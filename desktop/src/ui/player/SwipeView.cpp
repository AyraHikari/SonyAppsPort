#include "SwipeView.h"
#include <QMouseEvent>
#include <QtMath>
#include <QGuiApplication>

namespace {
constexpr int MAX_SETTLE_DURATION = 400; // APK
}

SwipeView::SwipeView(QWidget *parent) : QWidget(parent)
{
    setAttribute(Qt::WA_AcceptTouchEvents, false);
}

void SwipeView::setCount(int count) { m_count = qMax(1, count); }
void SwipeView::setCurrentIndex(int index)
{
    if (m_count <= 0) return;
    m_currentIndex = qBound(0, index, m_count - 1);
}

void SwipeView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
        m_horizontal = false;
        m_downPos = event->position();
        m_lastPos = m_downPos;
        m_dragOffsetPx = 0.0;
        m_timer.restart();
    }
    QWidget::mousePressEvent(event);
}

void SwipeView::mouseMoveEvent(QMouseEvent *event)
{
    if (!(event->buttons() & Qt::LeftButton)) return;
    const QPointF pos = event->position();
    const QPointF delta = pos - m_downPos;
    const qreal touchSlop = 8.0; // desktop adaptation of touch slop
    if (!m_dragging) {
        if (qAbs(delta.x()) > touchSlop || qAbs(delta.y()) > touchSlop) {
            m_dragging = true;
            m_horizontal = (m_count > 1) && (qAbs(delta.x()) > qAbs(delta.y()));
        }
    }
    if (m_dragging) {
        if (m_horizontal) {
            m_dragOffsetPx = pos.x() - m_downPos.x();
            emit scrolling(m_dragOffsetPx);
        }
    }
    m_lastPos = pos;
    QWidget::mouseMoveEvent(event);
}

void SwipeView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_dragging) {
        const QPointF pos = event->position();
        const qreal dx = pos.x() - m_downPos.x();
        const qreal dy = pos.y() - m_downPos.y();
        const qreal elapsed = qMax<qint64>(1, m_timer.elapsed());
        const qreal vx = dx / elapsed; // px/ms
        if (m_horizontal && m_count > 1) {
            // APK: fling/snap to next/prev
            const qreal threshold = width() * 0.2;
            int target = m_currentIndex;
            if (dx < -threshold || vx < -0.5) target = qMin(m_count - 1, m_currentIndex + 1);
            else if (dx > threshold || vx > 0.5) target = qMax(0, m_currentIndex - 1);
            if (target != m_currentIndex) {
                m_currentIndex = target;
                emit scrolledToPosition(m_currentIndex);
            }
            emit scrolling(0.0);
        } else if (!m_horizontal) {
            // APK onSwipeDown: vertical downward velocity/gesture
            const qreal vy = dy / elapsed;
            if (dy > height() * 0.15 || vy > 0.5) {
                emit swipeDown();
            }
        }
    }
    m_dragging = false;
    m_horizontal = false;
    QWidget::mouseReleaseEvent(event);
}
