#include "Day.h"

#include "LogFormat.h"

#include <QLocale>

using LogFormat::clean;

Day::Day(Clock clock, QObject *parent) : QAbstractListModel(parent), m_clock(std::move(clock)) {}

void Day::reset(const DayData &data)
{
    beginResetModel();
    m_day = data;
    endResetModel();
    emit nameChanged();
    emit counted();
}

void Day::setName(const QString &name)
{
    const QString now = clean(name).isEmpty() ? DefaultDayName : clean(name);
    if (now == m_day.name)
        return;
    m_day.name = now;
    emit nameChanged();
    emit edited();
}

QString Day::dateText() const { return QLocale::c().toString(m_day.date, "ddd d MMM"); }

int Day::doneCount() const
{
    return int(std::count_if(m_day.tasks.begin(), m_day.tasks.end(), [](const TaskData &t) { return !t.doneAt.isEmpty(); }));
}

void Day::addSession(const SessionData &session)
{
    m_day.sessions << session;  // sessions are answered one after the other, so this is their order
    emit edited();
}

bool Day::addTask(const QString &text)
{
    if (clean(text).isEmpty())
        return false;
    beginInsertRows({}, taskCount(), taskCount());
    m_day.tasks << TaskData{clean(text), {}};
    endInsertRows();
    emit counted();
    emit edited();
    return true;
}

bool Day::setTask(int task, const QString &text)
{
    if (!has(task) || clean(text).isEmpty())
        return false;
    if (m_day.tasks[task].text == clean(text))
        return true;
    m_day.tasks[task].text = clean(text);
    emit dataChanged(index(task), index(task));
    emit edited();
    return true;
}

bool Day::setDone(int task, bool done)
{
    if (!has(task) || done != m_day.tasks[task].doneAt.isEmpty())
        return false;
    m_day.tasks[task].doneAt = done ? m_clock().toString("HH:mm") : QString();
    emit dataChanged(index(task), index(task));
    emit counted();
    emit edited();
    if (done)
        emit ticked();
    return true;
}

bool Day::removeTask(int task)
{
    if (!has(task))
        return false;
    beginRemoveRows({}, task, task);
    m_day.tasks.removeAt(task);
    endRemoveRows();
    emit counted();
    emit edited();
    return true;
}

bool Day::moveTask(int task, int by)
{
    const int to = task + by;
    if (!has(task) || !has(to) || (by != 1 && by != -1))
        return false;
    beginMoveRows({}, task, task, {}, by > 0 ? to + 1 : to);
    m_day.tasks.move(task, to);
    endMoveRows();
    emit edited();
    return true;
}

QVariant Day::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    const TaskData &task = m_day.tasks[index.row()];
    return role == TextRole ? task.text : role == DoneAtRole ? task.doneAt : QVariant();
}
