#include "Document.hh"
#include "LayoutSource.hh"

#include <clocale>
#include <QCoreApplication>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QQuickItem>
#include <xkbcommon/xkbcommon-compose.h>

using namespace xkbmk;

namespace {
auto ReadText(auto Lookup) -> QString {
    auto Size = Lookup(nullptr, 0);
    if (Size <= 0) return {};

    QByteArray Buffer(Size + 1, '\0');
    Lookup(Buffer.data(), static_cast<std::size_t>(Buffer.size()));
    return QString::fromUtf8(Buffer.constData(), Size);
}

auto EditingKey(xkb_keysym_t Symbol) -> int {
    switch (Symbol) {
        case XKB_KEY_BackSpace: return Qt::Key_Backspace;
        case XKB_KEY_Return:
        case XKB_KEY_KP_Enter: return Qt::Key_Return;
        case XKB_KEY_Delete:
        case XKB_KEY_KP_Delete: return Qt::Key_Delete;
        case XKB_KEY_Left:
        case XKB_KEY_KP_Left: return Qt::Key_Left;
        case XKB_KEY_Right:
        case XKB_KEY_KP_Right: return Qt::Key_Right;
        case XKB_KEY_Up:
        case XKB_KEY_KP_Up: return Qt::Key_Up;
        case XKB_KEY_Down:
        case XKB_KEY_KP_Down: return Qt::Key_Down;
        case XKB_KEY_Home:
        case XKB_KEY_KP_Home: return Qt::Key_Home;
        case XKB_KEY_End:
        case XKB_KEY_KP_End: return Qt::Key_End;
        default: return 0;
    }
}

auto IsTextShortcut(const QKeyEvent& Key) -> bool {
    return Key.matches(QKeySequence::Copy) or
           Key.matches(QKeySequence::Cut) or
           Key.matches(QKeySequence::Paste) or
           Key.matches(QKeySequence::Undo) or
           Key.matches(QKeySequence::Redo) or
           Key.matches(QKeySequence::SelectAll);
}
} // namespace

auto xkbmk::LayoutSource::StartLayoutTest(QObject* Field) -> QString {
    auto* Input = qobject_cast<QQuickItem*>(Field);
    if (not EditorMode or not Document or not Input)
        return tr("No keyboard layout is available to test.");

    StopLayoutTest();
    auto Map = CompileSymbols(Context, MakeSymbols(*Document));
    if (not Map) return QString::fromStdString(Map.error());
    defer { xkb_keymap_unref(Map.value()); };
    TestState = xkb_state_new(Map.value());
    if (not TestState) return tr("Could not initialise the test keyboard.");

    auto* Locale = std::setlocale(LC_CTYPE, nullptr);
    auto* ComposeTable = xkb_compose_table_new_from_locale(
        Context,
        Locale ? Locale : "C",
        XKB_COMPOSE_COMPILE_NO_FLAGS
    );

    if (ComposeTable) {
        TestCompose = xkb_compose_state_new(ComposeTable, XKB_COMPOSE_STATE_NO_FLAGS);
        xkb_compose_table_unref(ComposeTable);
    }

    TestField = Field;
    // Keep the session's input method out of this field while the test state supplies text.
    Input->setFlag(QQuickItem::ItemAcceptsInputMethod, false);
    Window->installEventFilter(this);
    return {};
}

void xkbmk::LayoutSource::ReleaseTestKeys() {
    for (auto Code : TestPressedKeys) xkb_state_update_key(TestState, Code, XKB_KEY_UP);
    TestPressedKeys.clear();
    if (TestCompose) xkb_compose_state_reset(TestCompose);
}

void xkbmk::LayoutSource::StopLayoutTest() {
    if (TestField and Window) Window->removeEventFilter(this);
    TestField.clear();
    TestPressedKeys.clear();
    if (TestCompose) xkb_compose_state_unref(std::exchange(TestCompose, nullptr));
    if (TestState) xkb_state_unref(std::exchange(TestState, nullptr));
}

bool xkbmk::LayoutSource::eventFilter(QObject* Object, QEvent* Event) {
    auto* Input = qobject_cast<QQuickItem*>(TestField.data());
    if (Object != Window or not TestState or not Input) return false;
    auto Type = Event->type();
    if (Type == QEvent::WindowDeactivate or not Input->hasActiveFocus()) {
        ReleaseTestKeys();
        return false;
    }

    if (Type == QEvent::ShortcutOverride) {
        Event->accept();
        return true;
    }

    if (Type != QEvent::KeyPress and Type != QEvent::KeyRelease) return false;
    auto& Key = *static_cast<QKeyEvent*>(Event);

    // Qt's Wayland backend provides the XKB keycode as the native scan code.
    auto Code = Key.nativeScanCode();
    if (not Code) return true;

    if (Type == QEvent::KeyRelease) {
        if (not Key.isAutoRepeat() and std::erase(TestPressedKeys, Code))
            xkb_state_update_key(TestState, Code, XKB_KEY_UP);
        return false;
    }

    auto Symbol = xkb_state_key_get_one_sym(TestState, Code);
    if (not Key.isAutoRepeat() and not std::ranges::contains(TestPressedKeys, Code)) {
        xkb_state_update_key(TestState, Code, XKB_KEY_DOWN);
        TestPressedKeys.push_back(Code);
    }
    if (not Key.isAutoRepeat() and Key.key() == Qt::Key_Escape) return false;
    if (IsTextShortcut(Key)) return false;

    QString Text;
    if (TestCompose and Symbol != XKB_KEY_NoSymbol) {
        xkb_compose_state_feed(TestCompose, Symbol);
        switch (xkb_compose_state_get_status(TestCompose)) {
            case XKB_COMPOSE_COMPOSING: return true;
            case XKB_COMPOSE_CANCELLED:
                xkb_compose_state_reset(TestCompose);
                return true;
            case XKB_COMPOSE_COMPOSED:
                Text = ReadText([&](char* Buffer, std::size_t Size) {
                    return xkb_compose_state_get_utf8(TestCompose, Buffer, Size);
                });
                xkb_compose_state_reset(TestCompose);
                break;
            case XKB_COMPOSE_NOTHING: break;
        }
    }

    if (auto Edit = EditingKey(Symbol); Edit and Text.isEmpty()) {
        QKeyEvent EditingEvent(
            QEvent::KeyPress,
            Edit,
            Key.modifiers(),
            Edit == Qt::Key_Return ? QStringLiteral("\r") : QString{},
            Key.isAutoRepeat()
        );

        QCoreApplication::sendEvent(Input, &EditingEvent);
        return true;
    }

    if (Text.isEmpty()) {
        Text = ReadText([&](char* Buffer, std::size_t Size) {
            return xkb_state_key_get_utf8(TestState, Code, Buffer, Size);
        });
    }

    if (not Text.isEmpty() and std::ranges::none_of(Text, [](QChar Character) {
        return Character.category() == QChar::Other_Control;
    })) {
        QInputMethodEvent Commit;
        Commit.setCommitString(Text);
        QCoreApplication::sendEvent(Input, &Commit);
    }
    return true;
}
