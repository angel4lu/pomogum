#include "desktop/ScreenLock.h"

#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QSignalSpy>
#include <QTest>

// A login service of our own, on a private bus: the test never touches the real one.
class FakeLogin : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.login1.Manager")
public slots:
    QDBusObjectPath GetSession(const QString &id) { return QDBusObjectPath(id == "auto" ? "/org/freedesktop/login1/session/_37" : "/"); }
};
class FakeSession : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.login1.Session")
    Q_PROPERTY(bool LockedHint MEMBER locked)
public:
    bool locked = false;
};

class TestScreenLock : public QObject
{
    Q_OBJECT
    const QString path = "/org/freedesktop/login1/session/_37";
    QDBusConnection service = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "service");
    QDBusConnection client = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "client");
    FakeLogin login;
    FakeSession session;

    void announce(bool locked)
    {
        session.locked = locked;
        QDBusMessage m = QDBusMessage::createSignal(path, "org.freedesktop.DBus.Properties", "PropertiesChanged");
        m << "org.freedesktop.login1.Session" << QVariantMap{{"LockedHint", locked}} << QStringList();
        service.send(m);
    }
private slots:
    void withoutTheServiceItIsNotLocked()
    {
        ScreenLock lock(client);
        QTest::qWait(100);
        QVERIFY(!lock.locked());
    }
    void followsTheSession()
    {
        QVERIFY(service.registerObject("/org/freedesktop/login1", &login, QDBusConnection::ExportAllSlots));
        QVERIFY(service.registerObject(path, &session, QDBusConnection::ExportAllProperties));
        QVERIFY(service.registerService("org.freedesktop.login1"));
        session.locked = true;
        ScreenLock lock(client);
        QSignalSpy changed(&lock, &ScreenLock::changed);
        QTRY_VERIFY(lock.locked());
        announce(false);
        QTRY_VERIFY(!lock.locked());
        announce(true);
        QTRY_VERIFY(lock.locked());
        QCOMPARE(changed.size(), 3);
    }
};

QTEST_GUILESS_MAIN(TestScreenLock)
#include "tst_screenlock.moc"
