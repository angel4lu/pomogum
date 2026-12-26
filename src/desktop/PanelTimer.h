#pragma once

#include <QImage>
#include <QMenu>
#include <QSystemTrayIcon>

class PomodoroTimer;
class QWindow;

// The remaining time in the desktop's panel, with a small menu.
class PanelTimer : public QObject
{
    Q_OBJECT
public:
    PanelTimer(PomodoroTimer *timer, QWindow *bunny, QObject *parent = nullptr);

    // "25" minutes, rounded up; ":42" in the last minute; empty without a session.
    static QString labelFor(const QString &state, int secondsLeft);
    // The label on a piece of gum, or a small bunny without a label. Always square.
    static QImage picture(const QString &label, bool paused, int size);

signals:
    void toggleAsked();
    void startPauseAsked();
    void quitAsked();

private:
    void update();
    void updateTime();

    PomodoroTimer *m_timer;
    QWindow *m_bunny;
    QMenu m_menu;  // before the icon, which uses it until the end
    QAction *m_time, *m_toggle, *m_start;
    QSystemTrayIcon m_icon;
    QString m_shown = "?";  // what the icon shows now
    bool m_open = false;
};
