#pragma once

#include "Clock.h"

#include <QObject>
#include <QTimer>

class Settings;

// Everything the timer needs to go on after a crash or a restart.
struct TimerData {
    QString state = "ready";  // "ready", "running", "paused" or "asking" (whether to log it)
    QString type = "focus";   // "focus", "short" or "long"
    QString name;             // empty: named after its type
    int minutes = 0;          // of this session; 0 while ready: the default
    qint64 endsAt = 0;        // while running: when it ends, in ms since 1970
    qint64 remaining = 0;     // while paused or asking: ms
    qint64 startedAt = 0;     // ms since 1970
    qint64 endedAt = 0;       // while asking
    int focusDone = 0;        // 0 to 4
    bool gum = false;         // popped gum on the face
    QString typedName, typedNote;  // in the log question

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
    Q_PROPERTY(QString span READ span NOTIFY changed)  // while asking: "09:00 to 09:25"
    Q_PROPERTY(QString typedName READ typedName WRITE setTypedName NOTIFY changed)
    Q_PROPERTY(QString typedNote READ typedNote WRITE setTypedNote NOTIFY changed)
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
    QString span() const;
    QString typedName() const { return m_now.typedName; }
    void setTypedName(const QString &name);
    QString typedNote() const { return m_now.typedNote; }
    void setTypedNote(const QString &note);
    QString nextType() const;           // what comes after this session
    // Whether to ask about logging at the end of each session. Turning it off closes an open question.
    void setAsks(bool asks);
    int left() const;
    double share() const;

    Q_INVOKABLE void start();   // also resumes
    Q_INVOKABLE void pause();
    Q_INVOKABLE void skip();    // also a session that hasn't started
    Q_INVOKABLE void reset();   // same type, full length
    Q_INVOKABLE void startOver();  // while ready: back to the first focus session, no squares filled
    Q_INVOKABLE void answer(bool log);  // the log question
    Q_INVOKABLE void check();   // also called every second: ends the session when its time is up

signals:
    void changed();
    void ticked();
    void started();  // not on Resume
    // The user wants this session in the log.
    void logged(const QDateTime &start, const QDateTime &end, const QString &typeName, const QString &name, const QString &note);
    // Time is up (not on Skip). `late`: it ended a while ago, for example while the computer slept.
    void ended(const QString &type, const QString &name, bool late);

private:
    qint64 now() const { return m_clock().toMSecsSinceEpoch(); }
    qint64 length() const { return qint64(minutes()) * m_minuteMs; }
    qint64 remaining() const;
    void count();
    void finish(bool full);
    void next(bool gum);
    void update();
    void wait();

    Settings *m_settings;
    Clock m_clock;
    int m_minuteMs;
    bool m_asks = false;
    TimerData m_now;
    QTimer m_tick;
};
