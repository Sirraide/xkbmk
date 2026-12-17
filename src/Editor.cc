#include "Editor.hh"

#include "LayoutSource.hh"

#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QScreen>
#include <QSettings>
#include <QWindow>
#include <xkbcommon/xkbcommon.h>

using namespace xkbmk;

auto xkbmk::Editor::Run(char* ProgramName, bool EditorMode) -> int {
    int QtArgc = 1;
    char* QtArgv[]{ProgramName, nullptr};
    if (not qEnvironmentVariableIsSet("QT_QPA_PLATFORM")) qputenv("QT_QPA_PLATFORM", "wayland");
    QGuiApplication App(QtArgc, QtArgv);
    App.setOrganizationName("xkbmk");
    App.setApplicationName("xkbmk");

    auto* Context = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (not Context) return 1;
    defer { xkb_context_unref(Context); };

    // Restore the saved size and let the compositor place the window.
    QSettings Settings;
    auto SizeKey = QStringLiteral("Window/Size");
    auto WindowSize = Settings.value(SizeKey).toSize();
    if (WindowSize.isEmpty()) {
        WindowSize = QSize{1'600, 550};
        if (auto* Screen = App.primaryScreen()) {
            auto Available = Screen->availableSize();
            Available.rheight() = std::max(1, Available.height() - 32);
            WindowSize = WindowSize.boundedTo(Available);
        }
    }

    LayoutSource Source{EditorMode, Context};
    QQmlApplicationEngine Engine;
    Engine.setInitialProperties({
        {"fontFamilies", QFontDatabase::families()},
        {"keyboardFont", LayoutSource::KeyboardFont()},
        {"keyboardKeys", EditorMode ? QVariantList{} : MakeLegends()},
        {"editorMode", EditorMode},
        {"layoutSource", QVariant::fromValue(static_cast<QObject*>(&Source))},
        {"width", WindowSize.width()},
        {"height", WindowSize.height()},
    });

    Engine.load(QUrl{QStringLiteral("qrc:/qt/qml/Xkbmk/Preview.qml")});
    if (Engine.rootObjects().isEmpty()) return 1;
    auto* Window = qobject_cast<QWindow*>(Engine.rootObjects().front());
    Assert(Window);

    // Remember the normal size as the window is resized.
    auto SaveSize = [&Settings, &SizeKey, Window] {
        if (Window->windowState() == Qt::WindowNoState)
            Settings.setValue(SizeKey, Window->size());
    };

    QObject::connect(Window, &QWindow::widthChanged, &Settings, SaveSize);
    QObject::connect(Window, &QWindow::heightChanged, &Settings, SaveSize);

    wl_display* Display = nullptr;
#if QT_CONFIG(wayland)
    // Reuse Qt’s Wayland connection so keyboard focus events refer to our window.
    if (auto* Native = App.nativeInterface<QNativeInterface::QWaylandApplication>())
        Display = Native->display();
#endif
    Source.Start(*Window, Display);

    return App.exec();
}
