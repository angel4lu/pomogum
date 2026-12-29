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

xcb_window_t root() { return xcb_setup_roots_iterator(xcb_get_setup(display())).data->root; }

}

FullscreenWatch::FullscreenWatch(QWindow *bunny) : m_bunny(bunny)
{
    if (!display())
        return;
    QSurfaceFormat format;
    format.setAlphaBufferSize(8);
    // Without a group: GNOME keeps the bunny above all windows of its own group, so also above these two.
    const uint32_t hints[9] = {1, 0};  // only says: doesn't take the keyboard
    const xcb_atom_t states[] = {atom("_NET_WM_STATE_SKIP_TASKBAR"), atom("_NET_WM_STATE_SKIP_PAGER")};
    for (QWindow *window : {&m_normal, &m_panel}) {
        window->setFormat(format);
        window->setTitle("Pomogum (fullscreen watch)");
        window->setFlags(Qt::FramelessWindowHint | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus);
        window->resize(1, 1);
        window->create();
        const xcb_atom_t kind = atom(window == &m_panel ? "_NET_WM_WINDOW_TYPE_DOCK" : "_NET_WM_WINDOW_TYPE_NORMAL");
        const auto set = [id = xcb_window_t(window->winId())](xcb_atom_t name, xcb_atom_t type, uint32_t count, const void *data) {
            xcb_change_property(display(), XCB_PROP_MODE_REPLACE, id, name, type, 32, count, data);
        };
        set(atom("_NET_WM_WINDOW_TYPE"), XCB_ATOM_ATOM, 1, &kind);
        set(atom("_NET_WM_STATE"), XCB_ATOM_ATOM, 2, states);
        set(XCB_ATOM_WM_HINTS, XCB_ATOM_WM_HINTS, 9, hints);
    }
    m_order = atom("_NET_CLIENT_LIST_STACKING");
    connect(bunny, &QWindow::xChanged, this, &FullscreenWatch::follow);
    connect(bunny, &QWindow::yChanged, this, &FullscreenWatch::follow);
    follow();
    m_normal.show();
    m_panel.show();
    qGuiApp->installNativeEventFilter(this);
}

FullscreenWatch::~FullscreenWatch() { qGuiApp->removeNativeEventFilter(this); }

// They have to be on the same screen.
void FullscreenWatch::follow()
{
    const QPoint middle = m_bunny->geometry().center();
    m_normal.setPosition(middle);
    m_panel.setPosition(middle);
}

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
    auto *reply = xcb_get_property_reply(display(), xcb_get_property(display(), 0, root(), m_order, XCB_ATOM_WINDOW, 0, 4096), nullptr);
    if (!reply)
        return;
    const auto *windows = static_cast<const xcb_window_t *>(xcb_get_property_value(reply));
    int bunny = -1, normal = -1, panel = -1;
    for (int i = 0; i < xcb_get_property_value_length(reply) / int(sizeof *windows); ++i) {
        if (windows[i] == m_bunny->winId())
            bunny = i;
        else if (windows[i] == m_normal.winId())
            normal = i;
        else if (windows[i] == m_panel.winId())
            panel = i;
    }
    free(reply);
    // not before the bunny is there: it couldn't go behind yet
    if (bunny < 0 || normal < 0 || panel < 0 || (panel < normal) == m_fullscreen)
        return;
    m_fullscreen = !m_fullscreen;
    emit changed(m_fullscreen);
}

// GNOME ignores QWindow::lower() while another app was used more recently, but it follows this request.
void FullscreenWatch::sendBack()
{
    if (!display())
        return;
    xcb_client_message_event_t request{};
    request.response_type = XCB_CLIENT_MESSAGE;
    request.format = 32;
    request.window = xcb_window_t(m_bunny->winId());
    request.type = atom("_NET_RESTACK_WINDOW");
    request.data.data32[0] = 2;  // GNOME only listens to 2, "asked by the user"
    request.data.data32[2] = XCB_STACK_MODE_BELOW;
    xcb_send_event(display(), 0, root(), XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY | XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT,
                   reinterpret_cast<const char *>(&request));
    xcb_flush(display());
}
