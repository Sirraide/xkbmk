#pragma once

#include "Keyboard.hh"
#include <QByteArray>

struct xkb_context;

namespace xkbmk {
auto ReadDocument(const QByteArray& Text) -> Result<LayoutSnapshot>;
auto WriteDocument(const LayoutSnapshot& Layout) -> QByteArray;
auto CompileSymbols(xkb_context* Context, const QByteArray& Data) -> Result<xkb_keymap*>;
auto MakeSymbols(const LayoutSnapshot& Layout) -> QByteArray;
auto ExportDocument(xkb_context* Context, const LayoutSnapshot& Layout) -> Result<QByteArray>;
}
