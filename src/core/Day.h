#pragma once

#include "Clock.h"
#include "DayData.h"

#include <QAbstractListModel>

// Today's tasks as a list for QML, and every change the user can make to them.
class Day : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QString dateText READ dateText NOTIFY nameChanged)
    Q_PROPERTY(int taskCount READ taskCount NOTIFY counted)
    Q_PROPERTY(int doneCount READ doneCount NOTIFY counted)
public:
    enum Role { TextRole = Qt::UserRole, DoneAtRole };

    explicit Day(Clock clock, QObject *parent = nullptr);

    DayData data() const { return m_day; }
    void reset(const DayData &data);

    QString name() const { return m_day.name; }
    void setName(const QString &name);  // empty goes back to the default
    QString dateText() const;
    void addSession(const SessionData &session);
    int taskCount() const { return int(m_day.tasks.size()); }
    int doneCount() const;

    // Each returns whether it did something.
    Q_INVOKABLE bool addTask(const QString &text);
    Q_INVOKABLE bool setTask(int task, const QString &text);
    Q_INVOKABLE bool setDone(int task, bool done);
    Q_INVOKABLE bool removeTask(int task);
    Q_INVOKABLE bool moveTask(int task, int by);  // one step up (-1) or down (1)

    int rowCount(const QModelIndex & = {}) const override { return taskCount(); }
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override { return {{TextRole, "text"}, {DoneAtRole, "doneAt"}}; }

signals:
    void edited();   // by the user: to be saved
    void nameChanged();
    void counted();
    void ticked();   // a task was ticked off

private:
    bool has(int task) const { return task >= 0 && task < taskCount(); }

    Clock m_clock;
    DayData m_day;
};
