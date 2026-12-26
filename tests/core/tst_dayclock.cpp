#include "core/DayClock.h"

#include <QSignalSpy>
#include <QTest>
#include <QTimeZone>

class TestDayClock : public QObject
{
    Q_OBJECT
private slots:
    void date_data()
    {
        QTest::addColumn<QString>("now");
        QTest::addColumn<QTime>("start");
        QTest::addColumn<QString>("date");
        QTest::newRow("afternoon") << "2026-12-25T15:00" << QTime(4, 0) << "2026-12-25";
        QTest::newRow("after midnight") << "2026-12-26T01:30" << QTime(4, 0) << "2026-12-25";
        QTest::newRow("just before") << "2026-12-26T03:59:59" << QTime(4, 0) << "2026-12-25";
        QTest::newRow("exactly") << "2026-12-26T04:00" << QTime(4, 0) << "2026-12-26";
        QTest::newRow("new year") << "2027-01-01T02:00" << QTime(4, 0) << "2026-12-31";
        QTest::newRow("leap day") << "2028-03-01T00:10" << QTime(4, 0) << "2028-02-29";
        QTest::newRow("midnight start") << "2026-12-26T00:00" << QTime(0, 0) << "2026-12-26";
    }
    void date()
    {
        QFETCH(QString, now);
        QFETCH(QTime, start);
        QFETCH(QString, date);
        QCOMPARE(DayClock::dateAt(QDateTime::fromString(now, Qt::ISODate), start).toString(Qt::ISODate), date);
    }
    void summerTime()
    {
        const QTimeZone madrid("Europe/Madrid");
        // 02:00 becomes 03:00 on 28 March 2027
        QCOMPARE(DayClock::dateAt(QDateTime(QDate(2027, 3, 28), QTime(3, 30), madrid), QTime(4, 0)), QDate(2027, 3, 27));
        QCOMPARE(DayClock::dateAt(QDateTime(QDate(2027, 3, 28), QTime(4, 0), madrid), QTime(4, 0)), QDate(2027, 3, 28));
        // 03:00 becomes 02:00 on 31 October 2027
        QCOMPARE(DayClock::dateAt(QDateTime(QDate(2027, 10, 31), QTime(2, 30), madrid), QTime(4, 0)), QDate(2027, 10, 30));
    }
    void changesOnceEvenAfterSleep()
    {
        QDateTime now(QDate(2026, 12, 25), QTime(23, 0));
        DayClock clock([&] { return now; }, QTime(4, 0));
        QSignalSpy spy(&clock, &DayClock::dateChanged);
        clock.check();
        QCOMPARE(spy.count(), 0);
        now = now.addDays(2);  // the computer slept
        clock.check();
        clock.check();
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy[0][0].toDate(), QDate(2026, 12, 25));
        QCOMPARE(clock.date(), QDate(2026, 12, 27));
    }
};

QTEST_GUILESS_MAIN(TestDayClock)
#include "tst_dayclock.moc"
