#pragma once

#include "FilePicker.h"
#include "ScreenLock.h"

#include <QQuickView>
#include <QTimer>
#include <memory>

class DesktopSettings;
class FullscreenWatch;
class PomodoroTimer;
class Settings;
class Today;

// The see-through window in the shape of the bunny. QML knows it as `desk`.
class BunnyWindow : public QQuickView
{
    Q_OBJECT
    Q_PROPERTY(int cell READ cell NOTIFY cellChanged)                  // screen pixels per bunny pixel
    Q_PROPERTY(int freeCells READ freeCells NOTIFY cellChanged)        // free screen height, in bunny pixels
    Q_PROPERTY(int percent READ percent NOTIFY cellChanged)            // in %, as shown: the wanted one may not fit
    Q_PROPERTY(bool canGrow READ canGrow NOTIFY cellChanged)
    Q_PROPERTY(bool canShrink READ canShrink NOTIFY cellChanged)
    Q_PROPERTY(bool dark READ dark NOTIFY desktopChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion NOTIFY desktopChanged)
    Q_PROPERTY(bool byKeyboard READ byKeyboard NOTIFY byKeyboardChanged)  // whether to show the focus
    Q_PROPERTY(bool seen READ seen NOTIFY seenChanged)  // shown, not behind a fullscreen app, and the screen isn't locked
public:
    BunnyWindow(Settings *settings, Today *today, PomodoroTimer *timer, DesktopSettings *desktop);
    ~BunnyWindow() override;

    // Before the application starts: through XWayland, and without Qt's own scaling.
    static bool prepare();

    void showBunny();
    void toggle();   // show or hide
    void askQuit();  // shows the bunny with its question

    int cell() const { return m_cell; }
    int freeCells() const;
    int percent() const;
    bool canGrow() const;
    bool canShrink() const;
    bool dark() const;
    bool reducedMotion() const;
    bool byKeyboard() const { return m_byKeyboard; }
    bool seen() const { return m_seen; }

    Q_INVOKABLE void makeRoom(int stretch);  // room for a tummy this much longer
    Q_INVOKABLE void stepSize(int by);       // to the next size that fits: 1 larger, -1 smaller
    Q_INVOKABLE void startMove() { startSystemMove(); }
    Q_INVOKABLE void chooseFile() { m_picker.open(this, tr("Choose your log file")); }
    Q_INVOKABLE void quitApp();

signals:
    void cellChanged();
    void desktopChanged();
    void byKeyboardChanged();
    void seenChanged();
    void fileChosen(const QString &file);
    void quitAsked();  // closed by the desktop, for example with Alt+F4

protected:
    bool event(QEvent *event) override;
    void moveEvent(QMoveEvent *event) override;

private:
    QRect freeArea() const;
    void followScreen();
    void applySize();
    void stepAside(bool fullscreen);
    void look();
    void place(QPoint at);
    void check();
    void markHeadroom();
    QPoint inside(QPoint at, int height) const;

    Settings *m_settings;
    Today *m_today;
    DesktopSettings *m_desktop;
    FilePicker m_picker;
    ScreenLock m_lock;
    std::unique_ptr<FullscreenWatch> m_watch;
    double m_scale = 1;     // screen pixels per desktop pixel
    int m_cell = 4;
    int m_free = 0;         // the free screen height the size was chosen for
    int m_stretch = 0;
    bool m_byKeyboard = false;
    bool m_seen = false;
    QPoint m_home;          // where the user put it; an open tummy near the bottom moves it up for a while
    QPoint m_placed;        // where this class put it last
    QList<QPoint> m_late;    // earlier places that may still be reported
    QSize m_room;           // the size this class asked for last
    QTimer m_moved, m_check;
};
