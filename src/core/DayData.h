#pragma once

#include <QDate>
#include <QList>
#include <QString>

inline const QString NoPhase = QStringLiteral("No phase");
inline const QString DefaultDayName = QStringLiteral("My day");

struct TaskData {
    QString text;
    QString doneAt;  // "HH:mm" once it is done
    bool operator==(const TaskData &) const = default;
};

struct PhaseData {
    QString name;
    QList<TaskData> tasks;
    bool operator==(const PhaseData &) const = default;
};

struct SessionData {
    QString start, end;  // "HH:mm"
    QString type, name, note;
    bool operator==(const SessionData &) const = default;
};

// One day as it is saved. "No phase" is always the last phase.
struct DayData {
    QDate date;
    QString name = DefaultDayName;
    QList<PhaseData> phases{{NoPhase, {}}};
    QList<SessionData> sessions{};

    bool isEmpty() const { return name == DefaultDayName && phases.size() == 1 && phases.first().tasks.isEmpty() && sessions.isEmpty(); }
    int taskCount() const
    {
        int n = 0;
        for (const PhaseData &p : phases)
            n += int(p.tasks.size());
        return n;
    }
    bool operator==(const DayData &) const = default;
};
