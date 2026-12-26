#pragma once

#include <QAbstractNativeEventFilter>
#include <QWindow>

// Tells whether an app is fullscreen on the bunny's screen. GNOME keeps "always on top" windows above fullscreen
// apps, but moves panels to the back, below normal windows. So this shows a tiny, see-through window that says it is
// a panel, and looks whether that one is above or below the bunny.
class FullscreenWatch : public QObject, public QAbstractNativeEventFilter
{
    Q_OBJECT
public:
    explicit FullscreenWatch(QWindow *bunny);
    ~FullscreenWatch() override;

    bool fullscreen() const { return m_fullscreen; }

signals:
    void changed(bool fullscreen);

protected:
    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *) override;

private:
    void follow();
    void look();

    QWindow *m_bunny;
    QWindow m_panel;
    quint32 m_order = 0;  // the X11 name of the list of windows, from bottom to top
    bool m_fullscreen = false;
};
