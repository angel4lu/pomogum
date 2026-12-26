#include "Sounds.h"

#include "core/Day.h"
#include "core/PomodoroTimer.h"
#include "core/Settings.h"

#include <QSoundEffect>

namespace {
constexpr int Fastest = 900;  // ms between two ticks, so they sound the same in the sped-up test sessions
}

Sounds::Sounds(Settings *settings, PomodoroTimer *timer, Day *day, QObject *parent)
    : QObject(parent), m_settings(settings), m_timer(timer)
{
    connect(timer, &PomodoroTimer::started, this, [this] { play("start"); });
    connect(timer, &PomodoroTimer::ended, this, [this](const QString &type) { play(type == "focus" ? "pop" : "break"); });
    connect(timer, &PomodoroTimer::ticked, this, &Sounds::tick);
    connect(day, &Day::ticked, this, [this] { play("task"); });
}

// The timer also reports changes that are not a new second, such as Start.
void Sounds::tick()
{
    const int before = m_left;
    m_left = m_timer->state() == "running" && m_timer->type() == "focus" ? m_timer->left() : -1;
    if (m_left < 0 || before < 0 || m_left == before || !m_settings->tick())
        return;
    if (m_sinceTick.isValid() && m_sinceTick.elapsed() < Fastest)
        return;
    m_sinceTick.start();
    play("tick");
}

void Sounds::play(const QString &name)
{
    if (!m_settings->sounds())
        return;
    QSoundEffect *&effect = m_effects[name];
    if (!effect) {
        effect = new QSoundEffect(this);
        effect->setSource(QUrl("qrc:/sounds/" + name + ".wav"));
    }
    effect->play();
    emit played(name);
}
