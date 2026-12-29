#include "ScreenLock.h"

#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>

namespace {
const QString Service = "org.freedesktop.login1", Properties = "org.freedesktop.DBus.Properties";
const QString Session = "org.freedesktop.login1.Session", Hint = "LockedHint";
}

ScreenLock::ScreenLock(const QDBusConnection &bus, QObject *parent) : QObject(parent), m_bus(bus)
{
    // changes are announced under the session's own path, not under "auto"
    QDBusMessage call = QDBusMessage::createMethodCall(Service, "/org/freedesktop/login1", "org.freedesktop.login1.Manager", "GetSession");
    call << "auto";
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<QDBusObjectPath> reply = *w;
        if (reply.isValid())
            find(reply.value().path());
    });
}

void ScreenLock::find(const QString &session)
{
    m_bus.connect(Service, session, Properties, "PropertiesChanged", this, SLOT(follow(QString, QVariantMap)));
    QDBusMessage call = QDBusMessage::createMethodCall(Service, session, Properties, "Get");
    call << Session << Hint;
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<QDBusVariant> reply = *w;
        if (reply.isValid())
            set(reply.value().variant().toBool());
    });
}

void ScreenLock::follow(const QString &interface, const QVariantMap &now)
{
    if (interface == Session && now.contains(Hint))
        set(now[Hint].toBool());
}

void ScreenLock::set(bool locked)
{
    if (std::exchange(m_locked, locked) != locked)
        emit changed(locked);
}
