#pragma once
#include <QColor>
#include <QPalette>

// APK theme pair + wiring:
// - res/values/colors.xml: light_theme_* / dark_theme_*
// - res/values/styles.xml: AppTheme / AppTheme.Dark mapping
// - UIUtils.isUseDarkTheme() + ThemeColor.themeSwitch(light,dark)
namespace sony {

// Mode/wiring
bool isDarkTheme();
void setDarkTheme(bool dark);
QColor themeSwitch(const QColor &light, const QColor &dark);

// Theme pair tokens (light/dark)
QColor materialAccentLight();   // :98 #ff651fff
QColor materialAccentDark();    // :46 #ffb389ff
QColor materialAccentForPalette(const QPalette &pal);

QColor windowBackgroundLight(); // :94 #ffefefef
QColor windowBackgroundDark();  // :42 #ff1c1c1c
QColor materialPrimaryLight();  // :102 #fffcfcfc
QColor materialPrimaryLight2(); // :104 #fffafafa
QColor materialPrimaryDark();   // :50 #ff212121
QColor materialPrimaryDark2();  // :52 #ff282828
QColor materialPrimaryColorDarkLight(); // :103 #fffcfcfc
QColor materialPrimaryColorDarkDark();  // :51  #ff212121
QColor lightThemeStatusBarColor(); // :118 -> :103
QColor darkThemeStatusBarColor();  // :66  -> :51

QColor primaryTextLight();      // :105 -> black_87_pct
QColor secondaryTextLight();    // :109 -> black_54_pct
QColor primaryTextDark();       // :53  -> white_100_pct
QColor secondaryTextDark();     // :57  -> white_70_pct

QColor controlNormalLight();    // :101 -> black_87_pct
QColor controlNormalDark();     // :49  -> white_100_pct
QColor controlActivatedLight(); // :99  -> accent light
QColor controlActivatedDark();  // :47  -> accent dark

QColor primaryTextDisabledOnlyLight();        // :106 -> black_26_pct
QColor primaryTextDisabledOnlyDark();         // :54  -> white_30_pct
QColor primaryTextInverseLight();             // :107 -> white_100_pct
QColor primaryTextInverseDark();              // :55  -> black_87_pct
QColor primaryTextInverseDisabledOnlyLight(); // :108 -> white_30_pct
QColor primaryTextInverseDisabledOnlyDark();  // :56  -> black_26_pct
QColor secondaryTextInverseLight();           // :110 -> white_70_pct
QColor secondaryTextInverseDark();            // :58  -> black_54_pct

QColor drawerOverlayLight();    // :114 #defcfcfc
QColor drawerOverlayDark();     // :62 #de212121
QColor drawerSelectedLight();   // :116 #33000000
QColor drawerSelectedDark();    // :64 #33ffffff
QColor drawerPressedLight();    // :115 #4d000000
QColor drawerPressedDark();     // :63 #4dffffff

QColor listDividerLight();      // :96 #ffd1d1d1
QColor listDividerDark();       // :44 #ff494949
QColor movingBackgroundLight(); // :113 #ffe1e1e1
QColor movingBackgroundDark();  // :61 #ff1e1e1e
QColor miniPlayerBgLight();     // :111 #fffcfcfc
QColor miniPlayerBgDark();      // :59  #ff212121
QColor miniPlayerProgressBgLight();  // :112 #26000000
QColor miniPlayerProgressBgDark();   // :60  #26ffffff
QColor overscrollLight();       // :117 #1f000000
QColor overscrollDark();        // :65 #1f888888
QColor listHeadingsLight();     // :97 #ff673ab7
QColor listHeadingsDark();      // :45 #ff7e57c2
QColor iconColorLight();        // :95 -> black_54_pct
QColor iconColorDark();         // :43 -> white_70_pct
QColor foregroundLight();       // :85 foreground_material_light = black
QColor foregroundDark();        // :84 foreground_material_dark = white

// Active resolvers (ThemeColor.themeSwitch by theme mode)
QColor activeMaterialAccent();
QColor activeWindowBackground();
QColor activeStatusBarColor();
QColor activePrimaryText();
QColor activeSecondaryText();
QColor activeListDivider();
QColor activeDrawerOverlay();
QColor activeDrawerSelected();
QColor activeDrawerPressed();
QColor activeMovingBackground();
QColor activeMiniPlayerBg();
QColor activeMiniPlayerProgressBg();
QColor activeOverscrollColor();
QColor activeListHeadingColor();
QColor activeIconColor();
QColor activeForeground();
QColor activeControlHighlight();
QColor activeControlNormal();
QColor activeControlActivated();
QColor activePrimaryTextDisabledOnly();
QColor activePrimaryTextInverse();
QColor activePrimaryTextInverseDisabledOnly();
QColor activeSecondaryTextInverse();
QColor activeMaterialPrimaryColorDark();
QColor activeMaterialPrimary();
QColor activeMaterialPrimary2();

} // namespace sony
