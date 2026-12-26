#include "ScreenScale.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QScreen>
#include <cmath>

namespace ScreenScale {

namespace {

// GNOME: the screen's width in our pixels, divided by its width on the desktop. 0 if there is no answer.
double fromGnome(const QScreen *screen)
{
    QDBusMessage call = QDBusMessage::createMethodCall("org.gnome.Mutter.DisplayConfig", "/org/gnome/Mutter/DisplayConfig",
                                                       "org.gnome.Mutter.DisplayConfig", "GetCurrentState");
    const QDBusMessage reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 1000);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 4)
        return 0;
    // monitors: a((ssss)a(siiddada{sv})a{sv})
    QHash<QString, QSize> modes;
    const auto monitors = reply.arguments().at(1).value<QDBusArgument>();
    monitors.beginArray();
    while (!monitors.atEnd()) {
        QString connector, vendor, product, serial;
        monitors.beginStructure();
        monitors.beginStructure();
        monitors >> connector >> vendor >> product >> serial;
        monitors.endStructure();
        monitors.beginArray();
        while (!monitors.atEnd()) {
            QString id;
            int w, h;
            double rate, preferred;
            QList<double> scales;
            QVariantMap properties;
            monitors.beginStructure();
            monitors >> id >> w >> h >> rate >> preferred >> scales >> properties;
            monitors.endStructure();
            if (properties.value("is-current").toBool())
                modes[connector] = {w, h};
        }
        monitors.endArray();
        QVariantMap properties;
        monitors >> properties;
        monitors.endStructure();
    }
    monitors.endArray();
    // logical monitors: a(iiduba(ssss)a{sv})
    double first = 0;
    const auto logical = reply.arguments().at(2).value<QDBusArgument>();
    logical.beginArray();
    while (!logical.atEnd()) {
        int x, y;
        double scale;
        uint transform;
        bool primary;
        QString connector, vendor, product, serial;
        QVariantMap properties;
        logical.beginStructure();
        logical >> x >> y >> scale >> transform >> primary;
        logical.beginArray();
        while (!logical.atEnd()) {
            QString c;
            logical.beginStructure();
            logical >> c >> vendor >> product >> serial;
            logical.endStructure();
            if (connector.isEmpty())
                connector = c;
        }
        logical.endArray();
        logical >> properties;
        logical.endStructure();
        const QSize mode = modes.value(connector);
        if (mode.isEmpty() || scale <= 0)
            continue;
        const double wide = (transform % 2 ? mode.height() : mode.width()) / scale;
        const double answer = screen->geometry().width() / wide;
        if (connector == screen->name())
            return answer;
        if (!first)
            first = answer;
    }
    return first;
}

}

double of(const QScreen *screen)
{
    if (!screen)
        return 1;
    double scale = fromGnome(screen);
    if (scale <= 0)
        scale = screen->logicalDotsPerInch() / 96;
    return std::clamp(scale, 1., 8.);
}

int bunnyPixel(int size, double scale) { return std::max(1, int(std::floor(size * scale / 25 + .5))); }

int percent(int bunnyPixel, double scale) { return int(std::floor(bunnyPixel * 25 / scale + .5)); }

int smallest(double scale) { return std::max(1, int(std::ceil(60 * scale / 25 - .01))); }

int largestFitting(int wanted, double scale, int freeHeight)
{
    const int largest = int(std::floor(150 * scale / 25 + .01));
    return std::max(smallest(scale), std::min({wanted, largest, freeHeight / SettingsHeight}));
}

}
