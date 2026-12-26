#include "Day.h"

#include "LogFormat.h"

#include <QLocale>

using LogFormat::clean;

QVariant TaskList::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    const TaskData &task = m_tasks[index.row()];
    return role == TextRole ? task.text : role == DoneAtRole ? task.doneAt : QVariant();
}

void TaskList::insert(int at, const TaskData &task)
{
    beginInsertRows({}, at, at);
    m_tasks.insert(at, task);
    endInsertRows();
}

TaskData TaskList::take(int at)
{
    beginRemoveRows({}, at, at);
    const TaskData task = m_tasks.takeAt(at);
    endRemoveRows();
    return task;
}

void TaskList::set(int at, const TaskData &task)
{
    m_tasks[at] = task;
    emit dataChanged(index(at), index(at));
}

int TaskList::done() const
{
    return int(std::count_if(m_tasks.begin(), m_tasks.end(), [](const TaskData &t) { return !t.doneAt.isEmpty(); }));
}

Day::Day(Clock clock, QObject *parent) : QAbstractListModel(parent), m_clock(std::move(clock)) { reset({}); }

DayData Day::data() const
{
    DayData out{.date = m_date, .name = m_name, .phases = {}, .sessions = m_sessions};
    for (const Phase &p : m_phases)
        out.phases << PhaseData{p.name, p.tasks->m_tasks};
    return out;
}

void Day::reset(const DayData &data)
{
    beginResetModel();
    QStringList folded;
    for (const Phase &p : std::as_const(m_phases)) {
        if (!p.open && data.date == m_date)
            folded << p.name;
        p.tasks->deleteLater();
    }
    m_phases.clear();
    m_date = data.date;
    m_name = data.name;
    m_sessions = data.sessions;
    for (const PhaseData &p : data.phases) {
        auto *tasks = new TaskList(this);
        tasks->m_tasks = p.tasks;
        m_phases << Phase{p.name, !folded.contains(p.name), tasks};
    }
    endResetModel();
    emit nameChanged();
}

void Day::setName(const QString &name)
{
    const QString now = clean(name).isEmpty() ? DefaultDayName : clean(name);
    if (now == m_name)
        return;
    m_name = now;
    emit nameChanged();
    emit edited();
}

QString Day::dateText() const { return QLocale::c().toString(m_date, "ddd d MMM"); }

bool Day::nameIsFree(const QString &name, int except) const
{
    for (int i = 0; i < m_phases.size(); ++i)
        if (i != except && m_phases[i].name.compare(name, Qt::CaseInsensitive) == 0)
            return false;
    return !name.isEmpty();
}

void Day::counted(int phase)
{
    emit dataChanged(index(phase), index(phase), {DoneRole, TotalRole});
    emit edited();
}

bool Day::addPhase(const QString &name)
{
    const QString text = clean(name);
    if (!nameIsFree(text))
        return false;
    const int at = int(m_phases.size()) - 1;
    beginInsertRows({}, at, at);
    m_phases.insert(at, Phase{text, true, new TaskList(this)});
    endInsertRows();
    emit edited();
    return true;
}

bool Day::renamePhase(int phase, const QString &name)
{
    const QString text = clean(name);
    if (!has(phase) || phase == m_phases.size() - 1 || !nameIsFree(text, phase))
        return false;
    if (text == m_phases[phase].name)
        return true;
    m_phases[phase].name = text;
    emit dataChanged(index(phase), index(phase), {NameRole});
    emit edited();
    return true;
}

bool Day::movePhase(int phase, int by)
{
    const int to = phase + by, last = int(m_phases.size()) - 2;
    if (!has(phase) || phase > last || to < 0 || to > last || !by)
        return false;
    beginMoveRows({}, phase, phase, {}, by > 0 ? to + 1 : to);
    m_phases.move(phase, to);
    endMoveRows();
    emit edited();
    return true;
}

bool Day::removePhase(int phase)
{
    if (!has(phase) || phase == m_phases.size() - 1)
        return false;
    beginRemoveRows({}, phase, phase);
    const Phase gone = m_phases.takeAt(phase);
    endRemoveRows();
    TaskList *none = m_phases.last().tasks;
    for (const TaskData &task : std::as_const(gone.tasks->m_tasks))
        none->insert(none->rowCount(), task);
    gone.tasks->deleteLater();
    counted(int(m_phases.size()) - 1);
    return true;
}

void Day::addSession(const SessionData &session)
{
    m_sessions << session;  // sessions are answered one after the other, so this is their order
    emit edited();
}

void Day::setOpen(int phase, bool open)
{
    if (!has(phase) || m_phases[phase].open == open)
        return;
    m_phases[phase].open = open;
    emit dataChanged(index(phase), index(phase), {OpenRole});
}

bool Day::addTask(int phase, const QString &text)
{
    if (!has(phase) || clean(text).isEmpty())
        return false;
    TaskList *tasks = m_phases[phase].tasks;
    tasks->insert(tasks->rowCount(), {clean(text), {}});
    counted(phase);
    return true;
}

bool Day::setTask(int phase, int task, const QString &text)
{
    if (!has(phase, task) || clean(text).isEmpty())
        return false;
    TaskList *tasks = m_phases[phase].tasks;
    if (tasks->m_tasks[task].text == clean(text))
        return true;
    tasks->set(task, {clean(text), tasks->m_tasks[task].doneAt});
    emit edited();
    return true;
}

void Day::setDone(int phase, int task, bool done)
{
    if (!has(phase, task))
        return;
    TaskList *tasks = m_phases[phase].tasks;
    if (done != tasks->m_tasks[task].doneAt.isEmpty())
        return;
    tasks->set(task, {tasks->m_tasks[task].text, done ? m_clock().toString("HH:mm") : QString()});
    counted(phase);
}

bool Day::removeTask(int phase, int task)
{
    if (!has(phase, task))
        return false;
    m_phases[phase].tasks->take(task);
    counted(phase);
    return true;
}

QPoint Day::moveTask(int phase, int task, int by)
{
    if (!has(phase, task) || (by != 1 && by != -1))
        return {phase, task};
    TaskList *tasks = m_phases[phase].tasks;
    const int to = task + by;
    if (to >= 0 && to < tasks->rowCount()) {
        tasks->beginMoveRows({}, task, task, {}, by > 0 ? to + 1 : to);
        tasks->m_tasks.move(task, to);
        tasks->endMoveRows();
        emit edited();
        return {phase, to};
    }
    const int next = phase + by;
    if (!has(next))
        return {phase, task};
    setOpen(next, true);
    TaskList *target = m_phases[next].tasks;
    const int at = by > 0 ? 0 : target->rowCount();
    target->insert(at, tasks->take(task));
    emit dataChanged(index(phase), index(phase), {DoneRole, TotalRole});
    counted(next);
    return {next, at};
}

QVariant Day::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    const Phase &p = m_phases[index.row()];
    switch (role) {
    case NameRole: return p.name;
    case FixedRole: return index.row() == m_phases.size() - 1;
    case OpenRole: return p.open;
    case DoneRole: return p.tasks->done();
    case TotalRole: return p.tasks->rowCount();
    case TasksRole: return QVariant::fromValue(p.tasks);
    }
    return {};
}

QHash<int, QByteArray> Day::roleNames() const
{
    return {{NameRole, "name"}, {FixedRole, "fixed"}, {OpenRole, "open"}, {DoneRole, "done"}, {TotalRole, "total"}, {TasksRole, "tasks"}};
}
