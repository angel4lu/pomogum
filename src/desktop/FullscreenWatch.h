#pragma once

#include <QAbstractNativeEventFilter>
#include <QWindow>

// Tells whether an app is fullscreen on the bunny's screen. GNOME keeps panels above normal windows, but moves them to
// the back while an app is fullscreen. So this shows two tiny, see-through windows, one that says it is a panel and a
// normal one, and looks which of them is above the other.
class FullscreenWatch : public QObject, public QAbstractNativeEventFilter
{
    Q_OBJECT
public:
    explicit FullscreenWatch(QWindow *bunny);
    ~FullscreenWatch() override;

    bool fullscreen() const { return m_fullscreen; }
    void sendBack();  // the bunny, behind all other windows

signals:
    void changed(bool fullscreen);

protected:
    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *) override;

private:
    void follow();
    void look();

    QWindow *m_bunny;
    QWindow m_normal, m_panel;
    quint32 m_order = 0;  // the X11 name of the list of windows, from bottom to top
    bool m_fullscreen = false;
};
