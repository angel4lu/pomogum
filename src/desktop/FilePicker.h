#pragma once

#include <QDBusObjectPath>
#include <QObject>
#include <QVariantMap>

class QWindow;

// The desktop's own "open file" window, for existing text files.
class FilePicker : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
    void open(QWindow *parent, const QString &title);

signals:
    void chosen(const QString &file);
    void failed();

private slots:
    void answered(uint response, const QVariantMap &results);

private:
    QString m_request;
};
