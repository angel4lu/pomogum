#include "FullscreenWatch.h"

#include <QGuiApplication>
#include <QMetaObject>
#include <xcb/xcb.h>

namespace {

xcb_connection_t *display()
{
    const auto *x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    return x11 ? x11->connection() : nullptr;
}

xcb_atom_t atom(const QByteArray &name)
{
    auto *reply = xcb_intern_atom_reply(display(), xcb_intern_atom(display(), 0, uint16_t(name.size()), name.constData()), nullptr);
    const xcb_atom_t found = reply ? reply->atom : xcb_atom_t(XCB_ATOM_NONE);
    free(reply);
    return found;
}

}

FullscreenWatch::FullscreenWatch(QWindow *bunny) : m_bunny(bunny)
{
    if (!display())
        return;
    QSurfaceFormat format;
    format.setAlphaBufferSize(8);
    m_panel.setFormat(format);
    m_panel.setTitle("Pomodoro Bunny (fullscreen watch)");
    m_panel.setFlags(Qt::FramelessWindowHint | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus);
    m_panel.setTransientParent(bunny);  // so it is just above the bunny as long as nothing is fullscreen
    m_panel.resize(1, 1);
    m_panel.create();
    const xcb_atom_t dock = atom("_NET_WM_WINDOW_TYPE_DOCK");
    xcb_change_property(display(), XCB_PROP_MODE_REPLACE, xcb_window_t(m_panel.winId()), atom("_NET_WM_WINDOW_TYPE"),
                        XCB_ATOM_ATOM, 32, 1, &dock);
    m_order = atom("_NET_CLIENT_LIST_STACKING");
    connect(bunny, &QWindow::xChanged, this, &FullscreenWatch::follow);
    connect(bunny, &QWindow::yChanged, this, &FullscreenWatch::follow);
    follow();
    m_panel.show();
    qGuiApp->installNativeEventFilter(this);
}

FullscreenWatch::~FullscreenWatch() { qGuiApp->removeNativeEventFilter(this); }

// It has to be on the same screen.
void FullscreenWatch::follow() { m_panel.setPosition(m_bunny->geometry().center()); }

bool FullscreenWatch::nativeEventFilter(const QByteArray &type, void *message, qintptr *)
{
    if (type == "xcb_generic_event_t") {
        const auto *event = static_cast<xcb_generic_event_t *>(message);
        if ((event->response_type & 0x7f) == XCB_PROPERTY_NOTIFY
            && reinterpret_cast<const xcb_property_notify_event_t *>(event)->atom == m_order)
            QMetaObject::invokeMethod(this, &FullscreenWatch::look, Qt::QueuedConnection);
    }
    return false;
}

void FullscreenWatch::look()
{
    const xcb_window_t root = xcb_setup_roots_iterator(xcb_get_setup(display())).data->root;
    auto *reply = xcb_get_property_reply(display(), xcb_get_property(display(), 0, root, m_order, XCB_ATOM_WINDOW, 0, 4096), nullptr);
    if (!reply)
        return;
    const auto *windows = static_cast<const xcb_window_t *>(xcb_get_property_value(reply));
    int bunny = -1, panel = -1;
    for (int i = 0; i < xcb_get_property_value_length(reply) / int(sizeof *windows); ++i) {
        if (windows[i] == m_bunny->winId())
            bunny = i;
        else if (windows[i] == m_panel.winId())
            panel = i;
    }
    free(reply);
    if (bunny < 0 || panel < 0 || (panel < bunny) == m_fullscreen)
        return;
    m_fullscreen = !m_fullscreen;
    emit changed(m_fullscreen);
}
