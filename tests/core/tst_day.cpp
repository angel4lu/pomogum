#include "core/Day.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

class TestDay : public QObject
{
    Q_OBJECT
    QDateTime m_now{QDate(2026, 12, 25), QTime(10, 42)};

    static QStringList tasks(const Day &d)
    {
        QStringList out;
        for (const TaskData &t : d.data().tasks)
            out << t.text;
        return out;
    }
    void fill(Day &d)
    {
        d.reset({.date = m_now.date()});
        for (const char *t : {"a", "b", "c"})
            d.addTask(t);
    }

private slots:
    void emptyDay()
    {
        Day d([this] { return m_now; });
        QCOMPARE(d.name(), QString("My day"));
        QVERIFY(d.data().isEmpty());
        QCOMPARE(d.taskCount(), 0);
    }
    void doneAndNotDone()
    {
        Day d([this] { return m_now; });
        fill(d);
        QVERIFY(d.setDone(0, true));
        QCOMPARE(d.data().tasks[0].doneAt, QString("10:42"));
        m_now = m_now.addSecs(600);
        QVERIFY(!d.setDone(0, true));  // ticking again keeps the first time
        QCOMPARE(d.data().tasks[0].doneAt, QString("10:42"));
        QVERIFY(d.setTask(0, "a2"));
        QCOMPARE(d.data().tasks[0].doneAt, QString("10:42"));
        QVERIFY(d.setDone(0, false));
        QCOMPARE(d.data().tasks[0].doneAt, QString());
    }
    void counts()
    {
        Day d([this] { return m_now; });
        QSignalSpy spy(&d, &Day::counted);
        fill(d);
        QCOMPARE(spy.count(), 4);
        d.setDone(1, true);
        QCOMPARE(spy.count(), 5);
        QCOMPARE(d.doneCount(), 1);
        QCOMPARE(d.taskCount(), 3);
        d.removeTask(1);
        QCOMPARE(spy.count(), 6);
        QCOMPARE(d.doneCount(), 0);
        d.reset({.date = m_now.date(), .tasks = {{"x", "09:00"}}});  // from the file
        QCOMPARE(spy.count(), 7);
        QCOMPARE(d.doneCount(), 1);
    }
    void moving()
    {
        Day d([this] { return m_now; });
        const QAbstractItemModelTester tester(&d);
        fill(d);
        QVERIFY(!d.moveTask(0, -1));
        QVERIFY(!d.moveTask(2, 1));
        QVERIFY(!d.moveTask(0, 2));
        QVERIFY(d.moveTask(0, 1));
        QCOMPARE(tasks(d), (QStringList{"b", "a", "c"}));
        QVERIFY(d.moveTask(2, -1));
        QCOMPARE(tasks(d), (QStringList{"b", "c", "a"}));
        QVERIFY(d.removeTask(1));
        QCOMPARE(tasks(d), (QStringList{"b", "a"}));
    }
    void emptyTextsAreRefused()
    {
        Day d([this] { return m_now; });
        fill(d);
        QVERIFY(!d.addTask(" \n "));
        QVERIFY(!d.setTask(0, ""));
        QCOMPARE(tasks(d), (QStringList{"a", "b", "c"}));
        d.setName("Thesis");
        d.setName("  ");
        QCOMPARE(d.name(), QString("My day"));
    }
    void saysWhenSomethingChanged()
    {
        Day d([this] { return m_now; });
        fill(d);
        QSignalSpy spy(&d, &Day::edited);
        d.addTask("x");
        d.setDone(0, true);
        d.moveTask(0, 1);
        d.setName("Thesis");
        QCOMPARE(spy.count(), 4);
        d.setTask(0, "b");  // the same text
        d.removeTask(9);
        d.reset({});
        QCOMPARE(spy.count(), 4);
    }
};

QTEST_GUILESS_MAIN(TestDay)
#include "tst_day.moc"
