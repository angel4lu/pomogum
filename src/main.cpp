#include "core/Settings.h"
#include "core/TimerStore.h"
#include "core/Today.h"
#include "desktop/BunnyWindow.h"
#include "desktop/DesktopSettings.h"
#include "desktop/Notifier.h"
#include "desktop/PanelTimer.h"
#include "desktop/Shortcuts.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDir>
#include <QIcon>
#include <QLoggingCategory>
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
    QLoggingCategory::setFilterRules("qt.qpa.services.warning=false");  // Qt registers the app too, but later than this app does
    QApplication app(argc, argv);  // the panel icon needs more than a QGuiApplication
    app.setApplicationName("pomodoro-bunny");
    app.setApplicationDisplayName("Pomodoro Bunny");
    app.setDesktopFileName(Name);
    app.setWindowIcon(QIcon::fromTheme(Name));
    app.setQuitOnLastWindowClosed(false);

    const QCommandLineOption profile("test-profile", "Keep settings and timer in this folder, beside the normal ones.", "folder");
    const QCommandLineOption quick("minutes-as-seconds", "Every minute lasts one second. Needs --test-profile.");
    QCommandLineParser options;
    options.addHelpOption();
    options.addOptions({profile, quick});
    options.process(app);
    const bool testing = options.isSet(profile);
    if (options.isSet(quick) && !testing) {
        std::fputs("--minutes-as-seconds needs --test-profile, so your real settings stay as they are.\n", stderr);
        return 1;
    }
    const QDir folder(options.value(profile));

    OnlyOne only;
    const QString busName = testing ? Name + ".Test" : Name;
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.registerObject("/", &only, QDBusConnection::ExportScriptableSlots);
    if (bus.isConnected() && !bus.registerService(busName)) {
        bus.call(QDBusMessage::createMethodCall(busName, "/", Name, "Show"), QDBus::Block, 2000);
        return 0;
    }

    const bool registered = Shortcuts::registerApp(Name);
    Settings settings(testing ? folder.absoluteFilePath("settings.ini") : Settings::defaultFile());
    Today today(&settings);
    PomodoroTimer timer(&settings, systemTime, options.isSet(quick) ? 1000 : 60'000);
    const auto ask = [&] { timer.setAsks(today.logState() != "off"); };
    ask();
    QObject::connect(&today, &Today::logChanged, &timer, ask);
    QObject::connect(&timer, &PomodoroTimer::logged, &today, &Today::logSession);
    TimerStore store(&timer, testing ? folder.absoluteFilePath("timer.json") : TimerStore::defaultFile());
    DesktopSettings desktop;
    Notifier notifier(Name);
    BunnyWindow window(&settings, &today, &timer, &desktop);
    if (window.status() != QQuickView::Ready)
        return 1;

    QObject::connect(&only, &OnlyOne::asked, &window, &BunnyWindow::showBunny);
    QObject::connect(&notifier, &Notifier::clicked, &window, &BunnyWindow::showBunny);
    QObject::connect(&timer, &PomodoroTimer::ended, &notifier, [&](const QString &type, const QString &name) {
        notifier.sessionEnded(type, name, timer.state() == "asking" ? timer.nextType() : timer.type());
    });
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &today, [&] {
        today.saveNow();
        store.save();
    });
    window.showBunny();

    // from the panel or with a shortcut; an open log question has to be answered first
    const auto startOrPause = [&] {
        if (timer.state() == "asking")
            window.showBunny();
        else if (timer.state() == "running")
            timer.pause();
        else
            timer.start();
    };
    PanelTimer panel(&timer, &window);
    QObject::connect(&panel, &PanelTimer::toggleAsked, &window, &BunnyWindow::toggle);
    QObject::connect(&panel, &PanelTimer::startPauseAsked, &timer, startOrPause);
    QObject::connect(&panel, &PanelTimer::quitAsked, &window, &BunnyWindow::askQuit);
    Shortcuts shortcuts(&window);
    QObject::connect(&shortcuts, &Shortcuts::refused, &settings, [&] { settings.setShortcutsRefused(true); });
    QObject::connect(&shortcuts, &Shortcuts::toggleAsked, &window, &BunnyWindow::toggle);
    QObject::connect(&shortcuts, &Shortcuts::startPauseAsked, &timer, startOrPause);
    if (registered && !settings.shortcutsRefused())
        shortcuts.start();
    return app.exec();
}

#include "main.moc"
