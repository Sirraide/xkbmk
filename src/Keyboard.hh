#pragma once

#include <base/Base.hh>
#include <QString>
#include <QVariantList>
#include <string_view>
#include <span>
#include <vector>

struct xkb_keymap;

namespace xkbmk {
using namespace base;

struct Key {
    std::string_view Name;
    std::string_view Legend;
    double X, Y, Width = 1, Height = 1;
};

struct LayoutSnapshot {
    QString Name;
    std::vector<std::vector<std::vector<u32>>> Keys;
};

auto CaptureLayout(xkb_keymap* Map, unsigned Group) -> LayoutSnapshot;
auto MakeLegends(const LayoutSnapshot& Layout) -> QVariantList;
auto Ansi104() -> std::span<const Key>;
auto FormatScalar(char32_t Scalar) -> QString;
auto MakeLegends(xkb_keymap* Map = nullptr, unsigned Group = 0) -> QVariantList;
}
