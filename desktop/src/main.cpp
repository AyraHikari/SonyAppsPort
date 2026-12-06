#include <QApplication>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QIcon>
#include <QLockFile>
#include <QPalette>
#include <QSettings>
#include <QSize>
#include <QtGlobal>
#include "ui/shell/MainWindow.h"
#include "ui/common/SonyTheme.h"
#include "assets/AssetManager.h"

namespace {
QIcon loadSonyAppIcon()
{
    // Multi-size app icon dari mipmap Sony nyata (ADR-003/ADR-007). Ukuran
    // diverifikasi: hdpi=72, xhdpi=96, xxhdpi=144, xxxhdpi=192.
    QIcon icon;
    const QString resDir = QStringLiteral(SONY_MUSIC_RES_DIR);
    const struct {
        const char *dir;
        int size;
    } mipmaps[] = {
        {"mipmap-hdpi", 72},
        {"mipmap-xhdpi", 96},
        {"mipmap-xxhdpi", 144},
        {"mipmap-xxxhdpi", 192},
    };
    for (const auto &m : mipmaps) {
        const QString path = resDir + QStringLiteral("/") + QString::fromLatin1(m.dir)
            + QStringLiteral("/music_app_icon.png");
        if (QFile::exists(path)) {
            icon.addFile(path, QSize(m.size, m.size));
        }
    }
    // Pastikan ada pixmap konkret (fallback proven) agar titlebar/KDE selalu punya icon.
    const QPixmap px = AssetManager::pixmap(QStringLiteral("music_app_icon.png"));
    if (!px.isNull()) {
        icon.addPixmap(px);
    }
    if (icon.isNull()) {
        icon = QIcon::fromTheme(QStringLiteral("com.sonyericsson.music"));
    }
    return icon;
}
} // namespace

// Entry point target: aplikasi desktop Linux native dengan viewport mobile tetap.
// Referensi: com.sonyericsson.music.MusicActivity (launcher).
int main(int argc, char *argv[])
{
    // Presentasi jendela dipsesuaikan permintaan pengguna: 45% dari 720x1280.
    // Ini HANYA skala tampilan; viewport logis/widget tetap 720x1280 (9:16)
    // seperti ADR-003. Skrip bukti menimpa ini dengan QT_SCALE_FACTOR=1 agar
    // koordinat klik 720x1280 tetap reproducible.
    if (!qEnvironmentVariableIsSet("QT_SCALE_FACTOR")) {
        const QByteArray scale = qgetenv("SONY_MUSIC_WINDOW_SCALE");
        qputenv("QT_SCALE_FACTOR", scale.isEmpty() ? "0.45" : scale);
    }

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Sony Music"));
    app.setApplicationDisplayName(QStringLiteral("Music"));
    app.setOrganizationName(QStringLiteral("SonyEricsson"));
    app.setDesktopFileName(QStringLiteral("com.sonyericsson.music")); // Wayland app_id / icon

    // Single instance (B): jangan buka instance baru saat instance aktif.
    QLockFile instanceLock(QDir::temp().filePath(QStringLiteral("sony-music-desktop.lock")));
    instanceLock.setStaleLockTime(10000);
    if (!instanceLock.tryLock(100)) {
        return 0;
    }
    const QIcon appIcon = loadSonyAppIcon();
    if (!appIcon.isNull()) {
        app.setWindowIcon(appIcon);
    } else {
        app.setWindowIcon(QIcon::fromTheme(QStringLiteral("com.sonyericsson.music")));
    }

    // Font Android dari APK (DroidSans.ttf / Roboto) dipakai untuk seluruh
    // widget; ukuran body 14sp = 28px pada viewport 720x1280 (ADR-006).
    sony::installApplicationFont();
    app.setFont(sony::font(sony::kTextBodySp));

    // APK wiring: UIUtils.isUseDarkTheme() baca KEY_PREF_THEME (default light).
    // ThemeColor.themeSwitch memilih token light/dark. (UIUtils.java:240, ThemeColor.java)
    QSettings themeSettings;
    sony::setDarkTheme(themeSettings.value(QStringLiteral("theme/dark"), false).toBool());
    const bool dark = sony::isDarkTheme();
    QPalette pal;
    pal.setColor(QPalette::Window, dark ? sony::windowBackgroundDark() : sony::windowBackgroundLight());
    pal.setColor(QPalette::WindowText, dark ? sony::primaryTextDark() : sony::primaryTextLight());
    pal.setColor(QPalette::Base, dark ? sony::windowBackgroundDark() : sony::windowBackgroundLight());
    pal.setColor(QPalette::AlternateBase, dark ? sony::windowBackgroundDark() : sony::windowBackgroundLight());
    pal.setColor(QPalette::Text, dark ? sony::primaryTextDark() : sony::primaryTextLight());
    pal.setColor(QPalette::Button, dark ? sony::materialPrimaryDark() : sony::materialPrimaryLight());
    pal.setColor(QPalette::ButtonText, dark ? sony::primaryTextDark() : sony::primaryTextLight());
    pal.setColor(QPalette::Highlight, sony::activeMaterialAccent());
    pal.setColor(QPalette::HighlightedText, sony::white100());
    app.setPalette(pal);

    MainWindow window;
    window.show();
    return app.exec();
}
