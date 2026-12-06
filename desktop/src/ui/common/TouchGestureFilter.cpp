#include "TouchGestureFilter.h"

#include <QApplication>
#include <QEvent>
#include <QMouseEvent>
#include <QWidget>

TouchGestureFilter::TouchGestureFilter(QWidget *root, QObject *parent)
    : QObject(parent)
    , m_root(root)
{
    if (m_root) {
        qApp->installEventFilter(this);
    }
}

void TouchGestureFilter::setThreshold(int pixels)
{
    m_threshold = pixels > 0 ? pixels : 24;
}

int TouchGestureFilter::threshold() const
{
    return m_threshold;
}

bool TouchGestureFilter::eventFilter(QObject *watched, QEvent *event)
{
    auto *widget = qobject_cast<QWidget *>(watched);
    if (!m_root || !widget || !m_root->isAncestorOf(widget)) {
        return false;
    }

    switch (event->type()) {
    case QEvent::MouseButtonPress: {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton || m_pressed) {
            break;
        }
        m_pressed = true;
        m_dragging = false;
        m_start = widget->mapTo(m_root, mouse->position().toPoint());
        m_last = m_start;
        emit touched(m_start, true);
        break;
    }
    case QEvent::MouseMove: {
        if (!m_pressed) {
            break;
        }
        auto *mouse = static_cast<QMouseEvent *>(event);
        const QPoint position = widget->mapTo(m_root, mouse->position().toPoint());
        m_last = position;
        if (!m_dragging && (position - m_start).manhattanLength() >= m_threshold) {
            m_dragging = true;
        }
        if (m_dragging) {
            emit touched(position, false);
        }
        break;
    }
    case QEvent::MouseButtonRelease: {
        if (!m_pressed) {
            break;
        }
        auto *mouse = static_cast<QMouseEvent *>(event);
        const QPoint end = widget->mapTo(m_root, mouse->position().toPoint());
        m_pressed = false;
        const QPoint delta = end - m_start;
        const bool wasDragging = m_dragging;
        m_dragging = false;
        emit touched(end, false);

        if (!wasDragging || (qAbs(delta.x()) < m_threshold && qAbs(delta.y()) < m_threshold)) {
            break;
        }
        if (qAbs(delta.x()) >= qAbs(delta.y())) {
            emit swipe(delta.x() > 0 ? SwipeDirection::Right : SwipeDirection::Left,
                       m_start, end);
        } else {
            emit swipe(delta.y() > 0 ? SwipeDirection::Down : SwipeDirection::Up,
                       m_start, end);
        }
        break;
    }
    default:
        break;
    }

    // Penting: jangan menelan event; QPushButton dan widget lain tetap klik.
    return false;
}
