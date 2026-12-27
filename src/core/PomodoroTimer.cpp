#include "PomodoroTimer.h"

#include "Settings.h"

namespace {
constexpr int LateMs = 5000;
constexpr int Cycle = 4;  // focus sessions until a long break
}

PomodoroTimer::PomodoroTimer(Settings *settings, Clock clock, int minuteMs, QObject *parent)
    : QObject(parent), m_settings(settings), m_clock(std::move(clock)), m_minuteMs(minuteMs)
{
    m_tick.setSingleShot(true);
    m_tick.setTimerType(Qt::PreciseTimer);
    connect(&m_tick, &QTimer::timeout, this, &PomodoroTimer::check);
    connect(settings, &Settings::changed, this, &PomodoroTimer::update);  // the default minutes
}

QString PomodoroTimer::nameOf(const QString &type)
{
    return type == "short" ? "Short break" : type == "long" ? "Long break" : "Focus";
}

int PomodoroTimer::minutes() const { return m_now.minutes ? m_now.minutes : m_settings->minutes(m_now.type); }
int PomodoroTimer::least() const { return Settings::least(m_now.type); }
int PomodoroTimer::most() const { return Settings::most(m_now.type); }

qint64 PomodoroTimer::remaining() const
{
    const qint64 left = m_now.state == "running" ? m_now.endsAt - now() : m_now.state != "ready" ? m_now.remaining : length();
    return std::clamp<qint64>(left, 0, length());
}

int PomodoroTimer::left() const { return int((remaining() * 60 + m_minuteMs - 1) / m_minuteMs); }
double PomodoroTimer::share() const { return 1 - double(remaining()) / double(length()); }

// wakes up when the shown second changes
void PomodoroTimer::wait()
{
    const qint64 second = std::max(1, m_minuteMs / 60);
    m_tick.start(int(std::max<qint64>((remaining() + second - 1) % second + 1, 30)));
}

void PomodoroTimer::update()
{
    if (m_now.state == "running") {
        wait();
    } else {
        m_tick.stop();
    }
    emit changed();
    emit ticked();
}

void PomodoroTimer::check()
{
    if (m_now.state != "running")
        return;
    const qint64 over = now() - m_now.endsAt;
    if (over < 0) {
        wait();
        emit ticked();
        return;
    }
    const QString type = m_now.type, name = this->name();
    finish(true);
    emit ended(type, name, over > LateMs);
}

void PomodoroTimer::setName(const QString &name)
{
    const QString text = name.simplified();
    if (m_now.state != "ready" || text == m_now.name)
        return;
    m_now.name = text == typeName() ? QString() : text;
    emit changed();
}

void PomodoroTimer::setMinutes(int minutes)
{
    if (m_now.state != "ready")
        return;
    minutes = std::clamp(minutes, least(), most());
    m_now.minutes = minutes == m_settings->minutes(m_now.type) ? 0 : minutes;
    update();
}

void PomodoroTimer::start()
{
    if (m_now.state == "running" || m_now.state == "asking")
        return;
    const bool fresh = m_now.state == "ready";
    if (fresh) {
        m_now.minutes = minutes();
        m_now.startedAt = now();
        m_now.gum = false;
    }
    m_now.endsAt = now() + remaining();
    m_now.remaining = 0;
    m_now.state = "running";
    update();
    if (fresh)
        emit started();
}

void PomodoroTimer::pause()
{
    check();
    if (m_now.state != "running")
        return;
    m_now.remaining = remaining();
    m_now.endsAt = 0;
    m_now.state = "paused";
    update();
}

void PomodoroTimer::skip()
{
    const bool waiting = m_now.state == "ready";  // before check(): a session that ends right now isn't skipped twice
    check();
    if (waiting) {
        count();
        next(false);
    } else if (m_now.state == "running" || m_now.state == "paused") {
        finish(false);
    }
}

void PomodoroTimer::startOver()
{
    if (m_now.state != "ready")
        return;
    m_now = {};
    update();
}

void PomodoroTimer::reset()
{
    if (m_now.state != "running" && m_now.state != "paused")
        return;
    m_now.state = "ready";
    m_now.endsAt = m_now.remaining = m_now.startedAt = 0;
    if (m_now.minutes == m_settings->minutes(m_now.type))
        m_now.minutes = 0;
    update();
}

QString PomodoroTimer::nextType() const
{
    return m_now.type != "focus" ? "focus" : m_now.focusDone >= Cycle ? "long" : "short";
}

// Fills a square. A skipped focus session counts too, even if it never started.
void PomodoroTimer::count()
{
    if (m_now.type == "focus")
        m_now.focusDone = std::min(Cycle, m_now.focusDone + 1);
}

// The session is over, by itself (`full`) or with Skip.
void PomodoroTimer::finish(bool full)
{
    count();
    const bool gum = full && m_now.type == "focus";
    if (!m_asks)
        return next(gum);
    m_now.remaining = full ? 0 : remaining();
    m_now.endedAt = full ? m_now.endsAt : now();
    m_now.endsAt = 0;
    m_now.gum = gum;
    m_now.typedName = name();
    m_now.typedNote.clear();
    m_now.state = "asking";
    update();
}

void PomodoroTimer::answer(bool log)
{
    if (m_now.state != "asking")
        return;
    if (log) {
        const QString typed = m_now.typedName.simplified();
        emit logged(QDateTime::fromMSecsSinceEpoch(m_now.startedAt), QDateTime::fromMSecsSinceEpoch(m_now.endedAt),
                    typeName(), typed.isEmpty() ? typeName() : typed, m_now.typedNote.simplified());
    }
    next(false);
}

void PomodoroTimer::setAsks(bool asks)
{
    m_asks = asks;
    if (!asks)
        answer(false);
}

void PomodoroTimer::setTypedName(const QString &name)
{
    if (m_now.state != "asking" || name == m_now.typedName)
        return;
    m_now.typedName = name;
    emit changed();
}

void PomodoroTimer::setTypedNote(const QString &note)
{
    if (m_now.state != "asking" || note == m_now.typedNote)
        return;
    m_now.typedNote = note;
    emit changed();
}

QString PomodoroTimer::span() const
{
    if (m_now.state != "asking")
        return {};
    const auto time = [](qint64 ms) { return QDateTime::fromMSecsSinceEpoch(ms).toString("HH:mm"); };
    return time(m_now.startedAt) + " to " + time(m_now.endedAt);
}

void PomodoroTimer::next(bool gum)
{
    TimerData ready;
    ready.gum = gum;
    ready.type = nextType();
    ready.focusDone = m_now.type == "long" ? 0 : m_now.focusDone;
    m_now = ready;
    update();
}

void PomodoroTimer::restore(const TimerData &data)
{
    m_now = data;
    if (m_now.state == "running" && m_now.endsAt <= now())
        finish(true);
    else if (m_now.state == "asking" && !m_asks)
        next(false);
    else
        update();
}
