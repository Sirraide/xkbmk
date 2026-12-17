#include "Keyboard.hh"

#include <array>
#include <base/Text.hh>
#include <QChar>
#include <xkbcommon/xkbcommon-names.h>
#include <xkbcommon/xkbcommon.h>

using namespace xkbmk;

namespace {
constexpr Key Ansi104Keys[]{
    {"ESC", "Esc", 0, 0, 1, 1},
    {"FK01", "F1", 2, 0, 1, 1},
    {"FK02", "F2", 3, 0, 1, 1},
    {"FK03", "F3", 4, 0, 1, 1},
    {"FK04", "F4", 5, 0, 1, 1},
    {"FK05", "F5", 6.5, 0, 1, 1},
    {"FK06", "F6", 7.5, 0, 1, 1},
    {"FK07", "F7", 8.5, 0, 1, 1},
    {"FK08", "F8", 9.5, 0, 1, 1},
    {"FK09", "F9", 11, 0, 1, 1},
    {"FK10", "F10", 12, 0, 1, 1},
    {"FK11", "F11", 13, 0, 1, 1},
    {"FK12", "F12", 14, 0, 1, 1},
    {"TLDE", "", 0, 1.5, 1, 1},
    {"AE01", "", 1, 1.5, 1, 1},
    {"AE02", "", 2, 1.5, 1, 1},
    {"AE03", "", 3, 1.5, 1, 1},
    {"AE04", "", 4, 1.5, 1, 1},
    {"AE05", "", 5, 1.5, 1, 1},
    {"AE06", "", 6, 1.5, 1, 1},
    {"AE07", "", 7, 1.5, 1, 1},
    {"AE08", "", 8, 1.5, 1, 1},
    {"AE09", "", 9, 1.5, 1, 1},
    {"AE10", "", 10, 1.5, 1, 1},
    {"AE11", "", 11, 1.5, 1, 1},
    {"AE12", "", 12, 1.5, 1, 1},
    {"BKSP", "Backspace", 13, 1.5, 2, 1},
    {"TAB", "Tab", 0, 2.5, 1.5, 1},
    {"AD01", "", 1.5, 2.5, 1, 1},
    {"AD02", "", 2.5, 2.5, 1, 1},
    {"AD03", "", 3.5, 2.5, 1, 1},
    {"AD04", "", 4.5, 2.5, 1, 1},
    {"AD05", "", 5.5, 2.5, 1, 1},
    {"AD06", "", 6.5, 2.5, 1, 1},
    {"AD07", "", 7.5, 2.5, 1, 1},
    {"AD08", "", 8.5, 2.5, 1, 1},
    {"AD09", "", 9.5, 2.5, 1, 1},
    {"AD10", "", 10.5, 2.5, 1, 1},
    {"AD11", "", 11.5, 2.5, 1, 1},
    {"AD12", "", 12.5, 2.5, 1, 1},
    {"BKSL", "", 13.5, 2.5, 1.5, 1},
    {"CAPS", "Caps", 0, 3.5, 1.75, 1},
    {"AC01", "", 1.75, 3.5, 1, 1},
    {"AC02", "", 2.75, 3.5, 1, 1},
    {"AC03", "", 3.75, 3.5, 1, 1},
    {"AC04", "", 4.75, 3.5, 1, 1},
    {"AC05", "", 5.75, 3.5, 1, 1},
    {"AC06", "", 6.75, 3.5, 1, 1},
    {"AC07", "", 7.75, 3.5, 1, 1},
    {"AC08", "", 8.75, 3.5, 1, 1},
    {"AC09", "", 9.75, 3.5, 1, 1},
    {"AC10", "", 10.75, 3.5, 1, 1},
    {"AC11", "", 11.75, 3.5, 1, 1},
    {"RTRN", "Enter", 12.75, 3.5, 2.25, 1},
    {"LFSH", "Shift", 0, 4.5, 2.25, 1},
    {"AB01", "", 2.25, 4.5, 1, 1},
    {"AB02", "", 3.25, 4.5, 1, 1},
    {"AB03", "", 4.25, 4.5, 1, 1},
    {"AB04", "", 5.25, 4.5, 1, 1},
    {"AB05", "", 6.25, 4.5, 1, 1},
    {"AB06", "", 7.25, 4.5, 1, 1},
    {"AB07", "", 8.25, 4.5, 1, 1},
    {"AB08", "", 9.25, 4.5, 1, 1},
    {"AB09", "", 10.25, 4.5, 1, 1},
    {"AB10", "", 11.25, 4.5, 1, 1},
    {"RTSH", "Shift", 12.25, 4.5, 2.75, 1},
    {"LCTL", "Ctrl", 0, 5.5, 1.25, 1},
    {"LWIN", "Super", 1.25, 5.5, 1.25, 1},
    {"LALT", "Alt", 2.5, 5.5, 1.25, 1},
    {"SPCE", "", 3.75, 5.5, 6.25, 1},
    {"RALT", "Alt", 10, 5.5, 1.25, 1},
    {"RWIN", "Super", 11.25, 5.5, 1.25, 1},
    {"MENU", "Menu", 12.5, 5.5, 1.25, 1},
    {"RCTL", "Ctrl", 13.75, 5.5, 1.25, 1},
    {"PRSC", "Print", 15.25, 0, 1, 1},
    {"SCLK", "ScrLk", 16.25, 0, 1, 1},
    {"PAUS", "Pause", 17.25, 0, 1, 1},
    {"INS", "Ins", 15.25, 1.5, 1, 1},
    {"HOME", "Home", 16.25, 1.5, 1, 1},
    {"PGUP", "PgUp", 17.25, 1.5, 1, 1},
    {"DELE", "Del", 15.25, 2.5, 1, 1},
    {"END", "End", 16.25, 2.5, 1, 1},
    {"PGDN", "PgDn", 17.25, 2.5, 1, 1},
    {"UP", "↑", 16.25, 4.5, 1, 1},
    {"LEFT", "←", 15.25, 5.5, 1, 1},
    {"DOWN", "↓", 16.25, 5.5, 1, 1},
    {"RGHT", "→", 17.25, 5.5, 1, 1},
    {"NMLK", "Num", 18.5, 1.5, 1, 1},
    {"KPDV", "", 19.5, 1.5, 1, 1},
    {"KPMU", "", 20.5, 1.5, 1, 1},
    {"KPSU", "", 21.5, 1.5, 1, 1},
    {"KP7", "", 18.5, 2.5, 1, 1},
    {"KP8", "", 19.5, 2.5, 1, 1},
    {"KP9", "", 20.5, 2.5, 1, 1},
    {"KPAD", "", 21.5, 2.5, 1, 2},
    {"KP4", "", 18.5, 3.5, 1, 1},
    {"KP5", "", 19.5, 3.5, 1, 1},
    {"KP6", "", 20.5, 3.5, 1, 1},
    {"KP1", "", 18.5, 4.5, 1, 1},
    {"KP2", "", 19.5, 4.5, 1, 1},
    {"KP3", "", 20.5, 4.5, 1, 1},
    {"KPEN", "Enter", 21.5, 4.5, 1, 2},
    {"KP0", "", 18.5, 5.5, 2, 1},
    {"KPDL", "", 20.5, 5.5, 1, 1},
};
static_assert(std::size(Ansi104Keys) == 104);

auto DeadKeyScalar(xkb_keysym_t Symbol) -> char32_t {
    // Map dead keysyms to Unicode scalars because XKB’s Unicode conversion returns zero for them.
    switch (Symbol) {
        case XKB_KEY_dead_grave: return U'\u0300';
        case XKB_KEY_dead_acute: return U'\u0301';
        case XKB_KEY_dead_circumflex: return U'\u0302';
        case XKB_KEY_dead_tilde: return U'\u0303';
        case XKB_KEY_dead_macron: return U'\u0304';
        case XKB_KEY_dead_breve: return U'\u0306';
        case XKB_KEY_dead_abovedot: return U'\u0307';
        case XKB_KEY_dead_diaeresis: return U'\u0308';
        case XKB_KEY_dead_abovering: return U'\u030a';
        case XKB_KEY_dead_doubleacute: return U'\u030b';
        case XKB_KEY_dead_caron: return U'\u030c';
        case XKB_KEY_dead_cedilla: return U'\u0327';
        case XKB_KEY_dead_ogonek: return U'\u0328';
        case XKB_KEY_dead_iota: return U'\u0345';
        case XKB_KEY_dead_voiced_sound: return U'\u3099';
        case XKB_KEY_dead_semivoiced_sound: return U'\u309a';
        case XKB_KEY_dead_belowdot: return U'\u0323';
        case XKB_KEY_dead_hook: return U'\u0309';
        case XKB_KEY_dead_horn: return U'\u031b';
        case XKB_KEY_dead_stroke: return U'\u0335';
        case XKB_KEY_dead_abovecomma: return U'\u0313';
        case XKB_KEY_dead_abovereversedcomma: return U'\u0314';
        case XKB_KEY_dead_doublegrave: return U'\u030f';
        case XKB_KEY_dead_belowring: return U'\u0325';
        case XKB_KEY_dead_belowmacron: return U'\u0331';
        case XKB_KEY_dead_belowcircumflex: return U'\u032d';
        case XKB_KEY_dead_belowtilde: return U'\u0330';
        case XKB_KEY_dead_belowbreve: return U'\u032e';
        case XKB_KEY_dead_belowdiaeresis: return U'\u0324';
        case XKB_KEY_dead_invertedbreve: return U'\u0311';
        case XKB_KEY_dead_belowcomma: return U'\u0326';
        case XKB_KEY_dead_currency: return U'\u00a4';
        case XKB_KEY_dead_lowline: return U'\u0332';
        case XKB_KEY_dead_aboveverticalline: return U'\u030d';
        case XKB_KEY_dead_belowverticalline: return U'\u0329';
        case XKB_KEY_dead_longsolidusoverlay: return U'\u0338';
        case XKB_KEY_dead_small_schwa: return U'\u0259';
        case XKB_KEY_dead_capital_schwa: return U'\u018f';
        case XKB_KEY_dead_a: return U'a';
        case XKB_KEY_dead_A: return U'A';
        case XKB_KEY_dead_e: return U'e';
        case XKB_KEY_dead_E: return U'E';
        case XKB_KEY_dead_i: return U'i';
        case XKB_KEY_dead_I: return U'I';
        case XKB_KEY_dead_o: return U'o';
        case XKB_KEY_dead_O: return U'O';
        case XKB_KEY_dead_u: return U'u';
        case XKB_KEY_dead_U: return U'U';
#ifdef XKB_KEY_dead_hamza
        case XKB_KEY_dead_hamza: return U'\u0654';
#endif
#ifdef XKB_KEY_dead_apostrophe
        case XKB_KEY_dead_apostrophe: return U'\u0027';
#endif
        default: return 0;
    }
}

auto KeysymName(xkb_keysym_t Symbol) -> QString {
    char Name[128]{};
    auto Length = xkb_keysym_get_name(Symbol, Name, sizeof Name);
    return Length > 0 and static_cast<std::size_t>(Length) < sizeof Name
        ? QString::fromLatin1(Name, Length)
        : QString{};
}

auto SymbolLegend(xkb_keysym_t Symbol, char32_t Scalar) -> QString {
    if (Symbol == XKB_KEY_NoSymbol) return {};
    if (Symbol == XKB_KEY_dead_greek) return QStringLiteral("Greek");

    // Give invisible spaces visible legends and render other printable scalars directly.
    if (Scalar == U' ') return QStringLiteral("␠");
    if (Scalar == U'\u00a0') return QStringLiteral("NBSP");
    if (Scalar == U'\u202f') return QStringLiteral("NNBSP");
    if (Scalar and c32{Scalar}.category() != text::CharCategory::ControlChar)
        return FormatScalar(Scalar);

    switch (Symbol) {
        case XKB_KEY_ISO_Level3_Shift: return QStringLiteral("L3");
        case XKB_KEY_ISO_Level5_Shift: return QStringLiteral("L5");
        case XKB_KEY_ISO_Level3_Latch: return QStringLiteral("L3 latch");
        case XKB_KEY_ISO_Level5_Latch: return QStringLiteral("L5 latch");
        case XKB_KEY_ISO_Level3_Lock: return QStringLiteral("L3 lock");
        case XKB_KEY_ISO_Level5_Lock: return QStringLiteral("L5 lock");
        case XKB_KEY_KP_Insert: return QStringLiteral("Ins");
        case XKB_KEY_KP_Delete: return QStringLiteral("Del");
        case XKB_KEY_KP_Prior: return QStringLiteral("PgUp");
        case XKB_KEY_KP_Next: return QStringLiteral("PgDn");
        case XKB_KEY_KP_Left: return QStringLiteral("←");
        case XKB_KEY_KP_Right: return QStringLiteral("→");
        case XKB_KEY_KP_Up: return QStringLiteral("↑");
        case XKB_KEY_KP_Down: return QStringLiteral("↓");
        default: break;
    }

    return KeysymName(Symbol).remove(QStringLiteral("KP_"));
}
} // namespace

auto xkbmk::Ansi104() -> std::span<const Key> { return Ansi104Keys; }

auto xkbmk::FormatScalar(char32_t Scalar) -> QString {
    auto Text = QString::fromUcs4(&Scalar, 1);

    // Supply a dotted circle so an isolated combining mark has a visible base.
    using text::CharCategory;
    auto Category = c32{Scalar}.category();
    if (
        Category == CharCategory::NonSpacingMark or
        Category == CharCategory::CombiningSpacingMark or
        Category == CharCategory::EnclosingMark
    ) Text.prepend(QChar{u'◌'});
    return Text;
}

namespace {
auto UsesAlphabeticEightLevels(
    xkb_keymap* Map,
    xkb_keycode_t Code,
    xkb_layout_index_t Layout
) -> bool {
    auto LockIndex = xkb_keymap_mod_get_index(Map, XKB_MOD_NAME_CAPS);
    if (LockIndex >= std::numeric_limits<xkb_mod_mask_t>::digits) return false;
    auto Lock = xkb_mod_mask_t{1} << LockIndex;

    // An alphabetic type makes Caps Lock select the opposite member of every Shift pair.
    for (unsigned Level = 0; Level < 8; ++Level) {
        std::array<xkb_mod_mask_t, 32> Base{}, Partner{};
        auto BaseCount = xkb_keymap_key_get_mods_for_level(
            Map,
            Code,
            Layout,
            Level,
            Base.data(),
            Base.size()
        );

        auto PartnerCount = xkb_keymap_key_get_mods_for_level(
            Map,
            Code,
            Layout,
            Level ^ 1u,
            Partner.data(),
            Partner.size()
        );

        auto Match = rgs::any_of(std::span{Base}.first(BaseCount), [&](auto Mask) {
            return not(Mask & Lock) and
                   rgs::contains(std::span{Partner}.first(PartnerCount), Mask | Lock);
        });

        if (not Match) return false;
    }
    return true;
}
} // namespace

auto xkbmk::CaptureLayout(xkb_keymap* Map, unsigned Group) -> LayoutSnapshot {
    auto Geometry = Ansi104();
    LayoutSnapshot Snapshot{};
    Snapshot.Keys.resize(Geometry.size());
    Snapshot.EightLevelAlphabetic.resize(Geometry.size());
    if (not Map) return Snapshot;

    auto* State = xkb_state_new(Map);
    if (not State) return Snapshot;
    defer { xkb_state_unref(State); };

    // Resolve the effective group for each physical key before copying its levels.
    xkb_state_update_mask(State, 0, 0, 0, 0, 0, Group);
    Snapshot.Name = QString::fromUtf8(xkb_keymap_layout_get_name(Map, Group));
    if (Snapshot.Name.isEmpty()) Snapshot.Name = QStringLiteral("Layout %1").arg(Group + 1);

    for (std::size_t Index = 0; Index < Geometry.size(); ++Index) {
        auto Code = xkb_keymap_key_by_name(Map, Geometry[Index].Name.data());
        if (Code == XKB_KEYCODE_INVALID) continue;
        auto Layout = xkb_state_key_get_layout(State, Code);
        if (Layout == XKB_LAYOUT_INVALID) continue;

        auto Count = std::min(8u, xkb_keymap_num_levels_for_key(Map, Code, Layout));
        auto& Levels = Snapshot.Keys[Index];
        Levels.resize(Count);
        if (Count == 8 and Geometry[Index].IsCharacterKey())
            Snapshot.EightLevelAlphabetic[Index] = UsesAlphabeticEightLevels(Map, Code, Layout);

        for (unsigned Level = 0; Level < Count; ++Level) {
            const xkb_keysym_t* Symbols = nullptr;
            auto SymbolCount = xkb_keymap_key_get_syms_by_level(Map, Code, Layout, Level, &Symbols);
            if (SymbolCount <= 0) continue;
            Levels[Level].assign(Symbols, Symbols + SymbolCount);
            if (Level == 0) {
                auto Name = QString::fromLatin1(Geometry[Index].Name);
                if (Symbols[0] == XKB_KEY_ISO_Level3_Shift and Snapshot.Level3Selector.isEmpty())
                    Snapshot.Level3Selector = Name;
                if (Symbols[0] == XKB_KEY_ISO_Level5_Shift and Snapshot.Level5Selector.isEmpty())
                    Snapshot.Level5Selector = Name;
            }
        }
    }

    return Snapshot;
}

void xkbmk::RemoveNumpadXf86Symbols(LayoutSnapshot& Layout) {
    auto Geometry = Ansi104();
    Assert(Layout.Keys.size() == Geometry.size());

    for (std::size_t Index = 0; Index < Geometry.size(); ++Index) {
        if (not Geometry[Index].Name.starts_with("KP")) continue;
        for (auto& Level : Layout.Keys[Index])
            std::erase_if(Level, [](auto Symbol) { return KeysymName(Symbol).startsWith("XF86"); });
    }
}

auto xkbmk::MakeLegends(xkb_keymap* Map, unsigned Group) -> QVariantList {
    auto Layout = CaptureLayout(Map, Group);
    RemoveNumpadXf86Symbols(Layout);
    return MakeLegends(Layout, true);
}

auto xkbmk::MakeLegends(const LayoutSnapshot& Layout, bool Preview) -> QVariantList {
    auto Geometry = Ansi104();
    Assert(Layout.Keys.size() == Geometry.size());

    QVariantList Result;
    for (std::size_t Index = 0; Index < Geometry.size(); ++Index) {
        const auto& Key = Geometry[Index];
        QStringList Levels, UnicodeNames;
        QVariantList Details;
        auto ShowAssignments = Key.Legend.empty();
        xkb_keysym_t CommonSymbol = XKB_KEY_NoSymbol;
        QString CommonLabel;
        auto CanCentre = true;

        for (const auto& Symbols : Layout.Keys[Index]) {
            QStringList Labels, Codepoints, Names;
            for (auto Symbol : Symbols) {
                if (Symbol == XKB_KEY_NoSymbol) continue;

                auto Scalar = DeadKeyScalar(Symbol);
                if (not Scalar) Scalar = xkb_keysym_to_utf32(Symbol);
                auto Label = SymbolLegend(Symbol, Scalar);
                Labels.append(Label);
                auto Printable = Scalar and c32{Scalar}.category() != text::CharCategory::ControlChar;
                auto IsSelector = Symbol == XKB_KEY_ISO_Level3_Shift or Symbol == XKB_KEY_ISO_Level5_Shift;

                // Show Unicode and level selectors even on keys with a fixed legend.
                ShowAssignments |= Printable or IsSelector;

                // Match Unicode by codepoint and allow a level selector to centre in preview.
                auto CentredSymbol =
                    Printable              ? xkb_utf32_to_keysym(Scalar)
                  : Preview and IsSelector ? Symbol
                                           : XKB_KEY_NoSymbol;

                CanCentre &=
                    CentredSymbol != XKB_KEY_NoSymbol and
                    Labels.size() == 1 and
                    (CommonSymbol == XKB_KEY_NoSymbol or CentredSymbol == CommonSymbol);

                if (CanCentre and CommonSymbol == XKB_KEY_NoSymbol) {
                    CommonSymbol = CentredSymbol;
                    CommonLabel = Label;
                }

                auto Name = KeysymName(Symbol);
                auto Codepoint = QStringLiteral("—");
                if (Scalar) {
                    Codepoint = QString::fromStdString(std::format("U+{:04X}", static_cast<u32>(Scalar)));
                    if (auto UnicodeName = c32{Scalar}.name()) {
                        Name = QString::fromStdString(UnicodeName.value());
                        if (Preview) UnicodeNames.append(Name);
                    }
                }
                Codepoints.append(Codepoint);
                Names.append(Name);
            }

            Levels.append(Labels.join(QChar{u' '}));
            Details.append(QVariantMap{
                {"Characters", Labels.join(QChar{u'\n'})},
                {"Codepoints", Codepoints.join(QChar{u'\n'})},
                {"Names", Names.join(QChar{u'\n'})},
            });
        }

        auto Centre = CanCentre and CommonSymbol != XKB_KEY_NoSymbol;
        Result.append(QVariantMap{
            {"X", Key.X},
            {"Y", Key.Y},
            {"Width", Key.Width},
            {"Height", Key.Height},
            {"IsCharacterKey", Key.IsCharacterKey()},
            {
                "Legend",
                Centre          ? CommonLabel
              : ShowAssignments ? QString{}
                                : QString::fromUtf8(Key.Legend)
            },
            {"Levels", ShowAssignments and not Centre ? Levels : QStringList{}},
            {"Details", Key.Legend.empty() ? Details : QVariantList{}},
            {"UnicodeNames", std::move(UnicodeNames)},
        });
    }
    return Result;
}
