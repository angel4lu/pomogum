#include "Settings.h"

#include <QStandardPaths>

namespace {

struct Limits {
    int least, most, usual;
};

Limits limits(const QString &type)
{
    if (type == "short")
        return {1, 15, 5};
    if (type == "long")
        return {5, 60, 15};
    return {5, 60, 25};
}

const QStringList Looks{"system", "light", "dark"};
constexpr int Smallest = 60, Largest = 150;  // %

}

Settings::Settings(const QString &file, QObject *parent) : QObject(parent), m_file(file, QSettings::IniFormat) { }

QString Settings::defaultFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/pomodoro-bunny/settings.ini";
}

void Settings::write(const char *key, const QVariant &value)
{
    if (m_file.value(key) == value)
        return;
    m_file.setValue(key, value);
    emit changed();
}

QTime Settings::dayStart() const
{
    const QTime t = QTime::fromString(read("dayStart", QString()).toString(), "HH:mm");
    return t.isValid() ? t : QTime(4, 0);
}

void Settings::setDayStartText(const QString &text)
{
    const QTime t = QTime::fromString(text.trimmed(), "H:mm");
    if (t.isValid())
        write("dayStart", t.toString("HH:mm"));
}

int Settings::least(const QString &type) { return limits(type).least; }
int Settings::most(const QString &type) { return limits(type).most; }

int Settings::minutes(const QString &type) const
{
    const Limits l = limits(type);
    bool number = false;
    const int m = read(qPrintable(type + "Minutes"), l.usual).toInt(&number);
    return number && m >= l.least && m <= l.most ? m : l.usual;
}

void Settings::setMinutes(const QString &type, int minutes)
{
    const Limits l = limits(type);
    write(qPrintable(type + "Minutes"), std::clamp(minutes, l.least, l.most));
}

QString Settings::look() const
{
    const QString look = read("look", "system").toString();
    return Looks.contains(look) ? look : Looks.first();
}

void Settings::setLook(const QString &look)
{
    if (Looks.contains(look))
        write("look", look);
}

int Settings::size() const
{
    const int size = read("size", 100).toInt();
    return size >= Smallest && size <= Largest ? size : 100;
}

void Settings::setSize(int size)
{
    if (size >= Smallest && size <= Largest)
        write("size", size);
}

std::optional<QPoint> Settings::position() const
{
    const QVariant p = read("position", QVariant());
    return p.typeId() == QMetaType::QPoint ? std::optional(p.toPoint()) : std::nullopt;
}

void Settings::setPosition(QPoint position) { write("position", position); }
