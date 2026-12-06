#include "ArtPagerView.h"
#include <QPainter>
#include <QtMath>

ArtPagerView::ArtPagerView(QWidget *parent) : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent, false);
}

void ArtPagerView::setCount(int count)
{
    m_count = qMax(0, count);
    rebuildLayout();
    update();
}

int ArtPagerView::floorPos(qreal p) const
{
    return static_cast<int>(std::floor(p));
}

void ArtPagerView::setUserPosition(qreal pos)
{
    m_userPosition = pos;
    if (m_count > 0) {
        const int lp = floorPos(m_userPosition);
        if (m_layoutPosition != lp) {
            rebuildLayout();
        }
    }
    update();
}

void ArtPagerView::setCurrentPixmap(int index, const QPixmap &px)
{
    for (auto &s : m_slots) {
        if (s.adapterPos == index) { s.pixmap = px; update(); return; }
    }
    // keep a fallback: if no slots, store as single
    if (m_slots.isEmpty()) {
        m_slots.push_back({index, 0, px});
        update();
    }
}

void ArtPagerView::clearPixmaps()
{
    for (auto &s : m_slots) s.pixmap = QPixmap();
    update();
}

void ArtPagerView::rebuildLayout()
{
    if (m_count <= 0) { m_slots.clear(); m_layoutPosition = 0; return; }
    m_layoutPosition = floorPos(m_userPosition);
    int i, n;
    if (m_count < 3) { i = m_layoutPosition; n = m_count; }
    else { i = m_layoutPosition - 1; n = 3; }
    QVector<Slot> next;
    for (int k = i; k < i + n; ++k) {
        int adapterPos = ((k % m_count) + m_count) % m_count;
        Slot s;
        s.adapterPos = adapterPos;
        s.posOffset = k - m_layoutPosition;
        // reuse pixmap if same adapterPos
        for (const auto &old : m_slots) if (old.adapterPos == adapterPos) { s.pixmap = old.pixmap; break; }
        next.push_back(s);
    }
    m_slots = next;
}

void ArtPagerView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), Qt::black);
    if (m_slots.isEmpty()) return;
    const qreal w = width();
    const qreal h = height();
    const qreal frac = m_userPosition - m_layoutPosition;
    for (const auto &s : m_slots) {
        const qreal x = (s.posOffset - frac) * w;
        QRectF target(x, 0, w, h);
        QRectF clip = target.intersected(QRectF(0, 0, w, h));
        if (clip.isEmpty()) continue;
        p.save();
        p.setClipRect(clip);
        if (!s.pixmap.isNull()) {
            QPixmap scaled = s.pixmap.scaled(QSize(int(w), int(h)), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            QPointF topLeft(x + (w - scaled.width()) / 2.0, (h - scaled.height()) / 2.0);
            p.drawPixmap(topLeft, scaled);
        }
        p.restore();
    }
}
