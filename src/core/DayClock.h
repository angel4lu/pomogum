#pragma once

#include "Clock.h"

#include <QObject>
#include <QTimer>

// Which date is "today". A day starts at the user's day start time, not at midnight.
class DayClock : public QObject
{
    Q_OBJECT
public:
    explicit DayClock(Clock clock, QTime dayStart, QObject *parent = nullptr);

    static QDate dateAt(const QDateTime &now, QTime dayStart);

    QDate date() const { return m_date; }
    void setDayStart(QTime dayStart);
    void check();  // also called every few seconds, so sleep makes no difference

signals:
    void dateChanged(QDate from, QDate to);

private:
    Clock m_clock;
    QTime m_dayStart;
    QDate m_date;
    QTimer m_timer;
};
