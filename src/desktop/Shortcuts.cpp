#include "Shortcuts.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QGuiApplication>
#include <QRandomGenerator>
#include <QWindow>

struct Shortcut {
    QString id;
    QVariantMap options;
};
Q_DECLARE_METATYPE(Shortcut)

static QDBusArgument &operator<<(QDBusArgument &a, const Shortcut &s)
{
    a.beginStructure();
    a << s.id << s.options;
    a.endStructure();
    return a;
}
static const QDBusArgument &operator>>(const QDBusArgument &a, Shortcut &s)
{
    a.beginStructure();
    a >> s.id >> s.options;
    a.endStructure();
    return a;
}

namespace {
const QString Service = "org.freedesktop.portal.Desktop", Path = "/org/freedesktop/portal/desktop";
const QString Interface = "org.freedesktop.portal.GlobalShortcuts", Request = "org.freedesktop.portal.Request";

QString newToken() { return "bunny" + QString::number(QRandomGenerator::global()->generate()); }
}

Shortcuts::Shortcuts(QWindow *window, QObject *parent) : QObject(parent), m_window(window)
{
}

bool Shortcuts::registerApp(const QString &appId)
{
    QDBusMessage call = QDBusMessage::createMethodCall(Service, Path, "org.freedesktop.host.portal.Registry", "Register");
    call << appId << QVariantMap();
    const QDBusMessage reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 2000);
    if (reply.type() == QDBusMessage::ReplyMessage)
        return true;
    qInfo("No system-wide shortcuts until the app is installed: %s", qPrintable(reply.errorMessage()));
    return false;
}

void Shortcuts::start()
{
    qDBusRegisterMetaType<Shortcut>();
    qDBusRegisterMetaType<QList<Shortcut>>();
    QDBusConnection::sessionBus().connect(Service, Path, Interface, "Activated", this,
                                          SLOT(activated(QDBusObjectPath, QString, qulonglong, QVariantMap)));
    ask("CreateSession", {}, {{"session_handle_token", newToken()}}, SLOT(created(uint, QVariantMap)));
}

void Shortcuts::ask(const QString &method, QVariantList arguments, QVariantMap options, const char *answer)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    const QString token = newToken();
    // listen before asking, so the answer can't be missed
    m_request = "/org/freedesktop/portal/desktop/request/" + bus.baseService().mid(1).replace('.', '_') + '/' + token;
    bus.connect(Service, m_request, Request, "Response", this, answer);
    options["handle_token"] = token;
    QDBusMessage call = QDBusMessage::createMethodCall(Service, Path, Interface, method);
    call.setArguments(arguments << options);
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [method](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (w->isError())
            qInfo("No system-wide shortcuts (%s): %s", qPrintable(method), qPrintable(w->error().message()));
    });
}

void Shortcuts::answered(const char *slot)
{
    QDBusConnection::sessionBus().disconnect(Service, m_request, Request, "Response", this, slot);
}

void Shortcuts::created(uint response, const QVariantMap &results)
{
    answered(SLOT(created(uint, QVariantMap)));
    m_session = results.value("session_handle").toString();
    if (response != 0 || m_session.isEmpty())
        return;
    const QList<Shortcut> wanted{
        {"toggle-bunny", {{"description", tr("Show or hide the bunny")}, {"preferred_trigger", "CTRL+ALT+b"}}},
        {"start-pause", {{"description", tr("Start, pause or resume")}, {"preferred_trigger", "CTRL+ALT+p"}}},
    };
    const QString parent = QGuiApplication::platformName() == "xcb" ? "x11:" + QString::number(m_window->winId(), 16) : QString();
    ask("BindShortcuts", {QVariant::fromValue(QDBusObjectPath(m_session)), QVariant::fromValue(wanted), parent}, {},
        SLOT(bound(uint, QVariantMap)));
}

void Shortcuts::bound(uint response, const QVariantMap &)
{
    answered(SLOT(bound(uint, QVariantMap)));
    if (response == 1)
        emit refused();
}

void Shortcuts::activated(const QDBusObjectPath &session, const QString &id, qulonglong, const QVariantMap &)
{
    if (session.path() != m_session)
        return;
    if (id == "toggle-bunny")
        emit toggleAsked();
    else if (id == "start-pause")
        emit startPauseAsked();
}
