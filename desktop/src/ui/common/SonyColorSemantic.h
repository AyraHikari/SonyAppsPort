#pragma once
#include <QColor>

// APK fixed/semantic app color tokens (non light/dark pair), dari colors.xml.
namespace sony {

QColor blurDefaultColor();                 // :19 #ff1a1a1c
QColor cardItemFocusColor();               // :28 #30ffffff
QColor googleDriveCardBackground();        // :86 #ff00acc1
QColor headerImageFilter();                // :87 #20000000
QColor headerImageTop();                   // :41/:93 #30000000
QColor landingPageCategoryNameTextColorDark();  // :90 #de000000 (name in APK)
QColor landingPageCategoryNameTextColorLight(); // :91 #ffffffff (name in APK)
QColor landingPageTextShadowColor();       // :92 #33000000
QColor navigationDrawerTopShadeColor();    // frag_navigation_drawer.xml:5 #33000000 (fixed layout)
QColor listitemSelectedHoloColor();        // :119 #9934b6e4
QColor navigationDrawerDefaultHeaderBackground(); // :140 #ff478dfa
QColor playerProgressBackground();         // :144 #c0000000
QColor preferenceFallbackAccentColor();    // :145 #ff008577
QColor pressedColor();                     // :146 #4d808080
QColor quickPlayButtonDividerColor();      // :155 #ffe1e1e1
QColor timerCancelBtnText();               // :166 #ffffffff
QColor widgetTextColor();                  // :175 #ffffffff
QColor widgetTextShadowColor();            // :176 #ff000000
QColor itemFocusedColor();                 // :? #ff2aabe4 (drawable item_focused.9.png evidence)
QColor landingItemShadowBase();            // 0x59000000 (LandingPageItemView.java:31)

// Compat alias (theme-related but kept for old call sites)
QColor miniPlayerProgressBg();  // -> miniPlayerProgressBgLight()

} // namespace sony
