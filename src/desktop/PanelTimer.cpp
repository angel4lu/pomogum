#include "PanelTimer.h"

#include "art/BunnyArt.h"
#include "core/PomodoroTimer.h"

#include <QPainter>
#include <QWindow>

namespace {

// w fur, p pink, # line
const QStringList Face{"....wwwwwww....",
                       "..wwwwwwwwwww..",
                       ".wwwwwwwwwwwww.",
                       "wwwwwwwwwwwwwww",
                       "wpwww#www#wwwpw",
                       "wpwww#www#wwwpw",
                       "wpwwwwwpwwwwwpw",
                       "wpwwwww#wwwwwpw",
                       "wpwwwwwwwwwwwpw",
                       ".w.wwwwwwwww.w.",
                       "....wwwwwww...."};

}

QImage PanelTimer::picture(bool paused, int size)
{
    const QRgb fur = paused ? BunnyArt::Dark.fur : BunnyArt::Light.fur;
    QImage out(size, size, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    QPainter p(&out);
    const int cells = int(Face.first().size()), top = (cells - int(Face.size())) / 2;
    // every edge on a whole screen pixel, so it stays sharp in every size
    const auto edge = [&](int cell) { return int(std::lround(double(cell) * size / cells)); };
    for (int y = 0; y < Face.size(); ++y)
        for (int x = 0; x < cells; ++x) {
            const QChar c = Face[y][x];
            if (c == '.')
                continue;
            const QRgb color = c == '#' ? BunnyArt::Light.line : c == 'p' ? 0xffff9dbb : fur;
            p.fillRect(QRect(QPoint(edge(x), edge(y + top)), QPoint(edge(x + 1) - 1, edge(y + top + 1) - 1)), QColor::fromRgba(color));
        }
    return out;
}

PanelTimer::PanelTimer(PomodoroTimer *timer, QWindow *bunny, QObject *parent) : QObject(parent), m_timer(timer), m_bunny(bunny)
{
    m_time = m_menu.addAction(QString());
    m_time->setEnabled(false);
    m_toggle = m_menu.addAction(QString(), this, &PanelTimer::toggleAsked);
    m_start = m_menu.addAction(QString(), this, &PanelTimer::startPauseAsked);
    m_menu.addSeparator();
    m_menu.addAction(tr("Quit"), this, &PanelTimer::quitAsked);
    m_icon.setContextMenu(&m_menu);
    // a double click on Ubuntu, a single one on KDE
    connect(&m_icon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason why) {
        if (why == QSystemTrayIcon::Trigger || why == QSystemTrayIcon::DoubleClick)
            emit toggleAsked();
    });
    connect(timer, &PomodoroTimer::changed, this, &PanelTimer::update);
    connect(timer, &PomodoroTimer::ticked, this, &PanelTimer::update);
    connect(bunny, &QWindow::visibleChanged, this, &PanelTimer::update);
    update();
    m_icon.show();
}

void PanelTimer::update()
{
    const QString state = m_timer->state();
    const bool paused = state == "paused";
    if (int(paused) != m_shown) {
        m_shown = paused;
        QIcon icon;
        for (const int size : {16, 20, 22, 24, 27, 32, 36, 40, 44, 48, 64, 96})
            icon.addPixmap(QPixmap::fromImage(picture(paused, size)));
        m_icon.setIcon(icon);
    }
    updateTime();
    m_toggle->setText(m_bunny->isVisible() ? tr("Hide bunny") : tr("Show bunny"));
    m_start->setText(state == "running" ? tr("Pause") : paused ? tr("Resume") : tr("Start"));
    m_start->setEnabled(state != "asking");
}

void PanelTimer::updateTime()
{
    const int left = m_timer->left();
    QString text = m_timer->state() == "asking" ? tr("Log this session?")
        : QString("%1, %2:%3").arg(m_timer->name()).arg(left / 60, 2, 10, QChar('0')).arg(left % 60, 2, 10, QChar('0'));
    if (m_timer->state() == "paused")
        text += tr(", paused");
    if (text == m_text)
        return;
    m_text = text;
    m_time->setText(QString(text).replace('&', "&&"));
    m_icon.setToolTip(text);
}
