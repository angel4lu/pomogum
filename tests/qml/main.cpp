#include "core/Settings.h"
#include "core/PomodoroTimer.h"
#include "core/Today.h"

#include <QFile>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExtensionPlugin>
#include <QTemporaryDir>
#include <QtQuickTest>

Q_IMPORT_QML_PLUGIN(BunnyPlugin)
Q_IMPORT_QML_PLUGIN(Bunny_ControlsPlugin)

// Real settings, tasks and log file in a temporary folder, for the QML tests.
class Bench : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QObject *today READ today NOTIFY renewed)
    Q_PROPERTY(QObject *settings READ settings NOTIFY renewed)
    Q_PROPERTY(QObject *timer READ timer NOTIFY renewed)
    Q_PROPERTY(QString file READ file NOTIFY renewed)
public:
    Bench() { renew(); }
    QObject *today() const { return m_today.get(); }
    QObject *settings() const { return m_settings.get(); }
    QObject *timer() const { return m_timer.get(); }
    QString file() const { return m_dir->filePath("log.md"); }

    Q_INVOKABLE void renew()
    {
        const auto oldTimer = std::move(m_timer);
        const auto oldToday = std::move(m_today);
        const auto oldSettings = std::move(m_settings);
        const auto oldDir = std::move(m_dir);
        m_dir = std::make_unique<QTemporaryDir>();
        write("my notes\n");
        m_settings = std::make_unique<Settings>(m_dir->filePath("settings.ini"));
        m_today = std::make_unique<Today>(m_settings.get(), [] { return QDateTime({2026, 12, 25}, {10, 42}); });
        m_time = QDateTime({2026, 12, 25}, {10, 42});
        m_timer = std::make_unique<PomodoroTimer>(m_settings.get(), [this] { return m_time; });
        m_timer->setAsks(false);
        QObject::connect(m_today.get(), &Today::logChanged, m_timer.get(), [this] { m_timer->setAsks(m_today->logState() != "off"); });
        QObject::connect(m_timer.get(), &PomodoroTimer::logged, m_today.get(), &Today::logSession);
        QQmlEngine::setObjectOwnership(m_timer.get(), QQmlEngine::CppOwnership);
        QQmlEngine::setObjectOwnership(m_today.get(), QQmlEngine::CppOwnership);
        QQmlEngine::setObjectOwnership(m_settings.get(), QQmlEngine::CppOwnership);
        emit renewed();
    }
    Q_INVOKABLE QString read() const
    {
        QFile f(file());
        return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
    }
    Q_INVOKABLE void write(const QString &text) const
    {
        QFile f(file());
        if (f.open(QIODevice::WriteOnly))
            f.write(text.toUtf8());
    }
    Q_INVOKABLE void pass(int seconds)
    {
        m_time = m_time.addSecs(seconds);
        m_timer->check();
    }
    Q_INVOKABLE void hide() const { QFile::rename(file(), file() + ".away"); }
    Q_INVOKABLE void bringBack() const { QFile::rename(file() + ".away", file()); }

signals:
    void renewed();

private:
    std::unique_ptr<QTemporaryDir> m_dir;
    std::unique_ptr<Settings> m_settings;
    std::unique_ptr<Today> m_today;
    std::unique_ptr<PomodoroTimer> m_timer;
    QDateTime m_time;
};

class Setup : public QObject
{
    Q_OBJECT
public slots:
    void qmlEngineAvailable(QQmlEngine *engine) { engine->rootContext()->setContextProperty("bench", new Bench); }
};

QUICK_TEST_MAIN_WITH_SETUP(bunny, Setup)
#include "main.moc"
