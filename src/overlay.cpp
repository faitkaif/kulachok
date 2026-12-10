#include "overlay.h"
#include <LayerShellQt/Window>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQuickView>
#include <QRegularExpression>
#include <QStandardPaths>

QString focusedOutput(const QByteArray &monitors) {
    for (const auto &entry : QJsonDocument::fromJson(monitors).array()) {
        const auto m = entry.toObject();
        if (m["focused"].toBool()) return m["name"].toString();
    }
    return {};
}

static QColor themeAccent() {
    QFile colors(QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + "/omarchy/current/theme/colors.toml");
    static const QRegularExpression accent(R"re(^\s*accent\s*=\s*["'](#[0-9a-fA-F]{6})["'])re", QRegularExpression::MultilineOption);
    if (colors.open(QIODevice::ReadOnly)) {
        const auto match = accent.match(QString::fromUtf8(colors.readAll()));
        if (match.hasMatch()) return QColor(match.captured(1));
    }
    return QColor("#ffd60a");
}

std::unique_ptr<QQuickView> makeOverlay(const QString &output) {
    if (output.isEmpty()) return {};
    for (auto *screen : QGuiApplication::screens()) {
        if (screen->name() != output) continue;
        auto view = std::make_unique<QQuickView>();
        view->setScreen(screen);
        view->setFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus | Qt::WindowTransparentForInput);
        view->setColor(Qt::transparent);
        const int size = std::min({screen->size().width(), screen->size().height(), 520});
        view->resize(size, size);
        if (QGuiApplication::platformName() == "wayland") {
            auto *layer = LayerShellQt::Window::get(view.get());
            layer->setScreen(screen);
            layer->setScope("kulachok");
            layer->setLayer(LayerShellQt::Window::LayerOverlay);
            layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
            layer->setActivateOnShow(false);
            layer->setExclusiveZone(-1);
            layer->setAnchors(LayerShellQt::Window::AnchorNone);
            layer->setDesiredSize(view->size());
        }
        view->setResizeMode(QQuickView::SizeRootObjectToView);
        view->setInitialProperties({{"accent", themeAccent()}});
        view->setSource(QUrl("qrc:/Bump.qml"));
        if (view->status() != QQuickView::Ready) return {};
        return view;
    }
    return {};
}
