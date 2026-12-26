#pragma once

#include "PomodoroTimer.h"

// Keeps the timer on disk, so that it goes on after a crash or a restart. Tasks are never in this file.
class TimerStore : public QObject
{
    Q_OBJECT
public:
    explicit TimerStore(PomodoroTimer *timer, const QString &file = defaultFile(), QObject *parent = nullptr);

    static QString defaultFile();
    // A file that is missing, damaged or impossible gives a fresh timer.
    static TimerData read(const QString &file);
    bool save();

private:
    PomodoroTimer *m_timer;
    QString m_file;
    TimerData m_saved;
    QTimer m_later;
};
