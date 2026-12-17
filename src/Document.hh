#pragma once

#include "Keyboard.hh"

#include <QByteArray>

struct xkb_context;

namespace xkbmk {
auto ValidLayoutId(const QString& Id) -> bool;
auto ReadDocument(const QByteArray& Text) -> Result<LayoutSnapshot>;
auto WriteDocument(const LayoutSnapshot& Layout) -> QByteArray;
auto CompileSymbols(xkb_context* Context, const QByteArray& Data, const QByteArray& LayoutId = {}) -> Result<xkb_keymap*>;
auto MakeSymbols(const LayoutSnapshot& Layout) -> QByteArray;
auto ExportDocument(xkb_context* Context, const LayoutSnapshot& Layout) -> Result<QByteArray>;
} // namespace xkbmk
