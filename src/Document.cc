#include "Document.hh"

#include <base/Text.hh>
#include <nlohmann/json.hpp>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QUuid>
#include <xkbcommon/xkbcommon.h>

using namespace xkbmk;

namespace {
using Json = nlohmann::json;

auto SymbolName(u32 Symbol) -> std::string {
    char Name[128]{};
    auto Length = xkb_keysym_get_name(Symbol, Name, sizeof Name);
    if (Length <= 0 or static_cast<std::size_t>(Length) >= sizeof Name) return {};
    return {Name, static_cast<std::size_t>(Length)};
}

struct ActionName {
    std::string_view Name;
    u32 Symbol;
};

constexpr ActionName Actions[]{
    {"Escape", XKB_KEY_Escape},
    {"Tab", XKB_KEY_Tab},
    {"BackTab", XKB_KEY_ISO_Left_Tab},
    {"Enter", XKB_KEY_Return},
    {"Backspace", XKB_KEY_BackSpace},
    {"LeftShift", XKB_KEY_Shift_L},
    {"RightShift", XKB_KEY_Shift_R},
    {"LeftControl", XKB_KEY_Control_L},
    {"RightControl", XKB_KEY_Control_R},
    {"LeftAlt", XKB_KEY_Alt_L},
    {"RightAlt", XKB_KEY_Alt_R},
    {"LeftSuper", XKB_KEY_Super_L},
    {"RightSuper", XKB_KEY_Super_R},
    {"CapsLock", XKB_KEY_Caps_Lock},
    {"NumLock", XKB_KEY_Num_Lock},
    {"ScrollLock", XKB_KEY_Scroll_Lock},
    {"Menu", XKB_KEY_Menu},
    {"PrintScreen", XKB_KEY_Print},
    {"Pause", XKB_KEY_Pause},
    {"Left", XKB_KEY_Left},
    {"Right", XKB_KEY_Right},
    {"Up", XKB_KEY_Up},
    {"Down", XKB_KEY_Down},
    {"Delete", XKB_KEY_Delete},
    {"Insert", XKB_KEY_Insert},
    {"Home", XKB_KEY_Home},
    {"End", XKB_KEY_End},
    {"PageUp", XKB_KEY_Page_Up},
    {"PageDown", XKB_KEY_Page_Down},
    {"Level3Shift", XKB_KEY_ISO_Level3_Shift},
    {"Level5Shift", XKB_KEY_ISO_Level5_Shift},
    {"Level3Lock", XKB_KEY_ISO_Level3_Lock},
    {"Level5Lock", XKB_KEY_ISO_Level5_Lock},
    {"Level3Latch", XKB_KEY_ISO_Level3_Latch},
    {"Level5Latch", XKB_KEY_ISO_Level5_Latch},
    {"Compose", XKB_KEY_Multi_key},
    {"SystemRequest", XKB_KEY_Sys_Req},
    {"Break", XKB_KEY_Break},
    {"ReleaseInputGrab", XKB_KEY_XF86Ungrab},
    {"NextVideoMode", XKB_KEY_XF86Next_VMode},
    {"PreviousVideoMode", XKB_KEY_XF86Prev_VMode},
    {"SwitchToConsole1", XKB_KEY_XF86Switch_VT_1},
    {"SwitchToConsole2", XKB_KEY_XF86Switch_VT_2},
    {"SwitchToConsole3", XKB_KEY_XF86Switch_VT_3},
    {"SwitchToConsole4", XKB_KEY_XF86Switch_VT_4},
    {"SwitchToConsole5", XKB_KEY_XF86Switch_VT_5},
    {"SwitchToConsole6", XKB_KEY_XF86Switch_VT_6},
    {"SwitchToConsole7", XKB_KEY_XF86Switch_VT_7},
    {"SwitchToConsole8", XKB_KEY_XF86Switch_VT_8},
    {"SwitchToConsole9", XKB_KEY_XF86Switch_VT_9},
    {"SwitchToConsole10", XKB_KEY_XF86Switch_VT_10},
    {"SwitchToConsole11", XKB_KEY_XF86Switch_VT_11},
    {"SwitchToConsole12", XKB_KEY_XF86Switch_VT_12},
    {"Keypad0", XKB_KEY_KP_0},
    {"Keypad1", XKB_KEY_KP_1},
    {"Keypad2", XKB_KEY_KP_2},
    {"Keypad3", XKB_KEY_KP_3},
    {"Keypad4", XKB_KEY_KP_4},
    {"Keypad5", XKB_KEY_KP_5},
    {"Keypad6", XKB_KEY_KP_6},
    {"Keypad7", XKB_KEY_KP_7},
    {"Keypad8", XKB_KEY_KP_8},
    {"Keypad9", XKB_KEY_KP_9},
    {"KeypadDecimal", XKB_KEY_KP_Decimal},
    {"KeypadSeparator", XKB_KEY_KP_Separator},
    {"KeypadEnter", XKB_KEY_KP_Enter},
    {"KeypadAdd", XKB_KEY_KP_Add},
    {"KeypadSubtract", XKB_KEY_KP_Subtract},
    {"KeypadMultiply", XKB_KEY_KP_Multiply},
    {"KeypadDivide", XKB_KEY_KP_Divide},
    {"KeypadHome", XKB_KEY_KP_Home},
    {"KeypadEnd", XKB_KEY_KP_End},
    {"KeypadLeft", XKB_KEY_KP_Left},
    {"KeypadRight", XKB_KEY_KP_Right},
    {"KeypadUp", XKB_KEY_KP_Up},
    {"KeypadDown", XKB_KEY_KP_Down},
    {"KeypadPageUp", XKB_KEY_KP_Prior},
    {"KeypadPageDown", XKB_KEY_KP_Next},
    {"KeypadBegin", XKB_KEY_KP_Begin},
    {"KeypadInsert", XKB_KEY_KP_Insert},
    {"KeypadDelete", XKB_KEY_KP_Delete},
    {"F1", XKB_KEY_F1},
    {"F2", XKB_KEY_F2},
    {"F3", XKB_KEY_F3},
    {"F4", XKB_KEY_F4},
    {"F5", XKB_KEY_F5},
    {"F6", XKB_KEY_F6},
    {"F7", XKB_KEY_F7},
    {"F8", XKB_KEY_F8},
    {"F9", XKB_KEY_F9},
    {"F10", XKB_KEY_F10},
    {"F11", XKB_KEY_F11},
    {"F12", XKB_KEY_F12},
};

auto Encode(u32 Symbol) -> Json {
    if (Symbol == XKB_KEY_NoSymbol) return nullptr;

    auto Name = SymbolName(Symbol);
    if (Name.starts_with("dead_")) return Json{{"Dead", Name.substr(5)}};
    auto Action = std::ranges::find(Actions, Symbol, &ActionName::Symbol);
    if (Action != std::end(Actions)) return Json{{"Action", Action->Name}};
    if (auto Scalar = xkb_keysym_to_utf32(Symbol)) return Scalar;

    // Keep uncommon XKB assignments without treating their identifiers as Unicode.
    return Json{{"XkbKeysym", Symbol}};
}

auto Decode(const Json& Value) -> Result<u32> {
    if (Value.is_null()) return u32{0};
    if (Value.is_number_unsigned()) {
        auto Scalar = Value.get<uint64_t>();
        if (Scalar <= c32::max().value and (Scalar < 0xd800 or Scalar > 0xdfff)) {
            auto Symbol = xkb_utf32_to_keysym(static_cast<u32>(Scalar));
            if (Symbol) return Symbol;
        }
    }
    if (Value.is_object() and Value.size() == 1) {
        auto Item = Value.begin();
        if (Item.key() == "XkbKeysym" and Item->is_number_unsigned()) {
            auto Symbol = Item->get<uint64_t>();
            if (Symbol > 0 and Symbol <= XKB_KEYSYM_MAX) return static_cast<u32>(Symbol);
        }

        if (Item->is_string()) {
            auto Name = Item->get<std::string>();
            if (Item.key() == "Dead") {
                Name.insert(0, "dead_");
                if (auto Symbol = xkb_keysym_from_name(Name.c_str(), XKB_KEYSYM_NO_FLAGS)) return Symbol;
            } else if (Item.key() == "Action") {
                auto Action = std::ranges::find(Actions, std::string_view{Name}, &ActionName::Name);
                if (Action != std::end(Actions)) return Action->Symbol;
            }
        }
    }
    return Error("Invalid keyboard symbol.");
}

auto SupportedSelector(const QString& Name) -> bool {
    return Name == "RALT" or Name == "RWIN" or Name == "LWIN" or Name == "MENU" or Name == "CAPS";
}
} // namespace

auto xkbmk::ValidLayoutId(const QString& Id) -> bool {
    static const QRegularExpression Pattern(QStringLiteral(R"(^[A-Za-z][A-Za-z0-9_-]*\z)"));
    return Pattern.match(Id).hasMatch();
}

auto xkbmk::ReadDocument(const QByteArray& Text) -> Result<LayoutSnapshot> {
    if (Text.contains('\0')) return Error("Invalid keyboard document.");
    auto Root = Json::parse(Text.begin(), Text.end(), nullptr, false);
    if (not Root.is_object() or not Root.contains("Version") or Root["Version"] != 2 or
        not Root.contains("Geometry") or Root["Geometry"] != "ANSI-104" or
        not Root.contains("Name") or not Root["Name"].is_string() or
        not Root.contains("Id") or not Root["Id"].is_string() or
        not Root.contains("Keys") or not Root["Keys"].is_object() or
        not Root.contains("EightLevelTypes") or not Root["EightLevelTypes"].is_object())
        return Error("Invalid or unsupported keyboard document.");

    LayoutSnapshot Layout{};
    Layout.Name = QString::fromStdString(Root["Name"].get<std::string>());
    if (Layout.Name.isEmpty()) return Error("The keyboard document has no name.");
    Layout.Id = QString::fromStdString(Root["Id"].get<std::string>());
    if (not Layout.Id.isEmpty() and not ValidLayoutId(Layout.Id)) return Error("Invalid layout ID.");

    for (auto [Field, Selector] : {
        std::pair{"Level3Selector", &Layout.Level3Selector},
        std::pair{"Level5Selector", &Layout.Level5Selector},
    }) {
        auto Item = Root.find(Field);
        if (Item == Root.end() or not Item->is_string()) return Error("Invalid level selector.");
        *Selector = QString::fromStdString(Item->get<std::string>());
        if (not Selector->isEmpty() and not SupportedSelector(*Selector)) return Error("Unsupported level selector.");
    }

    if (not Layout.Level3Selector.isEmpty() and Layout.Level3Selector == Layout.Level5Selector)
        return Error("The level selectors must be different keys.");

    auto Geometry = Ansi104();
    Layout.Keys.resize(Geometry.size());
    Layout.EightLevelAlphabetic.resize(Geometry.size());
    const auto& Types = Root["EightLevelTypes"];
    for (auto Item = Root["Keys"].begin(); Item != Root["Keys"].end(); ++Item) {
        auto Key = std::ranges::find(Geometry, std::string_view{Item.key()}, &Key::Name);
        if (Key == Geometry.end() or not Key->IsCharacterKey() or not Item->is_array() or Item->size() > 8)
            return Error("Invalid physical key or level count.");

        auto Index = static_cast<std::size_t>(Key - Geometry.begin());
        auto& Levels = Layout.Keys[Index];
        for (const auto& Entry : *Item) {
            auto& Level = Levels.emplace_back();
            if (Entry.is_null()) continue;
            if (not Entry.is_array()) return Error("Invalid keyboard level.");
            for (const auto& Value : Entry) {
                auto Symbol = Try(Decode(Value));
                if (Symbol) Level.push_back(Symbol);
            }
        }

        if (Levels.size() <= 4) continue;
        auto Type = Types.find(Item.key());
        if (Type == Types.end()) return Error("Missing eight-level type for {}.", Item.key());
        if (*Type != "EIGHT_LEVEL" and *Type != "EIGHT_LEVEL_ALPHABETIC")
            return Error("Invalid eight-level type for {}.", Item.key());
        Layout.EightLevelAlphabetic[Index] = *Type == "EIGHT_LEVEL_ALPHABETIC";
    }
    return Layout;
}

auto xkbmk::WriteDocument(const LayoutSnapshot& Layout) -> QByteArray {
    Json Keys = Json::object();
    Json Types = Json::object();
    auto Geometry = Ansi104();
    for (std::size_t Index = 0; Index < Geometry.size(); ++Index) {
        if (not Geometry[Index].IsCharacterKey()) continue;
        Json Levels = Json::array();
        for (const auto& Level : Layout.Keys[Index]) {
            Json Symbols = Json::array();
            for (auto Symbol : Level) Symbols.push_back(Encode(Symbol));
            Levels.push_back(Symbols.empty() ? Json(nullptr) : std::move(Symbols));
        }
        auto Name = std::string{Geometry[Index].Name};
        if (Levels.size() > 4)
            Types[Name] = Layout.EightLevelAlphabetic[Index] ? "EIGHT_LEVEL_ALPHABETIC" : "EIGHT_LEVEL";
        Keys[Name] = std::move(Levels);
    }

    return QByteArray::fromStdString(Json{
        {"Version", 2},
        {"Geometry", "ANSI-104"},
        {"Name", Layout.Name.toStdString()},
        {"Id", Layout.Id.toStdString()},
        {"Level3Selector", SupportedSelector(Layout.Level3Selector) ? Layout.Level3Selector.toStdString() : ""},
        {"Level5Selector", SupportedSelector(Layout.Level5Selector) ? Layout.Level5Selector.toStdString() : ""},
        {"Keys", std::move(Keys)},
        {"EightLevelTypes", std::move(Types)},
    }.dump(2) + '\n');
}

auto xkbmk::MakeSymbols(const LayoutSnapshot& Layout) -> QByteArray {
    std::string Text =
        "default partial alphanumeric_keys modifier_keys keypad_keys\n"
        "xkb_symbols \"basic\" {\n";

    auto Name = Layout.Name;
    Name.replace(QChar{u'\\'}, QStringLiteral("\\\\")).replace(QChar{u'"'}, QStringLiteral("\\\""));
    Name.replace(QChar{u'\n'}, QChar{u' '}).replace(QChar{u'\r'}, QChar{u' '});
    Text += std::format("    name[Group1] = \"{}\";\n", Name.toStdString());

    auto Geometry = Ansi104();
    std::size_t MaxLevels = 0;
    for (std::size_t Index = 0; Index < Geometry.size(); ++Index) {
        const auto& Key = Geometry[Index];
        if (not Key.IsCharacterKey()) continue;

        const auto& Levels = Layout.Keys[Index];
        MaxLevels = std::max(MaxLevels, Levels.size());
        std::string Symbols;
        for (const auto& Level : Levels) {
            if (not Symbols.empty()) Symbols += ", ";
            if (Level.size() > 1) Symbols += "{ ";
            if (Level.empty()) Symbols += "NoSymbol";
            for (std::size_t Index = 0; Index < Level.size(); ++Index) {
                if (Index) Symbols += ", ";
                auto Name = SymbolName(Level[Index]);
                Symbols += Name.empty() ? "NoSymbol" : Name;
            }
            if (Level.size() > 1) Symbols += " }";
        }

        auto Type =
            Levels.size() > 4  ? (Layout.EightLevelAlphabetic[Index] ? "EIGHT_LEVEL_ALPHABETIC" : "EIGHT_LEVEL")
          : Levels.size() > 2  ? "FOUR_LEVEL"
          : Levels.size() == 2 ? (Key.Name.starts_with("KP") ? "KEYPAD" : "TWO_LEVEL")
                               : "ONE_LEVEL";

        if (
            Levels.size() == 2 and
            Levels[0].size() == 1 and
            Levels[1].size() == 1
        ) {
            auto Lower = Levels[0][0];
            auto Upper = Levels[1][0];
            if (
                Lower != Upper and
                xkb_keysym_to_upper(Lower) == Upper and
                xkb_keysym_to_lower(Upper) == Lower
            ) Type = "ALPHABETIC";
        }

        Text += std::format(
            "    replace key <{}> {{ type[Group1]=\"{}\", [ {} ] }};\n",
            Key.Name,
            Type,
            Symbols.empty() ? "NoSymbol" : Symbols
        );
    }

    auto Third = SupportedSelector(Layout.Level3Selector) ? Layout.Level3Selector : QStringLiteral("RALT");
    auto Fifth = SupportedSelector(Layout.Level5Selector) ? Layout.Level5Selector : QStringLiteral("RWIN");
    if (Third == Fifth) Fifth = Third == "RWIN" ? QStringLiteral("MENU") : QStringLiteral("RWIN");
    if (MaxLevels > 2)
        Text += std::format(
            "    replace key <{}> {{ [ ISO_Level3_Shift ] }};\n"
            "    modifier_map Mod5 {{ <{}> }};\n",
            Third.toStdString(),
            Third.toStdString()
        );
    if (MaxLevels > 4)
        Text += std::format(
            "    replace key <{}> {{ [ ISO_Level5_Shift ] }};\n"
            "    modifier_map Mod3 {{ <{}> }};\n",
            Fifth.toStdString(),
            Fifth.toStdString()
        );
    Text += "};\n";

    return QByteArray::fromStdString(Text);
}

auto xkbmk::ExportDocument(xkb_context* Context, const LayoutSnapshot& Layout) -> Result<QByteArray> {
    auto Data = MakeSymbols(Layout);
    auto* Map = Try(CompileSymbols(Context, Data));
    xkb_keymap_unref(Map);
    return Data;
}

auto xkbmk::CompileSymbols(
    xkb_context* Context,
    const QByteArray& Data,
    const QByteArray& LayoutId
) -> Result<xkb_keymap*> {
    // Compile by layout ID so validation follows the same rules as a user-installed layout.
    QTemporaryDir Root;
    auto Id = LayoutId.isEmpty() ? "xkbmk_" + QUuid::createUuid().toString(QUuid::Id128).toLatin1() : LayoutId;
    if (not Root.isValid() or not QDir(Root.path()).mkdir("symbols"))
        return Error("Could not create a temporary XKB directory.");

    QFile SymbolsFile(Root.filePath("symbols/" + QString::fromLatin1(Id)));
    if (
        not SymbolsFile.open(QIODevice::WriteOnly) or
        SymbolsFile.write(Data) != Data.size() or
        not SymbolsFile.flush()
    ) return Error("Could not stage the XKB symbols for validation.");
    SymbolsFile.close();

    auto* ValidationContext = xkb_context_new(XKB_CONTEXT_NO_DEFAULT_INCLUDES);
    if (not ValidationContext) return Error("Could not create an XKB validation context.");
    defer { xkb_context_unref(ValidationContext); };

    if (not xkb_context_include_path_append(ValidationContext, QFile::encodeName(Root.path()).constData()))
        return Error("Could not add the temporary XKB directory.");
    for (unsigned Index = 0; Index < xkb_context_num_include_paths(Context); ++Index)
        xkb_context_include_path_append(ValidationContext, xkb_context_include_path_get(Context, Index));

    xkb_rule_names Names{
        .rules = "evdev",
        .model = "pc104",
        .layout = Id.constData(),
        .variant = "",
        .options = "",
    };

    auto* Map = xkb_keymap_new_from_names(ValidationContext, &Names, XKB_KEYMAP_COMPILE_NO_FLAGS);
    if (not Map) return Error("Could not compile the XKB symbols file.");
    return Map;
}
