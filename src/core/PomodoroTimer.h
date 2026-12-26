#pragma once

#include "Clock.h"

#include <QObject>
#include <QTimer>

class Settings;

// Everything the timer needs to go on after a crash or a restart.
struct TimerData {
    QString state = "ready";  // "ready", "running" or "paused"
    QString type = "focus";   // "focus", "short" or "long"
    QString name;             // empty: named after its type
    int minutes = 0;          // of this session; 0 while ready: the default
    qint64 endsAt = 0;        // while running: when it ends, in ms since 1970
    qint64 remaining = 0;     // while paused: ms
    qint64 startedAt = 0;     // ms since 1970
    int focusDone = 0;        // 0 to 4
    bool gum = false;         // popped gum on the face

    bool operator==(const TimerData &) const = default;
};

// Focus sessions and breaks. The remaining time is always calculated from the end time, so it can't drift.
class PomodoroTimer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(QString type READ type NOTIFY changed)
    Q_PROPERTY(QString typeName READ typeName NOTIFY changed)
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY changed)
    Q_PROPERTY(int minutes READ minutes WRITE setMinutes NOTIFY changed)
    Q_PROPERTY(int least READ least NOTIFY changed)
    Q_PROPERTY(int most READ most NOTIFY changed)
    Q_PROPERTY(int focusDone READ focusDone NOTIFY changed)
    Q_PROPERTY(bool gum READ gum NOTIFY changed)
    Q_PROPERTY(int left READ left NOTIFY ticked)      // seconds, rounded up
    Q_PROPERTY(double share READ share NOTIFY ticked)  // how much has passed, 0 to 1
public:
    // A minute can be made shorter, to try sessions quickly.
    explicit PomodoroTimer(Settings *settings, Clock clock = systemTime, int minuteMs = 60'000, QObject *parent = nullptr);

    static QString nameOf(const QString &type);

    const TimerData &data() const { return m_now; }
    // Goes on with a saved timer. A session that ended meanwhile is shown as ended, without any signal of its end.
    void restore(const TimerData &data);

    QString state() const { return m_now.state; }
    QString type() const { return m_now.type; }
    QString typeName() const { return nameOf(m_now.type); }
    QString name() const { return m_now.name.isEmpty() ? typeName() : m_now.name; }
    void setName(const QString &name);  // only while ready
    int minutes() const;
    void setMinutes(int minutes);       // this session only, and only while ready
    int least() const;
    int most() const;
    int focusDone() const { return m_now.focusDone; }
    bool gum() const { return m_now.gum; }
    int left() const;
    double share() const;

    Q_INVOKABLE void start();   // also resumes
    Q_INVOKABLE void pause();
    Q_INVOKABLE void skip();
    Q_INVOKABLE void reset();   // same type, full length
    Q_INVOKABLE void check();   // also called every second: ends the session when its time is up

signals:
    void changed();
    void ticked();
    // Time is up (not on Skip). `late`: it ended a while ago, for example while the computer slept.
    void ended(const QString &type, const QString &name, bool late);

private:
    qint64 now() const { return m_clock().toMSecsSinceEpoch(); }
    qint64 length() const { return qint64(minutes()) * m_minuteMs; }
    qint64 remaining() const;
    void next(bool gum);
    void update();
    void wait();

    Settings *m_settings;
    Clock m_clock;
    int m_minuteMs;
    TimerData m_now;
    QTimer m_tick;
};
