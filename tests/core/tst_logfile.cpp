#include "core/LogFormat.h"
#include "core/Today.h"

#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <sys/wait.h>
#include <unistd.h>

class TestLogFile : public QObject
{
    Q_OBJECT
    std::unique_ptr<QTemporaryDir> m_dir;
    QDateTime m_now;
    const QByteArray Mine = "# My notes\n\n- something of mine\n";

    QString path(const char *name = "log.md") const { return m_dir->filePath(name); }
    static QByteArray content(const QString &file)
    {
        QFile f(file);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("(no file)");
    }
    static void put(const QString &file, const QByteArray &text)
    {
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(text);
    }
    std::optional<DayData> saved(QDate date, const char *name = "log.md") const
    {
        const QByteArray all = content(path(name));
        const auto p = LogFormat::find(all, date);
        return p.kind == LogFormat::Place::Found ? LogFormat::read(all.sliced(p.start, p.length), date) : std::nullopt;
    }
    struct App {
        App(const TestLogFile *t) : settings(t->path("settings.ini")), today(&settings, [t] { return t->m_now; }) { }
        Settings settings;
        Today today;
        void connectTo(const QString &file)
        {
            today.chooseLog(file);
            today.keepLog(true);
        }
    };

private slots:
    void init()
    {
        m_dir = std::make_unique<QTemporaryDir>();
        m_now = QDateTime(QDate(2026, 12, 25), QTime(10, 42));
        put(path(), Mine);
    }
    void cleanup()
    {
        QFile::setPermissions(m_dir->path(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }

    void offSavesNothing()
    {
        App a(this);
        a.today.chooseLog(path());
        a.today.day()->addTask(0, "secret");
        QVERIFY(a.today.saveNow());
        QCOMPARE(a.today.logState(), QString("off"));
        QCOMPARE(content(path()), Mine);
    }
    void nothingIsWrittenUntilThereIsSomething()
    {
        App a(this);
        a.connectTo(path());
        QVERIFY(a.today.saveNow());
        QCOMPARE(content(path()), Mine);
    }
    void savesByItselfWithinASecond()
    {
        App a(this);
        a.connectTo(path());
        a.today.day()->addTask(0, "tea");
        QTRY_VERIFY_WITH_TIMEOUT(saved(m_now.date()), 1000);
        QVERIFY(content(path()).startsWith(Mine));
    }
    void comesBackAfterARestart()
    {
        DayData before;
        {
            App a(this);
            a.connectTo(path());
            Day *d = a.today.day();
            d->addPhase("Research");
            d->addTask(0, "papers");
            d->addTask(1, "coffee");
            d->setDone(0, 0, true);
            d->setName("Thesis");
            before = d->data();
            QVERIFY(a.today.saveNow());
        }
        const QByteArray file = content(path());
        App b(this);
        QCOMPARE(b.today.day()->data(), before);
        QVERIFY(b.today.saveNow());
        QCOMPARE(content(path()), file);
    }
    void connectingKeepsBoth()
    {
        const DayData old{.date = m_now.date(), .phases = {{"Old", {{"from the file", {}}}}, {NoPhase, {}}}};
        put(path(), *LogFormat::replaced(Mine, old));
        App a(this);
        a.today.day()->addTask(0, "from the widget");
        a.connectTo(path());
        QVERIFY(a.today.saveNow());
        const DayData both = *saved(m_now.date());
        QCOMPARE(both.phases[0].tasks[0].text, QString("from the file"));
        QCOMPARE(both.phases[1].tasks[0].text, QString("from the widget"));
        QCOMPARE(a.today.day()->data(), both);
    }
    void keepsWhatOthersChange()
    {
        App a(this);
        a.connectTo(path());
        a.today.day()->addTask(0, "one");
        QVERIFY(a.today.saveNow());
        put(path(), "first line by hand\n" + content(path()) + "last line by hand");
        // and once more, exactly while the widget is saving
        int times = 0;
        a.today.log()->beforeReplace = [&] {
            if (!times++)
                put(path(), content(path()) + "\nat the same moment");
        };
        a.today.day()->addTask(0, "two");
        QVERIFY(a.today.saveNow());
        QCOMPARE(times, 2);
        const QByteArray now = content(path());
        QVERIFY(now.startsWith("first line by hand\n" + Mine));
        QVERIFY(now.endsWith("last line by hand\nat the same moment"));
        QCOMPARE(saved(m_now.date())->taskCount(), 2);
    }
    void givesUpWhenTheFileNeverRests()
    {
        App a(this);
        a.connectTo(path());
        int times = 0;
        a.today.log()->beforeReplace = [&] { put(path(), Mine + QByteArray::number(++times)); };
        a.today.day()->addTask(0, "one");
        QVERIFY(!a.today.saveNow());
        QCOMPARE(times, 5);
        QVERIFY(a.today.log()->hasUnsaved());
        a.today.log()->beforeReplace = nullptr;
        QVERIFY(a.today.saveNow());
    }
    void missingFile()
    {
        App a(this);
        a.connectTo(path());
        a.today.day()->addTask(0, "one");
        QVERIFY(a.today.saveNow());
        QVERIFY(QFile::rename(path(), path("moved.md")));
        a.today.day()->addTask(0, "two");
        QVERIFY(!a.today.saveNow());
        QCOMPARE(a.today.logState(), QString("missing"));
        QVERIFY(!QFile::exists(path()));  // never makes a new file
        QVERIFY(QFile::rename(path("moved.md"), path()));
        QTRY_COMPARE_WITH_TIMEOUT(a.today.logState(), QString("connected"), 3000);
        QCOMPARE(saved(m_now.date())->taskCount(), 2);
    }
    void noticesByItselfThatTheFileIsGone()
    {
        App a(this);
        a.connectTo(path());
        QFile::remove(path());
        QTRY_COMPARE_WITH_TIMEOUT(a.today.logState(), QString("missing"), 3000);
        QVERIFY(!QFile::exists(path()));
    }
    void missingAtTheStart()
    {
        const DayData old{.date = m_now.date(), .phases = {{NoPhase, {{"this morning", {}}}}}};
        put(path(), *LogFormat::replaced(Mine, old));
        {
            App a(this);
            a.connectTo(path());
        }
        QVERIFY(QFile::rename(path(), path("moved.md")));
        App b(this);
        QCOMPARE(b.today.logState(), QString("missing"));
        b.today.day()->addTask(0, "now");
        QVERIFY(QFile::rename(path("moved.md"), path()));
        QVERIFY(b.today.saveNow());
        QCOMPARE(saved(m_now.date())->phases[0].tasks, (QList<TaskData>{{"this morning", {}}, {"now", {}}}));
    }
    void lockedFileAndFolder()
    {
        if (geteuid() == 0)
            QSKIP("root can write everywhere");
        App a(this);
        a.connectTo(path());
        QFile::setPermissions(path(), QFile::ReadOwner);
        a.today.day()->addTask(0, "one");
        QVERIFY(!a.today.saveNow());
        QCOMPARE(content(path()), Mine);
        QFile::setPermissions(path(), QFile::ReadOwner | QFile::WriteOwner);
        QFile::setPermissions(m_dir->path(), QFile::ReadOwner | QFile::ExeOwner);
        QVERIFY(!a.today.saveNow());
        QCOMPARE(content(path()), Mine);
        QCOMPARE(a.today.logState(), QString("missing"));
    }
    void aBrokenSectionIsLeftAlone()
    {
        const QByteArray broken = Mine + "<!-- bunny 2026-12-25 -->\nI typed here\n<!-- /bunny 2026-12-25 -->\n";
        put(path(), broken);
        App a(this);
        a.connectTo(path());
        QCOMPARE(a.today.logState(), QString("unreadable"));
        a.today.day()->addTask(0, "one");
        QVERIFY(!a.today.saveNow());
        QCOMPARE(content(path()), broken);
        QCOMPARE(a.today.day()->taskCount(), 1);
        put(path(), Mine);  // the user repaired it
        QVERIFY(a.today.saveNow());
        QCOMPARE(a.today.logState(), QString("connected"));
        QCOMPARE(saved(m_now.date())->taskCount(), 1);
    }
    void linkAndPermissionsStay()
    {
        QVERIFY(QFile::link(path(), path("link.md")));
        QFile::setPermissions(path(), QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup);
        const auto permissions = QFile::permissions(path());
        App a(this);
        a.connectTo(path("link.md"));
        a.today.day()->addTask(0, "one");
        QVERIFY(a.today.saveNow());
        QVERIFY(QFileInfo(path("link.md")).isSymLink());
        QCOMPARE(QFile::permissions(path()), permissions);
        QCOMPARE(saved(m_now.date())->taskCount(), 1);
    }
    void aCrashWhileSavingLeavesTheOldFile()
    {
        const pid_t child = fork();
        if (!child) {
            App a(this);
            a.connectTo(path());
            a.today.log()->beforeReplace = [] { _exit(0); };
            a.today.day()->addTask(0, "one");
            a.today.saveNow();
            _exit(1);
        }
        int status = 1;
        waitpid(child, &status, 0);
        QCOMPARE(WEXITSTATUS(status), 0);
        QCOMPARE(content(path()), Mine);
    }
    static QDateTime at(int day, int hour, int minute) { return QDateTime(QDate(2026, 12, day), QTime(hour, minute)); }

    void logsSessionsAtOnce()
    {
        App a(this);
        a.today.logSession(at(25, 9, 0), at(25, 9, 25), "Focus", "Off", "");  // the log is off
        a.connectTo(path());
        a.today.day()->addTask(0, "one");
        a.today.logSession(at(25, 9, 0), at(25, 9, 25), "Focus", "Key · papers", "1 · 2 <!-- x -->");
        a.today.logSession(at(25, 9, 25), at(25, 9, 31), "Short break", "Short break", "");
        const QList<SessionData> want{{"09:00", "09:25", "Focus", "Key - papers", "1 - 2 x"}, {"09:25", "09:31", "Short break", "Short break", ""}};
        QCOMPARE(saved(QDate(2026, 12, 25))->sessions, want);  // without waiting
        QVERIFY(content(path()).startsWith(Mine));
        a.today.day()->addTask(0, "two");
        QVERIFY(a.today.saveNow());
        QCOMPARE(saved(QDate(2026, 12, 25))->sessions, want);
        App b(this);  // and after opening again
        b.today.logSession(at(25, 9, 40), at(25, 10, 5), "Focus", "Focus", "");
        QCOMPARE(saved(QDate(2026, 12, 25))->sessions.size(), 3);
        QCOMPARE(saved(QDate(2026, 12, 25))->taskCount(), 2);
    }
    void aSessionBelongsToTheDayItStarted()
    {
        App a(this);
        a.connectTo(path());
        a.today.day()->addTask(0, "yesterday's task");
        a.today.logSession(at(25, 9, 0), at(25, 9, 25), "Focus", "Early", "");
        m_now = at(26, 4, 10);
        a.today.logSession(at(26, 3, 50), at(26, 4, 10), "Focus", "Night", "");  // before anything noticed the new day
        a.today.day()->addTask(0, "today's task");
        QVERIFY(a.today.saveNow());
        const auto before = saved(QDate(2026, 12, 25)), now = saved(QDate(2026, 12, 26));
        QCOMPARE(before->taskCount(), 1);
        QCOMPARE(before->sessions.size(), 2);
        QCOMPARE(before->sessions[1].name, QString("Night"));
        QCOMPARE(now->taskCount(), 1);
        QVERIFY(now->sessions.isEmpty());
        QVERIFY(content(path()).startsWith(Mine));
    }
    void aSessionOfADayWithoutSection()
    {
        App a(this);
        a.connectTo(path());
        a.today.logSession(at(24, 22, 0), at(24, 22, 25), "Focus", "Late", "");
        QCOMPARE(saved(QDate(2026, 12, 24))->sessions.size(), 1);
        QVERIFY(!saved(QDate(2026, 12, 25)));
    }
    void sessionsWaitForTheFile()
    {
        App a(this);
        a.connectTo(path());
        QVERIFY(QFile::rename(path(), path("moved.md")));
        a.today.logSession(at(24, 22, 0), at(24, 22, 25), "Focus", "Yesterday", "");
        a.today.logSession(at(25, 9, 0), at(25, 9, 25), "Focus", "Today", "");
        QCOMPARE(a.today.logState(), QString("missing"));
        QVERIFY(a.today.hasUnsaved());
        QVERIFY(QFile::rename(path("moved.md"), path()));
        QVERIFY(a.today.saveNow());
        QVERIFY(a.today.saveNow());
        QCOMPARE(saved(QDate(2026, 12, 24))->sessions.size(), 1);  // once, not twice
        QCOMPARE(saved(QDate(2026, 12, 25))->sessions.size(), 1);
        QVERIFY(!a.today.hasUnsaved());
    }
    void sessionsOfTwoFilesInOrder()
    {
        m_now = at(26, 2, 0);
        App a(this);
        a.connectTo(path());
        a.today.logSession(at(25, 12, 0), at(25, 12, 25), "Focus", "Noon", "");
        a.today.logSession(at(26, 1, 0), at(26, 1, 25), "Focus", "Night", "");
        DayData other{.date = QDate(2026, 12, 25)};
        other.sessions = {{"08:00", "08:25", "Focus", "Morning", ""}, {"22:00", "22:25", "Focus", "Evening", ""}};
        put(path("other.md"), LogFormat::write(other));
        a.today.chooseLog(path("other.md"));
        QVERIFY(a.today.saveNow());
        QStringList names;
        const auto both = saved(QDate(2026, 12, 25), "other.md");
        for (const SessionData &s : both->sessions)
            names << s.name;
        QCOMPARE(names, (QStringList{"Morning", "Noon", "Evening", "Night"}));
    }
    void aNewDayStartsEmpty()
    {
        App a(this);
        a.connectTo(path());
        a.today.day()->addTask(0, "one");
        m_now = QDateTime(QDate(2026, 12, 26), QTime(3, 59));
        a.today.clock()->check();
        QCOMPARE(a.today.day()->taskCount(), 1);
        m_now = QDateTime(QDate(2026, 12, 26), QTime(4, 0));
        a.today.clock()->check();
        QCOMPARE(a.today.day()->taskCount(), 0);
        a.today.day()->addTask(0, "next day");
        QVERIFY(a.today.saveNow());
        QCOMPARE(saved(QDate(2026, 12, 25))->phases[0].tasks[0].text, QString("one"));
        QCOMPARE(saved(QDate(2026, 12, 26))->phases[0].tasks[0].text, QString("next day"));
    }
    void yesterdayWaitsForTheFile()
    {
        App a(this);
        a.connectTo(path());
        QVERIFY(QFile::rename(path(), path("moved.md")));
        a.today.day()->addTask(0, "late one");
        m_now = m_now.addDays(1);
        a.today.clock()->check();
        a.today.day()->addTask(0, "next day");
        QVERIFY(!a.today.saveNow());
        QVERIFY(QFile::rename(path("moved.md"), path()));
        QVERIFY(a.today.saveNow());
        QCOMPARE(saved(QDate(2026, 12, 25))->phases[0].tasks[0].text, QString("late one"));
        QCOMPARE(saved(QDate(2026, 12, 26))->phases[0].tasks[0].text, QString("next day"));
    }
    void yesterdayMovesToANewlyChosenFile()
    {
        App a(this);
        a.connectTo(path());
        QFile::remove(path());
        a.today.day()->addTask(0, "late one");
        m_now = m_now.addDays(1);
        a.today.clock()->check();
        put(path("other.md"), "other\n");
        a.today.chooseLog(path("other.md"));
        QVERIFY(a.today.saveNow());
        QCOMPARE(saved(QDate(2026, 12, 25), "other.md")->taskCount(), 1);
    }
    void changingTheDayStartWithoutALogKeepsTheTasks()
    {
        m_now = QDateTime(QDate(2026, 12, 26), QTime(2, 0));
        App a(this);
        a.today.day()->addTask(0, "one");
        a.settings.setDayStartText("01:00");
        QCOMPARE(a.today.clock()->date(), QDate(2026, 12, 26));
        QCOMPARE(a.today.day()->taskCount(), 1);
    }
    void turningItOffLeavesTheFile()
    {
        App a(this);
        a.connectTo(path());
        a.today.day()->addTask(0, "one");
        a.today.keepLog(false);  // saves what was waiting first
        QCOMPARE(saved(m_now.date())->taskCount(), 1);
        const QByteArray file = content(path());
        a.today.day()->addTask(0, "two");
        QVERIFY(a.today.saveNow());
        QCOMPARE(content(path()), file);
        QCOMPARE(a.today.day()->taskCount(), 2);
    }
};

QTEST_GUILESS_MAIN(TestLogFile)
#include "tst_logfile.moc"
