#pragma once
// Internal shared helpers for SettingsView category .cpp files.
// Not public API. Keep behavior identical to pre-split SettingsView.cpp.

#include <QCheckBox>
#include <QColor>
#include <QDialog>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QRadioButton>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>

#include "ui/common/SonyTheme.h"

namespace settings_detail {

inline constexpr int kDpToPx = 2;
inline constexpr int dp(int value) { return value * kDpToPx; }

// Theme-aware (ThemeColor.themeSwitch / active mode).
inline QString kWindowBackground() { return sony::activeMaterialPrimary2().name(QColor::HexArgb); } // :104/:52
inline QString kTitleText() { return sony::activePrimaryText().name(QColor::HexArgb); }             // :18/105,:53
inline QString kSummaryText() { return sony::activeSecondaryText().name(QColor::HexArgb); }         // :17/109,:57
inline QString kHeadingText() { return sony::preferenceFallbackAccentColor().name(QColor::HexArgb); } // :145 preference_fallback_accent_color
// ?listDividerColor light/dark
inline QString kListDividerColor() { return sony::activeListDivider().name(QColor::HexArgb); }      // :96/:44
// quick_play_selection.xml:18 @color/quick_play_button_divider_color (colors.xml:155)
inline const QString kQuickPlayButtonDivider = sony::quickPlayButtonDividerColor().name(QColor::HexArgb); // :155 #ffe1e1e1

inline constexpr int kPrefStartMarginDp = 15;
inline constexpr int kPrefEndMarginDp = 6;
inline constexpr int kPrefVerticalMarginDp = 6;
inline constexpr int kCategoryPaddingDp = 16;
inline constexpr int kCategoryVerticalMarginDp = 8;
inline constexpr int kTitleSp = 22;
inline constexpr int kSummarySp = 14;
inline constexpr int kHeadingSp = 14;

struct PrefRow {
    QWidget *row = nullptr;
    QLabel *title = nullptr;
    QLabel *summary = nullptr;
};

QLabel *makeText(const QString &value, const QString &color, int sizePx, QWidget *parent);
QIcon tintedIcon(const QPixmap &source, const QColor &color);
QWidget *makeListDivider(QWidget *parent);
QString listSelectorStyle(const QString &objName);
void addHeading(QListWidget *list, const QString &title);
PrefRow addPreference(QListWidget *list, const QString &title, const QString &summary,
                      QWidget *trailing = nullptr, const QString &objectName = QString());
QCheckBox *makeCheckBox(QWidget *parent);
bool audtoolBackendActive();

// Dialog helpers (B08 traceability / category click handlers).
void showSleepTimerDialog(QWidget *parent);
void showQuickPlayDialog(QWidget *parent);
void showGoogleDriveDialog(QWidget *parent);
void showCustomizeMyLibraryDialog(QWidget *parent);
void showThemeDialog(QWidget *parent);
void showDialogProgress(QWidget *parent, const QString &status);
void showInputDialog(QWidget *parent);
void showUpdateAsYouPlayDialog(QWidget *parent);

} // namespace settings_detail
