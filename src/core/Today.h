#pragma once

#include "Day.h"
#include "DayClock.h"
#include "LogFile.h"
#include "Settings.h"

// Ties together today's tasks, the day change, the settings and the log file.
class Today : public QObject
{
    Q_OBJECT
    Q_PROPERTY(Day *day READ day CONSTANT)
    Q_PROPERTY(QString logState READ logState NOTIFY logChanged)
    Q_PROPERTY(QString logName READ logName NOTIFY logChanged)
public:
    Today(Settings *settings, Clock clock = systemTime, QObject *parent = nullptr);

    Day *day() { return &m_day; }
    LogFile *log() { return &m_log; }
    DayClock *clock() { return &m_clock; }

    QString logState() const;  // "off", "connected", "missing" or "unreadable"
    QString logName() const;   // the file's name without its folder

    Q_INVOKABLE void keepLog(bool on);
    Q_INVOKABLE void chooseLog(const QString &file);
    // Saves a session under the day it started, right away.
    void logSession(const QDateTime &start, const QDateTime &end, const QString &typeName, const QString &name, const QString &note);
    Q_INVOKABLE bool hasUnsaved() const { return m_log.hasUnsaved(); }
    Q_INVOKABLE bool saveNow() { return m_log.flush(); }

signals:
    void logChanged();

private:
    void connectLog();
    void dayChanged(QDate from, QDate to);

    Settings *m_settings;
    Day m_day;
    DayClock m_clock;
    LogFile m_log;
    bool m_settingChanged = false;
};
