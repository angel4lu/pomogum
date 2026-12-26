#pragma once

#include <QObject>

// Tells the desktop that a session has ended: one notification and one sound.
class Notifier : public QObject
{
    Q_OBJECT
public:
    explicit Notifier(const QString &appId, QObject *parent = nullptr);

    struct Text {
        QString title, body;
    };
    static Text textFor(const QString &type, const QString &name, const QString &next);
    void sessionEnded(const QString &type, const QString &name, const QString &next);

signals:
    void clicked();

private slots:
    void invoked(uint id, const QString &action);

private:
    QString m_appId;
    uint m_id = 0;
    bool m_sound = false;  // the desktop plays the sound itself
};
