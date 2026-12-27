#include "core/PomodoroTimer.h"
#include "core/Settings.h"

#include <QElapsedTimer>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimeZone>

class TestTimer : public QObject
{
    Q_OBJECT

    QTemporaryDir dir;
    QDateTime time;
    std::unique_ptr<Settings> settings;
    std::unique_ptr<PomodoroTimer> timer;

    void pass(int seconds)
    {
        time = time.addSecs(seconds);
        timer->check();
    }
    void finish() { timer->start(); pass(timer->left()); }

private slots:
    void init()
    {
        time = QDateTime({2026, 12, 25}, {9, 0});
        QFile::remove(dir.filePath("s.ini"));
        settings = std::make_unique<Settings>(dir.filePath("s.ini"));
        timer = std::make_unique<PomodoroTimer>(settings.get(), [this] { return time; });
    }

    void startsReady()
    {
        QCOMPARE(timer->state(), "ready");
        QCOMPARE(timer->name(), "Focus");
        QCOMPARE(timer->left(), 25 * 60);
        QCOMPARE(timer->share(), 0.);
        timer->pause();
        timer->reset();
        QCOMPARE(timer->state(), "ready");
        QCOMPARE(timer->type(), "focus");
    }

    void skipsBeforeStarting()
    {
        QSignalSpy started(timer.get(), &PomodoroTimer::started), ended(timer.get(), &PomodoroTimer::ended),
            logged(timer.get(), &PomodoroTimer::logged);
        timer->setAsks(true);
        timer->setName("Key papers");
        timer->setMinutes(40);
        for (int done = 1; done <= 4; ++done) {
            QCOMPARE(timer->type(), "focus");
            timer->skip();
            QCOMPARE(timer->focusDone(), done);  // counts, even if it never started
            QCOMPARE(timer->type(), done < 4 ? "short" : "long");
            QCOMPARE(timer->name(), done < 4 ? "Short break" : "Long break");
            timer->skip();
            QCOMPARE(timer->state(), "ready");
        }
        QCOMPARE(timer->focusDone(), 0);
        QCOMPARE(timer->name(), "Focus");
        QCOMPARE(timer->left(), 25 * 60);
        QCOMPARE(started.size() + ended.size() + logged.size(), 0);
    }

    void skipsOnlyTheSessionThatJustEnded()
    {
        timer->start();
        time = time.addSecs(25 * 60);
        timer->skip();  // its time was already up
        QCOMPARE(timer->type(), "short");
        QCOMPARE(timer->focusDone(), 1);
    }

    void startsOver()
    {
        finish();
        QVERIFY(timer->gum());
        timer->skip();
        QVERIFY(!timer->gum());
        finish();
        QCOMPARE(timer->focusDone(), 2);
        timer->start();
        timer->startOver();  // not while running
        QCOMPARE(timer->state(), "running");
        timer->reset();
        QCOMPARE(timer->type(), "short");
        QCOMPARE(timer->focusDone(), 2);
        timer->setMinutes(9);
        timer->startOver();
        QCOMPARE(timer->data(), TimerData());
        QCOMPARE(timer->left(), 25 * 60);
    }

    void runsAndEnds()
    {
        QSignalSpy ended(timer.get(), &PomodoroTimer::ended);
        timer->setName("  Key   papers ");
        timer->start();
        QCOMPARE(timer->state(), "running");
        pass(10 * 60);
        QCOMPARE(timer->left(), 15 * 60);
        QCOMPARE(timer->share(), .4);
        pass(15 * 60 - 1);
        QCOMPARE(timer->left(), 1);
        QCOMPARE(ended.size(), 0);
        pass(1);
        QCOMPARE(ended.size(), 1);
        QCOMPARE(ended[0], (QVariantList{"focus", "Key papers", false}));
        QCOMPARE(timer->state(), "ready");  // the next one never starts on its own
        QCOMPARE(timer->type(), "short");
        QCOMPARE(timer->name(), "Short break");
        QCOMPARE(timer->left(), 5 * 60);
        QVERIFY(timer->gum());
        pass(3600);
        QCOMPARE(timer->state(), "ready");
        timer->start();
        QVERIFY(!timer->gum());
    }

    void pausesWithoutLosingTime()
    {
        timer->start();
        pass(600);
        timer->pause();
        QCOMPARE(timer->state(), "paused");
        pass(5000);
        QCOMPARE(timer->left(), 900);
        QCOMPARE(timer->share(), .4);
        timer->start();
        pass(899);
        QCOMPARE(timer->left(), 1);
        QCOMPARE(timer->state(), "running");
        pass(1);
        QCOMPARE(timer->type(), "short");
    }

    void pauseAfterTheEndIsTooLate()
    {
        timer->start();
        time = time.addSecs(26 * 60);
        timer->pause();
        QCOMPARE(timer->state(), "ready");
        QCOMPARE(timer->type(), "short");
    }

    void skipsWithoutGum()
    {
        QSignalSpy ended(timer.get(), &PomodoroTimer::ended);
        timer->start();
        pass(60);
        timer->skip();
        QCOMPARE(timer->type(), "short");
        QCOMPARE(timer->focusDone(), 1);
        QVERIFY(!timer->gum());
        timer->start();
        timer->pause();
        timer->skip();
        QCOMPARE(timer->type(), "focus");
        QCOMPARE(timer->focusDone(), 1);
        QCOMPARE(ended.size(), 0);
    }

    void resets()
    {
        timer->setMinutes(40);
        timer->setName("Papers");
        timer->start();
        pass(60);
        timer->reset();
        QCOMPARE(timer->state(), "ready");
        QCOMPARE(timer->name(), "Papers");
        QCOMPARE(timer->left(), 40 * 60);  // this session's full length
        timer->start();
        timer->pause();
        timer->reset();
        QCOMPARE(timer->state(), "ready");
        QCOMPARE(timer->focusDone(), 0);
    }

    void longBreakAfterFour()
    {
        for (int i = 1; i <= 4; ++i) {
            QCOMPARE(timer->type(), "focus");
            finish();
            QCOMPARE(timer->focusDone(), i);
            QCOMPARE(timer->type(), i == 4 ? "long" : "short");
            if (i < 4)
                finish();
        }
        QCOMPARE(timer->name(), "Long break");
        QCOMPARE(timer->left(), 15 * 60);
        finish();
        QCOMPARE(timer->type(), "focus");
        QCOMPARE(timer->focusDone(), 0);
    }

    void lengthForOneSession()
    {
        timer->setMinutes(40);
        QCOMPARE(timer->left(), 40 * 60);
        timer->start();
        timer->setMinutes(10);  // too late
        QCOMPARE(timer->minutes(), 40);
        pass(40 * 60);
        finish();
        QCOMPARE(timer->type(), "focus");
        QCOMPARE(timer->left(), 25 * 60);  // back to the default
    }

    void limits_data()
    {
        QTest::addColumn<int>("sessions");
        QTest::addColumn<int>("least");
        QTest::addColumn<int>("most");
        QTest::newRow("focus") << 0 << 5 << 60;
        QTest::newRow("short") << 1 << 1 << 15;
        QTest::newRow("long") << 7 << 5 << 60;
    }
    void limits()
    {
        QFETCH(int, sessions);
        for (int i = 0; i < sessions; ++i)
            finish();
        timer->setMinutes(0);
        QTEST(timer->minutes(), "least");
        timer->setMinutes(500);
        QTEST(timer->minutes(), "most");
    }

    void defaultsApplyFromTheNextSession()
    {
        settings->setMinutes("focus", 30);
        QCOMPARE(timer->left(), 30 * 60);
        timer->start();
        pass(60);
        settings->setMinutes("focus", 50);
        QCOMPARE(timer->left(), 29 * 60);
        timer->skip();
        timer->start();
        timer->skip();
        QCOMPARE(timer->left(), 50 * 60);
    }

    void names()
    {
        timer->setName("Thesis");
        QCOMPARE(timer->name(), "Thesis");
        timer->setName("  ");
        QCOMPARE(timer->name(), "Focus");
        timer->start();
        timer->setName("Too late");
        QCOMPARE(timer->name(), "Focus");
    }

    void endsWhileAsleep()
    {
        QSignalSpy ended(timer.get(), &PomodoroTimer::ended);
        timer->start();
        pass(3 * 3600);
        QCOMPARE(ended.size(), 1);
        QCOMPARE(ended[0][2].toBool(), true);  // late: no pop
        QVERIFY(timer->gum());
        QCOMPARE(timer->type(), "short");
        timer->check();
        QCOMPARE(ended.size(), 1);
    }

    void summerTimeChangesNothing()
    {
        time = QDateTime({2026, 3, 29}, {1, 50}, QTimeZone("Europe/Madrid"));  // 02:00 becomes 03:00
        timer->start();
        pass(20 * 60);
        QCOMPARE(time.time().hour(), 3);
        QCOMPARE(timer->left(), 5 * 60);
    }

    void asksWhenTheLogIsOn()
    {
        QSignalSpy logged(timer.get(), &PomodoroTimer::logged);
        timer->setAsks(true);
        timer->setName("Papers");
        timer->start();
        pass(600);
        timer->pause();
        pass(600);
        timer->start();
        pass(900);
        QCOMPARE(timer->state(), "asking");
        QCOMPARE(timer->type(), "focus");
        QCOMPARE(timer->nextType(), "short");
        QCOMPARE(timer->span(), "09:00 to 09:35");  // the pause is part of it
        QCOMPARE(timer->left(), 0);
        QCOMPARE(timer->focusDone(), 1);
        QVERIFY(timer->gum());
        // nothing but an answer goes on
        timer->start();
        timer->pause();
        timer->skip();
        timer->reset();
        pass(7200);
        QCOMPARE(timer->state(), "asking");
        QCOMPARE(timer->focusDone(), 1);
        QCOMPARE(timer->typedName(), "Papers");
        timer->setTypedName("Key papers");
        timer->setTypedNote("  two  done ");
        timer->answer(true);
        QCOMPARE(logged.size(), 1);
        QCOMPARE(logged[0][0].toDateTime().time(), QTime(9, 0));
        QCOMPARE(logged[0][1].toDateTime().time(), QTime(9, 35));
        QCOMPARE(logged[0][2].toString(), "Focus");
        QCOMPARE(logged[0][3].toString(), "Key papers");
        QCOMPARE(logged[0][4].toString(), "two done");
        QCOMPARE(timer->state(), "ready");
        QCOMPARE(timer->type(), "short");
        QVERIFY(!timer->gum());
        timer->answer(true);
        QCOMPARE(logged.size(), 1);
    }

    void asksAfterSkipAndBreaks()
    {
        QSignalSpy logged(timer.get(), &PomodoroTimer::logged);
        timer->setAsks(true);
        timer->start();
        pass(60);
        timer->skip();
        QCOMPARE(timer->state(), "asking");
        QCOMPARE(timer->span(), "09:00 to 09:01");
        QVERIFY(!timer->gum());
        timer->answer(false);
        QCOMPARE(logged.size(), 0);
        finish();
        QCOMPARE(timer->state(), "asking");
        QCOMPARE(timer->type(), "short");
        timer->setTypedName("");
        timer->answer(true);
        QCOMPARE(logged[0][3].toString(), "Short break");  // an empty name is the type
        QCOMPARE(timer->type(), "focus");
        QCOMPARE(timer->focusDone(), 1);
    }

    void turningTheLogOffClosesTheQuestion()
    {
        QSignalSpy logged(timer.get(), &PomodoroTimer::logged);
        timer->setAsks(true);
        finish();
        timer->setAsks(false);
        QCOMPARE(timer->state(), "ready");
        QCOMPARE(timer->type(), "short");
        QCOMPARE(logged.size(), 0);
    }

    void ticksByItself()
    {
        PomodoroTimer quick(settings.get(), systemTime, 60);  // a minute lasts 60 ms
        QSignalSpy ended(&quick, &PomodoroTimer::ended), ticked(&quick, &PomodoroTimer::ticked);
        QElapsedTimer real;
        real.start();
        quick.start();
        QVERIFY(ended.wait(3000));
        QVERIFY2(real.elapsed() >= 1490 && real.elapsed() < 1700, qPrintable(QString::number(real.elapsed())));
        QVERIFY(ticked.size() > 20);
    }

    void oneTickEachSecond()
    {
        PomodoroTimer real(settings.get());
        QSignalSpy ticked(&real, &PomodoroTimer::ticked);
        real.start();
        QTest::qWait(2500);
        QCOMPARE(ticked.size(), 1 + 2);  // the start, and two seconds
        QCOMPARE(real.left(), 25 * 60 - 2);
    }
};

QTEST_GUILESS_MAIN(TestTimer)
#include "tst_timer.moc"
