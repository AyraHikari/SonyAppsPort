// ADR-008: wiring aset APK (res/) -> Qt. Perilaku resolve tidak diubah; komentar
// diselaraskan dengan peta BAG baru. Lihat docs/porting/RESTRUCTURE_APK_FLOW_MAIN.md.
#include "AssetManager.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QImageReader>
#include <QMutexLocker>
#include <QRecursiveMutex>
#include <QPainter>
#include <QRegularExpression>
#include <QSet>
#include <QXmlStreamReader>

#include <algorithm>
#include <cmath>

namespace {

struct Qualifiers {
    QString type; // drawable, mipmap, color, etc.
    int densityDpi = 0; // 0 means default/unspecified
    bool nodpi = false;
    bool anydpi = false;
    bool ldpi = false;
    bool mdpi = false;
    bool hdpi = false;
    bool xhdpi = false;
    bool xxhdpi = false;
    bool xxxhdpi = false;
    bool tvdpi = false;
    int swDp = -1;
    int wDp = -1;
    int hDp = -1;
    QString orientation; // port, land
    QString night;       // night, notnight
    QString layoutDir;   // ldrtl, ltr
    int apiLevel = -1;   // vN
    bool watch = false;
    bool round = false;
    QString raw;
};

struct Candidate {
    QString path;
    QString dirName;
    QString fileName;
    QString baseName;
    QString ext; // lower, without dot
    Qualifiers q;
    AssetManager::ResourceKind kind = AssetManager::ResourceKind::Unknown;
};

struct ResourceIndex {
    QString root;
    QHash<QString, QVector<Candidate>> byKey; // key: type|name
    QHash<QString, AssetManager::ResolveResult> resolveCache;
    QHash<QString, QPixmap> pixmapCache;
};

QRecursiveMutex gMutex;
ResourceIndex gIndex;
AssetManager::DeviceConfig gConfig = []{
    AssetManager::DeviceConfig c;
    return c;
}();

int densityBucketDpi(const Qualifiers &q)
{
    if (q.nodpi) return -1;
    if (q.anydpi) return 0;
    if (q.ldpi) return 120;
    if (q.mdpi) return 160;
    if (q.hdpi) return 240;
    if (q.xhdpi) return 320;
    if (q.xxhdpi) return 480;
    if (q.xxxhdpi) return 640;
    if (q.tvdpi) return 213;
    return q.densityDpi;
}

QString normalizeName(QString name)
{
    name = name.trimmed();
    while (name.startsWith(QStringLiteral("res/"))) name = name.mid(4);
    // If caller passed type/name or dir/name, keep the last segment as name, but
    // do not destroy extension.
    const int slash = name.lastIndexOf(QLatin1Char('/'));
    if (slash >= 0) name = name.mid(slash + 1);
    return name;
}

QString nameWithoutExt(const QString &fileName)
{
    const int dot = fileName.lastIndexOf(QLatin1Char('.'));
    return dot < 0 ? fileName : fileName.left(dot);
}

QString extOf(const QString &fileName)
{
    const int dot = fileName.lastIndexOf(QLatin1Char('.'));
    return dot < 0 ? QString() : fileName.mid(dot + 1).toLower();
}

AssetManager::ResourceKind kindFromExtAndTag(const QString &ext, const QString &xmlRootTag)
{
    if (ext == QStringLiteral("png")) {
        // .9.png is handled by caller by filename; ext here is png.
        return AssetManager::ResourceKind::RasterImage;
    }
    if (ext == QStringLiteral("jpg") || ext == QStringLiteral("jpeg") || ext == QStringLiteral("webp")) {
        return AssetManager::ResourceKind::RasterImage;
    }
    if (ext != QStringLiteral("xml")) return AssetManager::ResourceKind::Unknown;
    if (xmlRootTag == QStringLiteral("selector")) return AssetManager::ResourceKind::SelectorXml;
    if (xmlRootTag == QStringLiteral("shape")) return AssetManager::ResourceKind::ShapeXml;
    if (xmlRootTag == QStringLiteral("layer-list")) return AssetManager::ResourceKind::LayerListXml;
    if (xmlRootTag == QStringLiteral("inset")) return AssetManager::ResourceKind::InsetXml;
    if (xmlRootTag == QStringLiteral("bitmap")) return AssetManager::ResourceKind::BitmapXml;
    if (xmlRootTag == QStringLiteral("vector")) return AssetManager::ResourceKind::VectorXml;
    if (xmlRootTag == QStringLiteral("ripple")) return AssetManager::ResourceKind::RippleXml;
    if (xmlRootTag == QStringLiteral("animation-list") || xmlRootTag == QStringLiteral("animated-vector")
        || xmlRootTag == QStringLiteral("animated-selector") || xmlRootTag == QStringLiteral("objectAnimator")
        || xmlRootTag == QStringLiteral("set")) {
        return AssetManager::ResourceKind::AnimatedXml;
    }
    if (!xmlRootTag.isEmpty()) return AssetManager::ResourceKind::OtherXml;
    return AssetManager::ResourceKind::OtherXml;
}

QString readXmlRootTag(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QXmlStreamReader xml(&f);
    while (!xml.atEnd()) {
        const auto token = xml.readNext();
        if (token == QXmlStreamReader::StartElement) return xml.name().toString();
    }
    return {};
}

Qualifiers parseQualifiers(const QString &dirName)
{
    Qualifiers q;
    q.raw = dirName;
    const QStringList parts = dirName.split(QLatin1Char('-'));
    if (parts.isEmpty()) return q;
    q.type = parts.first();
    for (int i = 1; i < parts.size(); ++i) {
        const QString p = parts.at(i);
        if (p == QStringLiteral("ldpi")) { q.ldpi = true; }
        else if (p == QStringLiteral("mdpi")) { q.mdpi = true; }
        else if (p == QStringLiteral("hdpi")) { q.hdpi = true; }
        else if (p == QStringLiteral("xhdpi")) { q.xhdpi = true; }
        else if (p == QStringLiteral("xxhdpi")) { q.xxhdpi = true; }
        else if (p == QStringLiteral("xxxhdpi")) { q.xxxhdpi = true; }
        else if (p == QStringLiteral("tvdpi")) { q.tvdpi = true; }
        else if (p == QStringLiteral("nodpi")) { q.nodpi = true; }
        else if (p == QStringLiteral("anydpi")) { q.anydpi = true; }
        else if (p.startsWith(QStringLiteral("sw")) && p.endsWith(QStringLiteral("dp"))) {
            bool ok = false; const int v = p.mid(2, p.size() - 4).toInt(&ok); if (ok) q.swDp = v;
        } else if (p.startsWith(QLatin1Char('w')) && p.endsWith(QStringLiteral("dp"))) {
            bool ok = false; const int v = p.mid(1, p.size() - 3).toInt(&ok); if (ok) q.wDp = v;
        } else if (p.startsWith(QLatin1Char('h')) && p.endsWith(QStringLiteral("dp"))) {
            bool ok = false; const int v = p.mid(1, p.size() - 3).toInt(&ok); if (ok) q.hDp = v;
        } else if (p == QStringLiteral("land") || p == QStringLiteral("port")) {
            q.orientation = p;
        } else if (p == QStringLiteral("night") || p == QStringLiteral("notnight")) {
            q.night = p;
        } else if (p == QStringLiteral("ldrtl") || p == QStringLiteral("ltr")) {
            q.layoutDir = p;
        } else if (p.startsWith(QLatin1Char('v'))) {
            bool ok = false; const int v = p.mid(1).toInt(&ok); if (ok) q.apiLevel = v;
        } else if (p == QStringLiteral("watch")) {
            q.watch = true;
        } else if (p == QStringLiteral("round")) {
            q.round = true;
        }
    }
    q.densityDpi = densityBucketDpi(q);
    return q;
}

bool isResourceTypeDir(const QString &dirName)
{
    return dirName.startsWith(QStringLiteral("drawable"))
        || dirName.startsWith(QStringLiteral("mipmap"))
        || dirName.startsWith(QStringLiteral("color"));
}

QString keyFor(const QString &type, const QString &name)
{
    return type + QLatin1Char('|') + name;
}

void ensureIndexLocked()
{
    const QString root = AssetManager::resourceRoot();
    if (root.isEmpty()) return;
    if (gIndex.root == root && !gIndex.byKey.isEmpty()) return;

    gIndex = ResourceIndex{};
    gIndex.root = root;

    const QDir rootDir(root);
    const QStringList dirs = rootDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &dirName : dirs) {
        if (!isResourceTypeDir(dirName)) continue;
        const Qualifiers q = parseQualifiers(dirName);
        const QDir d(rootDir.filePath(dirName));
        const QStringList files = d.entryList(QDir::Files);
        for (const QString &fileName : files) {
            Candidate c;
            c.path = d.filePath(fileName);
            c.dirName = dirName;
            c.fileName = fileName;
            c.baseName = nameWithoutExt(fileName);
            c.ext = extOf(fileName);
            c.q = q;
            if (fileName.endsWith(QStringLiteral(".9.png"))) {
                c.kind = AssetManager::ResourceKind::NinePatch;
                c.baseName = fileName.left(fileName.size() - 6); // remove .9.png
                c.ext = QStringLiteral("9.png");
            } else if (c.ext == QStringLiteral("xml")) {
                c.kind = kindFromExtAndTag(c.ext, readXmlRootTag(c.path));
            } else {
                c.kind = kindFromExtAndTag(c.ext, QString());
            }
            gIndex.byKey[keyFor(q.type, c.baseName)].push_back(c);
            // Also index by full filename without only .9 special? keep baseName canonical.
        }
    }
}

QString sha256OfFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QCryptographicHash h(QCryptographicHash::Sha256);
    while (!f.atEnd()) h.addData(f.read(65536));
    return QString::fromLatin1(h.result().toHex());
}

QString apkZipEntryFor(const QString &root, const QString &path)
{
    const QDir r(root);
    const QString rel = r.relativeFilePath(path);
    if (rel.startsWith(QStringLiteral(".."))) return {};
    return QStringLiteral("res/") + rel;
}

bool configMatches(const Qualifiers &q, const AssetManager::DeviceConfig &cfg, QStringList *whyNot)
{
    auto reject = [&](const QString &r) { if (whyNot) whyNot->push_back(r); return false; };
    if (q.swDp >= 0 && cfg.smallestWidthDp >= 0 && cfg.smallestWidthDp < q.swDp) return reject(QStringLiteral("sw"));
    if (q.wDp >= 0 && cfg.smallestWidthDp >= 0 && cfg.smallestWidthDp < q.wDp) return reject(QStringLiteral("w"));
    // hDp not evaluated strictly: desktop window can vary; do not hard-reject.
    if (!q.orientation.isEmpty() && !cfg.orientation.isEmpty() && q.orientation != cfg.orientation) return reject(QStringLiteral("orientation"));
    if (!q.night.isEmpty() && !cfg.uiModeNight.isEmpty() && q.night != cfg.uiModeNight) return reject(QStringLiteral("night"));
    if (!q.layoutDir.isEmpty() && !cfg.layoutDir.isEmpty() && q.layoutDir != cfg.layoutDir) return reject(QStringLiteral("layoutDir"));
    if (q.apiLevel >= 0 && cfg.apiLevel >= 0 && q.apiLevel > cfg.apiLevel) return reject(QStringLiteral("api"));
    if (q.watch) return reject(QStringLiteral("watch"));
    if (q.round) return reject(QStringLiteral("round"));
    return true;
}

int qualifierSpecificity(const Qualifiers &q)
{
    int s = 0;
    if (q.swDp >= 0) s += 100;
    if (q.wDp >= 0) s += 90;
    if (q.hDp >= 0) s += 80;
    if (!q.orientation.isEmpty()) s += 70;
    if (!q.night.isEmpty()) s += 60;
    if (!q.layoutDir.isEmpty()) s += 50;
    if (q.apiLevel >= 0) s += 40;
    if (q.densityDpi != 0 || q.nodpi || q.anydpi) s += 30;
    return s;
}

int densityDistance(const Candidate &c, const AssetManager::DeviceConfig &cfg)
{
    if (c.q.anydpi) return 1; // prefer anydpi when appropriate
    if (c.q.nodpi) return 300; // nodpi matches all densities but is fallback vs exact density
    const int d = densityBucketDpi(c.q);
    if (d <= 0) return 10000;
    return std::abs(d - cfg.densityDpi);
}

bool betterCandidate(const Candidate &a, const Candidate &b, const AssetManager::DeviceConfig &cfg)
{
    // Compat: drawer_* aset diprioritaskan xxhdpi (izin pengguna 2026-12-01,
    // perilaku lama AssetManager). Dipertahankan agar tidak mengubah tampilan.
    if (a.baseName.startsWith(QStringLiteral("drawer_")) && b.baseName.startsWith(QStringLiteral("drawer_"))) {
        const int ax = a.q.xxhdpi ? 2 : (a.q.xhdpi ? 1 : 0);
        const int bx = b.q.xxhdpi ? 2 : (b.q.xhdpi ? 1 : 0);
        if (ax != bx) return ax > bx;
    }

    // Higher specificity wins first (more exact qualifiers matched).
    const int sa = qualifierSpecificity(a.q);
    const int sb = qualifierSpecificity(b.q);
    if (sa != sb) return sa > sb;
    // Then density distance.
    const int da = densityDistance(a, cfg);
    const int db = densityDistance(b, cfg);
    if (da != db) return da < db;
    if (a.q.apiLevel != b.q.apiLevel) return a.q.apiLevel > b.q.apiLevel;
    return a.path < b.path;
}

AssetManager::ResolveResult resolveLocked(const QString &rawName, const QString &type,
                                          const AssetManager::DeviceConfig &cfg)
{
    AssetManager::ResolveResult r;
    r.name = rawName;
    r.type = type;

    ensureIndexLocked();
    if (gIndex.root.isEmpty()) {
        r.kind = AssetManager::ResourceKind::Missing;
        r.diagnostics.push_back(QStringLiteral("resource root not found"));
        return r;
    }

    QString name = normalizeName(rawName);
    const QString reqExt = extOf(name);
    const QString base = nameWithoutExt(name);
    const QString key = keyFor(type, base);
    QVector<Candidate> candidates = gIndex.byKey.value(key);

    // If caller asked by full filename with extension, prefer exact filename.
    if (!reqExt.isEmpty()) {
        QVector<Candidate> exact;
        for (const Candidate &c : candidates) {
            const QString cFile = c.fileName.toLower();
            if (cFile == name.toLower()) exact.push_back(c);
            else if (c.ext == QStringLiteral("9.png") && name.toLower().endsWith(QStringLiteral(".9.png"))
                     && c.fileName.toLower() == name.toLower()) exact.push_back(c);
        }
        if (!exact.isEmpty()) candidates = exact;
    }

    // Also try mipmap when type drawable and nothing found.
    if (candidates.isEmpty() && type == QStringLiteral("drawable")) {
        candidates = gIndex.byKey.value(keyFor(QStringLiteral("mipmap"), base));
        if (!candidates.isEmpty()) r.type = QStringLiteral("mipmap");
    }
    // Also try drawable when type mipmap.
    if (candidates.isEmpty() && type == QStringLiteral("mipmap")) {
        candidates = gIndex.byKey.value(keyFor(QStringLiteral("drawable"), base));
        if (!candidates.isEmpty()) r.type = QStringLiteral("drawable");
    }

    QVector<Candidate> compatible;
    for (const Candidate &c : candidates) {
        QStringList why;
        if (configMatches(c.q, cfg, &why)) compatible.push_back(c);
    }

    if (compatible.isEmpty()) {
        r.kind = AssetManager::ResourceKind::Missing;
        r.diagnostics.push_back(QStringLiteral("no compatible candidate"));
        r.diagnostics.push_back(QStringLiteral("root=") + gIndex.root);
        r.diagnostics.push_back(QStringLiteral("key=") + key);
        if (!candidates.isEmpty()) {
            r.diagnostics.push_back(QStringLiteral("incompatible_candidates=") + QString::number(candidates.size()));
        }
        return r;
    }

    std::sort(compatible.begin(), compatible.end(), [&](const Candidate &a, const Candidate &b) {
        return betterCandidate(a, b, cfg);
    });
    const Candidate &best = compatible.first();
    r.resolvedPath = best.path;
    r.qualifierDir = best.dirName;
    r.kind = best.kind;
    r.isNodpi = best.q.nodpi;
    r.sourceDensityDpi = densityBucketDpi(best.q);
    r.apkZipEntry = apkZipEntryFor(gIndex.root, best.path);
    r.sha256 = sha256OfFile(best.path);
    if (compatible.size() > 1) {
        r.diagnostics.push_back(QStringLiteral("candidates=") + QString::number(compatible.size()));
    }
    return r;
}

QPixmap loadRasterPixmap(const QString &path, const AssetManager::ResolveResult &res,
                         const AssetManager::RenderOptions &opt)
{
    QImageReader reader(path);
    reader.setAutoTransform(true);
    QImage img = reader.read();
    if (img.isNull()) return {};

    if (res.kind == AssetManager::ResourceKind::NinePatch) {
        // Strip 1px nine-patch border; preserve content as normal pixmap.
        if (img.width() > 2 && img.height() > 2) {
            img = img.copy(1, 1, img.width() - 2, img.height() - 2);
        }
    }

    // nodpi: keep natural pixels. Density-bucketed: optional scaling to device density.
    if (opt.applyDensityScale && !res.isNodpi && res.sourceDensityDpi > 0 && !opt.size.isValid()) {
        const AssetManager::DeviceConfig cfg = AssetManager::deviceConfig();
        if (cfg.densityDpi > 0 && res.sourceDensityDpi != cfg.densityDpi) {
            const qreal scale = qreal(cfg.densityDpi) / qreal(res.sourceDensityDpi);
            const QSize target(std::max(1, int(std::lround(img.width() * scale))),
                               std::max(1, int(std::lround(img.height() * scale))));
            img = img.scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        }
    }

    QPixmap px = QPixmap::fromImage(img);
    if (opt.size.isValid() && !opt.size.isEmpty()) {
        px = px.scaled(opt.size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    return px;
}

QColor parseColorValue(const QString &value, bool *ok = nullptr);

QPixmap renderShapeXml(const QString &path, const AssetManager::RenderOptions &opt);
QPixmap renderLayerListXml(const QString &path, const AssetManager::RenderOptions &opt);
QPixmap renderInsetXml(const QString &path, const AssetManager::RenderOptions &opt);
QPixmap renderBitmapXml(const QString &path, const AssetManager::RenderOptions &opt);
QPixmap renderXmlDrawable(const AssetManager::ResolveResult &res, const AssetManager::RenderOptions &opt);

QPixmap renderDrawableName(const QString &name, const AssetManager::RenderOptions &opt, int depth = 0)
{
    if (depth > 8 || name.isEmpty()) return {};
    QString n = name.trimmed();
    if (n.startsWith(QStringLiteral("@drawable/"))) n = n.mid(QStringLiteral("@drawable/").size());
    else if (n.startsWith(QStringLiteral("@mipmap/"))) n = n.mid(QStringLiteral("@mipmap/").size());
    else if (n.startsWith(QStringLiteral("@color/"))) {
        bool ok = false;
        const QColor c = AssetManager::color(n.mid(QStringLiteral("@color/").size()), nullptr);
        if (!c.isValid()) return {};
        QSize s = opt.size.isValid() ? opt.size : QSize(1, 1);
        QPixmap px(s);
        px.fill(c);
        return px;
    } else if (n.startsWith(QStringLiteral("@android:color/")) || n.startsWith(QStringLiteral("@android:drawable/"))) {
        return {}; // framework resource not resolved here
    }
    AssetManager::ResolveResult r = AssetManager::resolve(n, QStringLiteral("drawable"), AssetManager::deviceConfig());
    if (!r.ok()) return {};
    if (r.kind == AssetManager::ResourceKind::RasterImage || r.kind == AssetManager::ResourceKind::NinePatch)
        return loadRasterPixmap(r.resolvedPath, r, opt);
    if (r.resolvedPath.endsWith(QStringLiteral(".xml")))
        return renderXmlDrawable(r, opt);
    return loadRasterPixmap(r.resolvedPath, r, opt);
}

QColor parseColorValue(const QString &value, bool *ok)
{
    if (ok) *ok = false;
    QString v = value.trimmed();
    if (v.isEmpty()) return {};
    if (v.startsWith(QLatin1Char('#'))) {
        QColor c(v);
        if (c.isValid()) { if (ok) *ok = true; return c; }
        // Android allows #RGB, #ARGB, #RRGGBB, #AARRGGBB
        QString hex = v.mid(1);
        if (hex.size() == 4) { // ARGB
            QString a = hex.mid(0,1); QString r = hex.mid(1,1); QString g = hex.mid(2,1); QString b = hex.mid(3,1);
            QColor c2("#" + a+a + r+r + g+g + b+b);
            if (c2.isValid()) { if (ok) *ok = true; return c2; }
        } else if (hex.size() == 8) {
            // AARRGGBB - QColor expects #AARRGGBB in Qt6? Qt takes #RRGGBB and #AARRGGBB.
            QColor c2(v);
            if (c2.isValid()) { if (ok) *ok = true; return c2; }
        }
    }
    if (v.startsWith(QStringLiteral("@color/"))) {
        AssetManager::ResolveResult rr;
        QColor c = AssetManager::color(v.mid(QStringLiteral("@color/").size()), &rr);
        if (c.isValid()) { if (ok) *ok = true; return c; }
    }
    if (v.startsWith(QStringLiteral("@android:color/"))) {
        // minimal framework fallback for common values
        const QString n = v.mid(QStringLiteral("@android:color/").size());
        if (n == QStringLiteral("white")) { if (ok) *ok = true; return QColor(Qt::white); }
        if (n == QStringLiteral("black")) { if (ok) *ok = true; return QColor(Qt::black); }
        if (n == QStringLiteral("transparent")) { if (ok) *ok = true; return QColor(0,0,0,0); }
    }
    return {};
}

QPixmap renderShapeXml(const QString &path, const AssetManager::RenderOptions &opt)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QXmlStreamReader xml(&f);
    QSize size = opt.size.isValid() ? opt.size : QSize(64, 64);
    QColor solid(0,0,0,0);
    QColor strokeColor(0,0,0,0);
    int strokeWidth = 0;
    int radius = 0;
    bool hasSolid = false;
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement()) continue;
        const QString tag = xml.name().toString();
        if (tag == QStringLiteral("size")) {
            bool okW=false, okH=false;
            const int w = xml.attributes().value(QStringLiteral("android:width")).toString().replace(QStringLiteral("dp"), QString()).toInt(&okW);
            const int h = xml.attributes().value(QStringLiteral("android:height")).toString().replace(QStringLiteral("dp"), QString()).toInt(&okH);
            if (okW && w > 0 && !opt.size.isValid()) size.setWidth(w * 2); // approximate dp->px at xhdpi baseline
            if (okH && h > 0 && !opt.size.isValid()) size.setHeight(h * 2);
        } else if (tag == QStringLiteral("solid")) {
            bool ok=false; QColor c = parseColorValue(xml.attributes().value(QStringLiteral("android:color")).toString(), &ok);
            if (ok) { solid = c; hasSolid = true; }
        } else if (tag == QStringLiteral("stroke")) {
            bool ok=false; QColor c = parseColorValue(xml.attributes().value(QStringLiteral("android:color")).toString(), &ok);
            if (ok) strokeColor = c;
            bool okW=false; int w = xml.attributes().value(QStringLiteral("android:width")).toString().replace(QStringLiteral("dp"), QString()).toInt(&okW);
            if (okW) strokeWidth = std::max(0, w * 2);
        } else if (tag == QStringLiteral("corners")) {
            bool ok=false; int r = xml.attributes().value(QStringLiteral("android:radius")).toString().replace(QStringLiteral("dp"), QString()).toInt(&ok);
            if (ok) radius = std::max(0, r * 2);
        }
    }
    if (!hasSolid && strokeWidth <= 0) {
        // transparent shape still valid
    }
    QPixmap px(size);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, true);
    QRectF rect(0, 0, size.width(), size.height());
    if (strokeWidth > 0) rect.adjust(strokeWidth/2.0, strokeWidth/2.0, -strokeWidth/2.0, -strokeWidth/2.0);
    QPen pen = (strokeWidth > 0) ? QPen(strokeColor, strokeWidth) : Qt::NoPen;
    p.setPen(pen);
    p.setBrush(hasSolid ? QBrush(solid) : Qt::NoBrush);
    if (radius > 0) p.drawRoundedRect(rect, radius, radius);
    else p.drawRect(rect);
    return px;
}

QPixmap renderLayerListXml(const QString &path, const AssetManager::RenderOptions &opt)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QXmlStreamReader xml(&f);
    QSize size = opt.size.isValid() ? opt.size : QSize(64, 64);
    struct Layer { QString drawable; QColor color; int insetL=0,insetT=0,insetR=0,insetB=0; };
    QVector<Layer> layers;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.name() == QStringLiteral("item")) {
            Layer l;
            l.drawable = xml.attributes().value(QStringLiteral("android:drawable")).toString();
            auto readInset = [&](const char *attr, int &v){ bool ok=false; int n = xml.attributes().value(QLatin1String(attr)).toString().replace(QStringLiteral("dp"), QString()).toInt(&ok); if (ok) v = n*2; };
            readInset("android:left", l.insetL); readInset("android:top", l.insetT); readInset("android:right", l.insetR); readInset("android:bottom", l.insetB);
            // child drawable/color
            while (!xml.atEnd()) {
                xml.readNext();
                if (xml.isEndElement() && xml.name() == QStringLiteral("item")) break;
                if (xml.isStartElement()) {
                    const QString tag = xml.name().toString();
                    if (tag == QStringLiteral("color")) {
                        bool ok=false; QColor c = parseColorValue(xml.attributes().value(QStringLiteral("android:color")).toString(), &ok);
                        if (ok) l.color = c;
                    } else if (tag == QStringLiteral("shape")) {
                        // inline shape not fully handled; skip for now
                    } else if (tag == QStringLiteral("bitmap")) {
                        const QString src = xml.attributes().value(QStringLiteral("android:src")).toString();
                        if (!src.isEmpty()) l.drawable = src;
                    }
                }
            }
            layers.push_back(l);
        }
    }
    QPixmap px(size);
    px.fill(Qt::transparent);
    QPainter p(&px);
    for (const Layer &l : layers) {
        QRect r(l.insetL, l.insetT, size.width()-l.insetL-l.insetR, size.height()-l.insetT-l.insetB);
        if (r.width() <= 0 || r.height() <= 0) r = QRect(0,0,size.width(),size.height());
        if (l.color.isValid()) {
            p.fillRect(r, l.color);
        } else if (!l.drawable.isEmpty()) {
            QPixmap child = renderDrawableName(l.drawable, AssetManager::RenderOptions{r.size(),0,opt.enabled,opt.pressed,opt.focused,opt.selected,opt.checked});
            if (!child.isNull()) p.drawPixmap(r, child);
        }
    }
    return px;
}

QPixmap renderInsetXml(const QString &path, const AssetManager::RenderOptions &opt)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QXmlStreamReader xml(&f);
    QSize size = opt.size.isValid() ? opt.size : QSize(64,64);
    QString drawable;
    int l=0,t=0,r=0,b=0;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.name() == QStringLiteral("inset")) {
            drawable = xml.attributes().value(QStringLiteral("android:drawable")).toString();
            auto readInset = [&](const char *attr, int &v){ bool ok=false; QString s = xml.attributes().value(QLatin1String(attr)).toString(); int n = s.replace(QStringLiteral("dp"), QString()).toInt(&ok); if (ok) v = n*2; };
            readInset("android:insetLeft", l); readInset("android:insetTop", t); readInset("android:insetRight", r); readInset("android:insetBottom", b);
        } else if (xml.isStartElement() && drawable.isEmpty()) {
            // child drawable
            if (xml.name() == QStringLiteral("bitmap")) drawable = xml.attributes().value(QStringLiteral("android:src")).toString();
        }
    }
    QPixmap px(size);
    px.fill(Qt::transparent);
    QPainter p(&px);
    QRect rect(l,t,size.width()-l-r,size.height()-t-b);
    if (rect.width() <= 0 || rect.height() <= 0) rect = QRect(0,0,size.width(),size.height());
    QPixmap child = renderDrawableName(drawable, AssetManager::RenderOptions{rect.size(),0,opt.enabled,opt.pressed,opt.focused,opt.selected,opt.checked});
    if (!child.isNull()) p.drawPixmap(rect, child);
    return px;
}

QPixmap renderBitmapXml(const QString &path, const AssetManager::RenderOptions &opt)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QXmlStreamReader xml(&f);
    QString src;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.name() == QStringLiteral("bitmap")) {
            src = xml.attributes().value(QStringLiteral("android:src")).toString();
            break;
        }
    }
    return renderDrawableName(src, opt);
}

QPixmap renderSelectorXml(const QString &path, const AssetManager::RenderOptions &opt)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QXmlStreamReader xml(&f);
    struct StateReq { bool specified=false; bool value=false; };
    struct Item { StateReq pressed,focused,selected,checked,enabled; QString drawable; QColor color; };
    QVector<Item> items;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.name() == QStringLiteral("item")) {
            Item it;
            const auto attrs = xml.attributes();
            auto setReq = [&](const char *k, StateReq &r) {
                if (attrs.hasAttribute(QLatin1String(k))) {
                    r.specified = true;
                    r.value = attrs.value(QLatin1String(k)).toString() == QStringLiteral("true");
                }
            };
            setReq("android:state_pressed", it.pressed);
            setReq("android:state_focused", it.focused);
            setReq("android:state_selected", it.selected);
            setReq("android:state_checked", it.checked);
            setReq("android:state_enabled", it.enabled);
            it.drawable = attrs.value(QStringLiteral("android:drawable")).toString();
            bool ok=false; QColor c = parseColorValue(attrs.value(QStringLiteral("android:color")).toString(), &ok);
            if (ok) it.color = c;
            // child shape/color/bitmap
            while (!xml.atEnd()) {
                xml.readNext();
                if (xml.isEndElement() && xml.name() == QStringLiteral("item")) break;
                if (xml.isStartElement()) {
                    if (xml.name() == QStringLiteral("color")) {
                        bool ok2=false; QColor c2=parseColorValue(xml.attributes().value(QStringLiteral("android:color")).toString(), &ok2); if (ok2) it.color=c2;
                    } else if (xml.name() == QStringLiteral("bitmap") && it.drawable.isEmpty()) {
                        it.drawable = xml.attributes().value(QStringLiteral("android:src")).toString();
                    } else if (xml.name() == QStringLiteral("shape") && it.drawable.isEmpty()) {
                        // inline shape: not fully rendered in this pass; documented limitation
                    }
                }
            }
            items.push_back(it);
        }
    }
    auto matches = [&](const Item &it) {
        auto m = [&](const StateReq &r, bool actual) { return !r.specified || r.value == actual; };
        return m(it.enabled,opt.enabled) && m(it.pressed,opt.pressed) && m(it.focused,opt.focused)
            && m(it.selected,opt.selected) && m(it.checked,opt.checked);
    };
    for (const Item &it : items) {
        if (!matches(it)) continue;
        if (it.color.isValid()) {
            QSize s = opt.size.isValid() ? opt.size : QSize(1,1);
            QPixmap px(s); px.fill(it.color); return px;
        }
        if (!it.drawable.isEmpty()) return renderDrawableName(it.drawable, opt);
    }
    return {};
}

QPixmap renderXmlDrawable(const AssetManager::ResolveResult &res, const AssetManager::RenderOptions &opt)
{
    switch (res.kind) {
    case AssetManager::ResourceKind::ShapeXml: return renderShapeXml(res.resolvedPath, opt);
    case AssetManager::ResourceKind::LayerListXml: return renderLayerListXml(res.resolvedPath, opt);
    case AssetManager::ResourceKind::InsetXml: return renderInsetXml(res.resolvedPath, opt);
    case AssetManager::ResourceKind::BitmapXml: return renderBitmapXml(res.resolvedPath, opt);
    case AssetManager::ResourceKind::SelectorXml: return renderSelectorXml(res.resolvedPath, opt);
    case AssetManager::ResourceKind::VectorXml:
    case AssetManager::ResourceKind::RippleXml:
    case AssetManager::ResourceKind::AnimatedXml:
    case AssetManager::ResourceKind::OtherXml:
    default:
        return {};
    }
}

} // namespace

QString AssetManager::resourceRoot()
{
#ifdef SONY_MUSIC_RES_DIR
    const QString configured = QString::fromUtf8(SONY_MUSIC_RES_DIR);
    if (QDir(configured).exists()) {
        return configured;
    }
#endif
    // Fallback untuk layout repo AppsPort: desktop/build/... -> ../../SonyMusic/res
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString appsPortRes = QDir::cleanPath(appDir + QStringLiteral("/../../SonyMusic/res"));
    if (QDir(appsPortRes).exists()) {
        return appsPortRes;
    }
    return QDir::cleanPath(appDir + QStringLiteral("/../../res"));
}

AssetManager::DeviceConfig AssetManager::defaultDeviceConfig()
{
    DeviceConfig c;
    c.densityDpi = 320;      // xhdpi baseline per ADR-003
    c.smallestWidthDp = 360; // 720 / 2
    c.orientation = QStringLiteral("port");
    c.uiModeNight = QStringLiteral("notnight"); // Light default per UIUtils/PROJECT_STATUS
    c.layoutDir = QStringLiteral("ltr");
    c.apiLevel = 30;
    return c;
}

void AssetManager::setDeviceConfig(const DeviceConfig &config)
{
    QMutexLocker lock(&gMutex);
    gConfig = config;
    gIndex.resolveCache.clear();
    gIndex.pixmapCache.clear();
}

AssetManager::DeviceConfig AssetManager::deviceConfig()
{
    QMutexLocker lock(&gMutex);
    return gConfig;
}

AssetManager::ResolveResult AssetManager::resolve(const QString &name, const QString &type)
{
    return resolve(name, type, DeviceConfig{});
}

AssetManager::ResolveResult AssetManager::resolve(const QString &name, const QString &type,
                                                  const DeviceConfig &config)
{
    QMutexLocker lock(&gMutex);
    // Default-constructed DeviceConfig() == header default; treat as "use active config".
    const DeviceConfig headerDefault;
    const bool isHeaderDefault = (config.densityDpi == headerDefault.densityDpi
                                  && config.smallestWidthDp == headerDefault.smallestWidthDp
                                  && config.orientation == headerDefault.orientation
                                  && config.uiModeNight == headerDefault.uiModeNight
                                  && config.layoutDir == headerDefault.layoutDir
                                  && config.apiLevel == headerDefault.apiLevel);
    const DeviceConfig &useCfg = isHeaderDefault ? gConfig : config;
    const QString cacheKey = useCfg.orientation + "|" + useCfg.uiModeNight + "|" + useCfg.layoutDir
        + "|" + QString::number(useCfg.densityDpi) + "|" + QString::number(useCfg.smallestWidthDp)
        + "|" + QString::number(useCfg.apiLevel) + "|" + type + "|" + name;
    auto it = gIndex.resolveCache.find(cacheKey);
    if (it != gIndex.resolveCache.end()) return it.value();
    ResolveResult r = resolveLocked(name, type, useCfg);
    gIndex.resolveCache.insert(cacheKey, r);
    return r;
}

QString AssetManager::findDrawable(const QString &name)
{
    if (name.isEmpty()) return {};
    const ResolveResult r = resolve(name, QStringLiteral("drawable"), deviceConfig());
    if (!r.ok()) return {};
    // Backward compat: callers use path for QPixmap/stylesheet url(). Prefer
    // raster/nine-patch; if resolved to XML, try to find a raster candidate.
    if (r.kind == ResourceKind::RasterImage || r.kind == ResourceKind::NinePatch)
        return r.resolvedPath;
    // Try raster fallback for same name.
    QMutexLocker lock(&gMutex);
    ensureIndexLocked();
    const QString base = nameWithoutExt(normalizeName(name));
    QVector<Candidate> candidates = gIndex.byKey.value(keyFor(QStringLiteral("drawable"), base));
    if (candidates.isEmpty()) candidates = gIndex.byKey.value(keyFor(QStringLiteral("mipmap"), base));
    QVector<Candidate> raster;
    for (const Candidate &c : candidates) {
        if (c.kind == ResourceKind::RasterImage || c.kind == ResourceKind::NinePatch) {
            QStringList why;
            if (configMatches(c.q, gConfig, &why)) raster.push_back(c);
        }
    }
    if (!raster.isEmpty()) {
        std::sort(raster.begin(), raster.end(), [&](const Candidate &a, const Candidate &b) { return betterCandidate(a, b, gConfig); });
        return raster.first().path;
    }
    return r.resolvedPath;
}

QPixmap AssetManager::pixmap(const QString &name)
{
    return pixmapFor(name, RenderOptions{}, nullptr);
}

QPixmap AssetManager::pixmapFor(const QString &name, const RenderOptions &options)
{
    return pixmapFor(name, options, nullptr);
}

QPixmap AssetManager::pixmapFor(const QString &name)
{
    return pixmapFor(name, RenderOptions{}, nullptr);
}

QPixmap AssetManager::pixmapFor(const QString &name, const RenderOptions &options, ResolveResult *result)
{
    const ResolveResult r = resolve(name, QStringLiteral("drawable"), deviceConfig());
    if (result) *result = r;
    if (!r.ok()) return {};

    // Cache key includes render options that affect output.
    const QString cacheKey = r.resolvedPath + "|" + QString::number(options.size.width()) + "x"
        + QString::number(options.size.height()) + "|" + QString::number(options.enabled)
        + QString::number(options.pressed) + QString::number(options.focused)
        + QString::number(options.selected) + QString::number(options.checked);
    {
        QMutexLocker lock(&gMutex);
        auto it = gIndex.pixmapCache.find(cacheKey);
        if (it != gIndex.pixmapCache.end()) return it.value();
    }

    QPixmap px;
    if (r.kind == ResourceKind::RasterImage || r.kind == ResourceKind::NinePatch) {
        px = loadRasterPixmap(r.resolvedPath, r, options);
    } else if (r.resolvedPath.endsWith(QStringLiteral(".xml"))) {
        px = renderXmlDrawable(r, options);
        // Fallback: unsupported/unrenderable XML -> try raster candidate with same name.
        if (px.isNull()) {
            QMutexLocker lock(&gMutex);
            ensureIndexLocked();
            const QString base = nameWithoutExt(normalizeName(name));
            QVector<Candidate> candidates = gIndex.byKey.value(keyFor(QStringLiteral("drawable"), base));
            if (candidates.isEmpty()) candidates = gIndex.byKey.value(keyFor(QStringLiteral("mipmap"), base));
            QVector<Candidate> raster;
            for (const Candidate &c : candidates) {
                if ((c.kind == ResourceKind::RasterImage || c.kind == ResourceKind::NinePatch)) {
                    QStringList why;
                    if (configMatches(c.q, gConfig, &why)) raster.push_back(c);
                }
            }
            if (!raster.isEmpty()) {
                std::sort(raster.begin(), raster.end(), [&](const Candidate &a, const Candidate &b) { return betterCandidate(a, b, gConfig); });
                const Candidate &best = raster.first();
                ResolveResult rr = r;
                rr.resolvedPath = best.path;
                rr.qualifierDir = best.dirName;
                rr.kind = best.kind;
                rr.isNodpi = best.q.nodpi;
                rr.sourceDensityDpi = densityBucketDpi(best.q);
                rr.apkZipEntry = apkZipEntryFor(gIndex.root, best.path);
                rr.sha256 = sha256OfFile(best.path);
                rr.diagnostics.push_back(QStringLiteral("fallback_xml_to_raster"));
                if (result) *result = rr;
                px = loadRasterPixmap(rr.resolvedPath, rr, options);
            }
        }
    } else {
        px = loadRasterPixmap(r.resolvedPath, r, options);
    }

    if (!px.isNull()) {
        QMutexLocker lock(&gMutex);
        gIndex.pixmapCache.insert(cacheKey, px);
    }
    return px;
}

QIcon AssetManager::icon(const QString &name, ResolveResult *result)
{
    const ResolveResult r = resolve(name, QStringLiteral("drawable"), deviceConfig());
    if (result) *result = r;
    if (!r.ok()) return {};

    if (r.kind == ResourceKind::SelectorXml) {
        QIcon icon;
        auto addState = [&](QIcon::Mode mode, QIcon::State state, bool enabled, bool pressed, bool focused, bool selected, bool checked) {
            RenderOptions opt;
            opt.enabled = enabled; opt.pressed = pressed; opt.focused = focused; opt.selected = selected; opt.checked = checked;
            QPixmap px = renderSelectorXml(r.resolvedPath, opt);
            if (!px.isNull()) icon.addPixmap(px, mode, state);
        };
        addState(QIcon::Normal, QIcon::Off, true, false, false, false, false);
        addState(QIcon::Active, QIcon::Off, true, true, false, false, false);
        addState(QIcon::Selected, QIcon::Off, true, false, false, true, false);
        addState(QIcon::Disabled, QIcon::Off, false, false, false, false, false);
        addState(QIcon::Normal, QIcon::On, true, false, false, false, true);
        addState(QIcon::Selected, QIcon::On, true, false, false, true, true);
        if (!icon.isNull()) return icon;
    }

    const QPixmap px = pixmapFor(name, RenderOptions{}, nullptr);
    if (px.isNull()) return {};
    return QIcon(px);
}

QColor AssetManager::color(const QString &name, ResolveResult *result)
{
    ResolveResult r = resolve(name, QStringLiteral("color"), deviceConfig());
    if (!r.ok()) {
        // fallback to drawable if caller asked in wrong type
        r = resolve(name, QStringLiteral("drawable"), deviceConfig());
    }
    if (result) *result = r;
    if (!r.ok()) return {};

    if (r.kind == ResourceKind::SelectorXml || r.resolvedPath.endsWith(QStringLiteral(".xml"))) {
        QFile f(r.resolvedPath);
        if (f.open(QIODevice::ReadOnly)) {
            QXmlStreamReader xml(&f);
            // For color selector, return default item color.
            RenderOptions opt;
            QPixmap px = renderSelectorXml(r.resolvedPath, opt);
            if (!px.isNull()) return px.toImage().pixelColor(0, 0);
            // direct <color>?
            f.seek(0);
            QXmlStreamReader xml2(&f);
            while (!xml2.atEnd()) {
                xml2.readNext();
                if (xml2.isStartElement() && xml2.name() == QStringLiteral("color")) {
                    bool ok=false; QColor c = parseColorValue(xml2.attributes().value(QStringLiteral("android:color")).toString(), &ok);
                    if (ok) return c;
                }
            }
        }
    }
    return {};
}

QString AssetManager::kindName(ResourceKind kind)
{
    switch (kind) {
    case ResourceKind::RasterImage: return QStringLiteral("raster");
    case ResourceKind::NinePatch: return QStringLiteral("nine-patch");
    case ResourceKind::VectorXml: return QStringLiteral("vector-xml");
    case ResourceKind::ShapeXml: return QStringLiteral("shape-xml");
    case ResourceKind::SelectorXml: return QStringLiteral("selector-xml");
    case ResourceKind::LayerListXml: return QStringLiteral("layer-list-xml");
    case ResourceKind::InsetXml: return QStringLiteral("inset-xml");
    case ResourceKind::BitmapXml: return QStringLiteral("bitmap-xml");
    case ResourceKind::RippleXml: return QStringLiteral("ripple-xml");
    case ResourceKind::AnimatedXml: return QStringLiteral("animated-xml");
    case ResourceKind::OtherXml: return QStringLiteral("other-xml");
    case ResourceKind::Missing: return QStringLiteral("missing");
    case ResourceKind::Unknown: default: return QStringLiteral("unknown");
    }
}

bool AssetManager::isSupported(ResourceKind kind)
{
    switch (kind) {
    case ResourceKind::RasterImage:
    case ResourceKind::NinePatch:
    case ResourceKind::ShapeXml:
    case ResourceKind::LayerListXml:
    case ResourceKind::InsetXml:
    case ResourceKind::BitmapXml:
    case ResourceKind::SelectorXml:
        return true;
    case ResourceKind::VectorXml:
    case ResourceKind::RippleXml:
    case ResourceKind::AnimatedXml:
    case ResourceKind::OtherXml:
    case ResourceKind::Missing:
    case ResourceKind::Unknown:
    default:
        return false;
    }
}
