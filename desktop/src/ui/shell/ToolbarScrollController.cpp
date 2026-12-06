#include "ToolbarScrollController.h"

#include "ui/common/SonyTheme.h"

#include <QAbstractAnimation>
#include <QDateTime>
#include <QDebug>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QLabel>
#include <QPropertyAnimation>
#include <QVariantAnimation>
#include <QWidget>
#include <QEvent>

#include <QtGlobal>

namespace {
constexpr int kDp = 2;
constexpr int kActionBarSize = 56 * kDp; // ?actionBarSize -> @dimen/abc_action_bar_default_height_material (app_bar.xml)
constexpr int kLandingTopPaddingDp = 175; // @dimen/landing_page_top_padding (landing_page_top_padding.xml)
constexpr int kTopPaddingPx = kLandingTopPaddingDp * kDp; // top_paddingView.getBottom() = 350px
constexpr int kToolbarSnapMs = 300; // ViewPropertyAnimator default (ToolbarControl.java:334-343 animateTo)
constexpr int kColorizeMs = 400;    // ToolbarControl.java:25 COLORIZE_ANIMATION_DURATION
constexpr int kTextAnimationMs = 200; // ToolbarControl.java:26 COLORIZE_TEXT_ANIMATION_DURATION
constexpr int kShadowMs = 600;      // ShadowLayout.java:15 SHADOW_ANIMATION_DURATION
constexpr int kShadowBlurPx = 8 * kDp;   // @dimen/app_bar_shadow_height = 8dip
constexpr int kShadowOffsetPx = 4 * kDp; // shadow gradient 8dip, tengah 4dip
constexpr int kShadowAlphaFull = 64; // Qt adaptation: QGraphicsDropShadowEffect max alpha (APK 1.0f pada ShadowLayout)
inline QString kColorPrimary() { return sony::activeMaterialPrimary().name(QColor::HexArgb); } // colors.xml:102/50
inline QString kColorStatusBar() { return sony::activeStatusBarColor().name(QColor::HexArgb); } // colors.xml:118/66
} // namespace

ToolbarScrollController::ToolbarScrollController(QWidget *appBar, QObject *parent)
    : QObject(parent)
    , m_appBar(appBar)
{
    if (!m_appBar) {
        return;
    }

    // Padanan faktual desktop: status_bar_color (MainWindow.cpp, app_bar.xml id/status_bar_color, 0px)
    // dan appBarTitle (MainWindow.cpp, ToolbarControl.setTitle/startToolbarTextAnimation).
    m_statusBarWidget = m_appBar->findChild<QWidget *>(QStringLiteral("status_bar_color"));
    m_titleLabel = m_appBar->findChild<QLabel *>(QStringLiteral("appBarTitle"));
    if (m_titleLabel) {
        m_titleOpacity = new QGraphicsOpacityEffect(m_titleLabel);
        m_titleOpacity->setOpacity(1.0);
        m_titleLabel->setGraphicsEffect(m_titleOpacity);
    }

    // ToolbarControl.animateTo (334-344): ViewPropertyAnimator pada toolbarWrapper.translationY.
    m_appBarAnimation = new QPropertyAnimation(m_appBar, "pos", this);
    m_appBarAnimation->setDuration(kToolbarSnapMs);
    connect(m_appBarAnimation, &QPropertyAnimation::stateChanged, this,
            [this](QAbstractAnimation::State newState, QAbstractAnimation::State) {
                m_animationRunning = (newState == QAbstractAnimation::Running);
            });
    connect(m_appBarAnimation, &QPropertyAnimation::valueChanged, this,
            [this](const QVariant &) {
                if (m_shadowWidget && m_appBar) {
                    m_shadowWidget->setGeometry(m_appBar->x(), m_appBar->y() + m_appBar->height(),
                                                m_appBar->width(), m_shadowWidget->height());
                    m_shadowWidget->raise();
                }
            });

    // ToolbarControl.setToolbarColorized (275-277): BackgroundColorDrawable.setColorWithAnimation(..., 400ms)
    m_colorizeAnimation = new QVariantAnimation(this);
    m_colorizeAnimation->setDuration(kColorizeMs);
    connect(m_colorizeAnimation, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &value) {
                m_appBarColor = qvariant_cast<QColor>(value);
                if (m_appBar) {
                    m_appBar->setStyleSheet(QStringLiteral(
                        "QWidget#app_bar_wrap { background: %1; }"
                        "QWidget#app_bar_wrap QWidget { background: transparent; border: none; }"
                        "QWidget#app_bar_wrap QTabBar#slidingTabLayout { background: %2; border: none; }")
                        .arg(m_appBarColor.name(QColor::HexArgb), kColorPrimary()));
                }
            });

    // ToolbarControl.setStatusBarColorized (271-273)
    m_statusBarAnimation = new QVariantAnimation(this);
    m_statusBarAnimation->setDuration(kColorizeMs);
    connect(m_statusBarAnimation, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &value) {
                m_statusBarColor = qvariant_cast<QColor>(value);
                if (m_statusBarWidget) {
                    m_statusBarWidget->setStyleSheet(
                        QStringLiteral("QWidget#status_bar_color { background: %1; }")
                            .arg(m_statusBarColor.name(QColor::HexArgb)));
                }
            });

    // ToolbarControl.startToolbarTextAnimation (279-283): animateTextAlpha(from,to,200ms)
    m_textAnimation = new QVariantAnimation(this);
    m_textAnimation->setDuration(kTextAnimationMs);
    connect(m_textAnimation, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &value) {
                if (m_titleOpacity) {
                    m_titleOpacity->setOpacity(value.toReal());
                }
            });

    // ShadowLayout.java:15,69-84 + ToolbarWrap.getBoundsForShadow() (di bawah toolbar_wrap).
    // Qt adaptation: shadow dipisah sebagai widget sibling di bawah app_bar (bukan QGraphicsDropShadowEffect
    // pada seluruh appBar) untuk menghindari artefak buffer efek pada overlay transparan.
    if (auto *parent = m_appBar->parentWidget()) {
        m_shadowWidget = parent->findChild<QWidget *>(QStringLiteral("toolbar_shadow"));
        if (!m_shadowWidget) {
            m_shadowWidget = new QWidget(parent);
            m_shadowWidget->setObjectName(QStringLiteral("toolbar_shadow"));
            m_shadowWidget->setAttribute(Qt::WA_TransparentForMouseEvents);
            m_shadowWidget->setAttribute(Qt::WA_StyledBackground, true);
        }
        m_shadowWidget->setFixedHeight(kShadowBlurPx); // app_bar_shadow_height = 8dp
        m_shadowWidget->raise();
    }
    m_appBar->installEventFilter(this);
    m_shadowAlphaAnimation = new QVariantAnimation(this);
    m_shadowAlphaAnimation->setDuration(kShadowMs);
    connect(m_shadowAlphaAnimation, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &value) {
                const int a = qBound(0, value.toInt(), kShadowAlphaFull);
                if (m_shadowWidget) {
                    m_shadowWidget->setStyleSheet(QStringLiteral(
                        "QWidget#toolbar_shadow { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
                        " stop:0 rgba(0,0,0,%1), stop:1 rgba(0,0,0,0)); }").arg(a));
                    m_shadowWidget->setProperty("shadowAlpha", a);
                }
            });
    // initial transparent
    if (m_shadowWidget) {
        m_shadowWidget->setStyleSheet(QStringLiteral(
            "QWidget#toolbar_shadow { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
            " stop:0 rgba(0,0,0,0), stop:1 rgba(0,0,0,0)); }"));
        m_shadowWidget->setProperty("shadowAlpha", 0);
        syncShadowGeometry();
    }
}

void ToolbarScrollController::syncForStackPage(int stackIndex)
{
    if (!m_appBar) {
        return;
    }
    // Qt adaptation: reset translasi saat ganti halaman stack (MainWindow).
    if (m_appBarAnimation && m_appBarAnimation->state() == QAbstractAnimation::Running) {
        m_appBarAnimation->stop();
    }
    m_toolbarTranslationY = 0;
    m_animateTargetFraction = 0;
    m_appBar->move(0, 0);
    syncShadowGeometry();

    if (stackIndex == 4) { // MainWindow::PagePlayer
        // Player (page 4): toolbar overlay transparan di atas full player (APK PlayerFragment
        // toolbar hidden/translated; aksi via menu). Jangan colorize putih #fffcfcfc.
        setAppBarColorized(false);
        return;
    }
    if (stackIndex == 0) {
        // APK TransparentHeaderToolbarScroller.<init> OnPreDrawListener (LandingPageFragment.java:902-915):
        // if (getPaddingOffset() < 0) setAppBarColorized(true) else setAppBarTransparent().
        // Qt adaptation: gunakan m_landingScrollY terkini saat kembali ke Home; ini menjaga
        // state saat scroll sudah melewati header. Jika scroll belum diketahui, default top = transparan.
        const int paddingOffset = landingPaddingOffset(m_landingScrollY);
        if (paddingOffset < 0) {
            setAppBarColorized(true);
        } else {
            setAppBarColorized(false);
        }
        return;
    }

    // Halaman non-landing/non-player: toolbar solid.
    setAppBarColorized(true);
}

// D-B01-13/15 — port ToolbarControl + LandingPageFragment.TransparentHeaderToolbarScroller.
// Sumber APK: ToolbarControl.java:25,26,210-219,229-283,334-348;
//             LandingPageFragment.java:884-997; ShadowLayout.java:15,61-89.
int ToolbarScrollController::landingPaddingOffset(int scrollY) const
{
    // LandingPageFragment.java:991-996 getPaddingOffset:
    // topPaddingView.getBottom() - recyclerView.getScrollY() - appBarHeight()
    // topPaddingView.getBottom() = landing_page_top_padding = 350px (@2x).
    return kTopPaddingPx - scrollY - kActionBarSize;
}

int ToolbarScrollController::toolbarHeight() const
{
    // ToolbarControl.java:350-352 getToolbarHeight()
    return kActionBarSize;
}

int ToolbarScrollController::clamp(int min, int max, int value)
{
    // ToolbarControl.java:346-348: min(max(i3, i), i2)
    return qMin(qMax(value, min), max);
}

void ToolbarScrollController::setToolbarTranslation(int translationY, bool animated)
{
    if (!m_appBar) {
        return;
    }
    const int target = clamp(-toolbarHeight(), 0, translationY);
    m_toolbarTranslationY = target;
    if (animated) {
        animateTo(static_cast<float>(target) / static_cast<float>(toolbarHeight()));
    } else {
        if (m_appBarAnimation && m_appBarAnimation->state() == QAbstractAnimation::Running) {
            m_appBarAnimation->stop();
        }
        m_appBar->move(0, target);
        if (m_shadowWidget) {
            m_shadowWidget->setGeometry(m_appBar->x(), m_appBar->y() + m_appBar->height(),
                                        m_appBar->width(), m_shadowWidget->height());
            m_shadowWidget->raise();
        }
    }
}

void ToolbarScrollController::animateTo(float fraction)
{
    // ToolbarControl.java:334-344 animateTo(float f)
    if (!m_appBar || !m_appBarAnimation) {
        return;
    }
    const int height = static_cast<int>(fraction * static_cast<float>(toolbarHeight()));
    const int f2 = height;
    if (m_toolbarTranslationY == f2) {
        return;
    }
    if (m_animationRunning && m_animateTargetFraction == height) {
        return;
    }
    m_animateTargetFraction = height;
    m_toolbarTranslationY = f2;
    m_appBarAnimation->stop();
    m_appBarAnimation->setStartValue(m_appBar->pos());
    m_appBarAnimation->setEndValue(QPoint(0, f2));
    m_appBarAnimation->start();
}

void ToolbarScrollController::setToolbarShadowAlpha(float alpha)
{
    // ToolbarControl.java:245-248: cancelShadowAnimation(); setShadowAlpha(f)
    // APK ShadowLayout.setShadowAlpha(float f): mShadow.setAlpha(255*f), mShadowAlpha=f.
    // Qt adaptation: alpha shadow dipetakan ke 0..kShadowAlphaFull pada widget shadow terpisah
    // (bukan QGraphicsDropShadowEffect pada seluruh appBar).
    if (m_shadowAlphaAnimation) m_shadowAlphaAnimation->stop();
    const qreal clamped = qBound(0.0, static_cast<qreal>(alpha), 1.0);
    const int a = qRound(clamped * kShadowAlphaFull);
    if (m_shadowWidget) {
        m_shadowWidget->setStyleSheet(QStringLiteral(
            "QWidget#toolbar_shadow { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
            " stop:0 rgba(0,0,0,%1), stop:1 rgba(0,0,0,0)); }").arg(a));
        m_shadowWidget->setProperty("shadowAlpha", a);
    }
}

void ToolbarScrollController::animateToolbarShadowAlpha(float alpha)
{
    // ToolbarControl.java:250-252 -> ShadowLayout.animateShadowAlpha(SHADOW_ANIMATION_DURATION, f)
    // ShadowLayout.java:69-84: guard getTargetAlpha()==f; cancel; animate dari alpha saat ini.
    // Qt adaptation: animasi alpha pada widget shadow terpisah di bawah appBar.
    if (!m_shadowAlphaAnimation || !m_shadowWidget) return;
    const qreal clamped = qBound(0.0, static_cast<qreal>(alpha), 1.0);
    const int a = qRound(clamped * kShadowAlphaFull);
    const int current = m_shadowWidget->property("shadowAlpha").isValid()
        ? m_shadowWidget->property("shadowAlpha").toInt() : 0;
    if (current == a && m_shadowAlphaAnimation->state() != QAbstractAnimation::Running) return;
    if (m_shadowAlphaAnimation->state() == QAbstractAnimation::Running) {
        const QVariant endv = m_shadowAlphaAnimation->endValue();
        if (endv.isValid() && endv.toInt() == a) return;
    }
    m_shadowAlphaAnimation->stop();
    m_shadowAlphaAnimation->setStartValue(current);
    m_shadowAlphaAnimation->setEndValue(a);
    m_shadowAlphaAnimation->start();
    m_shadowWidget->setProperty("shadowAlpha", a);
}

void ToolbarScrollController::setToolbarColorized(bool colorized)
{
    // ToolbarControl.java:275-277: setColorWithAnimation(z ? mColorMaterialPrimary : 0, 400ms)
    // BackgroundColorDrawable.setColorWithAnimation: guard getTargetColor()==i.
    if (!m_appBar || !m_colorizeAnimation) {
        return;
    }
    if (m_toolbarColorized == colorized) {
        return;
    }
    m_toolbarColorized = colorized;
    m_colorizeAnimation->stop();
    m_colorizeAnimation->setStartValue(m_appBarColor);
    m_colorizeAnimation->setEndValue(
        QColor(colorized ? kColorPrimary() : sony::transparent().name(QColor::HexArgb)));
    m_colorizeAnimation->start();
}

void ToolbarScrollController::setStatusBarColorized(bool colorized)
{
    // ToolbarControl.java:271-273: setColorWithAnimation(z ? mStatusBarColor : 0, 400ms)
    // APK view: app_bar.xml:4 status_bar_color height=0.0dip; ThemeColor.statusBar = #fffcfcfc (light).
    // Qt desktop: MainWindow.cpp membuat status_bar_color 0px+hidden (tidak ada status bar Android nyata).
    // Batasan nyata framework/desktop: animasi warna tetap dijalankan pada widget 0px agar logika/pemanggilan
    // sama dengan APK; efek visualnya tidak terlihat sampai ada representasi status bar desktop yang nyata.
    if (!m_statusBarAnimation) {
        return;
    }
    if (m_statusBarColorized == colorized) {
        return;
    }
    m_statusBarColorized = colorized;
    m_statusBarAnimation->stop();
    m_statusBarAnimation->setStartValue(m_statusBarColor);
    m_statusBarAnimation->setEndValue(
        QColor(colorized ? kColorStatusBar() : sony::transparent().name(QColor::HexArgb)));
    m_statusBarAnimation->start();
}

void ToolbarScrollController::startToolbarTextAnimation(bool colorized)
{
    // ToolbarControl.java:279-283: animateTextAlpha(z ? 0:255, z ? 255:0, 200ms)
    // colorized=true  -> from 0   to 255 : judul muncul saat toolbar jadi solid.
    // colorized=false -> from 255 to 0   : judul tersembunyi saat toolbar transparan di atas hero LandingPage.
    // Qt adaptation: QGraphicsOpacityEffect pada QLabel#appBarTitle (bukan SpannableString/MutableAlphaSpan).
    // Mekanisme framework berbeda, perilaku/arah/timing (200ms) disamakan.
    if (!m_titleLabel || !m_titleOpacity || !m_textAnimation) {
        return;
    }
    if (m_textColorized == colorized) {
        return;
    }
    m_textColorized = colorized;
    m_textAnimation->stop();
    const qreal from = m_titleOpacity->opacity();
    const qreal to = colorized ? 1.0 : 0.0;
    m_textAnimation->setStartValue(from);
    m_textAnimation->setEndValue(to);
    m_textAnimation->start();
}

void ToolbarScrollController::setAppBarColorized(bool colorized)
{
    // APK ToolbarControl.setAppBarColorized(boolean) (229-233) + setAppBarTransparent (210-219).
    // Digunakan untuk transisi halaman non-landing (Qt adaptation: syncForStackPage).
    if (!m_appBar) {
        return;
    }
    if (colorized) {
        // ToolbarControl.java:229-243: set solid colors, shadow animated to 1.0f.
        animateToolbarShadowAlpha(1.0f);
        // Set warna langsung (setAppBarColorized(int,int,int,bool) di APK: cancelAnimation+setColor).
        if (m_colorizeAnimation) m_colorizeAnimation->stop();
        if (m_statusBarAnimation) m_statusBarAnimation->stop();
        m_toolbarColorized = true;
        m_statusBarColorized = true;
        m_appBarColor = QColor(kColorPrimary());
        m_statusBarColor = QColor(kColorStatusBar());
        if (m_appBar) {
            m_appBar->setStyleSheet(QStringLiteral(
                "QWidget#app_bar_wrap { background: %1; }"
                "QWidget#app_bar_wrap QWidget { background: transparent; border: none; }"
                "QWidget#app_bar_wrap QTabBar#slidingTabLayout { background: %2; border: none; }")
                .arg(kColorPrimary(), kColorPrimary()));
        }
        if (m_statusBarWidget) {
            m_statusBarWidget->setStyleSheet(
                QStringLiteral("QWidget#status_bar_color { background: %1; }").arg(kColorStatusBar()));
        }
        // Text: halaman colorized non-landing menampilkan judul (MyLibrary/Home title behavior
        // ditangani MainWindow; controller menjaga state konsisten).
        if (m_textAnimation) m_textAnimation->stop();
        m_textColorized = true;
        if (m_titleOpacity) m_titleOpacity->setOpacity(1.0);
    } else {
        // ToolbarControl.java:210-219 setAppBarTransparent()
        setToolbarShadowAlpha(0.0f);
        if (m_statusBarAnimation) m_statusBarAnimation->stop();
        if (m_colorizeAnimation) m_colorizeAnimation->stop();
        if (m_textAnimation) m_textAnimation->stop();
        m_statusBarColorized = false;
        m_toolbarColorized = false;
        m_textColorized = false;
        m_appBarColor = sony::transparent();
        m_statusBarColor = sony::transparent();
        if (m_appBar) {
            m_appBar->setStyleSheet(QStringLiteral(
                "QWidget#app_bar_wrap { background: transparent; }"
                "QWidget#app_bar_wrap QWidget { background: transparent; border: none; }"
                "QWidget#app_bar_wrap QTabBar#slidingTabLayout { background: %1; border: none; }")
                .arg(kColorPrimary()));
        }
        if (m_statusBarWidget) {
            m_statusBarWidget->setStyleSheet(QStringLiteral("QWidget#status_bar_color { background: transparent; }"));
        }
        if (m_titleOpacity) m_titleOpacity->setOpacity(0.0);
    }
}

void ToolbarScrollController::applyToolbarScrollState(int dy, int scrollY, bool isFling, float velocityY)
{
    Q_UNUSED(isFling);
    Q_UNUSED(velocityY);
    // LandingPageFragment.TransparentHeaderToolbarScroller.onScrollChanged (935-947)
    if (!m_appBar) {
        return;
    }

    m_landingScrollY = scrollY;
    const int paddingOffset = landingPaddingOffset(scrollY);

    // 937-939: saat header masih terlihat (paddingOffset > 0) dan scroll turun, dy di-nolkan.
    int effectiveDy = dy;
    if (effectiveDy > 0 && paddingOffset > 0) {
        effectiveDy = 0;
    }

    // 940-942: clamp(-toolbarHeight, 0, translationY - dy); setTranslationY(iClamp)
    const int iClamp = clamp(-toolbarHeight(), 0, m_toolbarTranslationY - effectiveDy);
    setToolbarTranslation(iClamp, false);

    // 943-946: kondisi colorize identik untuk toolbar color/shadow/text; status bar pakai paddingOffset < 0.
    const bool colorized = paddingOffset < iClamp;
    setToolbarColorized(colorized);
    startToolbarTextAnimation(colorized);
    animateToolbarShadowAlpha(colorized ? 1.0f : 0.0f);
    setStatusBarColorized(paddingOffset < 0);
}


void ToolbarScrollController::syncShadowGeometry()
{
    if (!m_appBar) return;
    if (auto *parent = m_appBar->parentWidget()) {
        if (m_shadowWidget && m_shadowWidget->parentWidget() != parent) {
            m_shadowWidget->setParent(parent);
        }
        if (!m_shadowWidget) {
            m_shadowWidget = parent->findChild<QWidget *>(QStringLiteral("toolbar_shadow"));
            if (!m_shadowWidget) {
                m_shadowWidget = new QWidget(parent);
                m_shadowWidget->setObjectName(QStringLiteral("toolbar_shadow"));
                m_shadowWidget->setAttribute(Qt::WA_TransparentForMouseEvents);
                m_shadowWidget->setAttribute(Qt::WA_StyledBackground, true);
                m_shadowWidget->setFixedHeight(kShadowBlurPx); // app_bar_shadow_height = 8dp
                m_shadowWidget->setStyleSheet(QStringLiteral(
                    "QWidget#toolbar_shadow { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
                    " stop:0 rgba(0,0,0,0), stop:1 rgba(0,0,0,0)); }"));
                m_shadowWidget->setProperty("shadowAlpha", 0);
            }
        }
    }
    if (!m_shadowWidget) return;
    m_shadowWidget->setGeometry(m_appBar->x(), m_appBar->y() + m_appBar->height(),
                                m_appBar->width(), m_shadowWidget->height());
    m_shadowWidget->raise();
    m_shadowWidget->setVisible(m_appBar->isVisible());
}

bool ToolbarScrollController::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_appBar && event) {
        switch (event->type()) {
        case QEvent::Move:
        case QEvent::Resize:
        case QEvent::Show:
        case QEvent::Hide:
            syncShadowGeometry();
            break;
        default:
            break;
        }
    }
    return QObject::eventFilter(watched, event);
}
void ToolbarScrollController::handleLandingScroll(int dy, int scrollY)
{
    // APK LandingPageFragment.TransparentHeaderToolbarScroller.onScrollStart (927-929):
    // getControl().getToolbarWrapper().animate().cancel();
    // Qt adaptation: cancel animasi translasi saat burst scroll baru dimulai.
    if (!m_landingScrollDragging || m_landingScrollState == 0) {
        if (m_appBarAnimation && m_appBarAnimation->state() == QAbstractAnimation::Running) {
            m_appBarAnimation->stop();
        }
        m_animationRunning = false;
        m_animateTargetFraction = m_toolbarTranslationY;
    }

    // Estimasi velocity untuk snap fling (APK VelocityTracker.getYVelocity()).
    // Qt adaptation: APK mendapat velocity dari MotionEvent/VelocityTracker; di Qt
    // dihitung dari delta scroll/time.
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (m_lastScrollMs > 0) {
        const qint64 dt = qMax<qint64>(1, now - m_lastScrollMs);
        m_scrollVelocityY = (static_cast<float>(dy) / static_cast<float>(dt)) * 1000.0f;
    }
    m_lastScrollMs = now;
    m_landingScrollDragging = true;
    // APK TransparentHeaderToolbarScroller: mScrollState != 0 saat scroll aktif.
    if (m_landingScrollState == 0) {
        m_landingScrollState = 1; // Qt adaptation: dragging/scrolling aktif sampai idle signal.
    }
    applyToolbarScrollState(dy, scrollY, false, m_scrollVelocityY);
}

void ToolbarScrollController::onScrollEnd(bool isFling, float velocityY)
{
    // LandingPageFragment.TransparentHeaderToolbarScroller.onScrollEnd (950-973)
    // APK: delayUntilAtRest(runnable) — jalankan saat mScrollState == 0, jika belum postOnAnimation ulang.
    // Qt adaptation: bila state belum idle, simpan pending dan tunggu handleLandingScrollStateChanged/Idle.
    if (m_landingScrollState != 0) {
        m_pendingScrollEnd = true;
        m_pendingScrollEndIsFling = isFling;
        m_pendingScrollEndVelocityY = velocityY;
        return;
    }
    m_pendingScrollEnd = false;

    const int paddingOffset = landingPaddingOffset(m_landingScrollY);
    const int translationY = m_toolbarTranslationY; // 955: (int) toolbarWrapper.getTranslationY()

    // 956-958
    if (paddingOffset > 0) {
        return;
    }

    // 959-964
    bool z2 = false;
    const bool z3 = (paddingOffset + toolbarHeight()) > 0;
    const bool z4 = translationY > (-toolbarHeight() / 2);
    if (z3 || (!isFling ? z4 : velocityY > 0.0f)) {
        z2 = true;
    }

    // 965
    animateTo(z2 ? 0.0f : -1.0f);

    // 966-970
    if (z2) {
        setToolbarColorized(true);
        startToolbarTextAnimation(true);
        animateToolbarShadowAlpha(1.0f);
    }
}

void ToolbarScrollController::handleLandingScrollIdle(int scrollY)
{
    // LandingPageFragment.java:950-973 + delayUntilAtRest(901-911): onScrollEnd dijalankan saat at rest.
    // Qt adaptation: sinyal idle dari LandingPageView menggantikan scrollState==0/postOnAnimation.
    m_landingScrollDragging = false;
    m_landingScrollState = 0;
    m_landingScrollY = scrollY;

    // APK onScrollEnd menerima (z=isFling, f=yVelocity).
    // VelocityTracker.getYVelocity() Android: positif = jari bergerak turun.
    // Estimasi Qt m_scrollVelocityY: dy positif = konten scroll turun (jari naik) -> kebalikan tanda.
    const bool isFling = qAbs(m_scrollVelocityY) > 500.0f;
    const float apkVelocityY = -m_scrollVelocityY;
    const int translationYBeforeEnd = m_toolbarTranslationY;
    m_pendingScrollEnd = false; // idle baru ini menggantikan pending lama dengan velocity terkini.
    onScrollEnd(isFling, apkVelocityY);
    m_scrollVelocityY = 0.0f;

    if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
        const int paddingOffset = landingPaddingOffset(scrollY);
        const bool z3 = (paddingOffset + toolbarHeight()) > 0;
        const bool z4 = translationYBeforeEnd > (-toolbarHeight() / 2);
        const bool z2 = z3 || (!isFling ? z4 : apkVelocityY > 0.0f);
        qDebug().noquote()
            << QStringLiteral("TOOLBAR=snap Y=%1 PO=%2 Z3=%3 Z4=%4 F=%5 V=%6 SHOW=%7")
                   .arg(scrollY).arg(paddingOffset).arg(z3 ? 1 : 0).arg(z4 ? 1 : 0)
                   .arg(isFling ? 1 : 0).arg(apkVelocityY).arg(z2 ? 1 : 0);
    }
}

void ToolbarScrollController::handleLandingScrollStateChanged(int scrollState)
{
    // APK LandingPageFragment.TransparentHeaderToolbarScroller.onScrollStateChanged (925-927):
    // mScrollState = i; delayUntilAtRest (1022-1025) + mCheckAtRest (901-911) menunda onScrollEnd
    // sampai mScrollState == 0, lalu postOnAnimation re-check.
    // Qt adaptation: tidak ada RecyclerView/postOnAnimation; state diteruskan oleh pemilik scroll.
    // Jika tidak dipanggil, handleLandingScrollIdle tetap memicu onScrollEnd saat at-rest.
    m_landingScrollState = scrollState;
    if (m_landingScrollState == 0) {
        m_landingScrollDragging = false;
        if (m_pendingScrollEnd) {
            const bool isFling = m_pendingScrollEndIsFling;
            const float velocityY = m_pendingScrollEndVelocityY;
            m_pendingScrollEnd = false;
            onScrollEnd(isFling, velocityY);
        }
    } else {
        m_landingScrollDragging = true;
    }
}
