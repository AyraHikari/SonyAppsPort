#pragma once
#include <QWidget>
#include <QPixmap>
#include <QVector>

// APK: com.sonyericsson.music.fullplayer.ArtPagerView
// Semantics: 3 child slots around layoutPosition=floor(userPosition),
// translation/clip by (posOffset - (userPosition-layoutPosition))*width.
class ArtPagerView : public QWidget
{
    Q_OBJECT
public:
    explicit ArtPagerView(QWidget *parent = nullptr);
    void setCount(int count);
    void setUserPosition(qreal pos); // adapter user position
    void setCurrentPixmap(int index, const QPixmap &px);
    void clearPixmaps();
    qreal userPosition() const { return m_userPosition; }
    int count() const { return m_count; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    struct Slot { int adapterPos = -1; int posOffset = 0; QPixmap pixmap; };
    void rebuildLayout();
    int floorPos(qreal p) const;

    int m_count = 0;
    qreal m_userPosition = 0.0;
    int m_layoutPosition = 0;
    QVector<Slot> m_slots;
};
