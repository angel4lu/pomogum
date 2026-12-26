#include "DesktopSettings.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

namespace {
const QString Service = "org.freedesktop.portal.Desktop", Path = "/org/freedesktop/portal/desktop";
const QString Interface = "org.freedesktop.portal.Settings", Group = "org.freedesktop.appearance";
}

DesktopSettings::DesktopSettings(QObject *parent) : QObject(parent)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(Service, Path, Interface, "SettingChanged", this, SLOT(set(QString, QString, QDBusVariant)));
    for (const QString key : {"color-scheme", "reduced-motion"}) {
        QDBusMessage call = QDBusMessage::createMethodCall(Service, Path, Interface, "ReadOne");
        call << Group << key;
        auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(call), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, key](QDBusPendingCallWatcher *w) {
            w->deleteLater();
            const QDBusPendingReply<QDBusVariant> reply = *w;
            if (reply.isValid())  // without an answer: light, with motion
                set(Group, key, reply.value());
        });
    }
}

void DesktopSettings::set(const QString &group, const QString &key, const QDBusVariant &value)
{
    if (group != Group)
        return;
    const bool on = value.variant().toUInt() == 1;
    if (key == "color-scheme" && on != m_dark)
        m_dark = on;
    else if (key == "reduced-motion" && on != m_reducedMotion)
        m_reducedMotion = on;
    else
        return;
    emit changed();
}
