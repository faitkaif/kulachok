#pragma once
#include <functional>
#include <QString>
using namespace Qt::StringLiterals;
class QCoreApplication;
int listen(QCoreApplication &app, const std::function<void()> &bump);
