#include "Today.h"

#include "LogFormat.h"

#include <QFileInfo>

Today::Today(Settings *settings, Clock clock, QObject *parent)
    : QObject(parent), m_settings(settings), m_day(clock), m_clock(clock, settings->dayStart())
{
    m_day.reset({.date = m_clock.date()});
    connect(&m_log, &LogFile::stateChanged, this, &Today::logChanged);
    connect(&m_log, &LogFile::loaded, this, [this](const DayData &found) {
        if (found.date != m_clock.date())
            return;
        const DayData both = LogFormat::merged(found, m_day.data());
        if (both != m_day.data())
            m_day.reset(both);
        if (both != found)
            m_log.save(both);
    });
    connect(&m_day, &Day::edited, this, [this] { m_log.save(m_day.data()); });
    connect(&m_clock, &DayClock::dateChanged, this, &Today::dayChanged);
    connect(settings, &Settings::changed, this, [this] {
        m_settingChanged = true;
        m_clock.setDayStart(m_settings->dayStart());
        m_settingChanged = false;
    });
    connectLog();
}

void Today::connectLog()
{
    m_log.setPath(m_settings->logOn() ? m_settings->logFile() : QString());
    m_log.load(m_clock.date());
    emit logChanged();
}

void Today::dayChanged(QDate, QDate to)
{
    // a changed day start, with nothing saved anywhere: keep the tasks, they would be lost
    if (m_settingChanged && m_log.state() == LogFile::Off) {
        DayData same = m_day.data();
        same.date = to;
        m_day.reset(same);
        return;
    }
    m_log.flush();  // if the file is missing, yesterday waits in the log until it is back
    m_day.reset({.date = to});
    m_log.load(to);
}

QString Today::logState() const
{
    static const char *const names[] = {"off", "connected", "missing", "unreadable"};
    return names[m_log.state()];
}

QString Today::logName() const { return QFileInfo(m_settings->logFile()).fileName(); }

void Today::keepLog(bool on)
{
    if (on == m_settings->logOn())
        return;
    if (!on)
        m_log.flush();
    m_settings->setLogOn(on);
    connectLog();
}

void Today::chooseLog(const QString &file)
{
    if (file.isEmpty() || file == m_settings->logFile())
        return;
    m_log.flush();
    m_settings->setLogFile(file);
    connectLog();
}
