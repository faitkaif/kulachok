#pragma once
#include <QByteArray>
#include <QString>
#include <memory>
class QQuickView;
QString focusedOutput(const QByteArray &monitors);
std::unique_ptr<QQuickView> makeOverlay(const QString &output);
