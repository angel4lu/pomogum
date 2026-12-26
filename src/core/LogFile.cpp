#include "LogFile.h"

#include "LogFormat.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

LogFile::LogFile(QObject *parent) : QObject(parent)
{
    m_soon.setSingleShot(true);
    m_soon.setInterval(200);
    connect(&m_soon, &QTimer::timeout, this, &LogFile::flush);
    m_watch.setInterval(2000);
    connect(&m_watch, &QTimer::timeout, this, &LogFile::watch);
}

void LogFile::setPath(const QString &path)
{
    m_path = path;
    m_wanted = {};
    m_known.clear();
    m_soon.stop();
    if (path.isEmpty()) {
        m_waiting.clear();
        m_late.clear();
        m_watch.stop();
        setState(Off);
    } else {
        m_watch.start();
        QByteArray content;
        setState(readFile(content) ? Connected : Missing);
        if (hasUnsaved())
            m_soon.start();
    }
}

void LogFile::setState(State state)
{
    if (state == m_state)
        return;
    m_state = state;
    emit stateChanged();
}

bool LogFile::readFile(QByteArray &out) const
{
    // a file that can't be saved to is as good as missing
    if (!QFileInfo(m_path).isFile() || !QFileInfo(m_path).isWritable())
        return false;
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    out = file.readAll();
    return file.error() == QFileDevice::NoError;
}

void LogFile::load(QDate date)
{
    if (m_state == Off)
        return;
    m_wanted = date;
    readWanted();
}

bool LogFile::readWanted()
{
    if (!m_wanted.isValid())
        return true;
    QByteArray content;
    if (!readFile(content)) {
        setState(Missing);
        return false;
    }
    DayData day{.date = m_wanted};
    const LogFormat::Place place = LogFormat::find(content, m_wanted);
    if (place.kind != LogFormat::Place::None) {
        const auto found = place.kind == LogFormat::Place::Found
            ? LogFormat::read(content.sliced(place.start, place.length), m_wanted) : std::nullopt;
        if (!found) {
            setState(Unreadable);
            return false;
        }
        day = *found;
    }
    m_known << m_wanted;
    m_wanted = {};
    setState(Connected);
    emit loaded(day);
    return true;
}

void LogFile::save(const DayData &day)
{
    if (m_state == Off)
        return;
    m_waiting[day.date] = day;
    if (!m_soon.isActive())
        m_soon.start();
}

void LogFile::addSession(QDate date, const SessionData &session)
{
    if (m_state == Off)
        return;
    m_late[date] << session;
    if (!m_soon.isActive())
        m_soon.start();
}

bool LogFile::flush()
{
    m_soon.stop();
    if (m_state == Off)
        return true;
    if (!readWanted())
        return false;
    for (int tries = 0; tries < 5; ++tries) {
        if (!hasUnsaved())
            return true;
        QByteArray was;
        if (!readFile(was))
            break;
        QByteArray now = was;
        for (auto it = m_waiting.begin(); it != m_waiting.end(); ++it) {
            DayData day = it.value();
            const LogFormat::Place place = LogFormat::find(now, it.key());
            // never seen what the file holds for this day: keep both
            if (!m_known.contains(it.key()) && place.kind == LogFormat::Place::Found)
                if (const auto old = LogFormat::read(now.sliced(place.start, place.length), it.key()))
                    day = LogFormat::merged(*old, day);
            if (place.kind == LogFormat::Place::None && day.isEmpty())
                continue;
            const auto next = LogFormat::replaced(now, day);
            if (!next) {
                setState(Unreadable);
                return false;
            }
            now = *next;
        }
        for (auto it = m_late.cbegin(); it != m_late.cend(); ++it) {
            DayData day{.date = it.key()};
            const LogFormat::Place place = LogFormat::find(now, it.key());
            if (place.kind == LogFormat::Place::Found)
                if (const auto old = LogFormat::read(now.sliced(place.start, place.length), it.key()))
                    day = *old;
            day.sessions << it.value();
            const auto next = LogFormat::replaced(now, day);  // refuses a section it can't understand
            if (!next) {
                setState(Unreadable);
                return false;
            }
            now = *next;
        }
        if (now != was) {
            if (beforeReplace)
                beforeReplace();
            QSaveFile out(m_path);  // replaces the file in one step, or not at all
            QByteArray check;
            if (!readFile(check) || !out.open(QIODevice::WriteOnly))
                break;
            if (check != was)
                continue;  // someone else saved in the meantime: start again from their version
            if (out.write(now) != now.size() || !out.commit())
                break;
        }
        for (auto it = m_waiting.cbegin(); it != m_waiting.cend(); ++it)
            m_known << it.key();
        m_waiting.clear();
        m_late.clear();
        setState(Connected);
        return true;
    }
    setState(Missing);
    return false;
}

// Every two seconds: notices that the file is gone, and saves what was waiting once it is back.
void LogFile::watch()
{
    if (m_state != Connected || m_wanted.isValid()) {
        if (flush() && m_state != Connected) {
            QByteArray content;
            setState(readFile(content) ? Connected : Missing);
        }
    } else if (!QFileInfo(m_path).isFile() || !QFileInfo(m_path).isWritable()) {
        setState(Missing);
    }
}
