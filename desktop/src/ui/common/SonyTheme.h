#pragma once
#include <QFont>
#include <QString>

// Umbrella header (backward compat). Pembagian sistem warna APK↔Qt (A-F, 1:1):
// A. Theme pair light/dark (`light_theme_*` / `dark_theme_*`) + wiring resolver
//    (UIUtils.isUseDarkTheme / ThemeColor.themeSwitch) -> SonyColorTheme.h
// B. Base palette (`black_*_pct` / `white_*_pct`) -> SonyColorBase.h
// C. Fixed semantic app tokens non-pair (token tetap non-pair) -> SonyColorSemantic.h
// D. Color state list (`res/color/*.xml`) = resource selector system
//    (bukan getter C++); adaptasi Qt via stylesheet/palette.
// E. Drawable/layout hardcode/fixed color = resource/usage evidence (bukan token getter C++).
// F. Framework/material/library colors = referensi framework, bukan token UI Sony utama.
// Catatan: D/E/F bukan API warna C++; detail/evidence: docs/audit/COLOR_SYSTEM_AUDIT_BAG1_2026_12_05.md.
#include "SonyColorBase.h"
#include "SonyColorTheme.h"
#include "SonyColorSemantic.h"

// Tema tipografi/ukuran Sony Music — sumber: res/values/dimens.xml + styles.xml.
// ADR-006: 1sp = 1dp = 2px karena viewport 360x640dp @2x = 720x1280 px.
namespace sony {

constexpr int kPxPerDp = 2;
constexpr int kPxPerSp = 2;

// res/values/dimens.xml (sp) dan styles.xml / abc_text_size_* (sp/dip).
constexpr int kTextTitleToolbarSp = 20;    // abc_text_size_title_material_toolbar
constexpr int kTextTabSp = 15;             // res/values/styles.xml MusicPagerTab (sliding_tab_layout.xml:2)
constexpr int kTextHeaderSp = 20;          // header_view_font_size
constexpr int kTextCardSp = 14;            // card_text_size
constexpr int kTextBodySp = 14;            // abc_text_size_body_1_material
constexpr int kTextSmallSp = 12;           // semc_text_size_extra_small
constexpr int kTextFullPlayer1Sp = 20;     // full_player_text_size_1
constexpr int kTextFullPlayer2Sp = 16;     // full_player_text_size_2
constexpr int kTextNotificationSp = 13;    // notification_action/subtext text size
constexpr int kTextWidgetArtistSp = 10;    // widget_artist_title_text_size (dip)

// Memuat berkas Android DroidSans.ttf. Bisa ditimpa dengan SONY_MUSIC
void installApplicationFont();
QString fontFamily();
// D-ADR008-DURATION-03: canonical duration formatter, port of APK
// StringUtils.formatDuration(int seconds) (StringUtils.java:22-33).
QString formatDuration(int seconds);

constexpr int sp(int value) { return value * kPxPerSp; }
constexpr int dp(int value) { return value * kPxPerDp; }
int scaledPx(int androidPx, qreal scale);

QFont font(int spValue, QFont::Weight weight = QFont::Normal);

} // namespace sony
