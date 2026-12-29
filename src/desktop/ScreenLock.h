#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QVariantMap>

class QDBusVariant;

// Whether the screen is locked, as the login service says. Without that service: not locked.
class ScreenLock : public QObject
{
    Q_OBJECT
public:
    explicit ScreenLock(const QDBusConnection &bus = QDBusConnection::systemBus(), QObject *parent = nullptr);

    bool locked() const { return m_locked; }

signals:
    void changed(bool locked);

private slots:
    void follow(const QString &interface, const QVariantMap &now);

private:
    void find(const QString &session);
    void set(bool locked);

    QDBusConnection m_bus;
    bool m_locked = false;
};
