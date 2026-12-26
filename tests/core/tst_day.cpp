#include "core/Day.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

class TestDay : public QObject
{
    Q_OBJECT
    QDateTime m_now{QDate(2026, 12, 25), QTime(10, 42)};

    static QStringList phases(const Day &d)
    {
        QStringList out;
        for (const PhaseData &p : d.data().phases)
            out << p.name;
        return out;
    }
    static QStringList tasks(const Day &d, int phase)
    {
        QStringList out;
        for (const TaskData &t : d.data().phases[phase].tasks)
            out << t.text;
        return out;
    }
    void fill(Day &d)
    {
        d.reset({.date = m_now.date()});
        d.addPhase("Research");
        d.addPhase("Build");
        d.addTask(0, "a");
        d.addTask(0, "b");
        d.addTask(1, "c");
        d.addTask(2, "coffee");
    }

private slots:
    void emptyDay()
    {
        Day d([this] { return m_now; });
        QCOMPARE(phases(d), QStringList{"No phase"});
        QCOMPARE(d.name(), QString("My day"));
        QVERIFY(d.data().isEmpty());
    }
    void noPhaseIsAlwaysLast()
    {
        Day d([this] { return m_now; });
        const QAbstractItemModelTester tester(&d);
        fill(d);
        QCOMPARE(phases(d), (QStringList{"Research", "Build", "No phase"}));
        QVERIFY(!d.renamePhase(2, "Other"));
        QVERIFY(!d.removePhase(2));
        QVERIFY(!d.movePhase(2, -1));
        QVERIFY(!d.movePhase(1, 1));
        QVERIFY(d.movePhase(0, 1));
        QCOMPARE(phases(d), (QStringList{"Build", "Research", "No phase"}));
        QCOMPARE(tasks(d, 1), (QStringList{"a", "b"}));
    }
    void phaseNames()
    {
        Day d([this] { return m_now; });
        fill(d);
        QVERIFY(!d.addPhase("  "));
        QVERIFY(!d.addPhase("research"));
        QVERIFY(!d.addPhase("no phase"));
        QVERIFY(!d.renamePhase(0, "Build"));
        QVERIFY(d.renamePhase(0, "Research"));
        QVERIFY(d.renamePhase(0, " Reading\n list "));
        QCOMPARE(phases(d).first(), QString("Reading list"));
    }
    void deletingAPhaseKeepsItsTasks()
    {
        Day d([this] { return m_now; });
        const QAbstractItemModelTester tester(&d);
        fill(d);
        QVERIFY(d.removePhase(0));
        QCOMPARE(phases(d), (QStringList{"Build", "No phase"}));
        QCOMPARE(tasks(d, 1), (QStringList{"coffee", "a", "b"}));
    }
    void doneAndNotDone()
    {
        Day d([this] { return m_now; });
        fill(d);
        d.setDone(0, 0, true);
        QCOMPARE(d.data().phases[0].tasks[0].doneAt, QString("10:42"));
        QCOMPARE(d.data(d.index(0), Day::DoneRole).toInt(), 1);
        QCOMPARE(d.data(d.index(0), Day::TotalRole).toInt(), 2);
        m_now = m_now.addSecs(600);
        d.setDone(0, 0, true);  // ticking again keeps the first time
        QCOMPARE(d.data().phases[0].tasks[0].doneAt, QString("10:42"));
        QVERIFY(d.setTask(0, 0, "a2"));
        QCOMPARE(d.data().phases[0].tasks[0].doneAt, QString("10:42"));
        d.setDone(0, 0, false);
        QCOMPARE(d.data().phases[0].tasks[0].doneAt, QString());
    }
    void movingTasksAcrossPhases()
    {
        Day d([this] { return m_now; });
        fill(d);
        QCOMPARE(d.moveTask(0, 0, -1), QPoint(0, 0));
        QCOMPARE(d.moveTask(0, 0, 1), QPoint(0, 1));
        QCOMPARE(tasks(d, 0), (QStringList{"b", "a"}));
        d.setOpen(1, false);
        QCOMPARE(d.moveTask(0, 1, 1), QPoint(1, 0));
        QCOMPARE(tasks(d, 1), (QStringList{"a", "c"}));
        QVERIFY(d.data(d.index(1), Day::OpenRole).toBool());  // opens, so the task stays in sight
        QCOMPARE(d.moveTask(1, 0, -1), QPoint(0, 1));
        QCOMPARE(tasks(d, 0), (QStringList{"b", "a"}));
        QCOMPARE(d.moveTask(2, 0, 1), QPoint(2, 0));
    }
    void emptyTextsAreRefused()
    {
        Day d([this] { return m_now; });
        fill(d);
        QVERIFY(!d.addTask(0, " \n "));
        QVERIFY(!d.setTask(0, 0, ""));
        QCOMPARE(tasks(d, 0), (QStringList{"a", "b"}));
        d.setName("Thesis");
        d.setName("  ");
        QCOMPARE(d.name(), QString("My day"));
    }
    void saysWhenSomethingChanged()
    {
        Day d([this] { return m_now; });
        fill(d);
        QSignalSpy spy(&d, &Day::edited);
        d.addTask(0, "x");
        d.setDone(0, 0, true);
        d.moveTask(0, 0, 1);
        d.setName("Thesis");
        QCOMPARE(spy.count(), 4);
        d.setOpen(0, false);  // folding is not saved
        d.setTask(0, 0, "b");
        QCOMPARE(spy.count(), 4);
        d.removeTask(9, 9);
        QCOMPARE(spy.count(), 4);
    }
};

QTEST_GUILESS_MAIN(TestDay)
#include "tst_day.moc"
