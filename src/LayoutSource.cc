#include "LayoutSource.hh"

#include <QFileInfo>
#include <QSet>
#include <QVariant>
#include <sys/mman.h>
#include <unistd.h>
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbregistry.h>

using namespace xkbmk;

namespace {
auto ReadKeymap(xkb_context* Context, uint32_t Format, int Fd, uint32_t Size) -> Result<xkb_keymap*> {
    // The compositor hands us ownership of the keymap file descriptor.
    defer { close(Fd); };
    if (Format != WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1 or Size < 2)
        return Error("Unsupported Wayland keymap format.");

    // Map the compositor’s keymap payload privately for parsing.
    auto* Buffer = mmap(nullptr, Size, PROT_READ, MAP_PRIVATE, Fd, 0);
    if (Buffer == MAP_FAILED) return Error("Could not read the Wayland keymap.");
    defer { munmap(Buffer, Size); };

    auto* Text = static_cast<const char*>(Buffer);
    if (Text[Size - 1] != '\0') return Error("Invalid Wayland keymap.");

    // Pass the keymap text without the protocol’s trailing null byte.
    auto* Map = xkb_keymap_new_from_buffer(
        Context,
        Text,
        Size - 1,
        XKB_KEYMAP_FORMAT_TEXT_V1,
        XKB_KEYMAP_COMPILE_NO_FLAGS
    );

    if (not Map) return Error("Could not compile the Wayland keymap.");
    return Map;
}

} // namespace

xkbmk::LayoutSource::LayoutSource(bool EditorMode, xkb_context* Context)
    : Context(Context), EditorMode(EditorMode) {}

xkbmk::LayoutSource::~LayoutSource() {
    StopLayoutTest();
    Stop();
    if (ImportedMap) xkb_keymap_unref(ImportedMap);
}

void xkbmk::LayoutSource::Stop() {
    DropKeyboard();
    for (auto& Seat : Seats) ReleaseSeat(Seat.Handle);
    Seats.clear();
    if (Registry) wl_registry_destroy(Registry);
    Registry = nullptr;
}

void xkbmk::LayoutSource::NewBlankLayout() {
    if (not EditorMode) return;

    auto Snapshot = CaptureLayout(nullptr, 0);
    Snapshot.Name = tr("Untitled Layout");
    LoadDocument(std::move(Snapshot));
}

void xkbmk::LayoutSource::UseCurrentLayout() {
    if (
        not EditorMode or
        not Window->property("currentLayoutAvailable").toBool()
    ) return;

    auto Snapshot = CaptureLayout(Map, Group.value_or(0));
    if (Snapshot.Name.isEmpty()) {
        Show(QStringLiteral("Could not copy the current layout."), true);
        return;
    }

    LoadDocument(std::move(Snapshot));
}

auto xkbmk::LayoutSource::SystemLayouts() const -> QVariantList {
    auto* RegistryContext = rxkb_context_new(RXKB_CONTEXT_NO_FLAGS);
    if (not RegistryContext) return {};
    defer { rxkb_context_unref(RegistryContext); };
    if (not rxkb_context_parse(RegistryContext, "evdev")) return {};

    // Wayland provides group names, so pin registry entries with matching descriptions.
    QSet<QString> EnabledNames;
    if (Map) {
        for (unsigned Index = 0; Index < xkb_keymap_num_layouts(Map); ++Index) {
            auto Name = QString::fromUtf8(xkb_keymap_layout_get_name(Map, Index));
            if (not Name.isEmpty()) EnabledNames.insert(Name.toCaseFolded());
        }
    }

    // The registry advertises ‘custom’ even when no such layout exists.
    auto IncludePaths = std::views::iota(0u, xkb_context_num_include_paths(Context));
    auto HasCustomSymbols = std::ranges::any_of(IncludePaths, [&](unsigned Index) {
        auto Path = QString::fromLocal8Bit(xkb_context_include_path_get(Context, Index));
        QFileInfo Symbols(Path + QStringLiteral("/symbols/custom"));
        return Symbols.isFile() and Symbols.isReadable();
    });

    QVariantList Layouts;
    for (auto* Entry = rxkb_layout_first(RegistryContext); Entry; Entry = rxkb_layout_next(Entry)) {
        auto Layout = QString::fromUtf8(rxkb_layout_get_name(Entry));
        if (Layout == QStringLiteral("custom") and not HasCustomSymbols) continue;
        auto Variant = QString::fromUtf8(rxkb_layout_get_variant(Entry));
        auto Name = QString::fromUtf8(rxkb_layout_get_description(Entry));
        auto Identifier = Variant.isEmpty() ? Layout : QStringLiteral("%1 (%2)").arg(Layout, Variant);
        if (Name.isEmpty()) Name = Identifier;
        Layouts.append(QVariantMap{
            {"Name", Name},
            {"Layout", Layout},
            {"Variant", Variant},
            {"Identifier", Identifier},
            {"Pinned", EnabledNames.contains(Name.toCaseFolded())},
        });
    }

    std::ranges::sort(Layouts, [](const auto& Left, const auto& Right) {
        auto A = Left.toMap();
        auto B = Right.toMap();
        auto PinnedA = A.value("Pinned").toBool();
        auto PinnedB = B.value("Pinned").toBool();
        if (PinnedA != PinnedB) return PinnedA;
        auto Order = QString::localeAwareCompare(A.value("Name").toString(), B.value("Name").toString());
        return Order != 0 ? Order < 0 : A.value("Identifier").toString() < B.value("Identifier").toString();
    });
    return Layouts;
}

auto xkbmk::LayoutSource::OpenSystemLayout(const QString& Layout, const QString& Variant) -> QString {
    if (not EditorMode or Layout.isEmpty()) return QStringLiteral("Choose a system layout.");

    auto LayoutName = Layout.toUtf8();
    auto VariantName = Variant.toUtf8();
    xkb_rule_names Names{
        .rules = "evdev",
        .model = "pc104",
        .layout = LayoutName.constData(),
        .variant = VariantName.constData(),
        .options = "",
    };

    auto* Keymap = xkb_keymap_new_from_names(Context, &Names, XKB_KEYMAP_COMPILE_NO_FLAGS);
    if (not Keymap) return QStringLiteral("Could not load the selected system layout.");
    defer { xkb_keymap_unref(Keymap); };

    auto Snapshot = CaptureLayout(Keymap, 0);
    if (Snapshot.Name.isEmpty()) return QStringLiteral("Could not copy the selected system layout.");
    if (Variant.isEmpty() and not InstalledMetadata(Layout).isEmpty()) Snapshot.Id = Layout;
    LoadDocument(std::move(Snapshot));
    return {};
}

void xkbmk::LayoutSource::LoadDocument(LayoutSnapshot Snapshot) {
    RemoveNumpadXf86Symbols(Snapshot);
    auto Geometry = Ansi104();
    Assert(Snapshot.Keys.size() == Geometry.size());
    for (std::size_t Index = 0; Index < Geometry.size(); ++Index)
        if (not Geometry[Index].IsCharacterKey())
            Snapshot.Keys[Index].clear();

    Document.emplace(std::move(Snapshot));
    OriginalDocument = *Document;
    SavedDocument = *Document;
    EditedKey.reset();
    RefreshDirty();
    SavePath.clear();
    ExportPath.clear();
    OriginalPath.clear();
    Window->setProperty("keyboardKeys", MakeLegends(*Document));
    Window->setProperty("layoutName", Document->Name);
    Window->setProperty("layoutId", Document->Id);
    Show({});
    Window->setProperty("layoutLoaded", true);
}

void xkbmk::LayoutSource::ReleaseSeat(wl_seat* Handle) {
    // Older seats have no release request, so only destroy the local proxy.
    if (wl_seat_get_version(Handle) >= WL_SEAT_RELEASE_SINCE_VERSION) wl_seat_release(Handle);
    else wl_seat_destroy(Handle);
}

void xkbmk::LayoutSource::DropKeyboard() {
    if (Keyboard) {
        if (wl_keyboard_get_version(Keyboard) >= WL_KEYBOARD_RELEASE_SINCE_VERSION)
            wl_keyboard_release(Keyboard);
        else
            wl_keyboard_destroy(Keyboard);
    }

    // Discard the layout state associated with the departing keyboard.
    if (Map) xkb_keymap_unref(Map);
    Keyboard = nullptr;
    Map = nullptr;
    Group.reset();
    Focused = false;
    Active.reset();
}

void xkbmk::LayoutSource::Show(QString Status, bool Clear) {
    if (
        not EditorMode or
        not Document or
        not Clear
    ) Window->setProperty("layoutStatus", std::move(Status));

    if (Clear) {
        if (EditorMode) Window->setProperty("currentLayoutAvailable", false);
        else Window->setProperty("keyboardKeys", MakeLegends());
    }
}

void xkbmk::LayoutSource::Refresh() {
    if (not Map) return;

    // Wait for the compositor to identify the active group when there are multiple layouts.
    auto Count = xkb_keymap_num_layouts(Map);
    if ((not Group and Count != 1) or Group.value_or(0) >= Count) {
        Show(QStringLiteral("Waiting for the selected layout…"), true);
        return;
    }

    if (EditorMode) {
        auto Available = Count == 1 or Focused;
        Window->setProperty("currentLayoutAvailable", Available);
        if (not Document) {
            Show(Available
                ? QString{}
                : QStringLiteral("Focus the editor to read the current layout.")
            );
        }
        return;
    }

    auto Index = Group.value_or(0);
    auto Name = QString::fromUtf8(xkb_keymap_layout_get_name(Map, Index));
    if (Name.isEmpty()) Name = QStringLiteral("Layout %1").arg(Index + 1);
    Show(Focused ? Name : QStringLiteral("Last observed: %1").arg(Name));
    Window->setProperty("keyboardKeys", MakeLegends(Map, Index));
}

void xkbmk::LayoutSource::SelectSeat() {
    static constexpr wl_keyboard_listener Listener{
        .keymap = [](void* Data, wl_keyboard*, uint32_t Format, int32_t Fd, uint32_t Size) {
            auto& Self = *static_cast<LayoutSource*>(Data);
            auto NewMap = ReadKeymap(Self.Context, Format, Fd, Size);

            if (Self.Map) xkb_keymap_unref(Self.Map);
            Self.Map = NewMap ? NewMap.value() : nullptr;

            if (NewMap) Self.Refresh();
            else Self.Show(QString::fromStdString(NewMap.error()), true);
        },

        // Enter and leave report when a window gains or loses keyboard focus.
        .enter = [](void* Data, wl_keyboard*, uint32_t, wl_surface*, wl_array*) {
            auto& Self = *static_cast<LayoutSource*>(Data);
            Self.Focused = true;
            if (Self.EditorMode) {
                // Wait for the group that follows this focus event.
                Self.Group.reset();
                Self.Refresh();
            }
        },
        .leave = [](void* Data, wl_keyboard*, uint32_t, wl_surface*) {
            auto& Self = *static_cast<LayoutSource*>(Data);
            Self.Focused = false;
            Self.PublishedFocus = false;
            Self.Refresh();
        },

        // Ignore keystrokes and repeat settings because the preview only needs the active group.
        .key = [](void*, wl_keyboard*, uint32_t, uint32_t, uint32_t, uint32_t) {},

        // The modifiers event carries the active XKB group alongside the modifier masks.
        .modifiers = [](
            void* Data,
            wl_keyboard*,
            uint32_t,
            uint32_t,
            uint32_t,
            uint32_t,
            uint32_t Group
        ) {
            auto& Self = *static_cast<LayoutSource*>(Data);
            if (Self.Group == Group and Self.Focused == Self.PublishedFocus) return;
            Self.Group = Group;
            Self.PublishedFocus = Self.Focused;
            Self.Refresh();
        },
        .repeat_info = [](void*, wl_keyboard*, int32_t, int32_t) {},
    };

    // Keep using the current seat while it still has a keyboard.
    if (Active and Seats[*Active].HasKeyboard) return;
    DropKeyboard();

    Show(QStringLiteral("Waiting for a Wayland keyboard…"), true);
    auto Candidate = rgs::find(Seats, true, &Seat::HasKeyboard);
    if (Candidate == Seats.end()) return;

    // Obtain a keyboard proxy to receive keymap, focus and group events for this seat.
    Active = static_cast<std::size_t>(Candidate - Seats.begin());
    Keyboard = wl_seat_get_keyboard(Seats[*Active].Handle);
    wl_keyboard_add_listener(Keyboard, &Listener, this);
}

void xkbmk::LayoutSource::Start(QObject& View, wl_display* Display) {
    Window = &View;
    if (not Display) {
        Show(QStringLiteral("A native Wayland session is required."));
        return;
    }

    static constexpr wl_registry_listener Listener{
        .global = [](
            void* Data,
            wl_registry* Registry,
            uint32_t Name,
            const char* Interface,
            uint32_t Version
        ) {
            if (std::string_view{Interface} != wl_seat_interface.name) return;

            auto& Self = *static_cast<LayoutSource*>(Data);
            auto* Handle = static_cast<wl_seat*>(wl_registry_bind(
                Registry,
                Name,
                &wl_seat_interface,
                std::min(Version, 5u)
            ));

            Self.Seats.push_back({Name, Handle});

            // Seat capabilities report whether a keyboard is currently available.
            static constexpr wl_seat_listener SeatListener{
                .capabilities = [](void* Data, wl_seat* Handle, uint32_t Capabilities) {
                    auto& Self = *static_cast<LayoutSource*>(Data);
                    auto Entry = rgs::find(Self.Seats, Handle, &Seat::Handle);
                    Assert(Entry != Self.Seats.end());

                    Entry->HasKeyboard = (Capabilities & WL_SEAT_CAPABILITY_KEYBOARD) != 0;
                    Self.SelectSeat();
                },
                .name = [](void*, wl_seat*, const char*) {},
            };

            wl_seat_add_listener(Handle, &SeatListener, Data);
        },
        .global_remove = [](void* Data, wl_registry*, uint32_t Name) {
            auto& Self = *static_cast<LayoutSource*>(Data);
            auto Entry = rgs::find(Self.Seats, Name, &Seat::Name);
            if (Entry == Self.Seats.end()) return;

            // Adjust the active seat index before erasing the entry.
            auto Index = static_cast<std::size_t>(Entry - Self.Seats.begin());
            if (Self.Active == Index) Self.DropKeyboard();
            else if (Self.Active and Index < *Self.Active) --*Self.Active;

            ReleaseSeat(Entry->Handle);
            Self.Seats.erase(Entry);
            Self.SelectSeat();
        },
    };

    Registry = wl_display_get_registry(Display);
    wl_registry_add_listener(Registry, &Listener, this);
}
