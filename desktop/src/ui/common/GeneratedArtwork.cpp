#include "GeneratedArtwork.h"

#include <QColor>
#include <QFont>
#include <QImage>
#include <QLinearGradient>
#include <QPainter>
#include <QPen>
#include <QtMath>

#include <algorithm>

namespace {
constexpr int kColors[] = {-12483085, -12483085, -2411725, -419298, -8475590, -11573384};
constexpr int kColorCount = 6;
constexpr float kBackgroundTintSaturation = 1.1f;
constexpr float kBackgroundTintValue = 0.75f;
constexpr int kFirstLetterAlpha = 46;
constexpr int kSecondLetterAlpha = 28;
constexpr float kOverlayRatio = 0.5f;

int javaStringHashCode(const QString &s)
{
    // Java String.hashCode(): s[0]*31^(n-1) + ... using 32-bit int arithmetic.
    qint32 h = 0;
    const QVector<uint> ucs = s.toUcs4();
    for (uint cp : ucs) {
        // Java uses UTF-16 code units; QString/UCS4 differs for surrogate pairs, but
        // artist/album names here are typical BMP text; keep close to Java behavior.
        if (cp <= 0xFFFF) {
            h = h * 31 + static_cast<qint32>(static_cast<quint16>(cp));
        } else {
            // surrogate pair
            const uint v = cp - 0x10000;
            const quint16 hi = static_cast<quint16>(0xD800 + (v >> 10));
            const quint16 lo = static_cast<quint16>(0xDC00 + (v & 0x3FF));
            h = h * 31 + static_cast<qint32>(hi);
            h = h * 31 + static_cast<qint32>(lo);
        }
    }
    return static_cast<int>(h);
}

QColor fromArgbInt(int argb)
{
    const quint32 v = static_cast<quint32>(argb);
    return QColor::fromRgba(v);
}

QColor tintColor(const QColor &c)
{
    float h = 0, sv = 0, v = 0, a = 0;
    c.getHsvF(&h, &sv, &v, &a);
    if (h < 0) h = 0;
    sv = std::min(sv * kBackgroundTintSaturation, 1.0f);
    v = std::min(v * kBackgroundTintValue, 1.0f);
    QColor out;
    out.setHsvF(h, sv, v, static_cast<float>(c.alphaF()));
    return out;
}

QVector<QString> splitWords(const QString &str)
{
    QVector<QString> out;
    const QStringList parts = str.trimmed().split(' ', Qt::SkipEmptyParts);
    for (const QString &p : parts) {
        const QString t = p.trimmed();
        if (!t.isEmpty()) out.append(t);
    }
    return out;
}

void drawLetter(QPainter &p, const QChar &ch, int alpha, qreal x, qreal y)
{
    if (ch.isNull()) return;
    const qreal f3 = alpha * kOverlayRatio;
    const int a = static_cast<int>(std::min(255.0, static_cast<double>(f3)));

    p.save();
    p.setPen(QColor(255, 255, 255, a));
    p.setCompositionMode(QPainter::CompositionMode_Plus); // PorterDuff.Mode.ADD
    p.drawText(QPointF(x, y), QString(ch));
    p.restore();

    p.save();
    p.setPen(QColor(255, 255, 255, a));
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    p.drawText(QPointF(x, y), QString(ch));
    p.restore();
}
} // namespace

namespace GeneratedArtwork {
QPixmap generate(const QString &text, int sizePx)
{
    if (text.trimmed().isEmpty() || sizePx <= 0) return QPixmap();
    const int s = std::max(1, sizePx);

    QImage img(s, s, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);

    const int hash = javaStringHashCode(text);
    const int idx = ((hash % kColorCount) + kColorCount) % kColorCount;
    const QColor c1 = fromArgbInt(kColors[idx]);
    const QColor c2 = tintColor(c1);

    QLinearGradient grad(0.0, 0.0, s, s);
    grad.setColorAt(0.0, c1);
    grad.setColorAt(1.0, c2);
    p.fillRect(QRectF(0, 0, s, s), grad);

    QChar first;
    QChar second;
    const QVector<QString> words = splitWords(text);
    if (words.size() == 1) {
        const QString w = words.at(0);
        if (!w.isEmpty()) first = w.at(0).toUpper();
        if (w.size() > 1) second = w.at(1).toUpper();
    } else if (words.size() > 1) {
        first = words.at(0).at(0).toUpper();
        second = words.at(1).at(0).toUpper();
    }

    p.save();
    p.translate(0, 0);
    p.rotate(20.0);
    QFont font;
    font.setBold(true);
    font.setPixelSize(std::max(1, static_cast<int>(s * 1.8)));
    p.setFont(font);

    const qreal x1 = -0.2 * s;
    const qreal y1 = 1.05 * s;
    const qreal x2 = 0.3 * s;
    const qreal y2 = 1.05 * s;
    drawLetter(p, first, kFirstLetterAlpha, x1, y1);
    drawLetter(p, second, kSecondLetterAlpha, x2, y2);
    p.restore();
    p.end();
    return QPixmap::fromImage(img);
}
} // namespace GeneratedArtwork
