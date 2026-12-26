#include "core/Settings.h"
#include "core/Today.h"
#include "desktop/BunnyWindow.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlExtensionPlugin>
#include <cstdio>

Q_IMPORT_QML_PLUGIN(BunnyPlugin)
Q_IMPORT_QML_PLUGIN(Bunny_ControlsPlugin)

namespace {
const QString Name = "io.github.pomodoro_bunny.PomodoroBunny";
}

// Lets a second start show the bunny that is already there.
class OnlyOne : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.pomodoro_bunny.PomodoroBunny")
public slots:
    Q_SCRIPTABLE void Show() { emit asked(); }
signals:
    void asked();
};

int main(int argc, char *argv[])
{
    if (!BunnyWindow::prepare()) {
        std::fputs("Pomodoro Bunny needs XWayland, or an X11 desktop, to stay on top.\n", stderr);
        return 1;
    }
    QGuiApplication app(argc, argv);
    app.setApplicationName("pomodoro-bunny");
    app.setApplicationDisplayName("Pomodoro Bunny");
    app.setDesktopFileName(Name);
    app.setWindowIcon(QIcon::fromTheme(Name));
    app.setQuitOnLastWindowClosed(false);

    OnlyOne only;
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.registerObject("/", &only, QDBusConnection::ExportScriptableSlots);
    if (bus.isConnected() && !bus.registerService(Name)) {
        bus.call(QDBusMessage::createMethodCall(Name, "/", Name, "Show"), QDBus::Block, 2000);
        return 0;
    }

    Settings settings;
    Today today(&settings);
    BunnyWindow window(&settings, &today);
    if (window.status() != QQuickView::Ready)
        return 1;
    QObject::connect(&only, &OnlyOne::asked, &window, &BunnyWindow::showBunny);
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &today, [&] { today.saveNow(); });
    window.showBunny();
    return app.exec();
}

#include "main.moc"
