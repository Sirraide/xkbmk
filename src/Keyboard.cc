#include "Keyboard.hh"

#include <base/Text.hh>
#include <QChar>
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
    {"KPML", "", 20.5, 1.5, 1, 1},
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

auto SymbolLegend(xkb_keysym_t Symbol) -> QString {
    // Map dead keysyms to Unicode scalars because XKB’s Unicode conversion returns zero for them.
    switch (Symbol) {
        case XKB_KEY_NoSymbol: return {};
        case XKB_KEY_dead_grave: return FormatScalar(U'\u0300');
        case XKB_KEY_dead_acute: return FormatScalar(U'\u0301');
        case XKB_KEY_dead_circumflex: return FormatScalar(U'\u0302');
        case XKB_KEY_dead_tilde: return FormatScalar(U'\u0303');
        case XKB_KEY_dead_macron: return FormatScalar(U'\u0304');
        case XKB_KEY_dead_breve: return FormatScalar(U'\u0306');
        case XKB_KEY_dead_abovedot: return FormatScalar(U'\u0307');
        case XKB_KEY_dead_diaeresis: return FormatScalar(U'\u0308');
        case XKB_KEY_dead_abovering: return FormatScalar(U'\u030a');
        case XKB_KEY_dead_doubleacute: return FormatScalar(U'\u030b');
        case XKB_KEY_dead_caron: return FormatScalar(U'\u030c');
        case XKB_KEY_dead_cedilla: return FormatScalar(U'\u0327');
        case XKB_KEY_dead_ogonek: return FormatScalar(U'\u0328');
        case XKB_KEY_dead_iota: return FormatScalar(U'\u0345');
        case XKB_KEY_dead_voiced_sound: return FormatScalar(U'\u3099');
        case XKB_KEY_dead_semivoiced_sound: return FormatScalar(U'\u309a');
        case XKB_KEY_dead_belowdot: return FormatScalar(U'\u0323');
        case XKB_KEY_dead_hook: return FormatScalar(U'\u0309');
        case XKB_KEY_dead_horn: return FormatScalar(U'\u031b');
        case XKB_KEY_dead_stroke: return FormatScalar(U'\u0335');
        case XKB_KEY_dead_abovecomma: return FormatScalar(U'\u0313');
        case XKB_KEY_dead_abovereversedcomma: return FormatScalar(U'\u0314');
        case XKB_KEY_dead_doublegrave: return FormatScalar(U'\u030f');
        case XKB_KEY_dead_belowring: return FormatScalar(U'\u0325');
        case XKB_KEY_dead_belowmacron: return FormatScalar(U'\u0331');
        case XKB_KEY_dead_belowcircumflex: return FormatScalar(U'\u032d');
        case XKB_KEY_dead_belowtilde: return FormatScalar(U'\u0330');
        case XKB_KEY_dead_belowbreve: return FormatScalar(U'\u032e');
        case XKB_KEY_dead_belowdiaeresis: return FormatScalar(U'\u0324');
        case XKB_KEY_dead_invertedbreve: return FormatScalar(U'\u0311');
        case XKB_KEY_dead_belowcomma: return FormatScalar(U'\u0326');
        case XKB_KEY_dead_currency: return FormatScalar(U'\u00a4');
        case XKB_KEY_dead_lowline: return FormatScalar(U'\u0332');
        case XKB_KEY_dead_aboveverticalline: return FormatScalar(U'\u030d');
        case XKB_KEY_dead_belowverticalline: return FormatScalar(U'\u0329');
        case XKB_KEY_dead_longsolidusoverlay: return FormatScalar(U'\u0338');
        case XKB_KEY_dead_small_schwa: return FormatScalar(U'\u0259');
        case XKB_KEY_dead_capital_schwa: return FormatScalar(U'\u018f');
        case XKB_KEY_dead_a: return FormatScalar(U'a');
        case XKB_KEY_dead_A: return FormatScalar(U'A');
        case XKB_KEY_dead_e: return FormatScalar(U'e');
        case XKB_KEY_dead_E: return FormatScalar(U'E');
        case XKB_KEY_dead_i: return FormatScalar(U'i');
        case XKB_KEY_dead_I: return FormatScalar(U'I');
        case XKB_KEY_dead_o: return FormatScalar(U'o');
        case XKB_KEY_dead_O: return FormatScalar(U'O');
        case XKB_KEY_dead_u: return FormatScalar(U'u');
        case XKB_KEY_dead_U: return FormatScalar(U'U');
        case XKB_KEY_dead_greek: return QStringLiteral("Greek");
#ifdef XKB_KEY_dead_hamza
        case XKB_KEY_dead_hamza: return FormatScalar(U'\u0654');
#endif
#ifdef XKB_KEY_dead_apostrophe
        case XKB_KEY_dead_apostrophe: return FormatScalar(U'\u0027');
#endif
        default: break;
    }

    // Give invisible spaces visible legends and render other printable scalars directly.
    auto Scalar = xkb_keysym_to_utf32(Symbol);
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

    char Name[128]{};
    auto Length = xkb_keysym_get_name(Symbol, Name, sizeof Name);
    return Length > 0 ? QString::fromLatin1(Name).remove(QStringLiteral("KP_")) : QString{};
}
}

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

auto xkbmk::MakeLegends(xkb_keymap* Map, unsigned Group) -> QVariantList {
    auto* State = Map ? xkb_state_new(Map) : nullptr;
    defer { if (State) xkb_state_unref(State); };

    // Set the group so XKB can resolve per-key fallback before reading all levels.
    if (State) xkb_state_update_mask(State, 0, 0, 0, 0, 0, Group);

    QVariantList Result;
    for (const auto& Key : Ansi104()) {
        QStringList Levels;
        auto ShowAssignments = Key.Legend.empty();
        if (State) {
            auto Code = xkb_keymap_key_by_name(Map, Key.Name.data());
            if (Code != XKB_KEYCODE_INVALID) {
                auto Layout = xkb_state_key_get_layout(State, Code);
                if (Layout != XKB_LAYOUT_INVALID) {
                    auto Count = std::min(8u, xkb_keymap_num_levels_for_key(Map, Code, Layout));
                    for (unsigned Level = 0; Level < Count; ++Level) {
                        const xkb_keysym_t* Symbols = nullptr;
                        auto SymbolCount = xkb_keymap_key_get_syms_by_level(Map, Code, Layout, Level, &Symbols);
                        QStringList Labels;
                        for (int Index = 0; Index < SymbolCount; ++Index) {
                            auto Symbol = Symbols[Index];
                            auto Scalar = xkb_keysym_to_utf32(Symbol);

                            // Show Unicode and level selectors even on keys with a fixed legend.
                            ShowAssignments |=
                                (Scalar and c32{Scalar}.category() != text::CharCategory::ControlChar) or
                                Symbol == XKB_KEY_ISO_Level3_Shift or
                                Symbol == XKB_KEY_ISO_Level5_Shift;
                            Labels.append(SymbolLegend(Symbol));
                        }

                        Levels.append(Labels.join(QChar{u' '}));
                    }
                }
            }
        }

        Result.append(QVariantMap{
            {"X", Key.X},
            {"Y", Key.Y},
            {"Width", Key.Width},
            {"Height", Key.Height},
            {"Legend", ShowAssignments ? QString{} : QString::fromUtf8(Key.Legend)},
            {"Levels", ShowAssignments ? Levels : QStringList{}},
        });
    }
    return Result;
}
