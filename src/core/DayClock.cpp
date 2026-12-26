#include "DayClock.h"

DayClock::DayClock(Clock clock, QTime dayStart, QObject *parent)
    : QObject(parent), m_clock(std::move(clock)), m_dayStart(dayStart), m_date(dateAt(m_clock(), dayStart))
{
    connect(&m_timer, &QTimer::timeout, this, &DayClock::check);
    m_timer.start(5000);
}

QDate DayClock::dateAt(const QDateTime &now, QTime dayStart)
{
    return now.time() < dayStart ? now.date().addDays(-1) : now.date();
}

void DayClock::setDayStart(QTime dayStart)
{
    m_dayStart = dayStart;
    check();
}

void DayClock::check()
{
    const QDate now = dateAt(m_clock(), m_dayStart);
    if (now == m_date)
        return;
    const QDate from = std::exchange(m_date, now);
    emit dateChanged(from, now);
}
