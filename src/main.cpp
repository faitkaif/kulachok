#include "overlay.h"
#include "speech.h"
#include <QGuiApplication>
#include <QProcess>
#include <QQuickItem>
#include <QQuickView>
#include <QTimer>

int main(int argc, char **argv) {
    qputenv("QT_WAYLAND_SHELL_INTEGRATION", "layer-shell");
    QQuickWindow::setDefaultAlphaBuffer(true);
    QGuiApplication app(argc, argv);
    app.setDesktopFileName("kulachok");
    app.setQuitOnLastWindowClosed(false);
    const bool demo = app.arguments().mid(1) == QStringList{"--demo"};
    if (!demo && app.arguments().size() != 1) { qCritical("Usage: kulachok [--demo]"); return 2; }
    QTimer delay;
    delay.setSingleShot(true);
    delay.setTimerType(Qt::PreciseTimer);
    std::unique_ptr<QQuickView> overlay;
    QObject::connect(&delay, &QTimer::timeout, &app, [&] {
        QProcess query;
        query.start("hyprctl", {"-j", "monitors"});
        if (query.waitForFinished(1000) && query.exitStatus() == QProcess::NormalExit && query.exitCode() == 0)
            overlay = makeOverlay(focusedOutput(query.readAllStandardOutput()));
        if (!overlay) {
            qWarning("No matching focused output or overlay unavailable");
            if (demo) app.exit(1);
            return;
        }
        QObject::connect(overlay->rootObject(), SIGNAL(finished()), overlay.get(), SLOT(close()));
        QObject::connect(overlay.get(), &QWindow::visibleChanged, &app, [&](bool visible) {
            if (!visible) QTimer::singleShot(0, &app, [&] { overlay.reset(); if (demo) app.quit(); });
        });
        overlay->show();
    });
    auto bump = [&] { if (!delay.isActive() && !overlay) delay.start(1000); };
    if (demo) { bump(); return app.exec(); }
    return listen(app, bump);
}
