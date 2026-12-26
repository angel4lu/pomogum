#include "core/Settings.h"
#include "core/TimerStore.h"

#include <QTemporaryDir>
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
    void open()
    {
        timer = std::make_unique<PomodoroTimer>(settings.get(), [this] { return time; });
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
        store.reset();
        timer.reset();
        dir = std::make_unique<QTemporaryDir>();
        time = QDateTime({2026, 12, 25}, {9, 0});
        settings = std::make_unique<Settings>(dir->filePath("s.ini"));
        open();
    }

    void crashWhileRunning()
    {
        timer->setName("Papers");
        timer->setMinutes(40);
        timer->start();
        time = time.addSecs(600);
        open();
        QCOMPARE(timer->state(), "running");
        QCOMPARE(timer->name(), "Papers");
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

    void nameIsSavedSoon()
    {
        timer->setName("Thesis");
        QTRY_COMPARE_WITH_TIMEOUT(TimerStore::read(file()).name, "Thesis", 2000);
    }

    void damagedFile_data()
    {
        QTest::addColumn<QByteArray>("text");
        QTest::newRow("empty") << QByteArray();
        QTest::newRow("half") << json("{'state': 'running', 'type': 'fo");
        QTest::newRow("unknown state") << json("{'state': 'flying', 'type': 'focus'}");
        QTest::newRow("no end") << json("{'state': 'running', 'type': 'focus', 'minutes': 25}");
        QTest::newRow("no length") << json("{'state': 'running', 'type': 'focus', 'endsAt': 99999999999999}");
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
