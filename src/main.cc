#include "Keyboard.hh"

#include <base/Clopts.hh>
#include <vector>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QScreen>
#include <sys/mman.h>
#include <unistd.h>
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>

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

struct LayoutSource : QObject {
    LIBBASE_IMMOVABLE(LayoutSource);
    Q_OBJECT

public:
    // A Wayland seat groups input devices for one user, such as a keyboard and pointer.
    struct Seat {
        uint32_t Name;
        wl_seat* Handle;
        bool HasKeyboard = false;
    };

    QObject* Window = nullptr;
    xkb_context* Context;
    wl_registry* Registry = nullptr;
    wl_keyboard* Keyboard = nullptr;
    xkb_keymap* Map = nullptr;
    std::vector<Seat> Seats;
    std::optional<LayoutSnapshot> Document;
    std::optional<std::size_t> Active;
    std::optional<unsigned> Group;
    bool Focused = false;
    bool PublishedFocus = false;
    bool EditorMode;

    LayoutSource(bool EditorMode, xkb_context* Context) : Context(Context), EditorMode(EditorMode) {}
    ~LayoutSource() override { Stop(); }

    void Stop() {
        DropKeyboard();
        for (auto& Seat : Seats) ReleaseSeat(Seat.Handle);
        Seats.clear();
        if (Registry) wl_registry_destroy(Registry);
        Registry = nullptr;
    }

    Q_INVOKABLE void UseCurrentLayout() {
        if (
            not EditorMode or
            Document or
            not Window->property("currentLayoutAvailable").toBool()
        ) return;

        auto Snapshot = CaptureLayout(Map, Group.value_or(0));
        if (Snapshot.Name.isEmpty()) {
            Show(QStringLiteral("Could not copy the current layout."), true);
            return;
        }

        // Stop listening once the editor owns a copy of the selected group.
        Document.emplace(std::move(Snapshot));
        Stop();
        Window->setProperty("keyboardKeys", MakeLegends(*Document));
        Show(Document->Name);
        Window->setProperty("layoutLoaded", true);
    }

    static void ReleaseSeat(wl_seat* Handle) {
        // Older seats have no release request, so only destroy the local proxy.
        if (wl_seat_get_version(Handle) >= WL_SEAT_RELEASE_SINCE_VERSION) wl_seat_release(Handle);
        else wl_seat_destroy(Handle);
    }

    void DropKeyboard() {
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

    void Show(QString Status, bool Clear = false) {
        Window->setProperty("layoutStatus", std::move(Status));
        if (Clear) {
            if (EditorMode) Window->setProperty("currentLayoutAvailable", false);
            else Window->setProperty("keyboardKeys", MakeLegends());
        }
    }

    void Refresh() {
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
            Show(Available ? QString{} : QStringLiteral("Focus the editor to read the current layout."));
            return;
        }

        auto Index = Group.value_or(0);
        auto Name = QString::fromUtf8(xkb_keymap_layout_get_name(Map, Index));
        if (Name.isEmpty()) Name = QStringLiteral("Layout %1").arg(Index + 1);
        Show(Focused ? Name : QStringLiteral("Last observed: %1").arg(Name));
        Window->setProperty("keyboardKeys", MakeLegends(Map, Index));
    }

    void SelectSeat() {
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
            .modifiers = [](void* Data, wl_keyboard*, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t Group) {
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

    void Start(wl_display* Display) {
        static constexpr wl_registry_listener Listener{
            .global = [](void* Data, wl_registry* Registry, uint32_t Name, const char* Interface, uint32_t Version) {
                if (std::string_view{Interface} != wl_seat_interface.name) return;

                auto& Self = *static_cast<LayoutSource*>(Data);
                auto* Handle = static_cast<wl_seat*>(wl_registry_bind(Registry, Name, &wl_seat_interface, std::min(Version, 5u)));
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
};
}

int main(int Argc, char** Argv) {
    using Options = cmd::clopts<
        cmd::flag<"--preview", "Preview the active Wayland keyboard layout">,
        cmd::help<>
    >;

    auto Parsed = Options::parse(Argc, Argv, [](std::string&& Message) -> bool {
        std::println(stderr, "xkbmk: {}", Message);
        std::exit(2);
    });

    auto EditorMode = not Parsed.get<"--preview">();

    int QtArgc = 1;
    char* QtArgv[]{Argv[0], nullptr};
    if (not qEnvironmentVariableIsSet("QT_QPA_PLATFORM")) qputenv("QT_QPA_PLATFORM", "wayland");
    QGuiApplication App(QtArgc, QtArgv);

    auto* Context = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (not Context) return 1;
    defer { xkb_context_unref(Context); };

    // Set the starting size before QML creates the visible window.
    auto PreviewSize = QSize{1600, 550};
    if (auto* Screen = App.primaryScreen()) {
        auto Available = Screen->availableSize();
        Available.rheight() = std::max(1, Available.height() - 32);
        PreviewSize = PreviewSize.boundedTo(Available);
    }

    LayoutSource Source{EditorMode, Context};
    QQmlApplicationEngine Engine;
    Engine.setInitialProperties({
        {"keyboardKeys", EditorMode ? QVariantList{} : MakeLegends()},
        {"editorMode", EditorMode},
        {"layoutSource", QVariant::fromValue(static_cast<QObject*>(&Source))},
        {"width", PreviewSize.width()},
        {"height", PreviewSize.height()},
    });
    Engine.load(QUrl{QStringLiteral("qrc:/qt/qml/Xkbmk/Preview.qml")});
    if (Engine.rootObjects().isEmpty()) return 1;

    Source.Window = Engine.rootObjects().front();

#if QT_CONFIG(wayland)
    // Reuse Qt’s Wayland connection so keyboard focus events refer to our window.
    if (auto* Native = App.nativeInterface<QNativeInterface::QWaylandApplication>())
        Source.Start(Native->display());
    else
#endif
        Source.Show(QStringLiteral("A native Wayland session is required."));

    return App.exec();
}

#include "main.moc"
