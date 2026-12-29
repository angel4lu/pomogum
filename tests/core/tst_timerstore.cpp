#include "core/Settings.h"
#include "core/TimerStore.h"

#include <QTemporaryDir>
#include <QSignalSpy>
#include <QTest>

class TestTimerStore : public QObject
{
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> dir;
    QDateTime time;
    std::unique_ptr<Settings> settings;
    std::unique_ptr<PomodoroTimer> timer;
    std::unique_ptr<TimerStore> store;

    QString file() const { return dir->filePath("deep/folder/timer.json"); }
    // like opening the app; the old one is simply gone, as after a crash
    bool asks = false;
    void open()
    {
        timer = std::make_unique<PomodoroTimer>(settings.get(), [this] { return time; });
        timer->setAsks(asks);
        store = std::make_unique<TimerStore>(timer.get(), file());
    }
    void write(const QByteArray &text)
    {
        QDir().mkpath(QFileInfo(file()).path());
        QFile f(file());
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(text);
    }

    static QByteArray json(QByteArray text) { return text.replace('\'', '"'); }

private slots:
    void init()
    {
        asks = false;
        store.reset();
        timer.reset();
        dir = std::make_unique<QTemporaryDir>();
        time = QDateTime({2026, 12, 25}, {9, 0});
        settings = std::make_unique<Settings>(dir->filePath("s.ini"));
        open();
    }

    void crashWhileRunning()
    {
        timer->setMinutes(40);
        timer->start();
        time = time.addSecs(600);
        open();
        QCOMPARE(timer->state(), "running");
        QCOMPARE(timer->left(), 30 * 60);
    }

    void crashWhilePaused()
    {
        timer->start();
        time = time.addSecs(600);
        timer->pause();
        time = time.addDays(1);
        open();
        QCOMPARE(timer->state(), "paused");
        QCOMPARE(timer->left(), 15 * 60);
    }

    void endedWhileClosed()
    {
        timer->start();
        time = time.addSecs(7200);
        open();
        QCOMPARE(timer->state(), "ready");
        QCOMPARE(timer->type(), "short");
        QCOMPARE(timer->focusDone(), 1);
        QVERIFY(timer->gum());
        open();
        QCOMPARE(timer->focusDone(), 1);  // counted once
    }

    void quittingStopsTheSession()
    {
        timer->start();
        time = time.addSecs(600);
        timer->reset();
        open();
        QCOMPARE(timer->state(), "ready");
        QCOMPARE(timer->type(), "focus");
        QCOMPARE(timer->left(), 25 * 60);
    }

    void theQuestionComesBack()
    {
        asks = true;
        open();
        timer->start();
        time = time.addSecs(7200);
        open();  // it ended while the app was closed
        QCOMPARE(timer->state(), "asking");
        QVERIFY(timer->complete());
        QCOMPARE(timer->span(), "09:00 to 09:25");
        timer->setTypedNote("two done");
        store->save();
        time = time.addDays(1);
        open();
        QCOMPARE(timer->state(), "asking");
        QCOMPARE(timer->span(), "09:00 to 09:25");
        QCOMPARE(timer->typedNote(), "two done");
        QCOMPARE(timer->focusDone(), 1);
        asks = false;  // the log was turned off meanwhile
        open();
        QCOMPARE(timer->state(), "ready");
        QCOMPARE(timer->type(), "short");
    }

    void aSkippedSessionStaysSkipped()
    {
        asks = true;
        open();
        timer->start();
        time = time.addSecs(60);
        timer->skip();
        QVERIFY(!timer->complete());
        open();
        QCOMPARE(timer->state(), "asking");
        QVERIFY(!timer->complete());
    }

    void theNoteIsSavedSoon()
    {
        asks = true;
        open();
        timer->start();
        time = time.addSecs(1500);
        timer->check();
        timer->setTypedNote("two done");
        QTRY_COMPARE_WITH_TIMEOUT(TimerStore::read(file()).typedNote, "two done", 2000);
        QFile f(file());
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray saved = f.readAll();
        QVERIFY(!saved.contains("\"name\"") && !saved.contains("typedName"));
    }

    // Version 0.3 let the user name a session. The name is dropped, the rest stays.
    void filesWithNames()
    {
        const QByteArray names = "'name': 'Papers', 'typedName': 'Key papers', 'typedNote': 'two done'}";
        write(json("{'state': 'ready', 'type': 'short', 'minutes': 7, 'focusDone': 2, 'gum': true, " + names));
        open();
        QCOMPARE(timer->type(), "short");
        QCOMPARE(timer->minutes(), 7);
        QCOMPARE(timer->focusDone(), 2);
        QVERIFY(timer->gum());

        const qint64 now = time.toMSecsSinceEpoch();
        write(json("{'state': 'running', 'type': 'focus', 'minutes': 25, 'startedAt': " + QByteArray::number(now - 600000)
                   + ", 'endsAt': " + QByteArray::number(now + 900000) + ", " + names));
        open();
        QCOMPARE(timer->state(), "running");
        QCOMPARE(timer->left(), 15 * 60);

        write(json("{'state': 'asking', 'type': 'focus', 'minutes': 25, 'startedAt': " + QByteArray::number(now - 1500000)
                   + ", 'endedAt': " + QByteArray::number(now) + ", 'focusDone': 1, " + names));
        asks = true;
        open();
        QCOMPARE(timer->state(), "asking");
        QCOMPARE(timer->span(), "08:35 to 09:00");
        QCOMPARE(timer->typedNote(), "two done");
        QSignalSpy logged(timer.get(), &PomodoroTimer::logged);
        timer->answer(true);
        QCOMPARE(logged[0][2].toString(), "Focus");
        QCOMPARE(logged[0][3].toString(), "two done");
    }

    void damagedFile_data()
    {
        QTest::addColumn<QByteArray>("text");
        QTest::newRow("empty") << QByteArray();
        QTest::newRow("half") << json("{'state': 'running', 'type': 'fo");
        QTest::newRow("unknown state") << json("{'state': 'flying', 'type': 'focus'}");
        QTest::newRow("no end") << json("{'state': 'running', 'type': 'focus', 'minutes': 25}");
        QTest::newRow("no length") << json("{'state': 'running', 'type': 'focus', 'endsAt': 99999999999999}");
        QTest::newRow("question without times") << json("{'state': 'asking', 'type': 'focus', 'minutes': 25}");
        QTest::newRow("too long") << json("{'state': 'ready', 'type': 'short', 'minutes': 700}");
        QTest::newRow("too many squares") << json("{'state': 'ready', 'type': 'short', 'focusDone': 9}");
    }
    void damagedFile()
    {
        QFETCH(QByteArray, text);
        write(text);
        open();
        QCOMPARE(timer->data(), TimerData{});
        timer->start();
        QCOMPARE(TimerStore::read(file()).state, "running");  // and it is repaired
    }
};

QTEST_GUILESS_MAIN(TestTimerStore)
#include "tst_timerstore.moc"
