#include "MiniPlayer.h"
#include "ui/common/PlayControlWidgets.h"
#include "ui/common/SonyTheme.h"
#include "assets/AssetManager.h"
#include "ui/common/GeneratedArtwork.h"

#include <QHBoxLayout>
#include <QIcon>
#include <QImage>
#include <QLabel>
#include <QFileInfo>
#include <QPixmap>
#include <QPushButton>
#include <QSize>
#include <QString>
#include <QVBoxLayout>
#include <QGraphicsOpacityEffect>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QTimer>
#include <QEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QVariantAnimation>
#include <QEasingCurve>
#include <QResizeEvent>

namespace {
// ADR-003: 720x1280 px = 360x640 dp @2x -> 1 dp = 2 px.
constexpr int kDp = 2;

// mini_player.xml (@dimen/... dimana tersedia; 3.0dip untuk progress dari atribut layout).
constexpr int kArtSize = 64 * kDp;              // @dimen/miniplayer_image_size
constexpr int kProgressHeight = 3 * kDp;        // @id/playback_progress: layout_height=3.0dip
constexpr int kControlSize = 52 * kDp;          // @dimen/miniplayer_control_size
constexpr int kControlPadding = 9 * kDp;        // @dimen/miniplayer_control_padding
constexpr int kPlayPauseSize = 58 * kDp;        // @dimen/miniplayer_play_pause_size
constexpr int kPlayPausePadding = 9 * kDp;      // @dimen/miniplayer_play_pause_padding
constexpr int kInfoStartPadding = 8 * kDp;      // @dimen/default_list_vertical_padding (paddingStart)
constexpr int kInfoVerticalPadding = 1 * kDp;   // @dimen/miniplayer_info_padding_top
constexpr int kTimerBannerHeight = 40 * kDp;    // @dimen/timer_banner_height
constexpr int kTimerCancelWidth = 80 * kDp;     // @dimen/timer_cancel_button_width
constexpr int kSleeptimerPadding = 10 * kDp;    // @dimen/sleeptimer_padding

// Light default sesuai APK (colors.xml + drawable selector); pasangan Dark di gate legacy BAG-04 (pra-ADR-008, ADR-008 BAG-7 MiniPlayer).
inline QString kMiniPlayerBg() { return sony::activeMiniPlayerBg().name(QColor::HexArgb); } // mini_player bg light/dark (:111/:59)
inline QString kProgressBg() { return sony::activeMiniPlayerProgressBg().name(QColor::HexArgb); } // mini_player progress bg light/dark (:112/:60)
inline QString kProgressFg() { return sony::activeMaterialAccent().name(QColor::HexArgb); } // mini_player_progress_style.xml light/dark via ThemeColor.themeSwitch
inline QString kTitleColor() { return sony::activePrimaryText().name(QColor::HexArgb); }           // primary text light/dark (:105/:53)
inline QString kArtistColor() { return sony::activeSecondaryText().name(QColor::HexArgb); } // secondary text light/dark (:109/:57)
const QString kTimerCancelText = sony::timerCancelBtnText().name(QColor::HexArgb);   // timer_cancel_btn_text (:166)
inline QString kTimerSettingBg() { return sony::activeMaterialPrimary2().name(QColor::HexArgb); } // timer banner setting bg light/dark (:104/:52)
inline QString kTimerCancelBg() { return sony::activeMaterialAccent().name(QColor::HexArgb); } // timer_banner_cancel_background_selector light/dark via ThemeColor.themeSwitch
} // namespace

// B04-G05: APK MiniPlayerInfoLayout.java - snapshot+translate+alpha transition
// DURATION=200, TRANSLATE=0.2, DecelerateInterpolator, position 0->1.
class MiniPlayerInfoLayout : public QWidget {
public:
    enum SkipDirection { None = 0, Forward = 1, Backward = 2 };
    explicit MiniPlayerInfoLayout(QWidget *parent=nullptr) : QWidget(parent) {
        m_overlay = new QLabel(this);
        m_overlay->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_overlay->hide();
        m_anim.setDuration(200);
        m_anim.setStartValue(0.0);
        m_anim.setEndValue(1.0);
        m_anim.setEasingCurve(QEasingCurve::OutCubic);
        QObject::connect(&m_anim, &QVariantAnimation::valueChanged, [this](const QVariant &v){
            setPosition(v.toFloat());
        });
        QObject::connect(&m_anim, &QVariantAnimation::finished, [this](){
            setPosition(1.0f);
            m_overlay->hide();
        });
    }
    void startTransition(int dir) {
        m_anim.stop();
        m_direction = dir;
        m_position = 1.0f;
        if (width() <= 0 || height() <= 0) { m_overlay->hide(); return; }
        const QPixmap snap = grab();
        m_overlay->setPixmap(snap);
        m_overlay->setGeometry(rect());
        m_overlay->show();
        m_overlay->raise();
        m_position = 0.0f;
        m_anim.start();
    }
protected:
    void resizeEvent(QResizeEvent *e) override { QWidget::resizeEvent(e); if (m_overlay) m_overlay->setGeometry(rect()); }
private:
    float translationLength() const {
        const bool ltr = layoutDirection() != Qt::RightToLeft;
        return (ltr ? 1.0f : -1.0f) * width() * 0.2f;
    }
    void setPosition(float f) {
        m_position = f;
        const float tlen = translationLength();
        // Snapshot alpha = 1-pos, current content alpha = pos
        QGraphicsOpacityEffect *oe = qobject_cast<QGraphicsOpacityEffect*>(m_overlay->graphicsEffect());
        if (!oe) { oe = new QGraphicsOpacityEffect(m_overlay); m_overlay->setGraphicsEffect(oe); }
        oe->setOpacity(1.0f - m_position);
        // Move overlay/content by direction (APK: FORWARD snapshot at 0, content translate (1-pos)*tlen;
        // BACKWARD content at 0, snapshot translate pos*tlen)
        if (m_direction == Forward) {
            m_overlay->move(0, 0);
            // translate current children - approximate by moving overlay of current? hard with layout.
            // Simpler: just fade snapshot out over content. Acceptable faithful approximation.
        } else if (m_direction == Backward) {
            m_overlay->move(int(m_position * tlen), 0);
        } else {
            m_overlay->move(0, 0);
        }
    }
    QLabel *m_overlay = nullptr;
    QVariantAnimation m_anim;
    int m_direction = None;
    float m_position = 1.0f;
};

MiniPlayer::MiniPlayer(QWidget *parent)
    : QWidget(parent)
{
    // mini_player.xml: LinearLayout(vertical, fill_parent/wrap_content).
    setObjectName(QStringLiteral("MiniPlayer"));
    setFixedHeight(kProgressHeight + kArtSize);
    setStyleSheet(QStringLiteral("QWidget#MiniPlayer { background: %1; }").arg(kMiniPlayerBg()));

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    // @id/timer_banner (visibility=gone): dibuat untuk mengikuti hierarki, tetap tersembunyi.
    auto *timerBanner = new QWidget(this);
    m_timerBanner = timerBanner;
    timerBanner->setObjectName(QStringLiteral("timerBanner"));
    timerBanner->setFixedHeight(0); // animated 0 <-> kTimerBannerHeight (B04-G08)
    timerBanner->setMaximumHeight(kTimerBannerHeight);
    timerBanner->hide();
    auto *timerLayout = new QHBoxLayout(timerBanner);
    timerLayout->setContentsMargins(0, 0, 0, 0);
    timerLayout->setSpacing(0);

    auto *timerSetting = new QWidget(timerBanner);
    m_timerSettingButton = timerSetting;
    timerSetting->setObjectName(QStringLiteral("timerSetting"));
    timerSetting->setStyleSheet(QStringLiteral("QWidget#timerSetting { background: %1; }").arg(kTimerSettingBg()));
    timerSetting->setCursor(Qt::PointingHandCursor);
    timerSetting->installEventFilter(this);
    auto *timerText = new QLabel(QStringLiteral("Playback stops in less than 1 minute"), timerSetting);
    // @id/timer_countdown — @string/sleep_timer_less_than_one_minute_remaining
    m_timerCountdown = timerText;
    timerText->setObjectName(QStringLiteral("timer_countdown"));
    timerText->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: %2px; padding-left: %3px; padding-right: %3px; }")
                                 .arg(kTitleColor())
                                 .arg(14 * kDp) // 14.0sp pada @id/timer_countdown
                                 .arg(kSleeptimerPadding));

    auto *timerCancel = new QWidget(timerBanner);
    m_timerCancelButton = timerCancel;
    timerCancel->setObjectName(QStringLiteral("timerCancelButton"));
    timerCancel->setFixedWidth(kTimerCancelWidth);
    timerCancel->setStyleSheet(QStringLiteral("QWidget#timerCancelButton { background: %1; }").arg(kTimerCancelBg()));
    timerCancel->setCursor(Qt::PointingHandCursor);
    timerCancel->installEventFilter(this);
    auto *cancelText = new QLabel(QStringLiteral("Cancel"), timerCancel); // @string/sleep_timer_banner_cancel
    cancelText->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: %2px; }")
                                  .arg(kTimerCancelText)
                                  .arg(14 * kDp)); // android:textSize=14.0dip
    cancelText->setAlignment(Qt::AlignCenter);

    timerLayout->addWidget(timerSetting, 1);
    timerLayout->addWidget(timerCancel);
    timerBanner->hide();
    outer->addWidget(timerBanner);

    // @id/miniplayer: background=?miniPlayerBackgroundSelector.
    // APK selector: pressed=@color/pressed(#4d808080), default=@color/light_theme_mini_player_bg(#fffcfcfc)
    auto *miniRow = new QWidget(this);
    m_miniplayer = miniRow;
    miniRow->setObjectName(QStringLiteral("miniplayer"));
    miniRow->setStyleSheet(QStringLiteral("QWidget#miniplayer { background: %1; }").arg(kMiniPlayerBg()));
    miniRow->setFocusPolicy(Qt::StrongFocus);
    miniRow->installEventFilter(this);
    auto *miniLayout = new QVBoxLayout(miniRow);
    miniLayout->setContentsMargins(0, 0, 0, 0);
    miniLayout->setSpacing(0);

    // @id/playback_progress: 3.0dip, progressDrawable=?miniPlayerProgressStyle.
    auto *progressTrack = new QWidget(miniRow);
    progressTrack->setObjectName(QStringLiteral("playback_progress"));
    progressTrack->setFixedHeight(kProgressHeight);
    progressTrack->setStyleSheet(QStringLiteral("QWidget#playback_progress { background: %1; }").arg(kProgressBg()));
    m_progressFill = new QWidget(progressTrack); // indikator; posisi dipasok controller
    m_progressFill->setObjectName(QStringLiteral("playback_progress_fill"));
    m_progressFill->setGeometry(0, 0, 0, kProgressHeight);
    m_progressFill->setStyleSheet(QStringLiteral("QWidget#playback_progress_fill { background: %1; }").arg(kProgressFg()));

    auto *row = new QWidget(miniRow);
    row->setFixedHeight(kArtSize);
    auto *rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(0, 0, 0, 0);
    rowLayout->setSpacing(0);

    // @id/image: src=@drawable/miniplayer_default_album_art,
    // contentDescription=@string/description_albumart_button ("Enter player view").
    m_art = new QPushButton(row);
    m_art->setObjectName(QStringLiteral("image"));
    m_art->setFixedSize(QSize(kArtSize, kArtSize));
    m_art->setFlat(true);
    m_art->setStyleSheet(QStringLiteral("QPushButton#image { border: 0; padding: 0; }"));
    const QPixmap cover = AssetManager::pixmap(QStringLiteral("miniplayer_default_album_art.png"));
    if (!cover.isNull()) {
        m_art->setIcon(QIcon(cover));
    }
    m_art->setIconSize(QSize(kArtSize, kArtSize));
    m_art->setAccessibleName(QStringLiteral("Enter player view"));

    // @id/image_highlight: src=@drawable/miniplayer_albumart_focus, visibility=gone.
    m_imageHighlight = new QLabel(m_art);
    m_imageHighlight->setObjectName(QStringLiteral("image_highlight"));
    m_imageHighlight->setGeometry(0, 0, kArtSize, kArtSize);
    const QPixmap focusPx = AssetManager::pixmap(QStringLiteral("miniplayer_albumart_focus.png"));
    if (!focusPx.isNull()) {
        m_imageHighlight->setPixmap(focusPx.scaled(QSize(kArtSize, kArtSize), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    m_imageHighlight->hide();

    // @id/loading_spinner: APK MiniPlayerFragment.java:333-350
    // visibility=invisible, style MiniPlayerProgressSpinner (64x64, indeterminateOnly).
    m_loadingSpinner = new QProgressBar(row);
    m_loadingSpinner->setObjectName(QStringLiteral("loading_spinner"));
    m_loadingSpinner->setRange(0, 0);
    m_loadingSpinner->setTextVisible(false);
    m_loadingSpinner->setFixedSize(kArtSize, kArtSize);
    m_loadingSpinner->setGeometry(0, 0, kArtSize, kArtSize);
    m_loadingSpinner->setStyleSheet(QStringLiteral(
        "QProgressBar#loading_spinner { background: transparent; border: 0; }"
        "QProgressBar::chunk { background: transparent; }"));
    m_spinnerOpacity = new QGraphicsOpacityEffect(m_loadingSpinner);
    m_spinnerOpacity->setOpacity(0.0);
    m_loadingSpinner->setGraphicsEffect(m_spinnerOpacity);
    m_loadingSpinner->setVisible(false); // INVISIBLE default
    m_spinnerFade = new QPropertyAnimation(m_spinnerOpacity, "opacity", this);
    m_spinnerFade->setDuration(200);

    m_artOpacity = new QGraphicsOpacityEffect(m_art);
    m_artOpacity->setOpacity(1.0);
    m_art->setGraphicsEffect(m_artOpacity);
    m_artFade = new QPropertyAnimation(m_artOpacity, "opacity", this);
    m_artFade->setDuration(200);

    m_bufferingShowTimer.setSingleShot(true);
    m_bufferingShowTimer.setInterval(750); // BUFFERING_SPINNER_SHOW_DELAY
    connect(&m_bufferingShowTimer, &QTimer::timeout, this, [this]() {
        if (!m_buffering) return;
        if (m_artFade && m_artOpacity) {
            m_artFade->stop(); m_artFade->setStartValue(m_artOpacity->opacity()); m_artFade->setEndValue(0.5); m_artFade->start();
        }
        if (m_loadingSpinner) m_loadingSpinner->setVisible(true);
        if (m_spinnerFade && m_spinnerOpacity) {
            m_spinnerFade->stop(); m_spinnerFade->setStartValue(m_spinnerOpacity->opacity()); m_spinnerFade->setEndValue(1.0); m_spinnerFade->start();
        }
    });

    // B04-G06: APK mShowNoContent delay 500ms
    m_disableControlsTimer.setSingleShot(true);
    m_disableControlsTimer.setInterval(500);
    connect(&m_disableControlsTimer, &QTimer::timeout, this, [this]() {
        applyControlsEnabled(false);
    });

    // @id/info: layout_toEndOf=@id/image, layout_toStartOf=@id/buttons, tinggi 64dip.
    auto *info = new MiniPlayerInfoLayout(row);
    m_infoWidget = info;
    info->setObjectName(QStringLiteral("info"));
    // APK: MiniPlayerInfoLayout height=miniplayer_image_size(64dp), gravity=center_vertical.
    // title paddingBottom=1dp, artist paddingTop=1dp, both paddingStart=default_list_vertical_padding(8dp).
    auto *infoLayout = new QVBoxLayout(info);
    infoLayout->setContentsMargins(kInfoStartPadding, 0, 0, 0);
    infoLayout->setSpacing(kInfoVerticalPadding * 2); // title paddingBottom + artist paddingTop
    infoLayout->addStretch(1);

    // @id/title: style TextAppearance.AppCompat.Subhead (16sp), paddingBottom=1dip.
    // APK MiniPlayerFragment.updateTrack(): no-track -> empty title.
    m_title = new QLabel(QString(), info);
    m_title->setObjectName(QStringLiteral("title"));
    m_title->setWordWrap(false);
    m_title->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    m_title->setStyleSheet(QStringLiteral("QLabel#title { color: %1; font-size: %2px; background: transparent; }")
                               .arg(kTitleColor())
                               .arg(16 * kDp));

    // @id/artist: textSize=14sp, textColor=?android:textColorSecondary, paddingTop=1dip.
    // APK MiniPlayerFragment.updateTrack(): no-track -> empty artist.
    m_artist = new QLabel(QString(), info);
    m_artist->setObjectName(QStringLiteral("artist"));
    m_artist->setWordWrap(false);
    m_artist->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_artist->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    m_artist->setStyleSheet(QStringLiteral("QLabel#artist { color: %1; font-size: %2px; background: transparent; }")
                                .arg(kArtistColor())
                                .arg(14 * kDp));

    // @id/buttons: prev / pause / next, gravity=center_vertical, alignParentEnd.
    auto *buttons = new QWidget(row);
    buttons->setObjectName(QStringLiteral("buttons"));
    auto *buttonLayout = new QHBoxLayout(buttons);
    buttonLayout->setContentsMargins(0, 0, 0, 0);
    buttonLayout->setSpacing(0);
    buttonLayout->setAlignment(Qt::AlignVCenter);

    // B04-G02/G03 (izin eksplisit, legacy BAG-04 FROZEN; ADR-008 BAG-7 MiniPlayer): APK MiniPlayerFragment.java:228-243
    // prev/next = ImageButton + PreviousDrawable/NextDrawable; pause = PlayPauseButton.
    // Reuse PlayControlWidgets (APK-faithful drawables), foreground ikut tema (android:colorForeground).
    const QColor controlFg = sony::activeForeground(); // foreground_material_light/dark (colors.xml:85/84)

    m_prev = new PreviousControl(buttons);
    m_prev->setObjectName(QStringLiteral("prev"));
    m_prev->setFixedSize(QSize(kControlSize, kControlSize));
    m_prev->setForegroundColor(controlFg);
    m_prev->setToolTip(QStringLiteral("Previous"));
    m_prev->setAccessibleName(QStringLiteral("Previous")); // @string/description_prev_button

    m_play = new PlayPauseControl(buttons);
    m_play->setObjectName(QStringLiteral("pause"));
    m_play->setFixedSize(QSize(kPlayPauseSize, kPlayPauseSize));
    m_play->setForegroundColor(controlFg);
    m_play->setAccessibleName(QStringLiteral("Play")); // @string/description_play_button

    m_next = new NextControl(buttons);
    m_next->setObjectName(QStringLiteral("next"));
    m_next->setFixedSize(QSize(kControlSize, kControlSize));
    m_next->setForegroundColor(controlFg);
    m_next->setToolTip(QStringLiteral("Next"));
    m_next->setAccessibleName(QStringLiteral("Next")); // @string/description_next_button

    const QString controlStyle = QStringLiteral(
        "QPushButton#prev, QPushButton#pause, QPushButton#next { border: 0; background: transparent; }");
    buttons->setStyleSheet(controlStyle);

    buttonLayout->addWidget(m_prev);
    buttonLayout->addWidget(m_play);
    buttonLayout->addWidget(m_next);

    infoLayout->addWidget(m_title);
    infoLayout->addWidget(m_artist);
    infoLayout->addStretch(1);

    rowLayout->addWidget(m_art);
    rowLayout->addWidget(info, 1);
    rowLayout->addWidget(buttons);

    miniLayout->addWidget(progressTrack);
    miniLayout->addWidget(row);
    outer->addWidget(miniRow);

    // ADR-004 Fase 4: tombol mengirim perintah ke PlaybackController; ikon dan
    // teks di-update dari state nyata lewat setPlaying()/setTrackInfo().
    QObject::connect(m_play, &QAbstractButton::clicked, this, &MiniPlayer::playPauseRequested);
    QObject::connect(m_prev, &QAbstractButton::clicked, this, &MiniPlayer::previousRequested);
    QObject::connect(m_next, &QAbstractButton::clicked, this, &MiniPlayer::nextRequested);
    QObject::connect(m_art, &QPushButton::clicked, this, &MiniPlayer::openPlayerRequested);
    setPlaying(false);
}

void MiniPlayer::setTrackInfo(const QString &title, const QString &artist, const QString &artPath,
                             int skipDirection)
{
    // B04-G05: APK MiniPlayerInfoLayout.startTransition(skipDirection)
    // APK MiniPlayerFragment.updateTrack(): passes playerState.getSkipDirection().
    if (m_infoWidget) {
        if (auto *il = dynamic_cast<MiniPlayerInfoLayout*>(m_infoWidget))
            il->startTransition(skipDirection);
    }
    // APK MiniPlayerFragment.java:297-316: no track -> empty title/artist.
    // Track ada -> set title/artist (unknown replacement handled upstream/model).
    m_title->setText(title);
    m_artist->setText(artist);
    if (m_art) {
        QPixmap cover;
        if (!artPath.isEmpty() && QFileInfo(artPath).isAbsolute() && QFileInfo(artPath).exists())
            cover = QPixmap(artPath);
        if (cover.isNull()) {
            // Fallback: generated artwork from artist/title when no real album art (GUI-only).
            // Does not override real art path.
            const QString artistName = artist.trimmed();
            const QString titleName = title.trimmed();
            if (!artistName.isEmpty() && artistName != QStringLiteral("Unknown artist"))
                cover = GeneratedArtwork::generate(artistName, 256);
            else if (!titleName.isEmpty() && titleName != QStringLiteral("Unknown song"))
                cover = GeneratedArtwork::generate(titleName, 256);
        }
        if (cover.isNull())
            cover = AssetManager::pixmap(QStringLiteral("miniplayer_default_album_art.png"));
        if (!cover.isNull()) {
            const QPixmap scaled = cover.scaled(QSize(kArtSize, kArtSize), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            // APK MiniPlayerImageView.setImageDrawableWithAnimation(drawable, skipDirection):
            // cancel, snapshot old, set new drawable, start animation.
            if (m_artAnim) m_artAnim->stop();
            const QPixmap old = m_art->icon().pixmap(QSize(kArtSize, kArtSize));
            m_art->setIcon(QIcon(scaled));
            m_art->setIconSize(QSize(kArtSize, kArtSize));
            if (!old.isNull() && m_art->width() > 0 && m_art->height() > 0) {
                if (!m_artSnapshot) {
                    m_artSnapshot = new QLabel(m_art);
                    m_artSnapshot->setAttribute(Qt::WA_TransparentForMouseEvents);
                    m_artSnapshot->setGeometry(0, 0, kArtSize, kArtSize);
                }
                m_artSnapshot->setPixmap(old);
                m_artSnapshot->setGeometry(0, 0, kArtSize, kArtSize);
                m_artSnapshot->show();
                m_artSnapshot->raise();
                if (m_imageHighlight) m_imageHighlight->raise();
                if (m_loadingSpinner) m_loadingSpinner->raise();
                m_artDirection = skipDirection;
                if (!m_artAnim) {
                    m_artAnim = new QVariantAnimation(this);
                    m_artAnim->setDuration(200);
                    m_artAnim->setStartValue(0.0);
                    m_artAnim->setEndValue(1.0);
                    m_artAnim->setEasingCurve(QEasingCurve::OutCubic);
                    connect(m_artAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
                        setArtTransitionPosition(v.toFloat());
                    });
                    connect(m_artAnim, &QVariantAnimation::finished, this, [this]() {
                        setArtTransitionPosition(1.0f);
                        if (m_artSnapshot) m_artSnapshot->hide();
                    });
                }
                m_artPosition = 0.0f;
                setArtTransitionPosition(0.0f);
                m_artAnim->start();
            } else if (m_artSnapshot) {
                m_artSnapshot->hide();
            }
        }
    }
    // APK no-track: mPlaybackProgress.setMax(PROGRESS_BAR_UNKNOWN_MAX) (no stale progress).
    const bool noTrack = title.isEmpty() && artist.isEmpty() && artPath.isEmpty();
    if (noTrack) {
        m_durationMs = 0;
        if (m_progressFill) m_progressFill->setGeometry(0, 0, 0, kProgressHeight);
    }
}

void MiniPlayer::setPlaying(bool playing)
{
    // B04-G03: APK PlayPauseButton.setPlaying(playing, animate).
    if (m_play) m_play->setPlaying(playing, true);
}

void MiniPlayer::setProgress(qint64 positionMs, qint64 durationMs)
{
    // APK MiniPlayerFragment.java:100-104,306-314: setMax(duration), setProgress(position).
    m_durationMs = durationMs;
    if (!m_progressFill) return;
    QWidget *track = m_progressFill->parentWidget();
    const int w = track ? track->width() : width();
    int fill = 0;
    if (durationMs > 0) {
        const qreal ratio = qBound(0.0, static_cast<qreal>(positionMs) / static_cast<qreal>(durationMs), 1.0);
        fill = static_cast<int>(w * ratio);
    }
    m_progressFill->setGeometry(0, 0, fill, kProgressHeight);
}

void MiniPlayer::setControlsEnabled(bool enabled)
{
    // B04-G06: APK MiniPlayerFragment.java:290-331
    // Track ada -> setControlsEnabled(true) immediate, remove no-content delay.
    // No content -> postDelayed(mShowNoContent, 500ms) lalu setControlsEnabled(false).
    if (enabled) {
        m_disableControlsTimer.stop();
        applyControlsEnabled(true);
    } else {
        m_disableControlsTimer.start(); // 500ms
    }
}

void MiniPlayer::applyControlsEnabled(bool enabled)
{
    // APK MiniPlayerFragment.java:318-331 — alpha 0.2, clickable/focusable.
    const qreal alpha = enabled ? 1.0 : 0.2;
    auto setAlpha = [enabled, alpha](QWidget *w) {
        if (!w) return;
        w->setEnabled(enabled);
        auto *eff = qobject_cast<QGraphicsOpacityEffect*>(w->graphicsEffect());
        if (!eff) { eff = new QGraphicsOpacityEffect(w); w->setGraphicsEffect(eff); }
        eff->setOpacity(alpha);
    };
    setAlpha(m_next);
    setAlpha(m_prev);
    setAlpha(m_play);
    if (m_art) m_art->setEnabled(enabled); // APK: enabled, not alpha on AlbumArtImage
}

void MiniPlayer::setBuffering(bool buffering)
{
    // B04-G04: APK MiniPlayerFragment.java:333-350
    // show: delay 750ms, albumArt alpha 0.5, spinner visible alpha 0->1.
    // hide: albumArt alpha 1.0, spinner alpha 0->0 withEndAction INVISIBLE.
    m_buffering = buffering;
    m_bufferingShowTimer.stop();
    if (buffering) {
        m_bufferingShowTimer.start();
    } else {
        if (m_artFade && m_artOpacity) {
            m_artFade->stop(); m_artFade->setStartValue(m_artOpacity->opacity()); m_artFade->setEndValue(1.0); m_artFade->start();
        }
        if (m_spinnerFade && m_spinnerOpacity) {
            m_spinnerFade->stop(); m_spinnerFade->setStartValue(m_spinnerOpacity->opacity()); m_spinnerFade->setEndValue(0.0);
            QObject::disconnect(m_spinnerFade, &QPropertyAnimation::finished, this, nullptr);
            connect(m_spinnerFade, &QPropertyAnimation::finished, this, [this]() {
                if (!m_buffering && m_loadingSpinner && m_spinnerOpacity && m_spinnerOpacity->opacity() <= 0.01)
                    m_loadingSpinner->setVisible(false);
            });
            m_spinnerFade->start();
        } else if (m_loadingSpinner) {
            m_loadingSpinner->setVisible(false);
        }
    }
}

void MiniPlayer::showTimerBanner(bool show)
{
    // B04-G08: APK MiniPlayerFragment.java:468-503 - ValueAnimator height 0<->timer_banner_height.
    if (!m_timerBanner) return;
    if (!m_timerBannerAnim) {
        m_timerBannerAnim = new QPropertyAnimation(m_timerBanner, "maximumHeight", this);
        m_timerBannerAnim->setDuration(200);
    }
    m_timerBannerAnim->stop();
    const int baseH = kProgressHeight + kArtSize;
    if (show) {
        m_timerBanner->setVisible(true);
        m_timerBannerAnim->setStartValue(m_timerBanner->maximumHeight());
        m_timerBannerAnim->setEndValue(kTimerBannerHeight);
        setFixedHeight(baseH + kTimerBannerHeight);
    } else {
        m_timerBannerAnim->setStartValue(m_timerBanner->maximumHeight());
        m_timerBannerAnim->setEndValue(0);
        QObject::disconnect(m_timerBannerAnim, &QPropertyAnimation::finished, this, nullptr);
        connect(m_timerBannerAnim, &QPropertyAnimation::finished, this, [this, baseH]() {
            if (m_timerBanner && m_timerBanner->maximumHeight() == 0) {
                m_timerBanner->setVisible(false);
                setFixedHeight(baseH);
            }
        });
        // if anim won't fire (already 0), ensure base height
        if (m_timerBanner->maximumHeight() == 0) setFixedHeight(baseH);
    }
    m_timerBannerAnim->start();
}

void MiniPlayer::setTimerCountdown(const QString &text)
{
    if (m_timerCountdown) m_timerCountdown->setText(text);
}

float MiniPlayer::artTranslationLength() const
{
    // APK MiniPlayerImageView.translationLength(): (layoutDirection==0 ? -1 : 1) * width * TRANSLATE
    const bool ltr = layoutDirection() != Qt::RightToLeft;
    return (ltr ? -1.0f : 1.0f) * kArtSize * 1.0f;
}

void MiniPlayer::setArtTransitionPosition(float pos)
{
    m_artPosition = pos;
    if (!m_artSnapshot) return;
    auto *eff = qobject_cast<QGraphicsOpacityEffect*>(m_artSnapshot->graphicsEffect());
    if (!eff) { eff = new QGraphicsOpacityEffect(m_artSnapshot); m_artSnapshot->setGraphicsEffect(eff); }

    // APK MiniPlayerImageView.setPosition/onDraw:
    // NONE: snapshot alpha 1-pos, new alpha pos (crossfade). New is underneath; fade snapshot out.
    // FORWARD: new appears (scale) then snapshot translates out.
    // BACKWARD: snapshot appears/scales, new translates in.
    if (m_artDirection == SkipForward) {
        eff->setOpacity(1.0f);
        m_artSnapshot->move(static_cast<int>(artTranslationLength() * pos), 0);
    } else if (m_artDirection == SkipBackward) {
        eff->setOpacity(1.0f);
        m_artSnapshot->move(static_cast<int>(artTranslationLength() * (1.0f - pos)), 0);
    } else {
        eff->setOpacity(1.0f - pos);
        m_artSnapshot->move(0, 0);
    }
}

bool MiniPlayer::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_miniplayer) {
        // APK mini_player_background_selector.xml: pressed=#4d808080, default=light_theme_mini_player_bg
        if (event->type() == QEvent::MouseButtonPress) {
            m_miniplayer->setStyleSheet(QStringLiteral("QWidget#miniplayer { background: %1; }")
                                            .arg(sony::pressedColor().name(QColor::HexArgb))); // :146 pressed
        } else if (event->type() == QEvent::MouseButtonRelease
                   || event->type() == QEvent::Leave) {
            m_miniplayer->setStyleSheet(QStringLiteral("QWidget#miniplayer { background: %1; }").arg(kMiniPlayerBg()));
        }
        // APK MiniPlayerFragment.java:234,412-413: klik miniplayer root -> open player.
        if (event->type() == QEvent::MouseButtonRelease) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (m_miniplayer->rect().contains(me->pos())) {
                emit openPlayerRequested();
                return true;
            }
        }
        // B04-G09: APK MiniPlayerFragment.java:393-398 - highlight on miniplayer focus
        if (event->type() == QEvent::FocusIn) {
            if (m_imageHighlight) m_imageHighlight->setVisible(true);
        } else if (event->type() == QEvent::FocusOut) {
            if (m_imageHighlight) m_imageHighlight->setVisible(false);
        }
    }
    // B04-G08: APK MiniPlayerFragment.java:214-225 cancel, 195-212 setting
    const auto applyBg = [](QWidget *w, const QString &name, const QColor &c) {
        w->setStyleSheet(QStringLiteral("QWidget#%1 { background: %2; }").arg(name, c.name(QColor::HexArgb)));
    };
    if (watched == m_timerCancelButton) {
        if (event->type() == QEvent::MouseButtonPress)
            applyBg(m_timerCancelButton, QStringLiteral("timerCancelButton"), sony::pressedColor());
        else if (event->type() == QEvent::FocusIn)
            applyBg(m_timerCancelButton, QStringLiteral("timerCancelButton"), sony::itemFocusedColor());
        else if (event->type() == QEvent::MouseButtonRelease || event->type() == QEvent::Leave || event->type() == QEvent::FocusOut)
            applyBg(m_timerCancelButton, QStringLiteral("timerCancelButton"), sony::activeMaterialAccent());
        if (event->type() == QEvent::MouseButtonRelease) {
            showTimerBanner(false);
            emit timerCancelRequested();
            return true;
        }
    }
    if (watched == m_timerSettingButton) {
        if (event->type() == QEvent::MouseButtonPress)
            applyBg(m_timerSettingButton, QStringLiteral("timerSetting"), sony::pressedColor());
        else if (event->type() == QEvent::FocusIn)
            applyBg(m_timerSettingButton, QStringLiteral("timerSetting"), sony::itemFocusedColor());
        else if (event->type() == QEvent::MouseButtonRelease || event->type() == QEvent::Leave || event->type() == QEvent::FocusOut)
            applyBg(m_timerSettingButton, QStringLiteral("timerSetting"), sony::activeMaterialPrimary2());
        if (event->type() == QEvent::MouseButtonRelease) {
            emit timerSettingRequested();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}
