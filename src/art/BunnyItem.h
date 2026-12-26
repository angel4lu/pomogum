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
    Q_PROPERTY(Mood mood READ mood WRITE setMood NOTIFY changed)
    Q_PROPERTY(double share READ share WRITE setShare NOTIFY changed)        // of the session, 0 to 1
    Q_PROPERTY(bool lastSeconds READ lastSeconds WRITE setLastSeconds NOTIFY changed)
    Q_PROPERTY(int shiver READ shiver WRITE setShiver NOTIFY changed)        // -1, 0 or 1
    Q_PROPERTY(double burst READ burst WRITE setBurst NOTIFY changed)        // 0 to 1 while the gum flies out
    Q_PROPERTY(bool dark MEMBER m_dark WRITE setDark NOTIFY changed)
    Q_PROPERTY(QRegion outline READ outline NOTIFY outlineChanged)
public:
    enum Mood { Plain, Bubble, Popped, Tea, Nap };
    Q_ENUM(Mood)

    explicit BunnyItem(QQuickItem *parent = nullptr);

    void setCell(int cell);
    int stretch() const { return m_view.stretch; }
    void setStretch(int stretch) { set(m_view.stretch, std::max(0, stretch)); }
    bool glasses() const { return m_view.glasses; }
    void setGlasses(bool on) { set(m_view.glasses, on); }
    Mood mood() const { return Mood(m_view.mood); }
    void setMood(Mood mood) { set(m_view.mood, BunnyArt::Mood(mood)); }
    double share() const { return m_view.share; }
    void setShare(double share) { set(m_view.share, std::clamp(share, 0., 1.)); }
    bool lastSeconds() const { return m_view.lastSeconds; }
    void setLastSeconds(bool last) { set(m_view.lastSeconds, last); }
    int shiver() const { return m_view.shiver; }
    void setShiver(int shiver) { set(m_view.shiver, shiver); }
    double burst() const { return m_view.burst; }
    void setBurst(double burst) { set(m_view.burst, std::clamp(burst, 0., 1.)); }
    void setDark(bool dark);
    QRegion outline() const { return m_outline; }

signals:
    void changed();
    void outlineChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override;

private:
    template<typename T> void set(T &now, T next)
    {
        if (now == next)
            return;
        now = next;
        redraw();
    }
    void redraw();

    BunnyArt::View m_view;
    int m_cell = 4;
    bool m_dark = false;
    QImage m_picture;
    QRegion m_outline;
};
