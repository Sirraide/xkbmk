#include "Editor.hh"
#include "LayoutSource.hh"

#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QScreen>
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

    // Set the starting size before QML creates the visible window.
    auto PreviewSize = QSize{1600, 550};
    if (auto* Screen = App.primaryScreen()) {
        auto Available = Screen->availableSize();
        Available.rheight() = std::max(1, Available.height() - 32);
        PreviewSize = PreviewSize.boundedTo(Available);
    }

    LayoutSource Source{EditorMode, Context};
    QQmlApplicationEngine Engine;
    Engine.setInitialProperties({
        {"fontFamilies", QFontDatabase::families()},
        {"keyboardFont", LayoutSource::KeyboardFont()},
        {"keyboardKeys", EditorMode ? QVariantList{} : MakeLegends()},
        {"editorMode", EditorMode},
        {"layoutSource", QVariant::fromValue(static_cast<QObject*>(&Source))},
        {"width", PreviewSize.width()},
        {"height", PreviewSize.height()},
    });
    Engine.load(QUrl{QStringLiteral("qrc:/qt/qml/Xkbmk/Preview.qml")});
    if (Engine.rootObjects().isEmpty()) return 1;

    wl_display* Display = nullptr;
#if QT_CONFIG(wayland)
    // Reuse Qt’s Wayland connection so keyboard focus events refer to our window.
    if (auto* Native = App.nativeInterface<QNativeInterface::QWaylandApplication>())
        Display = Native->display();
#endif
    Source.Start(*Engine.rootObjects().front(), Display);

    return App.exec();
}
