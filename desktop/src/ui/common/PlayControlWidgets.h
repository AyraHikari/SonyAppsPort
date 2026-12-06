#pragma once
#include <QAbstractButton>
#include <QColor>
#include <QPainterPath>
#include <QPropertyAnimation>

// APK: com.sonyericsson.music.ui.PlayControlDrawable / PlayPauseDrawable /
// NextDrawable / PreviousDrawable / PlayPauseButton
class PlayControlBase : public QAbstractButton
{
    Q_OBJECT
public:
    explicit PlayControlBase(QWidget *parent = nullptr);
    void setStateful(bool s) { m_stateful = s; update(); }
    void setStrokeWidthDp(float dp) { m_strokeWidthDp = dp; update(); }
    void setForegroundColor(const QColor &c) { m_foreground = c; update(); }

protected:
    void paintEvent(QPaintEvent *) override;
    void focusInEvent(QFocusEvent *event) override;
    virtual void drawContent(QPainter &p, qreal cx, qreal cy, qreal r) = 0;

    QColor m_foreground = Qt::white;
    bool m_stateful = true;
    float m_strokeWidthDp = 1.5f; // CIRCLE_STROKE_DEFAULT
};

class NextControl : public PlayControlBase
{
    Q_OBJECT
public:
    explicit NextControl(QWidget *parent = nullptr);
protected:
    void drawContent(QPainter &p, qreal cx, qreal cy, qreal r) override;
};

class PreviousControl : public NextControl
{
    Q_OBJECT
public:
    explicit PreviousControl(QWidget *parent = nullptr);
protected:
    void drawContent(QPainter &p, qreal cx, qreal cy, qreal r) override;
};

class PlayPauseControl : public PlayControlBase
{
    Q_OBJECT
    Q_PROPERTY(qreal position READ position WRITE setPosition)
public:
    explicit PlayPauseControl(QWidget *parent = nullptr);
    qreal position() const { return m_pos; }
    void setPosition(qreal p) { m_pos = p; update(); }
    void setPlaying(bool playing, bool animated);

protected:
    void drawContent(QPainter &p, qreal cx, qreal cy, qreal r) override;

private:
    void updateContentDescription(bool playing);
    qreal m_pos = 0.0f; // 0=play, 1=pause
    bool m_playing = false;
    QPropertyAnimation *m_anim = nullptr;
};
