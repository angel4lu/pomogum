#include "PanelTimer.h"

#include "art/BunnyArt.h"
#include "core/PomodoroTimer.h"

#include <QPainter>
#include <QWindow>

namespace {

// 3 by 5 pixels each, row by row
const char *const Digits[] = {"####.##.##.####", ".#.##..#..#.###", "###..#####..###", "###..####..####", "#.##.####..#..#",
                              "####..###..####", "####..####.####", "###..#..#..#..#", "####.#####.####", "####.####..####"};

// # line, o pink, - fur
const QStringList Bunny{"...######...",
                        "..#------#..",
                        ".##------##.",
                        "#o#-#--#-#o#",
                        "#o#-#--#-#o#",
                        "#o#------#o#",
                        "#o#--oo--#o#",
                        "#o##----##o#",
                        ".#..####..#."};

constexpr QRgb Gum = 0xffff9dbb;

}

QString PanelTimer::labelFor(const QString &state, int secondsLeft)
{
    if (state != "running" && state != "paused")
        return {};
    return secondsLeft >= 60 ? QString::number((secondsLeft + 59) / 60) : QString(":%1").arg(secondsLeft, 2, 10, QChar('0'));
}

QImage PanelTimer::picture(const QString &label, bool paused, int size)
{
    const QRgb ink = BunnyArt::Light.line, fur = BunnyArt::Light.fur;
    QImage out(size, size, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    QPainter p(&out);
    const int cells = label.isEmpty() ? 12 : label.startsWith(':') ? 11 : 9;
    // every edge on a whole screen pixel, so it stays sharp in every size
    const auto edge = [&](int cell) { return int(std::lround(double(cell) * size / cells)); };
    const auto fill = [&](int x, int y, int w, int h, QRgb color) {
        p.fillRect(QRect(QPoint(edge(x), edge(y)), QPoint(edge(x + w) - 1, edge(y + h) - 1)), QColor::fromRgba(color));
    };
    if (label.isEmpty()) {
        for (int y = 0; y < Bunny.size(); ++y) {
            for (int x = 0; x < cells; ++x)
                if (Bunny[y][x] != '.')
                    fill(x, y + 1, 1, 1, Bunny[y][x] == '#' ? ink : Bunny[y][x] == 'o' ? Gum : fur);
        }
        return out;
    }
    fill(1, 0, cells - 2, cells, paused ? fur : Gum);
    fill(0, 1, cells, cells - 2, paused ? fur : Gum);
    const int wide = label.startsWith(':') ? 9 : int(label.size()) * 4 - 1;
    int x = (cells - wide) / 2;
    const int top = (cells - 5) / 2;
    for (const QChar c : label) {
        if (c == ':') {
            fill(x, top + 1, 1, 1, ink);
            fill(x, top + 3, 1, 1, ink);
            x += 2;
            continue;
        }
        for (int i = 0; i < 15; ++i)
            if (Digits[c.digitValue()][i] == '#')
                fill(x + i % 3, top + i / 3, 1, 1, ink);
        x += 4;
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
    connect(&m_menu, &QMenu::aboutToShow, this, [this] { m_open = true; updateTime(); });
    connect(&m_menu, &QMenu::aboutToHide, this, [this] { m_open = false; });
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
    const QString state = m_timer->state(), label = labelFor(state, m_timer->left());
    const bool paused = state == "paused";
    if (const QString now = label + (paused ? "p" : ""); now != m_shown) {  // usually once a minute
        m_shown = now;
        QIcon icon;
        for (const int size : {16, 20, 22, 24, 27, 32, 36, 40, 44, 48, 64, 96})
            icon.addPixmap(QPixmap::fromImage(picture(label, paused, size)));
        m_icon.setIcon(icon);
        updateTime();
    } else if (m_open) {
        updateTime();
    }
    m_toggle->setText(m_bunny->isVisible() ? tr("Hide bunny") : tr("Show bunny"));
    m_start->setText(state == "running" ? tr("Pause") : paused ? tr("Resume") : tr("Start"));
    m_start->setEnabled(state != "asking");
}

void PanelTimer::updateTime()
{
    const int left = m_timer->left();
    const QString text = m_timer->state() == "asking" ? tr("Log this session?")
        : QString("%1, %2:%3").arg(m_timer->name()).arg(left / 60, 2, 10, QChar('0')).arg(left % 60, 2, 10, QChar('0'));
    m_time->setText(QString(text).replace('&', "&&"));
    m_icon.setToolTip(m_timer->name());
}
