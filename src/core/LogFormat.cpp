#include "LogFormat.h"

#include <QLocale>
#include <QRegularExpression>
#include <QStringDecoder>

namespace LogFormat {

namespace {

QByteArray startMark(QDate d) { return "<!-- bunny " + d.toString(Qt::ISODate).toLatin1() + " -->"; }
QByteArray endMark(QDate d) { return "<!-- /bunny " + d.toString(Qt::ISODate).toLatin1() + " -->"; }

const QString Dot = QStringLiteral(" · ");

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
    for (const PhaseData &phase : day.phases) {
        if (phase.name == NoPhase && phase.tasks.isEmpty())
            continue;
        out << "" << "#### " + clean(phase.name);
        for (const TaskData &task : phase.tasks)
            out << (task.doneAt.isEmpty() ? "- [ ] " + clean(task.text) : "- [x] " + clean(task.text) + " ✅ " + task.doneAt);
    }
    if (!day.sessions.isEmpty()) {
        out << "" << "### Sessions";
        for (const SessionData &s : day.sessions) {
            QStringList parts{s.start + "-" + s.end, s.type, clean(s.name)};
            if (const QString note = clean(s.note); !note.isEmpty())
                parts << note;
            out << "- " + parts.join(Dot);
        }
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

    static const QRegularExpression title("^## [^:]+: (.+)$"), phase("^#### (.+)$"), open("^- \\[ \\] (.+)$"),
        done("^- \\[x\\] (.+) ✅ (\\d\\d:\\d\\d)$"),
        session("^- (\\d\\d:\\d\\d)-(\\d\\d:\\d\\d) · (Focus|Short break|Long break) · (.+?)(?: · (.+))?$");
    DayData day{.date = date, .phases = {}};
    QRegularExpressionMatch m = title.match(lines.takeFirst());
    if (!m.hasMatch() || lines.isEmpty() || lines.takeFirst() != "### Tasks")
        return std::nullopt;
    day.name = m.captured(1);
    bool sessions = false;
    for (const QString &line : std::as_const(lines)) {
        if (!sessions && line == "### Sessions")
            sessions = true;
        else if (!sessions && (m = phase.match(line)).hasMatch())
            day.phases << PhaseData{m.captured(1), {}};
        else if (!sessions && !day.phases.isEmpty() && (m = done.match(line)).hasMatch())
            day.phases.last().tasks << TaskData{m.captured(1), m.captured(2)};
        else if (!sessions && !day.phases.isEmpty() && (m = open.match(line)).hasMatch())
            day.phases.last().tasks << TaskData{m.captured(1), {}};
        else if (sessions && (m = session.match(line)).hasMatch())
            day.sessions << SessionData{m.captured(1), m.captured(2), m.captured(3), m.captured(4), m.captured(5)};
        else
            return std::nullopt;
    }
    // "No phase" always exists and is always last; the same name twice becomes one phase
    QList<PhaseData> phases;
    PhaseData none{NoPhase, {}};
    for (const PhaseData &p : std::as_const(day.phases)) {
        const auto same = std::find_if(phases.begin(), phases.end(), [&](const PhaseData &q) { return q.name == p.name; });
        if (p.name == NoPhase)
            none.tasks << p.tasks;
        else if (same != phases.end())
            same->tasks << p.tasks;
        else
            phases << p;
    }
    day.phases = phases << none;
    return day;
}

std::optional<QByteArray> replaced(const QByteArray &file, const DayData &day)
{
    const qsizetype firstBreak = file.indexOf('\n');
    const QByteArray lineEnd = firstBreak > 0 && file[firstBreak - 1] == '\r' ? "\r\n" : "\n";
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
    for (const PhaseData &p : widget.phases) {
        auto into = std::find_if(out.phases.begin(), out.phases.end(), [&](const PhaseData &q) { return q.name == p.name; });
        if (into == out.phases.end()) {
            out.phases.insert(out.phases.size() - 1, p);
            continue;
        }
        QList<int> used;
        for (const TaskData &task : p.tasks) {
            int same = -1;
            for (int i = 0; i < into->tasks.size() && same < 0; ++i)
                if (!used.contains(i) && into->tasks[i].text == task.text)
                    same = i;
            if (same < 0) {
                same = int(into->tasks.size());
                into->tasks << task;
            } else if (into->tasks[same].doneAt.isEmpty()) {
                into->tasks[same].doneAt = task.doneAt;
            }
            used << same;
        }
    }
    for (const SessionData &s : widget.sessions)
        if (!out.sessions.contains(s))
            out.sessions << s;
    return out;
}

}
