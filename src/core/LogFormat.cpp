#include "LogFormat.h"

#include <QLocale>
#include <QRegularExpression>
#include <QStringDecoder>

namespace LogFormat {

namespace {

QByteArray startMark(QDate d) { return "<!-- bunny " + d.toString(Qt::ISODate).toLatin1() + " -->"; }
QByteArray endMark(QDate d) { return "<!-- /bunny " + d.toString(Qt::ISODate).toLatin1() + " -->"; }

const QString Dot = QStringLiteral(" · ");

QString sessionLine(const SessionData &s)
{
    QStringList parts{s.start + "-" + s.end, s.type, clean(s.name)};
    if (const QString note = clean(s.note); !note.isEmpty())
        parts << note;
    return "- " + parts.join(Dot);
}

QByteArray lineEndOf(const QByteArray &file)
{
    const qsizetype firstBreak = file.indexOf('\n');
    return firstBreak > 0 && file[firstBreak - 1] == '\r' ? "\r\n" : "\n";
}

}

QString clean(QString text)
{
    while (text.contains("<!--") || text.contains("-->"))
        text.remove("<!--").remove("-->");
    text = text.simplified();
    // twice, because separators can share a space: "a · · b"
    for (int i = 0; i < 2; ++i)
        text.replace(Dot, " - ");
    if (text.startsWith("· "))
        text.replace(0, 1, "-");
    if (text.endsWith(" ·"))
        text.replace(text.size() - 1, 1, "-");
    return text;
}

Place find(const QByteArray &file, QDate date)
{
    const QByteArray first = startMark(date), last = endMark(date);
    int starts = 0, ends = 0;
    qsizetype from = -1, to = -1;
    for (qsizetype at = 0; at < file.size();) {
        qsizetype end = file.indexOf('\n', at);
        if (end < 0)
            end = file.size();
        const QByteArray line = file.sliced(at, end - at).trimmed();
        if (line == first) {
            ++starts;
            from = file.indexOf(first, at);
        } else if (line == last) {
            ++ends;
            to = file.indexOf(last, at) + last.size();
        }
        at = end + 1;
    }
    if (!starts && !ends)
        return {};
    if (starts != 1 || ends != 1 || to < from)
        return {Place::Broken, 0, 0};
    return {Place::Found, from, to - from};
}

QByteArray write(const DayData &day, const QByteArray &lineEnd)
{
    QStringList out;
    const QString name = clean(day.name);
    out << "## " + QLocale::c().toString(day.date, "ddd d MMM yyyy") + ": " + (name.isEmpty() ? DefaultDayName : name)
        << "" << "### Tasks";
    for (const TaskData &task : day.tasks)
        out << (task.doneAt.isEmpty() ? "- [ ] " + clean(task.text) : "- [x] " + clean(task.text) + " ✅ " + task.doneAt);
    if (!day.sessions.isEmpty()) {
        out << "" << "### Sessions";
        for (const SessionData &s : day.sessions)
            out << sessionLine(s);
    }
    QByteArray text = startMark(day.date) + '\n' + out.join('\n').toUtf8() + '\n' + endMark(day.date);
    return lineEnd == "\n" ? text : text.replace("\n", lineEnd);
}

std::optional<DayData> read(const QByteArray &section, QDate date)
{
    QStringDecoder utf8(QStringDecoder::Utf8);
    const QString text = utf8(section);
    if (utf8.hasError())
        return std::nullopt;
    QStringList lines = text.split('\n');
    for (QString &line : lines)
        line = line.trimmed();
    lines.removeAll(QString());
    if (lines.size() < 4 || lines.takeFirst().toUtf8() != startMark(date) || lines.takeLast().toUtf8() != endMark(date))
        return std::nullopt;

    static const QRegularExpression title("^## [^:]+: (.+)$"), open("^- \\[ \\] (.+)$"),
        done("^- \\[x\\] (.+) ✅ (\\d\\d:\\d\\d)$"),
        session("^- (\\d\\d:\\d\\d)-(\\d\\d:\\d\\d) · (Focus|Short break|Long break) · (.+?)(?: · (.+))?$");
    DayData day{.date = date};
    QRegularExpressionMatch m = title.match(lines.takeFirst());
    if (!m.hasMatch() || lines.isEmpty() || lines.takeFirst() != "### Tasks")
        return std::nullopt;
    day.name = m.captured(1);
    bool sessions = false;
    for (const QString &line : std::as_const(lines)) {
        if (!sessions && line == "### Sessions")
            sessions = true;
        else if (!sessions && line.startsWith("#### "))
            continue;  // the name of a phase, from an earlier version
        else if (!sessions && (m = done.match(line)).hasMatch())
            day.tasks << TaskData{m.captured(1), m.captured(2)};
        else if (!sessions && (m = open.match(line)).hasMatch())
            day.tasks << TaskData{m.captured(1), {}};
        else if (sessions && (m = session.match(line)).hasMatch())
            day.sessions << SessionData{m.captured(1), m.captured(2), m.captured(3), m.captured(4), m.captured(5)};
        else
            return std::nullopt;
    }
    return day;
}

std::optional<QByteArray> replaced(const QByteArray &file, const DayData &day)
{
    const QByteArray lineEnd = lineEndOf(file);
    const Place place = find(file, day.date);
    if (place.kind == Place::Broken)
        return std::nullopt;
    if (place.kind == Place::Found) {
        if (!read(file.sliced(place.start, place.length), day.date))
            return std::nullopt;
        return file.first(place.start) + write(day, lineEnd) + file.sliced(place.start + place.length);
    }
    QByteArray before = file;
    if (!before.isEmpty() && !before.endsWith('\n'))
        before += lineEnd;
    if (!before.isEmpty() && !before.endsWith(lineEnd + lineEnd))
        before += lineEnd;
    return before + write(day, lineEnd) + lineEnd;
}

std::optional<QByteArray> withSessions(const QByteArray &file, QDate date, const QList<SessionData> &sessions)
{
    const Place place = find(file, date);
    if (place.kind == Place::None)
        return replaced(file, {.date = date, .sessions = sessions});
    const auto day = place.kind == Place::Found ? read(file.sliced(place.start, place.length), date) : std::nullopt;
    if (!day)
        return std::nullopt;
    const QByteArray lineEnd = lineEndOf(file);
    QByteArray lines = !file.sliced(place.start, place.length).contains("\n### Sessions") ? lineEnd + "### Sessions" + lineEnd : QByteArray();
    for (const SessionData &s : sessions)
        lines += sessionLine(s).toUtf8() + lineEnd;
    const QByteArray last = endMark(date);
    // the end mark may be indented: go to the start of its line
    const qsizetype at = file.lastIndexOf('\n', place.start + place.length - last.size()) + 1;
    return file.first(at) + lines + file.sliced(at);
}

QList<SessionData> ordered(QList<SessionData> sessions, QTime dayStart)
{
    const auto sinceStart = [dayStart](const SessionData &s) {
        return (dayStart.secsTo(QTime::fromString(s.start, "HH:mm")) + 86400) % 86400;
    };
    std::stable_sort(sessions.begin(), sessions.end(),
                     [&](const SessionData &a, const SessionData &b) { return sinceStart(a) < sinceStart(b); });
    return sessions;
}

DayData merged(const DayData &file, const DayData &widget)
{
    DayData out = file;
    if (widget.name != DefaultDayName)
        out.name = widget.name;
    QList<int> used;
    for (const TaskData &task : widget.tasks) {
        int same = -1;
        for (int i = 0; i < out.tasks.size() && same < 0; ++i)
            if (!used.contains(i) && out.tasks[i].text == task.text)
                same = i;
        if (same < 0) {
            same = int(out.tasks.size());
            out.tasks << task;
        } else if (out.tasks[same].doneAt.isEmpty()) {
            out.tasks[same].doneAt = task.doneAt;
        }
        used << same;
    }
    for (const SessionData &s : widget.sessions)
        if (!out.sessions.contains(s))
            out.sessions << s;
    return out;
}

}
