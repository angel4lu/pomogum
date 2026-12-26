#include "TimerStore.h"

#include "Settings.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

TimerStore::TimerStore(PomodoroTimer *timer, const QString &file, QObject *parent)
    : QObject(parent), m_timer(timer), m_file(file), m_saved(read(file))
{
    timer->restore(m_saved);
    m_later.setSingleShot(true);
    m_later.setInterval(500);
    connect(&m_later, &QTimer::timeout, this, &TimerStore::save);
    connect(timer, &PomodoroTimer::changed, this, [this] {
        // typing can wait a moment, everything else is saved at once
        TimerData renamed = m_saved;
        renamed.name = m_timer->data().name;
        renamed.typedName = m_timer->data().typedName;
        renamed.typedNote = m_timer->data().typedNote;
        if (renamed == m_timer->data())
            m_later.start();
        else
            save();
    });
    save();
}

QString TimerStore::defaultFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + "/pomodoro-bunny/timer.json";
}

bool TimerStore::save()
{
    m_later.stop();
    const TimerData &t = m_timer->data();
    if (t == m_saved)
        return true;
    const QJsonObject json{{"state", t.state}, {"type", t.type}, {"name", t.name}, {"minutes", t.minutes},
                           {"endsAt", t.endsAt}, {"remaining", t.remaining}, {"startedAt", t.startedAt}, {"endedAt", t.endedAt},
                           {"focusDone", t.focusDone}, {"gum", t.gum},
                           {"typedName", t.typedName}, {"typedNote", t.typedNote}};
    QDir().mkpath(QFileInfo(m_file).path());
    QSaveFile file(m_file);
    if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(json).toJson()) < 0 || !file.commit()) {
        qWarning("Can't save the timer: %s", qPrintable(file.errorString()));
        return false;
    }
    m_saved = t;
    return true;
}

TimerData TimerStore::read(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QJsonObject json = QJsonDocument::fromJson(file.readAll()).object();
    const TimerData t{.state = json["state"].toString(), .type = json["type"].toString(), .name = json["name"].toString(),
                      .minutes = json["minutes"].toInt(), .endsAt = json["endsAt"].toInteger(),
                      .remaining = json["remaining"].toInteger(), .startedAt = json["startedAt"].toInteger(),
                      .endedAt = json["endedAt"].toInteger(),
                      .focusDone = json["focusDone"].toInt(), .gum = json["gum"].toBool(),
                      .typedName = json["typedName"].toString(), .typedNote = json["typedNote"].toString()};
    const bool ready = t.state == "ready", running = t.state == "running", paused = t.state == "paused", asking = t.state == "asking";
    const bool known = (ready || running || paused || asking) && (t.type == "focus" || t.type == "short" || t.type == "long");
    const bool length = (ready && !t.minutes) || (t.minutes >= Settings::least(t.type) && t.minutes <= Settings::most(t.type));
    if (!known || !length || t.focusDone < 0 || t.focusDone > 4 || (running && t.endsAt <= 0) || (paused && t.remaining <= 0)
        || (asking && (t.startedAt <= 0 || t.endedAt < t.startedAt)))
        return {};
    return t;
}
