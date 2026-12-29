#include "PanelTimer.h"

#include "core/PomodoroTimer.h"

#include <QBitmap>
#include <QPainter>
#include <QWindow>

// The app's logo, a little rounder so it is taller in a square (tools/icons/make.py).
QImage PanelTimer::picture(bool paused, int size)
{
    static const QImage logo = [] {
        const QImage file = QImage(":/panel.png").convertToFormat(QImage::Format_ARGB32_Premultiplied);
        return file.copy(QRegion(QBitmap::fromImage(file.createAlphaMask())).boundingRect());
    }();
    const QImage small = logo.scaledToWidth(size, Qt::SmoothTransformation);
    QImage out(size, size, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    QPainter(&out).drawImage(0, (size - small.height()) / 2, small);
    if (paused)
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) {
                const QRgb c = out.pixel(x, y);
                out.setPixel(x, y, qRgba(qGray(c), qGray(c), qGray(c), qAlpha(c)));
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
        : QString("%1, %2:%3").arg(m_timer->typeName()).arg(left / 60, 2, 10, QChar('0')).arg(left % 60, 2, 10, QChar('0'));
    if (m_timer->state() == "paused")
        text += tr(", paused");
    if (text == m_text)
        return;
    m_text = text;
    m_time->setText(QString(text).replace('&', "&&"));
    m_icon.setToolTip(text);
}
