#include "core/Day.h"
#include "core/PomodoroTimer.h"
#include "core/Settings.h"
#include "desktop/Sounds.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class TestSounds : public QObject
{
    Q_OBJECT

    QTemporaryDir dir;
    QDateTime time;
    std::unique_ptr<Settings> settings;
    std::unique_ptr<PomodoroTimer> timer;
    std::unique_ptr<Day> day;
    std::unique_ptr<Sounds> sounds;
    std::unique_ptr<QSignalSpy> spy;

    QStringList heard()
    {
        QStringList names;
        for (const auto &call : std::as_const(*spy))
            names << call.first().toString();
        spy->clear();
        return names;
    }
    void pass(int seconds)
    {
        time = time.addSecs(seconds);
        timer->check();
    }

private slots:
    void init()
    {
        time = QDateTime({2026, 12, 25}, {9, 0});
        QFile::remove(dir.filePath("s.ini"));
        const Clock clock = [this] { return time; };
        settings = std::make_unique<Settings>(dir.filePath("s.ini"));
        timer = std::make_unique<PomodoroTimer>(settings.get(), clock);
        day = std::make_unique<Day>(clock);
        sounds = std::make_unique<Sounds>(settings.get(), timer.get(), day.get());
        spy = std::make_unique<QSignalSpy>(sounds.get(), &Sounds::played);
    }

    void everySoundIsThere_data()
    {
        QTest::addColumn<QString>("name");
        for (const char *name : {"start", "tick", "pop", "break", "task"})
            QTest::newRow(name) << name;
    }
    void everySoundIsThere()
    {
        QFETCH(QString, name);
        QFile file(":/sounds/" + name + ".wav");
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.read(4), "RIFF");
    }

    void sessions()
    {
        timer->start();
        QCOMPARE(heard(), QStringList{"start"});
        pass(60);
        timer->pause();
        timer->start();
        QCOMPARE(heard(), QStringList{});  // no tick unless it is on, and Resume is silent
        pass(24 * 60);
        QCOMPARE(heard(), QStringList{"pop"});
        timer->start();
        pass(5 * 60);
        QCOMPARE(heard(), (QStringList{"start", "break"}));
    }

    void skipAndResetAreSilent()
    {
        timer->start();
        timer->reset();
        timer->start();
        timer->skip();
        QCOMPARE(heard(), (QStringList{"start", "start"}));
    }

    void tasks()
    {
        day->addTask("Read");
        QCOMPARE(heard(), QStringList{});
        day->setDone(0, true);
        QCOMPARE(heard(), QStringList{"task"});
        day->setDone(0, false);
        QCOMPARE(heard(), QStringList{});
    }

    void ticksWhileATimerRuns()
    {
        settings->setTick(true);
        timer->start();
        QCOMPARE(heard(), QStringList{"start"});
        pass(1);
        QCOMPARE(heard(), QStringList{"tick"});
        settings->setLook("dark");  // any change of the settings updates the timer too
        timer->check();
        QCOMPARE(heard(), QStringList{});
        QTest::qWait(920);
        pass(1);
        QCOMPARE(heard(), QStringList{"tick"});
        QTest::qWait(920);
        timer->pause();
        pass(1);
        timer->start();
        QCOMPARE(heard(), QStringList{});
        pass(25 * 60);
        QCOMPARE(heard(), QStringList{"pop"});
        timer->start();
        QTest::qWait(920);
        pass(1);
        QCOMPARE(heard(), (QStringList{"start", "tick"}));  // a break ticks too
    }

    void neverTicksFast()
    {
        settings->setTick(true);
        timer->start();
        heard();
        for (int i = 0; i < 20; i++)
            pass(1);
        QCOMPARE(heard(), QStringList{"tick"});
    }

    void offIsSilent()
    {
        settings->setTick(true);
        settings->setSounds(false);
        timer->start();
        pass(1);
        pass(25 * 60);
        day->addTask("Read");
        day->setDone(0, true);
        QCOMPARE(heard(), QStringList{});
    }
};

QTEST_MAIN(TestSounds)
#include "tst_sounds.moc"
