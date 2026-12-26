#include "core/Settings.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class TestSettings : public QObject
{
    Q_OBJECT
    QTemporaryDir m_dir;
    QString file() const { return m_dir.filePath(QString(QTest::currentTestFunction()) + ".ini"); }

private slots:
    void defaults()
    {
        const Settings s(file());
        QCOMPARE(s.logOn(), false);
        QCOMPARE(s.logFile(), QString());
        QCOMPARE(s.dayStart(), QTime(4, 0));
        QCOMPARE(s.minutes("focus"), 25);
        QCOMPARE(s.minutes("short"), 5);
        QCOMPARE(s.minutes("long"), 15);
        QCOMPARE(s.look(), QString("system"));
        QCOMPARE(s.size(), 100);
        QCOMPARE(s.listOpen(), false);
        QCOMPARE(s.sounds(), true);
        QCOMPARE(s.tick(), false);
        QVERIFY(!s.position());
    }
    void remembers()
    {
        {
            Settings s(file());
            s.setLogOn(true);
            s.setLogFile("/a b/ñ.md");
            s.setDayStartText("6:30");
            s.setMinutes("focus", 40);
            s.setPosition({-5, 70});
            s.setSounds(false);
            s.setTick(true);
        }
        const Settings s(file());
        QCOMPARE(s.logOn(), true);
        QCOMPARE(s.logFile(), QString("/a b/ñ.md"));
        QCOMPARE(s.dayStartText(), QString("06:30"));
        QCOMPARE(s.minutes("focus"), 40);
        QCOMPARE(*s.position(), QPoint(-5, 70));
        QCOMPARE(s.sounds(), false);
        QCOMPARE(s.tick(), true);
    }
    void keepsToTheLimits()
    {
        Settings s(file());
        s.setMinutes("focus", 90);
        QCOMPARE(s.minutes("focus"), 60);
        s.setMinutes("short", 0);
        QCOMPARE(s.minutes("short"), 1);
        s.setDayStartText("25:00");
        QCOMPARE(s.dayStart(), QTime(4, 0));
        s.setSize(300);
        QCOMPARE(s.size(), 100);
    }
    void damagedValuesBecomeTheDefault()
    {
        {
            QSettings raw(file(), QSettings::IniFormat);
            raw.setValue("focusMinutes", 900);
            raw.setValue("shortMinutes", "soon");
            raw.setValue("dayStart", "never");
            raw.setValue("look", "plaid");
            raw.setValue("size", 20);
            raw.setValue("position", "middle");
        }
        const Settings s(file());
        QCOMPARE(s.minutes("focus"), 25);
        QCOMPARE(s.minutes("short"), 5);
        QCOMPARE(s.dayStart(), QTime(4, 0));
        QCOMPARE(s.look(), QString("system"));
        QCOMPARE(s.size(), 100);
        QVERIFY(!s.position());
    }
    void saysWhenSomethingChanged()
    {
        Settings s(file());
        QSignalSpy spy(&s, &Settings::changed);
        s.setLogOn(true);
        s.setLogOn(true);
        QCOMPARE(spy.count(), 1);
    }
};

QTEST_GUILESS_MAIN(TestSettings)
#include "tst_settings.moc"
