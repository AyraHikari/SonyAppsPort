#pragma once

#include <QColor>
#include <QIcon>
#include <QImage>
#include <QPixmap>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QVariantMap>

// AssetManager — wiring aset APK Sony (res/) -> Qt
//
// Sumber: hasil dekompilasi APK read-only (ADR-003). Tidak ada salin aset ke bundle.
// Acuan: ADR-008 BAG-1..BAG-9 (lihat desktop/src/assets/README.md).
//
// Tanggung jawab:
// - Resolve resource Android (drawable/mipmap/color) berdasarkan nama + DeviceConfig.
// - Render raster/XML sederhana (vector/shape/selector/layer-list/inset/bitmap/ripple, dll).
// - Pertahankan API lama untuk kompatibilitas: resourceRoot/findDrawable/pixmap.
//
// Batasan:
// - Jangan ubah perilaku resolve tanpa bukti APK + konfirmasi.
// - Jangan memperlakukan ini sebagai salinan aset berlisensi untuk distribusi.
class AssetManager
{
public:
    enum class ResourceKind {
        Unknown,
        RasterImage,   // png/jpg/jpeg/webp
        NinePatch,     // .9.png
        VectorXml,     // <vector>
        ShapeXml,      // <shape>
        SelectorXml,   // <selector> / color selector
        LayerListXml,  // <layer-list>
        InsetXml,      // <inset>
        BitmapXml,     // <bitmap>
        RippleXml,     // <ripple>
        AnimatedXml,   // animation-list/animated-vector/animated-selector/objectAnimator
        OtherXml,
        Missing
    };

    struct DeviceConfig {
        int densityDpi = 320;      // xhdpi baseline (ADR-003, 720x1280 @2x)
        int smallestWidthDp = 360; // 720dp / density 2.0
        QString orientation;       // "port" / "land" / empty=any
        QString uiModeNight;       // "night" / "notnight" / empty=any
        QString layoutDir;         // "ldrtl" / "ltr" / empty=any
        int apiLevel = 30;         // default modern; qualifier vN dibandingkan <= apiLevel
    };

    struct ResolveResult {
        QString name;
        QString type;              // drawable/mipmap/color
        QString resolvedPath;      // path absolut di res/ dekompilasi, kosong jika missing
        QString qualifierDir;      // nama direktori resource terpilih, mis. drawable-xhdpi
        QString apkZipEntry;       // res/... jika dapat dipetakan ke APK
        QString sha256;
        ResourceKind kind = ResourceKind::Unknown;
        bool isNodpi = false;
        int sourceDensityDpi = 0;  // 0 jika tidak diketahui/nodpi
        QStringList diagnostics;
        bool ok() const { return !resolvedPath.isEmpty(); }
    };

    struct RenderOptions {
        QSize size;                // ukuran target; kosong = ukuran natural
        int state = 0;             // Qt state flag bitmask (QIcon::Off/On etc) untuk selector
        bool enabled = true;
        bool pressed = false;
        bool focused = false;
        bool selected = false;
        bool checked = false;
        bool applyDensityScale = false; // jika true, skala density bucket -> device dpi (nodpi tetap 1:1)
    };

    static QString resourceRoot();
    static DeviceConfig defaultDeviceConfig();
    static void setDeviceConfig(const DeviceConfig &config);
    static DeviceConfig deviceConfig();

    // Resolusi resource Android berdasarkan nama dan tipe.
    static ResolveResult resolve(const QString &name, const QString &type,
                                 const DeviceConfig &config);
    static ResolveResult resolve(const QString &name, const QString &type = QStringLiteral("drawable"));

    // Kompatibilitas API lama: mencari path drawable/mipmap raster/XML.
    static QString findDrawable(const QString &name);
    // Kompatibilitas API lama: memuat pixmap raster; XML sederhana dirender bila didukung.
    static QPixmap pixmap(const QString &name);

    // API baru: muat ikon/pixmap dengan opsi render dan diagnostik.
    static QPixmap pixmapFor(const QString &name, const RenderOptions &options,
                             ResolveResult *result);
    static QPixmap pixmapFor(const QString &name, const RenderOptions &options);
    static QPixmap pixmapFor(const QString &name);
    static QIcon icon(const QString &name, ResolveResult *result = nullptr);
    static QColor color(const QString &name, ResolveResult *result = nullptr);

    static QString kindName(ResourceKind kind);
    static bool isSupported(ResourceKind kind);
};
