#pragma once

#include <QDBusObjectPath>
#include <QObject>
#include <QVariantMap>

class QWindow;

// Keys that work in every app, through the desktop portal. The first time, the desktop asks the user which keys to use.
// Without the portal, or if the user refuses, there are simply no shortcuts.
class Shortcuts : public QObject
{
    Q_OBJECT
public:
    explicit Shortcuts(QWindow *window, QObject *parent = nullptr);

    // Tells the portal the app's name; has to come before anything else asks the portal something.
    // Works only if the app's .desktop file is installed. Without it, the keys would be saved for another app.
    static bool registerApp(const QString &appId);

    void start();

signals:
    void toggleAsked();
    void startPauseAsked();
    void refused();  // the user pressed Cancel

private slots:
    void created(uint response, const QVariantMap &results);
    void bound(uint response, const QVariantMap &results);
    void activated(const QDBusObjectPath &session, const QString &id, qulonglong time, const QVariantMap &options);

private:
    // Calls the portal; the answer comes later, to a slot of this class.
    void ask(const QString &method, QVariantList arguments, QVariantMap options, const char *answer);
    void answered(const char *slot);

    QWindow *m_window;
    QString m_request;
    QString m_session;
};
