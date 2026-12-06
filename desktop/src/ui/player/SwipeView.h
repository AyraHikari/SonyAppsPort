#pragma once
#include <QWidget>
#include <QPropertyAnimation>
#include <QElapsedTimer>

// APK: com.sonyericsson.music.fullplayer.SwipeView (semantics: horizontal snap, swipe-down)
// Desktop adaptation: mouse events (ADAPTED input), behavior faithful to APK signals.
class SwipeView : public QWidget
{
    Q_OBJECT
public:
    explicit SwipeView(QWidget *parent = nullptr);
    void setCount(int count);
    void setCurrentIndex(int index);
    int currentIndex() const { return m_currentIndex; }

signals:
    void scrolledToPosition(int index);
    void swipeDown();
    void scrolling(qreal offsetPx);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    int m_count = 1;
    int m_currentIndex = 0;
    bool m_dragging = false;
    bool m_horizontal = false;
    QPointF m_downPos;
    QPointF m_lastPos;
    qreal m_dragOffsetPx = 0.0;
    QElapsedTimer m_timer;
};
