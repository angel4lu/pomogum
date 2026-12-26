#include "BunnyWindow.h"

#include "DesktopSettings.h"
#include "FullscreenWatch.h"
#include "ScreenScale.h"
#include "art/BunnyItem.h"
#include "core/PomodoroTimer.h"
#include "core/Settings.h"
#include "core/Today.h"

#include <QGuiApplication>
#include <QQmlContext>
#include <QScreen>
#include <xcb/xcb.h>

bool BunnyWindow::prepare()
{
    // Wayland doesn't let an app stay on top or choose its place; through XWayland it can.
    if (qgetenv("QT_QPA_PLATFORM") != "offscreen") {
        if (qEnvironmentVariableIsEmpty("DISPLAY"))
            return false;
        qputenv("QT_QPA_PLATFORM", "xcb");
    }
    qputenv("QT_ENABLE_HIGHDPI_SCALING", "0");
    qputenv("QT_QPA_PLATFORMTHEME", "generic");
    for (const char *name : {"QT_SCALE_FACTOR", "QT_SCREEN_SCALE_FACTORS", "QT_FONT_DPI"})
        qunsetenv(name);
    return true;
}

BunnyWindow::BunnyWindow(Settings *settings, Today *today, PomodoroTimer *timer, DesktopSettings *desktop)
    : m_settings(settings), m_today(today), m_desktop(desktop)
{
    setTitle("Pomodoro Bunny");
    setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setProperty("_q_showWithoutActivating", true);
    setColor(Qt::transparent);
    setResizeMode(QQuickView::SizeViewToRootObject);

    m_moved.setSingleShot(true);
    m_moved.setInterval(400);
    connect(&m_moved, &QTimer::timeout, this, [this] { m_settings->setPosition(m_home); });
    connect(&m_picker, &FilePicker::chosen, this, &BunnyWindow::fileChosen);
    connect(settings, &Settings::changed, this, &BunnyWindow::applySize);
    connect(settings, &Settings::changed, this, &BunnyWindow::desktopChanged);  // the look
    connect(desktop, &DesktopSettings::changed, this, &BunnyWindow::desktopChanged);
    connect(this, &QWindow::screenChanged, this, &BunnyWindow::followScreen);

    followScreen();
    setInitialProperties({{"desk", QVariant::fromValue<QObject *>(this)},
                          {"today", QVariant::fromValue<QObject *>(today)},
                          {"timer", QVariant::fromValue<QObject *>(timer)},
                          {"settings", QVariant::fromValue<QObject *>(settings)}});
    loadFromModule("Bunny", "Main");
    setResizeMode(QQuickView::SizeRootObjectToView);
    if (auto *bunny = rootObject() ? rootObject()->findChild<BunnyItem *>() : nullptr) {
        setMask(bunny->outline());
        connect(bunny, &BunnyItem::outlineChanged, this, [this, bunny] { setMask(bunny->outline()); });
    }

    const QRect free = freeArea();
    const QPoint corner(free.right() - BunnyArt::Wide * m_cell - 10 * m_cell, free.top() + 10 * m_cell);
    m_home = inside(settings->position().value_or(corner), BunnyArt::Shut * m_cell);
    makeRoom(m_stretch);
    markHeadroom();
    m_watch = std::make_unique<FullscreenWatch>(this);
    connect(m_watch.get(), &FullscreenWatch::changed, this, &BunnyWindow::stepAside);
}

BunnyWindow::~BunnyWindow() = default;

// Behind a fullscreen app, and on top again afterwards.
void BunnyWindow::stepAside(bool fullscreen)
{
    setFlag(Qt::WindowStaysOnTopHint, !fullscreen);
    if (fullscreen)
        lower();
    else
        raise();
}

QRect BunnyWindow::freeArea() const
{
    // the screen the bunny is on, also before the window is shown
    const QPoint middle = m_home + QPoint(BunnyArt::Wide, BunnyArt::Shut) * m_cell / 2;
    for (const QScreen *s : QGuiApplication::screens())
        if (s->geometry().contains(middle))
            return s->availableGeometry();
    return screen()->availableGeometry();
}

bool BunnyWindow::dark() const { return m_settings->look() == "dark" || (m_settings->look() == "system" && m_desktop->dark()); }

bool BunnyWindow::reducedMotion() const { return m_desktop->reducedMotion(); }

int BunnyWindow::freeCells() const { return freeArea().height() / m_cell; }

void BunnyWindow::followScreen()
{
    if (QScreen *s = screen()) {
        s->disconnect(this);
        connect(s, &QScreen::availableGeometryChanged, this, &BunnyWindow::applySize);
    }
    applySize();
}

void BunnyWindow::applySize()
{
    const double scale = ScreenScale::of(screen());
    const int free = freeArea().height(), size = ScreenScale::largestFitting(m_settings->size(), scale, free);
    const int cell = ScreenScale::bunnyPixel(size, scale);
    if (cell == m_cell && size == m_size && free == m_free && scale == m_scale)
        return;
    m_scale = scale;
    const bool resized = cell != m_cell;
    m_cell = cell;
    m_size = size;
    m_free = free;
    if (resized && isVisible()) {  // a larger bunny at the edge moves back onto the screen
        m_home = inside(m_home, BunnyArt::Shut * m_cell);
        m_moved.start();
    }
    emit cellChanged();
    makeRoom(m_stretch);
    markHeadroom();
}

// Above the head there is only room for flying gum. The desktop must know that it's empty:
// otherwise that part stops at the top panel, and the bunny can't be dragged all the way up.
void BunnyWindow::markHeadroom()
{
    const auto *x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x11)
        return;
    xcb_connection_t *display = x11->connection();
    const char name[] = "_GTK_FRAME_EXTENTS";
    auto *atom = xcb_intern_atom_reply(display, xcb_intern_atom(display, 0, sizeof name - 1, name), nullptr);
    if (!atom)
        return;
    const uint32_t empty[] = {0, 0, uint32_t(BunnyArt::Top * m_cell), 0};  // left, right, top, bottom
    xcb_change_property(display, XCB_PROP_MODE_REPLACE, xcb_window_t(winId()), atom->atom, XCB_ATOM_CARDINAL, 32, 4, empty);
    xcb_flush(display);
    free(atom);
}

int BunnyWindow::nextSize(int by) const
{
    const int i = int(ScreenScale::Sizes.indexOf(m_size)) + by;
    if (i < 0 || i >= ScreenScale::Sizes.size())
        return m_size;
    const int next = ScreenScale::Sizes[i];
    return by < 0 || ScreenScale::fits(next, m_scale, m_free) ? next : m_size;
}

void BunnyWindow::stepSize(int by) { m_settings->setSize(nextSize(by)); }

QPoint BunnyWindow::inside(QPoint at, int height) const
{
    QRect free = screen()->availableGeometry();
    for (const QScreen *s : QGuiApplication::screens())
        if (s->geometry().contains(at + QPoint(BunnyArt::Wide, BunnyArt::Shut) * m_cell / 2))
            free = s->availableGeometry();
    const int top = free.top() - BunnyArt::Top * m_cell;  // the head may touch the panel
    return {std::clamp(at.x(), free.left(), std::max(free.left(), free.right() + 1 - BunnyArt::Wide * m_cell)),
            std::clamp(at.y(), top, std::max(top, free.bottom() + 1 - height))};
}

void BunnyWindow::place(QPoint at)
{
    m_placed = at;
    if (at != position())
        setPosition(at);
}

void BunnyWindow::makeRoom(int stretch)
{
    const bool longer = stretch > m_stretch;
    m_stretch = stretch;
    const QSize size(BunnyArt::Wide * m_cell, (BunnyArt::Shut + stretch) * m_cell);
    QPoint at = m_home;
    // a longer tummy that would leave the screen at the bottom moves the bunny up; it goes back afterwards
    if (stretch)
        at.setY(std::min(m_home.y(), inside(m_home, size.height()).y()));
    if (longer)
        place(at);
    resize(size);
    if (!longer)
        place(at);
}

void BunnyWindow::moveEvent(QMoveEvent *event)
{
    QQuickView::moveEvent(event);
    if (!isVisible() || position() == m_placed)
        return;
    m_placed = m_home = position();
    m_moved.start();
}

bool BunnyWindow::event(QEvent *event)
{
    const auto keyboard = [this](bool on) {
        if (std::exchange(m_byKeyboard, on) != on)
            emit byKeyboardChanged();
    };
    switch (event->type()) {
    case QEvent::KeyPress: keyboard(true); break;
    case QEvent::MouseButtonPress: keyboard(false); break;
    case QEvent::Close:
        event->ignore();
        askQuit();
        return true;
    default: break;
    }
    return QQuickView::event(event);
}

void BunnyWindow::showBunny()
{
    show();
    raise();
    if (m_placed != position())
        setPosition(m_placed);  // the desktop may have put it elsewhere
}

void BunnyWindow::toggle()
{
    if (isVisible())
        hide();
    else
        showBunny();
}

void BunnyWindow::askQuit()
{
    showBunny();
    emit quitAsked();
}

void BunnyWindow::quitApp()
{
    m_today->saveNow();
    if (m_moved.isActive())
        m_settings->setPosition(m_home);
    QCoreApplication::exit();
}
