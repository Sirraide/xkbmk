#include "LayoutSource.hh"

#include <QRegularExpression>
#include <QVariant>
#include <base/Text.hh>
#include <xkbcommon/xkbcommon.h>

using namespace xkbmk;

namespace {
auto ParseScalar(const QString& Text) -> std::optional<u32> {
    if (Text.isEmpty()) return 0;
    u32 Scalar = 0;
    if (Text.startsWith(QStringLiteral("U+"), Qt::CaseInsensitive)) {
        static const QRegularExpression Codepoint(QStringLiteral("^U\\+[0-9a-f]{1,6}$"),
                                                  QRegularExpression::CaseInsensitiveOption);
        if (not Codepoint.match(Text).hasMatch()) return std::nullopt;
        Scalar = Text.mid(2).toUInt(nullptr, 16);
    } else if (Text.size() == 1 and not Text.front().isSurrogate()) {
        Scalar = Text.front().unicode();
    } else if (Text.size() == 2 and Text.front().isHighSurrogate() and Text.back().isLowSurrogate()) {
        Scalar = QChar::surrogateToUcs4(Text.front(), Text.back());
    } else {
        return std::nullopt;
    }

    if (not Scalar or Scalar > 0x10ffff or (Scalar >= 0xd800 and Scalar <= 0xdfff))
        return std::nullopt;
    auto Symbol = xkb_utf32_to_keysym(Scalar);
    if (not Symbol or xkb_keysym_to_utf32(Symbol) != Scalar) return std::nullopt;
    return Scalar;
}

auto IsAlphabetic(const std::vector<std::vector<u32>>& Levels) -> bool {
    bool HasPair = false;
    for (std::size_t Index = 0; Index < Levels.size(); Index += 2) {
        const auto& Lower = Levels[Index];
        auto Upper = Index + 1 < Levels.size() ? std::span<const u32>{Levels[Index + 1]} : std::span<const u32>{};
        if (Lower.empty() and Upper.empty()) continue;
        if (Lower.size() != 1 or Upper.size() != 1 or Lower[0] == Upper[0] or
            xkb_keysym_to_upper(Lower[0]) != Upper[0] or xkb_keysym_to_lower(Upper[0]) != Lower[0])
            return false;
        HasPair = true;
    }
    return HasPair;
}
}

auto xkbmk::LayoutSource::DescribeCodepoint(const QString& Text) -> QVariantMap {
    auto Scalar = ParseScalar(Text);
    if (not Scalar) return {{"Valid", false}};
    if (not *Scalar) return {{"Valid", true}, {"Characters", QString{}}, {"Names", QString{}}};

    auto Name = c32{*Scalar}.name();
    return {
        {"Valid", true},
        {"Characters", FormatScalar(*Scalar)},
        {"Names", Name ? QString::fromStdString(Name.value()) : QString{}},
    };
}

auto xkbmk::LayoutSource::EditRows(const LayoutSnapshot& Layout) const -> QVariantList {
    auto Rows = MakeLegends(Layout).at(static_cast<qsizetype>(*EditedKey)).toMap().value("Details").toList();
    while (Rows.size() < 8) Rows.append(QVariantMap{});
    return Rows;
}

auto xkbmk::LayoutSource::BeginKeyEdit(int Index) -> QVariantList {
    if (not EditorMode or not Document or Index < 0) return {};
    auto KeyIndex = static_cast<std::size_t>(Index);
    auto Geometry = Ansi104();
    if (KeyIndex >= Geometry.size() or not Geometry[KeyIndex].IsCharacterKey()) return {};

    EditedKey = KeyIndex;
    ResetDraft = false;
    return EditRows(*Document);
}

auto xkbmk::LayoutSource::ResetKeyEdit() -> QVariantList {
    if (not Document or not EditedKey) return {};
    ResetDraft = true;
    return EditRows(OriginalDocument);
}

auto xkbmk::LayoutSource::CommitKeyEdit(const QVariantMap& Changes) -> bool {
    if (not Document or not EditedKey) return false;
    auto Index = *EditedKey;
    const auto& Base = ResetDraft ? OriginalDocument : *Document;
    auto Levels = Base.Keys[Index];
    auto Alphabetic = Base.EightLevelAlphabetic[Index];
    auto PreviousCount = Levels.size();

    // Validate and apply the draft locally before replacing any document data.
    for (auto Entry = Changes.begin(); Entry != Changes.end(); ++Entry) {
        bool IsNumber = false;
        auto Level = Entry.key().toUInt(&IsNumber);
        auto Scalar = ParseScalar(Entry.value().toString());
        if (not IsNumber or Level >= 8 or not Scalar) return false;
        if (Level >= Levels.size()) {
            if (not *Scalar) continue;
            Levels.resize(Level + 1);
        }
        Levels[Level].clear();
        if (*Scalar) Levels[Level].push_back(xkb_utf32_to_keysym(*Scalar));
    }
    if (PreviousCount <= 4 and Levels.size() > 4) Alphabetic = IsAlphabetic(Levels);

    EditedKey.reset();
    if (Levels == Document->Keys[Index] and Alphabetic == Document->EightLevelAlphabetic[Index]) return true;
    Document->Keys[Index] = std::move(Levels);
    Document->EightLevelAlphabetic[Index] = Alphabetic;
    Window->setProperty("keyboardKeys", MakeLegends(*Document));
    RefreshDirty();
    return true;
}

void xkbmk::LayoutSource::RefreshDirty() {
    Window->setProperty("documentDirty", Document and
        (Document->Keys != SavedDocument.Keys or Document->EightLevelAlphabetic != SavedDocument.EightLevelAlphabetic));
}
