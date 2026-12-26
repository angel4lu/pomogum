#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QObject>

class Day;
class PomodoroTimer;
class QSoundEffect;
class Settings;

// The pixel sounds: "start", "tick", "pop", "break" (it is over) and "task" (ticked off).
class Sounds : public QObject
{
    Q_OBJECT
public:
    Sounds(Settings *settings, PomodoroTimer *timer, Day *day, QObject *parent = nullptr);

signals:
    void played(const QString &name);

private:
    void play(const QString &name);
    void tick();

    Settings *m_settings;
    PomodoroTimer *m_timer;
    QHash<QString, QSoundEffect *> m_effects;  // loaded when first needed
    int m_left = -1;                           // the last second shown while running
    QElapsedTimer m_sinceTick;
};
