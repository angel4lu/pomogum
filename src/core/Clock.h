#pragma once

#include <QDateTime>
#include <functional>

// The current time. Tests replace it, so that sleep and day changes need no waiting.
using Clock = std::function<QDateTime()>;

inline QDateTime systemTime() { return QDateTime::currentDateTime(); }
