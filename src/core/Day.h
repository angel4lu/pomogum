#pragma once

#include "Clock.h"
#include "DayData.h"

#include <QAbstractListModel>
#include <QPoint>

// The tasks of one phase, as a list for QML.
class TaskList : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role { TextRole = Qt::UserRole, DoneAtRole };
    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex & = {}) const override { return int(m_tasks.size()); }
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override { return {{TextRole, "text"}, {DoneAtRole, "doneAt"}}; }

private:
    friend class Day;
    void insert(int at, const TaskData &task);
    TaskData take(int at);
    void set(int at, const TaskData &task);
    int done() const;

    QList<TaskData> m_tasks;
};

// Today's phases and tasks: a list of phases for QML, and every change the user can make to them.
class Day : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QString dateText READ dateText NOTIFY nameChanged)
    Q_PROPERTY(int taskCount READ taskCount NOTIFY edited)
public:
    enum Role { NameRole = Qt::UserRole, FixedRole, OpenRole, DoneRole, TotalRole, TasksRole };

    explicit Day(Clock clock, QObject *parent = nullptr);

    DayData data() const;
    void reset(const DayData &data);

    QString name() const { return m_name; }
    void setName(const QString &name);  // empty goes back to the default
    QString dateText() const;
    void addSession(const SessionData &session);
    int taskCount() const { return data().taskCount(); }

    // Each returns whether it did something.
    Q_INVOKABLE bool addPhase(const QString &name);
    Q_INVOKABLE bool renamePhase(int phase, const QString &name);
    Q_INVOKABLE bool movePhase(int phase, int by);
    Q_INVOKABLE bool removePhase(int phase);  // its tasks move to "No phase"
    Q_INVOKABLE void setOpen(int phase, bool open);

    Q_INVOKABLE bool addTask(int phase, const QString &text);
    Q_INVOKABLE bool setTask(int phase, int task, const QString &text);
    Q_INVOKABLE void setDone(int phase, int task, bool done);
    Q_INVOKABLE bool removeTask(int phase, int task);
    // One step up (-1) or down (1), also into the next phase. Returns the new place: x = phase, y = task.
    Q_INVOKABLE QPoint moveTask(int phase, int task, int by);

    int rowCount(const QModelIndex & = {}) const override { return int(m_phases.size()); }
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

signals:
    void edited();
    void nameChanged();

private:
    struct Phase {
        QString name;
        bool open = true;
        TaskList *tasks = nullptr;
    };
    bool has(int phase) const { return phase >= 0 && phase < m_phases.size(); }
    bool has(int phase, int task) const { return has(phase) && task >= 0 && task < m_phases[phase].tasks->rowCount(); }
    bool nameIsFree(const QString &name, int except = -1) const;
    void counted(int phase);

    Clock m_clock;
    QDate m_date;
    QString m_name = DefaultDayName;
    QList<Phase> m_phases;
    QList<SessionData> m_sessions;
};
