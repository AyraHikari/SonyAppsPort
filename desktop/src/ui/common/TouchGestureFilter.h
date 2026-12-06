#pragma once
#include <QObject>
#include <QPoint>

class QEvent;
class QWidget;

// Lapisan input mouse -> touch untuk viewport Sony (ADR-006).
// Sumber APK: TouchInterceptLayout (@id/content), SwipeView (@id/swipe),
// SlidingTabLayout, RearrangeableListView.
//
// Filter dipasang di qApp tetapi hanya memproses mouse pada descendant root.
// Selalu mengembalikan false: klik tombol/button wrapper tetap bisa diproses.
class TouchGestureFilter : public QObject
{
    Q_OBJECT
public:
    enum class SwipeDirection { Left, Right, Up, Down };
    Q_ENUM(SwipeDirection)

    explicit TouchGestureFilter(QWidget *root, QObject *parent = nullptr);

    // Ambang gerakan sebelum dianggap swipe: 24px = 12dp @2x (ADR-006).
    void setThreshold(int pixels);
    int threshold() const;

signals:
    void swipe(SwipeDirection direction, QPoint start, QPoint end);
    void touched(QPoint position, bool pressed);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QWidget *m_root = nullptr;
    QPoint m_start;
    QPoint m_last;
    int m_threshold = 24;
    bool m_pressed = false;
    bool m_dragging = false;
};
