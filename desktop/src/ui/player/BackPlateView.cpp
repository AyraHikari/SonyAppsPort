#include "BackPlateView.h"
#include "ui/common/SonyTheme.h"
#include <QPainter>
#include <QGraphicsBlurEffect>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>

static QPixmap blurPixmap(const QPixmap &src, qreal radius)
{
    if (src.isNull()) return src;
    QGraphicsScene scene;
    QGraphicsPixmapItem item;
    item.setPixmap(src);
    auto *blur = new QGraphicsBlurEffect;
    blur->setBlurRadius(radius);
    item.setGraphicsEffect(blur);
    scene.addItem(&item);
    QPixmap result(src.size());
    result.fill(Qt::transparent);
    QPainter p(&result);
    scene.render(&p, QRectF(), QRectF(0, 0, src.width(), src.height()));
    return result;
}

BackPlateView::BackPlateView(QWidget *parent) : QWidget(parent)
{
    m_anim = new QPropertyAnimation(this, "crossfade", this);
    m_anim->setDuration(400);
    setAttribute(Qt::WA_OpaquePaintEvent, false);
}

void BackPlateView::setImage(const QPixmap &px, bool animate)
{
    QPixmap blurred = px.isNull() ? QPixmap() : blurPixmap(px.scaled(64, 64, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation), 20);
    if (!blurred.isNull()) blurred = blurred.scaled(size().isEmpty() ? QSize(720,720) : size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    m_previous = m_current;
    m_current = blurred;
    if (animate && !m_previous.isNull()) {
        m_crossfade = 0.0;
        m_anim->stop();
        m_anim->setStartValue(0.0);
        m_anim->setEndValue(1.0);
        m_anim->start();
    } else {
        m_anim->stop();
        m_crossfade = 1.0;
        update();
    }
}

void BackPlateView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), sony::blurDefaultColor()); // APK blur_default_color #ff1a1a1c (colors.xml:19)
    auto draw = [&](const QPixmap &px, qreal alpha) {
        if (px.isNull() || alpha <= 0.0) return;
        p.setOpacity(alpha);
        QSize s = px.size().scaled(size(), Qt::KeepAspectRatioByExpanding);
        QPoint topLeft((width() - s.width()) / 2, (height() - s.height()) / 2);
        p.drawPixmap(QRect(topLeft, s), px);
    };
    if (m_crossfade < 1.0) draw(m_previous, 1.0);
    draw(m_current, m_crossfade);
}
