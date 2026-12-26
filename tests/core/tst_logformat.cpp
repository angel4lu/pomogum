#include "core/LogFormat.h"

#include <QTest>

using namespace LogFormat;

namespace {

const QDate Date(2026, 12, 25);

DayData example()
{
    return {.date = Date,
            .name = "Thesis chapter 2",
            .tasks = {{"Read the three key papers", "10:42"}, {"Summarise findings", {}}, {"Buy coffee", {}}},
            .sessions = {{"09:00", "09:25", "Focus", "Key papers", "finished paper 1"}, {"23:50", "00:15", "Short break", "Short break", {}}}};
}

const QByteArray Text = "<!-- bunny 2026-12-25 -->\n"
                        "## Fri 25 Dec 2026: Thesis chapter 2\n\n"
                        "### Tasks\n"
                        "- [x] Read the three key papers ✅ 10:42\n"
                        "- [ ] Summarise findings\n"
                        "- [ ] Buy coffee\n\n"
                        "### Sessions\n"
                        "- 09:00-09:25 · Focus · Key papers · finished paper 1\n"
                        "- 23:50-00:15 · Short break · Short break\n"
                        "<!-- /bunny 2026-12-25 -->";

}

class TestLogFormat : public QObject
{
    Q_OBJECT
private slots:
    void writes() { QCOMPARE(write(example()), Text); }
    void readsBack()
    {
        QCOMPARE(read(Text, Date), std::optional(example()));
        QCOMPARE(read(write(example(), "\r\n"), Date), std::optional(example()));
        const DayData empty{.date = Date};
        QCOMPARE(read(write(empty), Date), std::optional(empty));
    }
    // sections from when tasks had phases
    static QByteArray withPhases()
    {
        return QByteArray(Text).replace("### Tasks\n", "### Tasks\n\n#### Research\n")
            .replace("- [ ] Buy", "\n#### Empty\n\n#### No phase\n- [ ] Buy");
    }
    void readsPhasesAsOneList()
    {
        QVERIFY(withPhases().contains("#### No phase"));
        QCOMPARE(read(withPhases(), Date), std::optional(example()));
        QCOMPARE(*replaced("a\n" + withPhases() + "\nb", example()), "a\n" + Text + "\nb");
    }
    void addingASessionChangesNothingElse()
    {
        const QList<SessionData> more{{"01:00", "01:25", "Focus", "Late · one", "x"}};
        const QByteArray line = "- 01:00-01:25 · Focus · Late - one · x\n", end = "<!-- /bunny 2026-12-25 -->";
        const QByteArray file = "mine\n" + withPhases() + "\n\nmore";
        QCOMPARE(*withSessions(file, Date, more), QByteArray(file).replace(end, line + end));
        const QByteArray windows = QByteArray(file).replace("\n", "\r\n");
        QCOMPARE(*withSessions(windows, Date, more), QByteArray(*withSessions(file, Date, more)).replace("\n", "\r\n"));
        DayData none = example();
        none.sessions.clear();
        DayData with = none;
        with.sessions = more;
        with.sessions[0].name = "Late - one";
        QCOMPARE(*withSessions(write(none), Date, more), write(with));                       // its first session
        QCOMPARE(*withSessions("", Date, more), write({.date = Date, .sessions = more}) + "\n");  // no section yet
        QVERIFY(!withSessions(QByteArray(file).replace("### Tasks", "Tasks"), Date, more));
    }
    void strangeTextsReadBack_data()
    {
        QTest::addColumn<QString>("text");
        for (const char *t : {"a · b", "a · · b", "· a ·", "- [x] trick ✅ 10:00", "### Sessions", "#### Phase", "<!-- /bunny 2026-12-25 -->",
                              "<<!--!-- x", "ñandú 🐰 “quotes”", "a: b: c", "tab\there", "## x", "✅ 11:11", "a ✅ 10:42"})
            QTest::newRow(t) << QString(t);
    }
    void strangeTextsReadBack()
    {
        QFETCH(QString, text);
        const QString safe = clean(text);
        DayData day{.date = Date, .name = text, .tasks = {{text, {}}, {text, "10:42"}},
                    .sessions = {{"09:00", "09:25", "Focus", text, text}}};
        const DayData wanted{.date = Date, .name = safe, .tasks = {{safe, {}}, {safe, "10:42"}},
                             .sessions = {{"09:00", "09:25", "Focus", safe, safe}}};
        QCOMPARE(read(write(day), Date), std::optional(wanted));
        QCOMPARE(find(write(day), Date).kind, Place::Found);
    }
    void notUnderstood_data()
    {
        QTest::addColumn<QByteArray>("section");
        const auto changed = [](const char *from, const char *to) { return QByteArray(Text).replace(from, to); };
        QTest::newRow("no end mark") << changed("\n<!-- /bunny 2026-12-25 -->", "");
        QTest::newRow("no start mark") << changed("<!-- bunny 2026-12-25 -->\n", "");
        QTest::newRow("start mark twice") << Text + "\n" + Text;
        QTest::newRow("no title") << changed("## Fri", "Fri");
        QTest::newRow("no tasks title") << changed("### Tasks\n", "");
        QTest::newRow("a line of its own") << changed("- [ ] Buy coffee", "remember this!");
        QTest::newRow("tick without time") << changed(" ✅ 10:42", "");
        QTest::newRow("unknown session type") << changed("Focus", "Nap");
        QTest::newRow("another day inside") << changed("- [ ] Summarise findings", "<!-- bunny 2026-12-24 -->");
        QTest::newRow("not text") << changed("coffee", "\xff\xfe");
    }
    void notUnderstood()
    {
        QFETCH(QByteArray, section);
        const QByteArray file = "# mine\n\n" + section + "\n\nmore of mine\n";
        QVERIFY(!replaced(file, example()));
    }
    void onlyItsOwnPartChanges_data()
    {
        QTest::addColumn<QByteArray>("before");
        QTest::addColumn<QByteArray>("after");
        QTest::newRow("plain") << QByteArray("# mine\n\n") << QByteArray("\n\nmore\n");
        QTest::newRow("windows line ends") << QByteArray("# mine\r\n\r\n") << QByteArray("\r\nmore\r\n");
        QTest::newRow("no last line end") << QByteArray("x\n") << QByteArray("\nend");
        QTest::newRow("not valid text") << QByteArray("\xff\xfe\x00 caf\xc3\n", 9) << QByteArray("\n\xc0\xaf");
        QTest::newRow("alone") << QByteArray() << QByteArray();
        QTest::newRow("other days") << QByteArray("<!-- bunny 2026-12-24 -->\nwhatever\n") << QByteArray("\n<!-- /bunny 2026-12-24 -->\n");
    }
    void onlyItsOwnPartChanges()
    {
        QFETCH(QByteArray, before);
        QFETCH(QByteArray, after);
        DayData day = example();
        day.tasks[1].doneAt = "11:00";
        const auto now = replaced(before + Text + after, day);
        QVERIFY(now);
        QVERIFY(now->startsWith(before));
        QVERIFY(now->endsWith(after));
        const Place p = find(*now, Date);
        QCOMPARE(p.start, before.size());
        QCOMPARE(p.start + p.length, now->size() - after.size());
        QCOMPARE(read(now->sliced(p.start, p.length), Date), std::optional(day));
    }
    void newSectionGoesLast()
    {
        const QByteArray s = write(example());
        QCOMPARE(*replaced("", example()), s + "\n");
        QCOMPARE(*replaced("notes", example()), "notes\n\n" + s + "\n");
        QCOMPARE(*replaced("notes\n", example()), "notes\n\n" + s + "\n");
        QCOMPARE(*replaced("notes\n\n", example()), "notes\n\n" + s + "\n");
        QCOMPARE(*replaced("notes\r\n", example()), "notes\r\n\r\n" + write(example(), "\r\n") + "\r\n");
    }
    void merging()
    {
        const DayData file = example();
        DayData widget{.date = Date, .tasks = {{"Summarise findings", "12:00"}, {"New one", {}}, {"Buy coffee", {}}, {"Buy coffee", {}}}};
        const DayData both = merged(file, widget);
        QCOMPARE(both.name, file.name);
        QCOMPARE(both.tasks, (QList<TaskData>{{"Read the three key papers", "10:42"}, {"Summarise findings", "12:00"}, {"Buy coffee", {}}, {"New one", {}}, {"Buy coffee", {}}}));
        QCOMPARE(both.sessions, file.sessions);
        QCOMPARE(merged(file, file), file);
        widget.name = "Mine";
        QCOMPARE(merged(file, widget).name, QString("Mine"));
    }
};

QTEST_GUILESS_MAIN(TestLogFormat)
#include "tst_logformat.moc"
