#pragma once

#include <QImage>
#include <QMenu>
#include <QSystemTrayIcon>

class PomodoroTimer;
class QWindow;

// The bunny's face in the desktop's panel, with a small menu that shows the remaining time.
class PanelTimer : public QObject
{
    Q_OBJECT
public:
    PanelTimer(PomodoroTimer *timer, QWindow *bunny, QObject *parent = nullptr);

    // A small bunny face, grey while a session is paused. The time is in the menu. Always square.
    static QImage picture(bool paused, int size);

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
    int m_shown = -1;  // what the icon shows now: 0 the face, 1 the paused one
    QString m_text;    // the first line of the menu
};
