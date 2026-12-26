#include "Notifier.h"

#include "core/PomodoroTimer.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

namespace {
const QString Service = "org.freedesktop.Notifications", Path = "/org/freedesktop/Notifications";

QDBusMessage method(const QString &name) { return QDBusMessage::createMethodCall(Service, Path, Service, name); }
}

Notifier::Notifier(const QString &appId, QObject *parent) : QObject(parent), m_appId(appId)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(Service, Path, Service, "ActionInvoked", this, SLOT(invoked(uint, QString)));
}

Notifier::Text Notifier::textFor(const QString &type, const QString &name, const QString &next)
{
    if (type != "focus")
        return {tr("Break’s over"), tr("Ready for the next focus session.")};
    return {tr("Time’s up!"), tr("“%1” is done. Next: %2.").arg(name, PomodoroTimer::nameOf(next).toLower())};
}

void Notifier::sessionEnded(const QString &type, const QString &name, const QString &next)
{
    const Text text = textFor(type, name, next);
    // Sounds plays the app's own sound
    const QVariantMap hints{{"desktop-entry", m_appId}, {"category", "x-pomogum.ended"}, {"suppress-sound", true}};
    QDBusMessage call = method("Notify");
    call << "Pomogum" << m_id << m_appId << text.title << text.body.toHtmlEscaped()
         << QStringList{"default", tr("Show the bunny")} << hints << -1;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<uint> reply = *w;
        if (reply.isValid())
            m_id = reply.value();
        else
            qWarning("Can't show a notification: %s", qPrintable(reply.error().message()));
    });
}

void Notifier::invoked(uint id, const QString &)
{
    if (id == m_id)
        emit clicked();
}
