#pragma once

#include <QDate>
#include <QList>
#include <QString>

inline const QString DefaultDayName = QStringLiteral("My day");

struct TaskData {
    QString text;
    QString doneAt;  // "HH:mm" once it is done
    bool operator==(const TaskData &) const = default;
};

struct SessionData {
    QString start, end;  // "HH:mm"
    QString type, name, note;
    bool operator==(const SessionData &) const = default;
};

// One day as it is saved.
struct DayData {
    QDate date;
    QString name = DefaultDayName;
    QList<TaskData> tasks{};
    QList<SessionData> sessions{};

    bool isEmpty() const { return name == DefaultDayName && tasks.isEmpty() && sessions.isEmpty(); }
    bool operator==(const DayData &) const = default;
};
