#pragma once

#include <QDBusVariant>
#include <QObject>

// Dark mode and reduced motion, as chosen in the desktop's own settings.
class DesktopSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool dark READ dark NOTIFY changed)
    Q_PROPERTY(bool reducedMotion READ reducedMotion NOTIFY changed)
public:
    explicit DesktopSettings(QObject *parent = nullptr);

    bool dark() const { return m_dark; }
    bool reducedMotion() const { return m_reducedMotion; }

signals:
    void changed();

private slots:
    void set(const QString &group, const QString &key, const QDBusVariant &value);

private:
    bool m_dark = false;
    bool m_reducedMotion = false;
};
