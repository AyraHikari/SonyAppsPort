#pragma once

#include <QColor>
#include <QObject>
#include <QTimer>

#include "ui/common/SonyTheme.h"

class QGraphicsOpacityEffect;
class QLabel;
class QPropertyAnimation;
class QVariantAnimation;
class QWidget;

// Qt adaptation (MW-D1): mengekstrak state/animasi toolbar scroll-colorize dari
// MainWindow. Sumber APK: ToolbarControl.java (25-26,210-219,229-283,334-348),
// LandingPageFragment.TransparentHeaderToolbarScroller (884-997),
// ShadowLayout.java (15). Tidak ada status bar Android nyata di desktop;
// status_bar_color adalah QWidget 0px di app_bar_wrap (MainWindow) — padanan faktual.
class ToolbarScrollController : public QObject
{
    Q_OBJECT
public:
    explicit ToolbarScrollController(QWidget *appBar, QObject *parent = nullptr);

    void syncForStackPage(int stackIndex);
    void handleLandingScroll(int dy, int scrollY);
    void handleLandingScrollIdle(int scrollY);
    // APK LandingPageFragment.TransparentHeaderToolbarScroller.onScrollStateChanged (925-927)
    // + delayUntilAtRest (1022-1025). Qt adaptation: dipanggil oleh pemilik scroll
    // bila ada sinyal state; handleLandingScrollIdle tetap jadi jalur at-rest utama.
    void handleLandingScrollStateChanged(int scrollState);

    // APK ToolbarControl.java:275-277
    void setToolbarColorized(bool colorized);
    // APK ToolbarControl.java:271-273
    void setStatusBarColorized(bool colorized);
    // APK ToolbarControl.java:279-283
    void startToolbarTextAnimation(bool colorized);
    // APK ToolbarControl.java:250-252
    void animateToolbarShadowAlpha(float alpha);
    // APK ToolbarControl.java:245-248
    void setToolbarShadowAlpha(float alpha);
    // APK ToolbarControl.java:334-344
    void animateTo(float fraction);
    // APK ToolbarControl.java:346-348
    static int clamp(int min, int max, int value);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setToolbarTranslation(int translationY, bool animated);
    void setAppBarColorized(bool colorized);
    void applyToolbarScrollState(int dy, int scrollY, bool isFling, float velocityY);
    void onScrollEnd(bool isFling, float velocityY);
    void syncShadowGeometry();
    int  landingPaddingOffset(int scrollY) const;
    int  toolbarHeight() const;

    QWidget *m_appBar = nullptr;
    QWidget *m_statusBarWidget = nullptr; // @id/status_bar_color (app_bar.xml), 0px desktop
    QLabel *m_titleLabel = nullptr;       // @id/appBarTitle
    QGraphicsOpacityEffect *m_titleOpacity = nullptr;
    QPropertyAnimation *m_appBarAnimation = nullptr;
    QVariantAnimation *m_colorizeAnimation = nullptr;
    QVariantAnimation *m_statusBarAnimation = nullptr;
    QVariantAnimation *m_textAnimation = nullptr;
    QVariantAnimation *m_shadowAlphaAnimation = nullptr;
    QWidget *m_shadowWidget = nullptr; // APK ToolbarWrap/ShadowLayout: shadow di bawah app bar
    QColor m_appBarColor = sony::transparent();
    QColor m_statusBarColor = sony::transparent();
    bool m_toolbarColorized = false;
    bool m_statusBarColorized = false;
    bool m_textColorized = false;
    int m_toolbarTranslationY = 0;
    int m_landingScrollY = 0;
    int m_animateTargetFraction = 0; // APK ToolbarControl.mAnimateTargetFraction (px target)
    bool m_animationRunning = false; // APK ToolbarControl.mAnimationRunning
    qint64 m_lastScrollMs = 0;
    float m_scrollVelocityY = 0.0f;
    bool m_landingScrollDragging = false;
    // APK TransparentHeaderToolbarScroller: mScrollState (925-927), delayUntilAtRest (1022-1025).
    int m_landingScrollState = 0; // RecyclerView.SCROLL_STATE_IDLE = 0
    bool m_pendingScrollEnd = false;
    bool m_pendingScrollEndIsFling = false;
    float m_pendingScrollEndVelocityY = 0.0f;
};
