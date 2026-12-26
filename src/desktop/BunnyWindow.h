#pragma once

#include "FilePicker.h"

#include <QQuickView>
#include <QTimer>

class DesktopSettings;
class PomodoroTimer;
class Settings;
class Today;

// The see-through window in the shape of the bunny. QML knows it as `desk`.
class BunnyWindow : public QQuickView
{
    Q_OBJECT
    Q_PROPERTY(int cell READ cell NOTIFY cellChanged)                  // screen pixels per bunny pixel
    Q_PROPERTY(int freeCells READ freeCells NOTIFY cellChanged)        // free screen height, in bunny pixels
    Q_PROPERTY(bool reducedMotion READ reducedMotion NOTIFY desktopChanged)
    Q_PROPERTY(bool byKeyboard READ byKeyboard NOTIFY byKeyboardChanged)  // whether to show the focus
public:
    BunnyWindow(Settings *settings, Today *today, PomodoroTimer *timer, DesktopSettings *desktop);

    // Before the application starts: through XWayland, and without Qt's own scaling.
    static bool prepare();

    void showBunny();

    int cell() const { return m_cell; }
    int freeCells() const;
    bool reducedMotion() const;
    bool byKeyboard() const { return m_byKeyboard; }

    Q_INVOKABLE void makeRoom(int stretch);  // room for a tummy this much longer
    Q_INVOKABLE void startMove() { startSystemMove(); }
    Q_INVOKABLE void chooseFile() { m_picker.open(this, tr("Choose your log file")); }
    Q_INVOKABLE void quitApp();

signals:
    void cellChanged();
    void desktopChanged();
    void byKeyboardChanged();
    void fileChosen(const QString &file);
    void quitAsked();  // closed by the desktop, for example with Alt+F4

protected:
    bool event(QEvent *event) override;
    void moveEvent(QMoveEvent *event) override;

private:
    QRect freeArea() const;
    void followScreen();
    void applySize();
    void place(QPoint at);
    void markHeadroom();
    QPoint inside(QPoint at, int height) const;

    Settings *m_settings;
    Today *m_today;
    DesktopSettings *m_desktop;
    FilePicker m_picker;
    int m_cell = 4;
    int m_stretch = 0;
    bool m_byKeyboard = false;
    QPoint m_home;          // where the user put it; an open tummy near the bottom moves it up for a while
    QPoint m_placed;        // where this class put it last
    QTimer m_moved;
};
