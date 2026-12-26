#pragma once

#include "BunnyArt.h"

#include <QQuickItem>
#include <QRegion>
#include <QtQml/qqmlregistration.h>

// The bunny in QML. It is only drawn again when something in the picture changes.
class BunnyItem : public QQuickItem
{
    Q_OBJECT
    QML_NAMED_ELEMENT(BunnyPicture)
    Q_PROPERTY(int cell MEMBER m_cell WRITE setCell NOTIFY changed)          // screen pixels per bunny pixel
    Q_PROPERTY(int stretch READ stretch WRITE setStretch NOTIFY changed)     // extra tummy, in bunny pixels
    Q_PROPERTY(bool glasses READ glasses WRITE setGlasses NOTIFY changed)
    Q_PROPERTY(bool dark MEMBER m_dark WRITE setDark NOTIFY changed)
    Q_PROPERTY(QRegion outline READ outline NOTIFY outlineChanged)
public:
    explicit BunnyItem(QQuickItem *parent = nullptr);

    void setCell(int cell);
    int stretch() const { return m_view.stretch; }
    void setStretch(int stretch);
    bool glasses() const { return m_view.glasses; }
    void setGlasses(bool on);
    void setDark(bool dark);
    QRegion outline() const { return m_outline; }

signals:
    void changed();
    void outlineChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override;

private:
    void redraw();

    BunnyArt::View m_view;
    int m_cell = 4;
    bool m_dark = false;
    QImage m_picture;
    QRegion m_outline;
};
