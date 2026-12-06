#pragma once
#include <QWidget>
#include <QPixmap>
#include <QPropertyAnimation>

// APK: com.sonyericsson.music.fullplayer.BackPlateView (ADAPTED: basic blur+crossfade)
class BackPlateView : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(qreal crossfade READ crossfade WRITE setCrossfade)
public:
    explicit BackPlateView(QWidget *parent = nullptr);
    void setImage(const QPixmap &px, bool animate);
    qreal crossfade() const { return m_crossfade; }
    void setCrossfade(qreal v) { m_crossfade = v; update(); }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QPixmap m_current;
    QPixmap m_previous;
    qreal m_crossfade = 1.0; // 1=current fully visible
    QPropertyAnimation *m_anim = nullptr;
};
