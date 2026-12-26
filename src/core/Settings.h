#pragma once

#include <QObject>
#include <QPoint>
#include <QSettings>
#include <QTime>
#include <optional>

// The user's settings, in a small file. Values outside their limits become the default when read.
class Settings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool logOn READ logOn WRITE setLogOn NOTIFY changed)
    Q_PROPERTY(QString logFile READ logFile WRITE setLogFile NOTIFY changed)
    Q_PROPERTY(QString dayStart READ dayStartText WRITE setDayStartText NOTIFY changed)
    Q_PROPERTY(QString look READ look WRITE setLook NOTIFY changed)
    Q_PROPERTY(int size READ size WRITE setSize NOTIFY changed)
    Q_PROPERTY(bool listOpen READ listOpen WRITE setListOpen NOTIFY changed)
public:
    explicit Settings(const QString &file = defaultFile(), QObject *parent = nullptr);
    static QString defaultFile();

    bool logOn() const { return read("logOn", false).toBool(); }
    void setLogOn(bool on) { write("logOn", on); }
    QString logFile() const { return read("logFile", QString()).toString(); }
    void setLogFile(const QString &file) { write("logFile", file); }

    QTime dayStart() const;
    QString dayStartText() const { return dayStart().toString("HH:mm"); }
    void setDayStartText(const QString &text);  // anything that is not a time is ignored

    int minutes(const QString &type) const;     // "focus", "short" or "long"
    void setMinutes(const QString &type, int minutes);

    QString look() const;
    void setLook(const QString &look);
    int size() const;
    void setSize(int size);

    std::optional<QPoint> position() const;
    void setPosition(QPoint position);
    bool listOpen() const { return read("listOpen", false).toBool(); }
    void setListOpen(bool open) { write("listOpen", open); }

signals:
    void changed();

private:
    QVariant read(const char *key, const QVariant &fallback) const { return m_file.value(key, fallback); }
    void write(const char *key, const QVariant &value);

    QSettings m_file;
};
