#pragma once

#include "DayData.h"

#include <QByteArray>
#include <QTime>
#include <optional>

// The text format of the log file: specs/001-pomodoro-todo-widget/contracts/log-file.md
namespace LogFormat {

// Makes a text safe for one line of the log, so that it can always be read back.
QString clean(QString text);

struct Place {
    enum Kind { None, Found, Broken } kind = None;
    qsizetype start = 0, length = 0;  // from the first byte of the start mark to the last of the end mark
};
Place find(const QByteArray &file, QDate date);

QByteArray write(const DayData &day, const QByteArray &lineEnd = "\n");
std::optional<DayData> read(const QByteArray &section, QDate date);  // nothing if it can't be understood

// The file with this day's section put in; nothing if the old section can't be understood.
std::optional<QByteArray> replaced(const QByteArray &file, const DayData &day);
// The file with these sessions at the end of a day; the rest of that day stays exactly as it is.
std::optional<QByteArray> withSessions(const QByteArray &file, QDate date, const QList<SessionData> &sessions);

// Both days in one, without repeating tasks that are in both. The first one leads.
QList<SessionData> ordered(QList<SessionData> sessions, QTime dayStart);  // by start time, in a day that starts then
DayData merged(const DayData &file, const DayData &widget);

}
