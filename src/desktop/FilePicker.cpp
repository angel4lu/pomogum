#include "FilePicker.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QGuiApplication>
#include <QRandomGenerator>
#include <QUrl>
#include <QWindow>

struct FilterRule {
    uint kind = 0;
    QString pattern;
};
struct FileFilter {
    QString name;
    QList<FilterRule> rules;
};
Q_DECLARE_METATYPE(FilterRule)
Q_DECLARE_METATYPE(FileFilter)

static QDBusArgument &operator<<(QDBusArgument &a, const FilterRule &r)
{
    a.beginStructure();
    a << r.kind << r.pattern;
    a.endStructure();
    return a;
}
static const QDBusArgument &operator>>(const QDBusArgument &a, FilterRule &r)
{
    a.beginStructure();
    a >> r.kind >> r.pattern;
    a.endStructure();
    return a;
}
static QDBusArgument &operator<<(QDBusArgument &a, const FileFilter &f)
{
    a.beginStructure();
    a << f.name << f.rules;
    a.endStructure();
    return a;
}
static const QDBusArgument &operator>>(const QDBusArgument &a, FileFilter &f)
{
    a.beginStructure();
    a >> f.name >> f.rules;
    a.endStructure();
    return a;
}

namespace {
const QString Service = "org.freedesktop.portal.Desktop", RequestInterface = "org.freedesktop.portal.Request";
}

void FilePicker::open(QWindow *parent, const QString &title)
{
    if (!m_request.isEmpty())
        return;  // already open
    qDBusRegisterMetaType<FilterRule>();
    qDBusRegisterMetaType<QList<FilterRule>>();
    qDBusRegisterMetaType<FileFilter>();
    qDBusRegisterMetaType<QList<FileFilter>>();

    QDBusConnection bus = QDBusConnection::sessionBus();
    const QString token = "bunny" + QString::number(QRandomGenerator::global()->generate());
    // listen before asking, so the answer can't be missed
    m_request = "/org/freedesktop/portal/desktop/request/" + bus.baseService().mid(1).replace('.', '_') + '/' + token;
    bus.connect(Service, m_request, RequestInterface, "Response", this, SLOT(answered(uint, QVariantMap)));

    const QList<FileFilter> filters{{"Text and Markdown", {{0, "*.md"}, {0, "*.markdown"}, {0, "*.txt"}}}, {"All files", {{0, "*"}}}};
    QDBusMessage call = QDBusMessage::createMethodCall(Service, "/org/freedesktop/portal/desktop", "org.freedesktop.portal.FileChooser", "OpenFile");
    const bool x11 = QGuiApplication::platformName() == "xcb";
    call << (parent && x11 ? "x11:" + QString::number(parent->winId(), 16) : QString()) << title
         << QVariantMap{{"handle_token", token}, {"accept_label", "Choose"}, {"filters", QVariant::fromValue(filters)}};
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (w->isError()) {
            qWarning("Can't open the file window: %s", qPrintable(w->error().message()));
            m_request.clear();
            emit failed();
        }
    });
}

void FilePicker::answered(uint response, const QVariantMap &results)
{
    QDBusConnection::sessionBus().disconnect(Service, m_request, RequestInterface, "Response", this, SLOT(answered(uint, QVariantMap)));
    m_request.clear();
    const QStringList uris = results.value("uris").toStringList();
    if (response == 0 && !uris.isEmpty())
        emit chosen(QUrl(uris.first()).toLocalFile());
}
