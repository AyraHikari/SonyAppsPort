#include "PlayControlWidgets.h"
#include <QPainter>
#include <QFocusEvent>
#include <QPaintEvent>
#include <QtMath>
#include <algorithm>

namespace {
// APK PlayControlDrawable constants
constexpr int CIRCLE_COLOR_FOCUSED = static_cast<int>(0xFF2FBAEA);
constexpr int CIRCLE_COLOR_PRESSED = static_cast<int>(0x73888888);
constexpr float CIRCLE_STROKE_DEFAULT = 1.5f;
constexpr float CIRCLE_STROKE_FOCUSED = 1.33f;

// PlayPauseDrawable constants
constexpr float PSEUDO_PERSPECTIVE = 1.13f;
constexpr float SPACE = 0.16f;
constexpr float Z = 0.08f;
// NextDrawable constants
constexpr float BAR_WIDTH = 0.095f;
constexpr float H_OFFSET = -0.05f;
constexpr float E_CONST = 0.26f;
const float H_CONST = static_cast<float>(std::sqrt(3.0)) * E_CONST;
const float DX_CONST = H_CONST * 0.98f;

QColor fromArgbInt(int argb) {
    const quint32 u = static_cast<quint32>(argb);
    return QColor((u >> 16) & 0xFF, (u >> 8) & 0xFF, u & 0xFF, (u >> 24) & 0xFF);
}
float lerp(float a, float b, float t) { return a * (1.0f - t) + b * t; }
int ilerp(int a, int b, float t) { return static_cast<int>(a * (1.0f - t) + b * t); }
} // namespace

PlayControlBase::PlayControlBase(QWidget *parent) : QAbstractButton(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent, false);
    setCursor(Qt::PointingHandCursor);
}

void PlayControlBase::focusInEvent(QFocusEvent *event)
{
    // Desktop mouse click tidak boleh meninggalkan focus ring biru persisten (APK touch behavior).
    if (event && event->reason() == Qt::MouseFocusReason) {
        clearFocus();
        return;
    }
    QAbstractButton::focusInEvent(event);
}

void PlayControlBase::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF b = rect();
    const qreal cx = b.center().x();
    const qreal cy = b.center().y();
    const qreal r = std::min(b.width(), b.height()) * 0.5;

    bool pressed = false;
    bool focused = false;
    if (m_stateful) {
        pressed = isDown();
        focused = hasFocus();
    }

    const qreal density = std::min<qreal>(2.5, devicePixelRatioF());
    qreal strokeW = m_strokeWidthDp * density;
    if (focused) strokeW *= CIRCLE_STROKE_FOCUSED;

    // circle
    if (pressed) {
        p.setPen(Qt::NoPen);
        p.setBrush(fromArgbInt(CIRCLE_COLOR_PRESSED));
        p.drawEllipse(QPointF(cx, cy), r - strokeW * 0.5, r - strokeW * 0.5);
    }
    p.setPen(QPen(focused ? fromArgbInt(CIRCLE_COLOR_FOCUSED) : m_foreground, strokeW));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QPointF(cx, cy), r - strokeW * 0.5, r - strokeW * 0.5);

    drawContent(p, cx, cy, r);
}

// ---- Next ----
NextControl::NextControl(QWidget *parent) : PlayControlBase(parent) {}

void NextControl::drawContent(QPainter &p, qreal cx, qreal cy, qreal r)
{
    // APK NextDrawable.drawContent
    const qreal f = cx + (H_OFFSET * r);
    const qreal f2 = cy;
    QPainterPath path;
    const qreal f4 = E_CONST * r;
    const qreal f5 = f2 - f4;
    path.moveTo(f, f5);
    path.lineTo((H_CONST * r) + f, f2);
    const qreal f6 = f2 + f4;
    path.lineTo(f, f6);
    path.closeSubpath();
    p.save();
    p.translate((-DX_CONST) * r, 0.0);
    p.setPen(Qt::NoPen);
    p.setBrush(m_foreground);
    p.drawPath(path);
    p.translate((DX_CONST) * r, 0.0);
    p.drawPath(path);
    const qreal f7 = DX_CONST;
    p.drawRect(QRectF(f + (f7 * r), f5, BAR_WIDTH * r, f6 - f5));
    p.restore();
}

// ---- Previous ----
PreviousControl::PreviousControl(QWidget *parent) : NextControl(parent) {}

void PreviousControl::drawContent(QPainter &p, qreal cx, qreal cy, qreal r)
{
    p.save();
    p.translate(cx, cy);
    p.scale(-1.0, 1.0);
    p.translate(-cx, -cy);
    NextControl::drawContent(p, cx, cy, r);
    p.restore();
}

// ---- PlayPause ----
namespace {
struct P3 { float x=0,y=0,z=0; void set(float X,float Y,float Z){x=X;y=Y;z=Z;} };
}
PlayPauseControl::PlayPauseControl(QWidget *parent) : PlayControlBase(parent)
{
    m_anim = new QPropertyAnimation(this, "position", this);
    m_anim->setDuration(350); // ANIM_DURATION_MS
    updateContentDescription(false);
}

void PlayPauseControl::setPlaying(bool playing, bool animated)
{
    if (m_playing == playing) return;
    m_playing = playing;
    if (animated) {
        m_anim->stop();
        m_anim->setStartValue(m_pos);
        m_anim->setEndValue(playing ? 1.0 : 0.0);
        m_anim->start();
    } else {
        m_anim->stop();
        setPosition(playing ? 1.0 : 0.0);
    }
    updateContentDescription(playing);
}

void PlayPauseControl::updateContentDescription(bool playing)
{
    setToolTip(playing ? QStringLiteral("Pause") : QStringLiteral("Play"));
    setAccessibleName(toolTip());
}

void PlayPauseControl::drawContent(QPainter &p, qreal cx, qreal cy, qreal r)
{
    // APK PlayPauseDrawable: draw two bars (SPACE and -SPACE), each as 3D-morphed shape
    auto drawOne = [&](float space) {
        P3 model[7], screen[7];
        model[0].set(-0.35f, -0.35f, Z);
        model[1].set(-0.35f, -0.35f, -0.08f);
        model[2].set(0.4725f, 0.0f, -0.08f);
        model[3].set(-0.35f, 0.35f, -0.08f);
        model[4].set(-0.35f, 0.35f, Z);
        model[5].set(-1.0f, 0.0f, 0.0f);
        model[6].set(0.0f, 0.0f, -1.0f);

        const float fLerp = lerp(1.0f, PSEUDO_PERSPECTIVE, static_cast<float>(m_pos)) * static_cast<float>(r);
        const double d = static_cast<double>(m_pos) * 0.5 * M_PI;
        const float fCos = static_cast<float>(std::cos(d));
        const float fSin = static_cast<float>(std::sin(d));
        for (int i = 0; i < 7; ++i) {
            const P3 &pt = model[i];
            float fx, fy, fz;
            if (i < 5) {
                fx = pt.x * fLerp;
                fy = pt.y * fLerp;
                fz = (pt.z + space) * fLerp;
            } else {
                fx = pt.x; fy = pt.y; fz = pt.z;
            }
            screen[i].x = (fCos * fx) - (fSin * fz);
            screen[i].y = fy;
            screen[i].z = (fx * fSin) + (fz * fCos);
        }
        p.save();
        p.translate(cx, cy);
        p.setPen(Qt::NoPen);
        p.setBrush(m_foreground);
        // bar rect: points 0 (top-left) to 3 (bottom-right) in 2D projection
        p.drawRect(QRectF(screen[0].x, screen[0].y, screen[3].x - screen[0].x, screen[3].y - screen[0].y));
        // triangle 1,2,3
        QPainterPath tri;
        tri.moveTo(screen[1].x, screen[1].y);
        tri.lineTo(screen[2].x, screen[2].y);
        tri.lineTo(screen[3].x, screen[3].y);
        tri.closeSubpath();
        // normal2Color(-screen[6].z)
        const float nz = -screen[6].z;
        QColor fg = m_foreground;
        float h, s, v; fg.getHsvF(&h, &s, &v);
        int vi = ilerp(128, static_cast<int>(v * 255.0f), nz);
        vi = std::clamp(vi, 0, 255);
        QColor nc(vi, vi, vi, 255);
        p.setBrush(nc);
        p.drawPath(tri);
        p.restore();
    };
    drawOne(SPACE);
    drawOne(-SPACE);
}
