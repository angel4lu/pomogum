#pragma once

#include "DayData.h"

#include <QMap>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <functional>

// Saves days in the user's own text file, and changes nothing else in it.
// The rules are in specs/001-pomodoro-todo-widget/contracts/log-file.md
class LogFile : public QObject
{
    Q_OBJECT
public:
    enum State { Off, Connected, Missing, Unreadable };
    Q_ENUM(State)

    explicit LogFile(QObject *parent = nullptr);

    QString path() const { return m_path; }
    void setPath(const QString &path);  // empty: off, and forgets anything not saved yet
    State state() const { return m_state; }

    // Reads a day; `loaded` follows now, or as soon as the file is back.
    void load(QDate date);
    void save(const DayData &day);  // a moment later
    void addSession(QDate date, const SessionData &session);  // to an earlier day, keeping what it has
    bool flush();                   // now; true when nothing is left to save
    bool hasUnsaved() const { return !m_waiting.isEmpty() || !m_late.isEmpty(); }

    std::function<void()> beforeReplace;  // for tests: runs just before the file is read again

signals:
    void loaded(const DayData &day);  // what the file holds for a day that load() asked for
    void stateChanged();

private:
    void setState(State state);
    bool readFile(QByteArray &out) const;
    bool readWanted();
    void watch();

    QString m_path;
    State m_state = Off;
    QDate m_wanted;                  // a day still to be read
    QSet<QDate> m_known;             // days whose section has been read
    QMap<QDate, DayData> m_waiting;  // days still to be saved
    QMap<QDate, QList<SessionData>> m_late;  // sessions still to be added to earlier days
    QTimer m_soon, m_watch;
};
