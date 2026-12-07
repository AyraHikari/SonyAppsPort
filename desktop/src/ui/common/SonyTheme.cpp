#include "SonyTheme.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QDebug>
#include <QFontDatabase>
#include <QtGlobal>

namespace {

QString g_family;

QStringList candidatePaths()
{
    QStringList paths;
    const QByteArray override = qgetenv("SONY_MUSIC_FONT");
    if (!override.isEmpty()) {
        paths.append(QString::fromUtf8(override.constData()));
    }
    // Font Android yang diminta pengguna. fc-query melaporkan family "Roboto",
    // tetapi berkasnya memang bernama DroidSans.ttf (lihat ADR-006).
    paths.append(QDir::homePath() + QStringLiteral("/.local/share/fonts/d/DroidSans.ttf"));
    paths.append(QStringLiteral("/usr/share/fonts/truetype/droid/DroidSans.ttf"));
    return paths;
}

} // namespace

void sony::installApplicationFont()
{
    if (!g_family.isEmpty()) {
        return;
    }

    const QStringList installed = QFontDatabase::families();
    for (const QString &path : candidatePaths()) {
        if (!QFile::exists(path)) {
            continue;
        }
        const int id = QFontDatabase::addApplicationFont(path);
        if (id < 0) {
            continue;
        }
        const QStringList families = QFontDatabase::applicationFontFamilies(id);
        if (!families.isEmpty()) {
            g_family = families.first();
            if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
                qDebug().noquote() << QStringLiteral("FONT_FAMILY=%1 FILE=%2")
                                          .arg(g_family, path);
            }
            return;
        }
    }

    const QStringList fallback = {
        QStringLiteral("Droid Sans"),
        QStringLiteral("Roboto"),
        QStringLiteral("sans-serif")
    };
    for (const QString &family : fallback) {
        if (installed.contains(family, Qt::CaseInsensitive)) {
            g_family = family;
            return;
        }
    }
    g_family = QStringLiteral("sans-serif");
}

QString sony::fontFamily()
{
    if (g_family.isEmpty()) {
        installApplicationFont();
    }
    return g_family;
}

QString sony::formatDuration(int seconds)
{
    // APK StringUtils.formatDuration(int): seconds input, %02d:%02d or %02d:%02d:%02d.
    if (seconds <= 0) {
        seconds = 0;
    }
    if (seconds >= 360000) {
        seconds = 0;
    }
    const int h = seconds / 3600;
    const int m = (seconds / 60) % 60;
    const int s = seconds % 60;
    if (h > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(h, 2, 10, QLatin1Char('0'))
            .arg(m, 2, 10, QLatin1Char('0'))
            .arg(s, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2")
        .arg(m, 2, 10, QLatin1Char('0'))
        .arg(s, 2, 10, QLatin1Char('0'));
}

QFont sony::font(int sp, QFont::Weight weight)
{
    QFont result(fontFamily());
    result.setPixelSize(sp * kPxPerSp);
    result.setWeight(weight);
    return result;
}

QColor sony::materialAccentLight()
{
    // APK: res/values/colors.xml:98 light_theme_material_accent_color
    return QColor(QStringLiteral("#ff651fff"));
}

QColor sony::materialAccentDark()
{
    // APK: res/values/colors.xml:46 dark_theme_material_accent_color
    return QColor(QStringLiteral("#ffb389ff"));
}

namespace {
bool g_darkTheme = false; // APK default: pref_theme_value_light (UIUtils.java:240)
} // namespace

bool sony::isDarkTheme()
{
    return g_darkTheme;
}

void sony::setDarkTheme(bool dark)
{
    g_darkTheme = dark;
}

QColor sony::themeSwitch(const QColor &light, const QColor &dark)
{
    // APK: ThemeColor.themeSwitch(context, lightRes, darkRes)
    return g_darkTheme ? dark : light;
}

QColor sony::materialAccentForPalette(const QPalette &pal)
{
    // APK light/dark accent split; pilih berdasarkan tone window saat ini.
    return pal.color(QPalette::Window).lightness() < 128 ? materialAccentDark()
                                                         : materialAccentLight();
}

QColor sony::windowBackgroundLight()
{
    return QColor(QStringLiteral("#ffefefef")); // colors.xml:94 light_theme_default_window_background_color
}

QColor sony::windowBackgroundDark()
{
    return QColor(QStringLiteral("#ff1c1c1c")); // colors.xml:42 dark_theme_default_window_background_color
}

QColor sony::materialPrimaryLight()
{
    return QColor(QStringLiteral("#fffcfcfc")); // colors.xml:102 light_theme_material_primary_color
}

QColor sony::materialPrimaryLight2()
{
    return QColor(QStringLiteral("#fffafafa")); // colors.xml:104 light_theme_material_primary_color_light
}

QColor sony::materialPrimaryDark()
{
    return QColor(QStringLiteral("#ff212121")); // colors.xml:50 dark_theme_material_primary_color
}

QColor sony::materialPrimaryDark2()
{
    return QColor(QStringLiteral("#ff282828")); // colors.xml:52 dark_theme_material_primary_color_light
}

QColor sony::lightThemeStatusBarColor()
{
    // APK: res/values/colors.xml:118 light_theme_status_bar_color
    // -> colors.xml:103 light_theme_material_primary_color_dark = #fffcfcfc
    return QColor(QStringLiteral("#fffcfcfc"));
}

QColor sony::darkThemeStatusBarColor()
{
    // APK: res/values/colors.xml:66 dark_theme_status_bar_color
    // -> colors.xml:51 dark_theme_material_primary_color_dark = #ff212121
    return QColor(QStringLiteral("#ff212121"));
}

QColor sony::primaryTextLight()
{
    return QColor(QStringLiteral("#de000000")); // colors.xml:18 black_87_pct / :105 primary_text
}

QColor sony::secondaryTextLight()
{
    return QColor(QStringLiteral("#8a000000")); // colors.xml:17 black_54_pct / :109 secondary_text
}

QColor sony::primaryTextDark()
{
    return QColor(QStringLiteral("#ffffffff")); // colors.xml:53 dark_theme_material_primary_text_color -> white_100_pct
}

QColor sony::secondaryTextDark()
{
    return QColor(QStringLiteral("#b3ffffff")); // colors.xml:57 dark_theme_material_secondary_text_color -> white_70_pct
}

QColor sony::drawerOverlayLight()
{
    return QColor(QStringLiteral("#defcfcfc")); // colors.xml:114 light_theme_navigation_drawer_overlay
}

QColor sony::drawerSelectedLight()
{
    return QColor(QStringLiteral("#33000000")); // colors.xml:116 light_theme_navigation_drawer_selected_background
}

QColor sony::drawerPressedLight()
{
    return QColor(QStringLiteral("#4d000000")); // colors.xml:115 light_theme_navigation_drawer_pressed_background
}

QColor sony::drawerOverlayDark()
{
    return QColor(QStringLiteral("#de212121")); // colors.xml:62 dark_theme_navigation_drawer_overlay
}

QColor sony::drawerSelectedDark()
{
    return QColor(QStringLiteral("#33ffffff")); // colors.xml:64 dark_theme_navigation_drawer_selected_background
}

QColor sony::drawerPressedDark()
{
    return QColor(QStringLiteral("#4dffffff")); // colors.xml:63 dark_theme_navigation_drawer_pressed_background
}

QColor sony::listDividerLight()
{
    return QColor(QStringLiteral("#ffd1d1d1")); // colors.xml:96 light_theme_list_divider_color
}

QColor sony::listDividerDark()
{
    return QColor(QStringLiteral("#ff494949")); // colors.xml:44 dark_theme_list_divider_color
}

QColor sony::transparent()
{
    return QColor(QStringLiteral("#00000000"));
}

QColor sony::white100()
{
    return QColor(QStringLiteral("#ffffffff")); // colors.xml:170 white_100_pct
}

QColor sony::white87Pct()
{
    return QColor(QStringLiteral("#deffffff")); // styles.xml:1584 PlayerViewText2
}

QColor sony::white12Pct()
{
    return QColor(QStringLiteral("#1fffffff")); // colors.xml:171 white_12_pct
}

QColor sony::white50Pct()
{
    return QColor(QStringLiteral("#80ffffff")); // colors.xml:173 white_50_pct
}

QColor sony::white30Pct()
{
    return QColor(QStringLiteral("#4dffffff")); // colors.xml:172 white_30_pct
}

QColor sony::white70Pct()
{
    return QColor(QStringLiteral("#b3ffffff")); // colors.xml:174 white_70_pct
}

QColor sony::black100Pct()
{
    return QColor(QStringLiteral("#ff000000")); // colors.xml:13 black_100_pct
}

QColor sony::black87Pct()
{
    return QColor(QStringLiteral("#de000000")); // colors.xml:18 black_87_pct
}

QColor sony::black54Pct()
{
    return QColor(QStringLiteral("#8a000000")); // colors.xml:17 black_54_pct
}

QColor sony::black38Pct()
{
    return QColor(QStringLiteral("#61000000")); // colors.xml:16 black_38_pct
}

QColor sony::black26Pct()
{
    return QColor(QStringLiteral("#42000000")); // colors.xml:15 black_26_pct
}

QColor sony::black12Pct()
{
    return QColor(QStringLiteral("#1f000000")); // colors.xml:14 black_12_pct
}

QColor sony::cardItemFocusColor()
{
    return QColor(QStringLiteral("#30ffffff")); // colors.xml:28 carditem_focus_color
}

QColor sony::headerImageFilter()
{
    return QColor(QStringLiteral("#20000000")); // colors.xml:87 header_image_filter
}

QColor sony::headerImageTop()
{
    return QColor(QStringLiteral("#30000000")); // colors.xml:41/93 dark/light_header_image_top
}

QColor sony::googleDriveCardBackground()
{
    return QColor(QStringLiteral("#ff00acc1")); // colors.xml:86 google_drive_card_background
}

QColor sony::pressedColor()
{
    return QColor(QStringLiteral("#4d808080")); // colors.xml:146 pressed
}

QColor sony::movingBackgroundLight()
{
    return QColor(QStringLiteral("#ffe1e1e1")); // colors.xml:113 light_theme_moving_background
}

QColor sony::movingBackgroundDark()
{
    return QColor(QStringLiteral("#ff1e1e1e")); // colors.xml:61 dark_theme_moving_background
}

QColor sony::miniPlayerBgLight()
{
    return QColor(QStringLiteral("#fffcfcfc")); // colors.xml:111 light_theme_mini_player_bg -> material_primary
}

QColor sony::miniPlayerBgDark()
{
    return QColor(QStringLiteral("#ff212121")); // colors.xml:59 dark_theme_mini_player_bg -> material_primary
}

QColor sony::miniPlayerProgressBgLight()
{
    return QColor(QStringLiteral("#26000000")); // colors.xml:112 light_theme_mini_player_progress_bg
}

QColor sony::miniPlayerProgressBgDark()
{
    return QColor(QStringLiteral("#26ffffff")); // colors.xml:60 dark_theme_mini_player_progress_bg
}

QColor sony::overscrollLight()
{
    return QColor(QStringLiteral("#1f000000")); // colors.xml:117 light_theme_overscroll_color
}

QColor sony::overscrollDark()
{
    return QColor(QStringLiteral("#1f888888")); // colors.xml:65 dark_theme_overscroll_color
}

QColor sony::listHeadingsLight()
{
    return QColor(QStringLiteral("#ff673ab7")); // colors.xml:97 light_theme_list_headings_color
}

QColor sony::listHeadingsDark()
{
    return QColor(QStringLiteral("#ff7e57c2")); // colors.xml:45 dark_theme_list_headings_color
}

QColor sony::iconColorLight()
{
    return QColor(QStringLiteral("#8a000000")); // colors.xml:95 light_theme_icon_color -> black_54_pct
}

QColor sony::iconColorDark()
{
    return QColor(QStringLiteral("#b3ffffff")); // colors.xml:43 dark_theme_icon_color -> white_70_pct
}

QColor sony::foregroundLight()
{
    return QColor(QStringLiteral("#ff000000")); // colors.xml:85 foreground_material_light -> black
}

QColor sony::foregroundDark()
{
    return QColor(QStringLiteral("#ffffffff")); // colors.xml:84 foreground_material_dark -> white
}

QColor sony::controlNormalLight()
{
    return QColor(QStringLiteral("#de000000")); // colors.xml:101 light_theme_material_control_normal_color -> black_87_pct
}

QColor sony::controlNormalDark()
{
    return QColor(QStringLiteral("#ffffffff")); // colors.xml:49 dark_theme_material_control_normal_color -> white_100_pct
}

QColor sony::controlActivatedLight()
{
    return QColor(QStringLiteral("#ff651fff")); // colors.xml:99 light_theme_material_control_activated_color -> accent
}

QColor sony::controlActivatedDark()
{
    return QColor(QStringLiteral("#ffb389ff")); // colors.xml:47 dark_theme_material_control_activated_color -> accent
}

QColor sony::primaryTextDisabledOnlyLight()
{
    return QColor(QStringLiteral("#42000000")); // colors.xml:106 -> black_26_pct
}

QColor sony::primaryTextDisabledOnlyDark()
{
    return QColor(QStringLiteral("#4dffffff")); // colors.xml:54 -> white_30_pct
}

QColor sony::primaryTextInverseLight()
{
    return QColor(QStringLiteral("#ffffffff")); // colors.xml:107 -> white_100_pct
}

QColor sony::primaryTextInverseDark()
{
    return QColor(QStringLiteral("#de000000")); // colors.xml:55 -> black_87_pct
}

QColor sony::primaryTextInverseDisabledOnlyLight()
{
    return QColor(QStringLiteral("#4dffffff")); // colors.xml:108 -> white_30_pct
}

QColor sony::primaryTextInverseDisabledOnlyDark()
{
    return QColor(QStringLiteral("#42000000")); // colors.xml:56 -> black_26_pct
}

QColor sony::secondaryTextInverseLight()
{
    return QColor(QStringLiteral("#b3ffffff")); // colors.xml:110 -> white_70_pct
}

QColor sony::secondaryTextInverseDark()
{
    return QColor(QStringLiteral("#8a000000")); // colors.xml:58 -> black_54_pct
}

QColor sony::materialPrimaryColorDarkLight()
{
    return QColor(QStringLiteral("#fffcfcfc")); // colors.xml:103 light_theme_material_primary_color_dark
}

QColor sony::materialPrimaryColorDarkDark()
{
    return QColor(QStringLiteral("#ff212121")); // colors.xml:51 dark_theme_material_primary_color_dark
}

QColor sony::miniPlayerProgressBg()
{
    return miniPlayerProgressBgLight(); // compat alias
}

QColor sony::timerCancelBtnText()
{
    return QColor(QStringLiteral("#ffffffff")); // colors.xml:166 timer_cancel_btn_text
}

QColor sony::itemFocusedColor()
{
    // AUDIT-OK:apk-evidence item_focused.9.png xhdpi rgba(42,171,228,255)
    return QColor(QStringLiteral("#ff2aabe4"));
}

QColor sony::landingItemShadowBase()
{
    // APK: LandingPageItemView.java:31 mGradientBaseColor=1493172224 (0x59000000)
    return QColor(QStringLiteral("#59000000"));
}

QColor sony::playerProgressBackground()
{
    return QColor(QStringLiteral("#c0000000")); // colors.xml:144 player_progress_background
}

QColor sony::preferenceFallbackAccentColor()
{
    return QColor(QStringLiteral("#ff008577")); // colors.xml:145 preference_fallback_accent_color
}

QColor sony::quickPlayButtonDividerColor()
{
    return QColor(QStringLiteral("#ffe1e1e1")); // colors.xml:155 quick_play_button_divider_color
}

QColor sony::blurDefaultColor()
{
    return QColor(QStringLiteral("#ff1a1a1c")); // colors.xml:19 blur_default_color
}

QColor sony::landingPageCategoryNameTextColorDark()
{
    return QColor(QStringLiteral("#de000000")); // colors.xml:90 landing_page_category_name_text_color_dark
}

QColor sony::landingPageCategoryNameTextColorLight()
{
    return QColor(QStringLiteral("#ffffffff")); // colors.xml:91 landing_page_category_name_text_color_light
}

QColor sony::landingPageTextShadowColor()
{
    return QColor(QStringLiteral("#33000000")); // colors.xml:92 landing_page_text_shadow_color
}

QColor sony::navigationDrawerTopShadeColor()
{
    return QColor(QStringLiteral("#33000000")); // frag_navigation_drawer.xml:5 fixed
}

QColor sony::listitemSelectedHoloColor()
{
    return QColor(QStringLiteral("#9934b6e4")); // colors.xml:119 listitem_selected_holo_color
}

QColor sony::navigationDrawerDefaultHeaderBackground()
{
    return QColor(QStringLiteral("#ff478dfa")); // colors.xml:140 navigation_drawer_default_header_background
}

QColor sony::widgetTextColor()
{
    return QColor(QStringLiteral("#ffffffff")); // colors.xml:175 widget_text_color
}

QColor sony::widgetTextShadowColor()
{
    return QColor(QStringLiteral("#ff000000")); // colors.xml:176 widget_text_shadow_color
}

// === Active resolvers (APK: ThemeColor.themeSwitch) ===
QColor sony::activeMaterialAccent() { return themeSwitch(materialAccentLight(), materialAccentDark()); }
QColor sony::activeWindowBackground() { return themeSwitch(windowBackgroundLight(), windowBackgroundDark()); }
QColor sony::activeStatusBarColor() { return themeSwitch(lightThemeStatusBarColor(), darkThemeStatusBarColor()); }
QColor sony::activePrimaryText() { return themeSwitch(primaryTextLight(), primaryTextDark()); }
QColor sony::activeSecondaryText() { return themeSwitch(secondaryTextLight(), secondaryTextDark()); }
QColor sony::activeListDivider() { return themeSwitch(listDividerLight(), listDividerDark()); }
QColor sony::activeDrawerOverlay() { return themeSwitch(drawerOverlayLight(), drawerOverlayDark()); }
QColor sony::activeDrawerSelected() { return themeSwitch(drawerSelectedLight(), drawerSelectedDark()); }
QColor sony::activeDrawerPressed() { return themeSwitch(drawerPressedLight(), drawerPressedDark()); }
QColor sony::activeMovingBackground() { return themeSwitch(movingBackgroundLight(), movingBackgroundDark()); }
QColor sony::activeMiniPlayerBg() { return themeSwitch(miniPlayerBgLight(), miniPlayerBgDark()); }
QColor sony::activeMiniPlayerProgressBg() { return themeSwitch(miniPlayerProgressBgLight(), miniPlayerProgressBgDark()); }
QColor sony::activeOverscrollColor() { return themeSwitch(overscrollLight(), overscrollDark()); }
QColor sony::activeListHeadingColor() { return themeSwitch(listHeadingsLight(), listHeadingsDark()); }
QColor sony::activeIconColor() { return themeSwitch(iconColorLight(), iconColorDark()); }
QColor sony::activeForeground() { return themeSwitch(foregroundLight(), foregroundDark()); }
QColor sony::activeControlHighlight() { return themeSwitch(black12Pct(), white12Pct()); } // colors.xml:100/48
QColor sony::activeControlNormal() { return themeSwitch(controlNormalLight(), controlNormalDark()); }
QColor sony::activeControlActivated() { return themeSwitch(controlActivatedLight(), controlActivatedDark()); }
QColor sony::activePrimaryTextDisabledOnly() { return themeSwitch(primaryTextDisabledOnlyLight(), primaryTextDisabledOnlyDark()); }
QColor sony::activePrimaryTextInverse() { return themeSwitch(primaryTextInverseLight(), primaryTextInverseDark()); }
QColor sony::activePrimaryTextInverseDisabledOnly() { return themeSwitch(primaryTextInverseDisabledOnlyLight(), primaryTextInverseDisabledOnlyDark()); }
QColor sony::activeSecondaryTextInverse() { return themeSwitch(secondaryTextInverseLight(), secondaryTextInverseDark()); }
QColor sony::activeMaterialPrimaryColorDark() { return themeSwitch(materialPrimaryColorDarkLight(), materialPrimaryColorDarkDark()); }
QColor sony::activeMaterialPrimary() { return themeSwitch(materialPrimaryLight(), materialPrimaryDark()); }
QColor sony::activeMaterialPrimary2() { return themeSwitch(materialPrimaryLight2(), materialPrimaryDark2()); }

