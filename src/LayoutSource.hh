#pragma once

#include "Keyboard.hh"

#include <QObject>

struct wl_display;
struct wl_keyboard;
struct wl_registry;
struct wl_seat;
struct xkb_context;

namespace xkbmk {
class LayoutSource : public QObject {
    LIBBASE_IMMOVABLE(LayoutSource);
    Q_OBJECT

public:
    LayoutSource(bool EditorMode, xkb_context* Context);
    ~LayoutSource() override;

    void Start(QObject& View, wl_display* Display);
    Q_INVOKABLE void UseCurrentLayout();
    Q_INVOKABLE auto SystemLayouts() const -> QVariantList;
    Q_INVOKABLE auto OpenSystemLayout(const QString& Layout, const QString& Variant) -> QString;

private:
    // A Wayland seat groups input devices for one user, such as a keyboard and pointer.
    struct Seat {
        uint32_t Name;
        wl_seat* Handle;
        bool HasKeyboard = false;
    };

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

    QObject* Window = nullptr;

    void Stop();
    void LoadDocument(LayoutSnapshot Snapshot);
    static void ReleaseSeat(wl_seat* Handle);
    void DropKeyboard();
    void Show(QString Status, bool Clear = false);
    void Refresh();
    void SelectSeat();
};
}
