#include "BunnyItem.h"

#include <QQuickWindow>
#include <QSGImageNode>

BunnyItem::BunnyItem(QQuickItem *parent) : QQuickItem(parent)
{
    setFlag(ItemHasContents);
    redraw();
}

void BunnyItem::setCell(int cell)
{
    if (cell < 1 || cell == m_cell)
        return;
    m_cell = cell;
    redraw();
}

void BunnyItem::setStretch(int stretch)
{
    stretch = std::max(0, stretch);
    if (stretch == m_view.stretch)
        return;
    m_view.stretch = stretch;
    redraw();
}

void BunnyItem::setGlasses(bool on)
{
    if (on == m_view.glasses)
        return;
    m_view.glasses = on;
    redraw();
}

void BunnyItem::setDark(bool dark)
{
    if (dark == m_dark)
        return;
    m_dark = dark;
    redraw();
}

void BunnyItem::redraw()
{
    m_picture = BunnyArt::draw(m_dark ? BunnyArt::Dark : BunnyArt::Light, m_view);
    setImplicitSize(m_picture.width() * m_cell, m_picture.height() * m_cell);

    // the outline: runs of drawn pixels, with equal rows joined into one rectangle
    QList<QRect> rects;
    QList<std::pair<int, int>> before;
    qsizetype first = 0;
    for (int y = 0; y < m_picture.height(); ++y) {
        const QRgb *row = reinterpret_cast<const QRgb *>(m_picture.constScanLine(y));
        QList<std::pair<int, int>> runs;
        for (int x = 0; x < m_picture.width(); ++x) {
            if (!qAlpha(row[x]))
                continue;
            const int from = x;
            while (x < m_picture.width() && qAlpha(row[x]))
                ++x;
            runs << std::pair{from, x};
        }
        if (y && runs == before) {
            for (qsizetype i = first; i < rects.size(); ++i)
                rects[i].setHeight(rects[i].height() + m_cell);
            continue;
        }
        first = rects.size();
        for (const auto &[from, to] : std::as_const(runs))
            rects << QRect(from * m_cell, y * m_cell, (to - from) * m_cell, m_cell);
        before = runs;
    }
    QRegion outline;
    outline.setRects(rects);
    update();
    emit changed();
    if (outline != m_outline) {
        m_outline = outline;
        emit outlineChanged();
    }
}

QSGNode *BunnyItem::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    auto *node = static_cast<QSGImageNode *>(old);
    if (!node) {
        node = window()->createImageNode();
        node->setOwnsTexture(true);
        node->setFiltering(QSGTexture::Nearest);  // enlarged without blur
    }
    node->setTexture(window()->createTextureFromImage(m_picture, QQuickWindow::TextureHasAlphaChannel));
    node->setRect(0, 0, m_picture.width() * m_cell, m_picture.height() * m_cell);
    node->setSourceRect(m_picture.rect());
    return node;
}
