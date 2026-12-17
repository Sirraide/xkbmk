#pragma once

#include <base/Base.hh>
#include <QString>
#include <QVariantList>
#include <span>
#include <string_view>
#include <vector>

struct xkb_keymap;

namespace xkbmk {
using namespace base;

struct Key {
    std::string_view Name;
    std::string_view Legend;
    double X, Y, Width = 1, Height = 1;
    constexpr auto IsCharacterKey() const -> bool { return Legend.empty(); }
};

struct LayoutSnapshot {
    QString Name, Id;
    QString Level3Selector;
    QString Level5Selector;
    std::vector<std::vector<std::vector<u32>>> Keys;
    std::vector<bool> EightLevelAlphabetic;
};

auto CaptureLayout(xkb_keymap* Map, unsigned Group) -> LayoutSnapshot;
void RemoveNumpadXf86Symbols(LayoutSnapshot& Layout);
auto MakeLegends(const LayoutSnapshot& Layout, bool Preview = false) -> QVariantList;
auto Ansi104() -> std::span<const Key>;
auto FormatScalar(char32_t Scalar) -> QString;
auto MakeLegends(xkb_keymap* Map = nullptr, unsigned Group = 0) -> QVariantList;
} // namespace xkbmk
