#include "PlayerView.h"
#include "assets/AssetManager.h"
#include "ui/common/GeneratedArtwork.h"
#include "ui/common/PlayControlWidgets.h"
#include "ui/common/SonyTheme.h"
#include "ui/player/SwipeView.h"
#include "ui/player/ArtPagerView.h"
#include "ui/player/BackPlateView.h"
#include "model/library/LibraryModel.h"

#include <QApplication>
#include <QEvent>
#include <QFileInfo>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QPalette>
#include <QPixmap>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSize>
#include <QSizePolicy>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>

namespace {

// 720x1280 px = 360x640 dp @2x (ADR-003). Semua angka di bawah dari dimens.xml /
// styles.xml / full_player.xml Sony, dikali 2 untuk px.
constexpr int kPxPerDp = 2;
constexpr int kControlSizePx = 40 * kPxPerDp;        // full_player_control_size (-2dp total, user test 2026-12-02)
constexpr int kPlayPauseSizePx = 54 * kPxPerDp;      // full_player_play_pause_size (-2dp total, user test 2026-12-02)
constexpr int kControlsTopPaddingPx = 4 * kPxPerDp;  // full_player_controls_top_padding
constexpr int kTitlePaddingPx = 10 * kPxPerDp;       // full_player_play_title_padding
constexpr int kTextSpacingPx = 2 * kPxPerDp;         // full_player_text_spacing
constexpr int kMetadataBottomPaddingPx = 2 * kPxPerDp; // full_player_metadata_bottom_padding
constexpr int kSmallPaddingPx = 3 * kPxPerDp;        // full_player_padding_small
constexpr int kMediumPaddingPx = 9 * kPxPerDp;       // full_player_padding_medium
constexpr int kTrackingPaddingPx = 16 * kPxPerDp;    // tracking_text padding
constexpr int kTrackingTextSizePx = 35 * kPxPerDp;   // full_player_tracking_size
constexpr int kTitleTextSizePx = 20 * kPxPerDp;      // full_player_text_size_1 / PlayerViewText1
constexpr int kMetaTextSizePx = 16 * kPxPerDp;       // full_player_text_size_2 / PlayerViewText2
constexpr int kTimeTextSizePx = 12 * kPxPerDp;       // track_position / track_duration

const QString kTitleColor = sony::white100().name(QColor::HexArgb);      // PlayerViewText1 (styles.xml:1574) / white_100_pct
const QString kMetaColor = sony::white87Pct().name(QColor::HexArgb);       // PlayerViewText2 (styles.xml:1584) #deffffff
const QString kProgressColor = sony::playerProgressBackground().name(QColor::HexArgb); // colors.xml:144 player_progress_background

QString playerTrackTimeColor()
{
    // APK: full_player.xml track_position/duration tanpa textColor eksplisit (inherit).
    // Konteks full player = overlay gelap/white controls (PlayerViewText1/2 putih).
    // Qt pakai putih agar konsisten dengan konteks player overlay.
    return sony::white100().name(QColor::HexArgb);
}

constexpr const char *kArt[] = {
    "music_lib_playlist_favourites.jpg",
    "music_lib_recently_played_playlist.jpg",
    "music_lib_newly_added_playlist.jpg",
    "music_lib_most_played_playlist.jpg"
};
constexpr int kArtCount = 4;

QPixmap sonyPixmap(const QString &name, const QSize &size)
{
    const QPixmap pixmap = AssetManager::pixmap(name);
    if (pixmap.isNull() || size.isEmpty()) {
        return pixmap;
    }
    return pixmap.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

QPushButton *iconButton(const QString &asset, const QSize &iconSize,
                        const QString &toolTip, QWidget *parent,
                        int horizontalPaddingPx = 0)
{
    auto *button = new QPushButton(parent);
    button->setObjectName(QStringLiteral("sonyIconButton"));
    button->setToolTip(toolTip);
    button->setFlat(true);
    button->setFocusPolicy(Qt::StrongFocus);
    // D-B03-18: APK wrap_content + paddingStart/End/selectableItemBackgroundBorderless.
    button->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    button->setIcon(QIcon(AssetManager::pixmap(asset)));
    button->setIconSize(iconSize);
    button->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; border: 0px; padding: 0px %1px; }"
        "QPushButton:hover { background: %2; }"
        "QPushButton:pressed { background: %2; }")
        .arg(horizontalPaddingPx)
        .arg(sony::activeControlHighlight().name(QColor::HexArgb))); // ADAPTED: selectableItemBackgroundBorderless
    return button;
}

QString formatElapsed(int seconds)
{
    // APK StringUtils.formatDuration(int): seconds input, %02d:%02d or %02d:%02d:%02d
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

} // namespace

PlayerView::PlayerView(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("PlayerView"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // full_player.xml: @id/swipe > @id/backplate + @id/padded_content.
    auto *swipe = new SwipeView(this);
    swipe->setObjectName(QStringLiteral("swipe"));
    m_swipe = swipe;
    auto *swipeLayout = new QVBoxLayout(swipe);
    swipeLayout->setContentsMargins(0, 0, 0, 0);
    swipeLayout->setSpacing(0);
    connect(swipe, &SwipeView::scrolledToPosition, this, &PlayerView::playQueuePositionRequested);
    connect(swipe, &SwipeView::scrolledToPosition, this, [this](int position) {
        Q_UNUSED(position);
        if (m_metadataOpacity) m_metadataOpacity->setOpacity(1.0);
    });
    connect(swipe, &SwipeView::swipeDown, this, &PlayerView::swipeDownRequested);

    auto *backPlate = new BackPlateView(swipe);
    backPlate->setObjectName(QStringLiteral("backplate"));
    backPlate->lower();
    m_backPlate = backPlate;
    // keep it behind content; layout will be handled by resize if needed
    backPlate->setGeometry(0, 0, 720, 1280);

    auto *padded = new QWidget(swipe);
    padded->setObjectName(QStringLiteral("padded_content"));
    auto *paddedLayout = new QVBoxLayout(padded);
    paddedLayout->setContentsMargins(0, 0, 0, 0);
    paddedLayout->setSpacing(0);

    // @id/album_art_container → @id/art_pager (fill_parent) + tracking_text.
    auto *artContainer = new QFrame(padded);
    artContainer->setObjectName(QStringLiteral("album_art_container"));
    m_artContainer = artContainer;
    m_artContainer->installEventFilter(this);
    auto *artLayout = new QVBoxLayout(artContainer);
    artLayout->setContentsMargins(0, 0, 0, 0);
    artLayout->setSpacing(0);

    m_art = new ArtPagerView(artContainer);
    m_art->setObjectName(QStringLiteral("art_pager"));
    m_art->setAccessibleName(QStringLiteral("Album art. Tap for menu. Swipe to change song."));
    m_art->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    artLayout->addWidget(m_art, 1);
    // APK: SwipeView.onScrolling -> ArtPagerAdapter.setUserPosition -> ArtPagerView.
    if (m_swipe) {
        connect(m_swipe, &SwipeView::scrolling, this, [this](qreal offsetPx) {
            if (!m_art || m_art->width() <= 0) return;
            const qreal pos = static_cast<qreal>(m_swipe->currentIndex()) - (offsetPx / m_art->width());
            m_art->setUserPosition(pos);
            updateMetadataForUserPosition(pos);
        });
    }

    m_trackingText = new QLabel(artContainer);
    m_trackingText->setObjectName(QStringLiteral("tracking_text"));
    m_trackingText->setAlignment(Qt::AlignCenter);
    m_trackingText->setText(QStringLiteral("0:00"));
    m_trackingText->setStyleSheet(QStringLiteral(
        "QLabel { color: %1; background: %2; padding: %3px; font-size: %4px; }")
        .arg(kTitleColor, kProgressColor)
        .arg(kTrackingPaddingPx)
        .arg(kTrackingTextSizePx));
    m_trackingTextOpacity = new QGraphicsOpacityEffect(m_trackingText);
    m_trackingTextOpacity->setOpacity(0.0);
    m_trackingText->setGraphicsEffect(m_trackingTextOpacity);
    m_trackingTextFade = new QPropertyAnimation(m_trackingTextOpacity, "opacity", this);
    m_trackingTextFade->setDuration(200);
    connect(m_trackingTextFade, &QPropertyAnimation::finished, this, [this]() {
        if (m_trackingText && m_trackingTextOpacity && m_trackingTextOpacity->opacity() <= 0.01)
            m_trackingText->hide();
    });
    m_trackingText->hide();
    // T-B03-NEW-02: overlay centered (full_player.xml:10 layout_gravity=center), bukan item layout.
    m_trackingText->raise();

    // APK PlayerView.java:100 portrait: album art square = lebar tersedia (720x720 @720px).
    paddedLayout->addWidget(artContainer, 0);

    // @id/metadata: title_layout → title, artist, album.
    // D-B03-09a: wrapper container untuk translationX (MetadataView.java:153).
    auto *metadataContainer = new QWidget(padded);
    metadataContainer->setObjectName(QStringLiteral("metadata_container"));
    m_metadataContainer = metadataContainer;
    m_metadataContainer->installEventFilter(this);
    auto *metadata = new QWidget(metadataContainer);
    metadata->setObjectName(QStringLiteral("metadata"));
    m_metadataWidget = metadata;
    m_metadataOpacity = new QGraphicsOpacityEffect(metadata);
    m_metadataOpacity->setOpacity(1.0);
    metadata->setGraphicsEffect(m_metadataOpacity);
    auto *metaLayout = new QVBoxLayout(metadata);
    // APK full_player.xml: metadata hanya paddingBottom; padding horizontal ada di child.
    metaLayout->setContentsMargins(0, 0, 0, kMetadataBottomPaddingPx);
    metaLayout->setSpacing(0);

    // @id/title_layout — RelativeLayout berisi favorite/title/add_to_playlist.
    auto *titleLayoutWidget = new QWidget(metadata);
    titleLayoutWidget->setObjectName(QStringLiteral("title_layout"));
    auto *titleRow = new QHBoxLayout(titleLayoutWidget);
    // APK title buttons pakai paddingStart/End title_padding (16dp).
    titleRow->setContentsMargins(kTitlePaddingPx, 0, kTitlePaddingPx, 0);
    titleRow->setSpacing(0);
    m_favoriteButton = iconButton(QStringLiteral("ic_fullscreen_favorite_off.png"),
                                   QSize(48, 48), QString(), metadata, kTitlePaddingPx);
    m_favoriteButton->setObjectName(QStringLiteral("add_to_remove_from_favorites"));
    m_favoriteButton->hide();
    titleRow->addWidget(m_favoriteButton);

    m_title = new QLabel(metadata);
    m_title->setObjectName(QStringLiteral("title"));
    m_title->setAlignment(Qt::AlignCenter);
    m_title->setWordWrap(false); // PlayerViewText1: singleLine=true
    m_title->setLayoutDirection(Qt::LeftToRight); // PlayerViewText1: textDirection=ltr
    // D-B03-13: sans-serif/ltr/center/singleLine. marquee/fadingEdge ADAPTED sementara (user minta marquee nyata nanti).
    m_title->setStyleSheet(QStringLiteral(
        "QLabel { color: %1; font-size: %2px; font-family: sans-serif; }")
        .arg(kTitleColor).arg(kTitleTextSizePx));
    titleRow->addWidget(m_title, 1);

    m_addToPlaylistButton = iconButton(QStringLiteral("ic_add_circle.png"),
                                        QSize(48, 48),
                                        QStringLiteral("Add to playlist"), metadata, kTitlePaddingPx);
    m_addToPlaylistButton->setObjectName(QStringLiteral("add_to_playlist"));
    m_addToPlaylistButton->hide();
    titleRow->addWidget(m_addToPlaylistButton);
    metaLayout->addWidget(titleLayoutWidget);
    metaLayout->addSpacing(kTextSpacingPx);

    m_artist = new QLabel(metadata);
    m_artist->setObjectName(QStringLiteral("artist"));
    // APK full_player.xml:17-18 artist/album wrap_content + layout_centerInParent (centered).
    // PlayerViewText2: singleLine/ltr/sans-serif; fadingEdge ADAPTED sementara.
    m_artist->setAlignment(Qt::AlignHCenter | Qt::AlignVCenter);
    m_artist->setWordWrap(false);
    m_artist->setLayoutDirection(Qt::LeftToRight);
    // APK full_player.xml:17-18 artist/album marginStart/End 10.0dip.
    m_artist->setStyleSheet(QStringLiteral(
        "QLabel { color: %1; font-size: %2px; font-family: sans-serif; padding-left: %3px; padding-right: %3px; }")
        .arg(kMetaColor).arg(kMetaTextSizePx).arg(10 * kPxPerDp));
    metaLayout->addWidget(m_artist);
    metaLayout->addSpacing(kTextSpacingPx);

    m_album = new QLabel(metadata);
    m_album->setObjectName(QStringLiteral("album"));
    m_album->setAlignment(Qt::AlignHCenter | Qt::AlignVCenter);
    m_album->setWordWrap(false);
    m_album->setLayoutDirection(Qt::LeftToRight);
    m_album->setStyleSheet(m_artist->styleSheet());
    metaLayout->addWidget(m_album);
    paddedLayout->addWidget(metadataContainer);

    // @id/track_time: seekbar + track_position / track_duration.
    auto *trackTime = new QWidget(padded);
    trackTime->setObjectName(QStringLiteral("track_time"));
    auto *timeLayout = new QVBoxLayout(trackTime);
    timeLayout->setContentsMargins(kTitlePaddingPx, 0, kTitlePaddingPx, 0);
    timeLayout->setSpacing(0);

    m_seek = new QSlider(Qt::Horizontal, trackTime);
    m_seek->setObjectName(QStringLiteral("seekbar"));
    m_seek->setRange(0, 1000); // APK SeekHandler.SEEKBAR_MAX = 1000
    // APK: music_playview_progress_dot_selector.xml
    // focused->dot_focused, pressed->dot_pressed, enabled/default->dot
    const QString dotPath = AssetManager::findDrawable(QStringLiteral("music_playview_progress_dot.png"));
    const QString dotFocused = AssetManager::findDrawable(QStringLiteral("music_playview_progress_dot_focused.png"));
    const QString dotPressed = AssetManager::findDrawable(QStringLiteral("music_playview_progress_dot_pressed.png"));
    m_seek->setStyleSheet(QStringLiteral(
        "QSlider::groove:horizontal { background: %1; height: %2px; border: 0px; }"
        "QSlider::sub-page:horizontal { background: %3; height: %2px; }"
        "QSlider::handle:horizontal { image: url(%4); width: %2px; height: %2px; margin: -%5px 0 -%5px 0; }"
        "QSlider::handle:horizontal:focus { image: url(%6); }"
        "QSlider::handle:horizontal:pressed { image: url(%7); }")
        .arg(sony::activeControlNormal().name(QColor::HexArgb)) // APK scrubber background tint ?colorControlNormal
        .arg(kTimeTextSizePx / 2)
        .arg(kTitleColor)
        .arg(dotPath)
        .arg(kTimeTextSizePx / 4)
        .arg(dotFocused.isEmpty() ? dotPath : dotFocused)
        .arg(dotPressed.isEmpty() ? dotPath : dotPressed));
    timeLayout->addWidget(m_seek);

    auto *timeRow = new QHBoxLayout();
    timeRow->setContentsMargins(0, 0, 0, 0);
    timeRow->setSpacing(0);
    m_elapsed = new QLabel(trackTime);
    m_elapsed->setObjectName(QStringLiteral("track_position"));
    m_durationLabel = new QLabel(trackTime);
    auto *duration = m_durationLabel;
    duration->setObjectName(QStringLiteral("track_duration"));
    duration->setText(QStringLiteral("00:00")); // music_player_unknown_total_track_duration_txt
    // D-B03-15: full_player.xml track_position/duration 12dip, maxLines 1, sans-serif-medium.
    // D-THEME-04: warna diwarisi tema textColorPrimary (light=#de000000, dark=#ffffffff), bukan hardcode #deffffff.
    const QString timeStyle = QStringLiteral(
        "QLabel { color: %1; font-size: %2px; font-family: sans-serif; font-weight: 500; }")
        .arg(playerTrackTimeColor()).arg(kTimeTextSizePx);
    m_elapsed->setWordWrap(false);
    m_elapsed->setLayoutDirection(Qt::LeftToRight);
    m_elapsed->setStyleSheet(timeStyle);
    duration->setWordWrap(false);
    duration->setLayoutDirection(Qt::LeftToRight);
    duration->setStyleSheet(timeStyle);
    timeRow->addWidget(m_elapsed);
    timeRow->addStretch(1);
    timeRow->addWidget(duration);
    timeLayout->addLayout(timeRow);
    paddedLayout->addWidget(trackTime);

    // @id/player_controls_container:
    // shuffle → previous → play_pause → next → repeat (bobot 0.2 / 0.15).
    auto *controls = new QWidget(padded);
    controls->setObjectName(QStringLiteral("player_controls_container"));
    auto *controlLayout = new QHBoxLayout(controls);
    controlLayout->setContentsMargins(0, kControlsTopPaddingPx, 0, 12 * kPxPerDp); // nudge up 12dp (ADAPTED, user test 2026-12-02)
    controlLayout->setSpacing(0);

    m_shuffle = iconButton(QStringLiteral("playerview_shuffle_off.png"),
                           QSize(48, 48), QStringLiteral("Turn on shuffle"), controls);
    m_shuffle->setObjectName(QStringLiteral("shuffle"));
    controlLayout->addWidget(m_shuffle);
    controlLayout->setStretch(controlLayout->count() - 1, 4);

    controlLayout->addSpacing(kSmallPaddingPx);
    // A-01 resolved (izin eksplisit 2026-12-01): APK Full Player memakai ImageButton
    // previous/next dan com.sonyericsson.music.ui.PlayPauseButton (custom drawables),
    // bukan widget_*_normal.png. Legacy BAG-10 (widget, pra-ADR-008) tidak diubah; ADR-008: widget/statusbar notification ADAPTED terkait BAG-9/BAG-7/BAG-5.
    m_previous = new PreviousControl(controls);
    m_previous->setObjectName(QStringLiteral("previous"));
    m_previous->setFixedSize(kControlSizePx, kControlSizePx);
    m_previous->setToolTip(QStringLiteral("Previous"));
    m_previous->setAccessibleName(QStringLiteral("Previous"));
    controlLayout->addWidget(m_previous);
    controlLayout->setStretch(controlLayout->count() - 1, 3);
    controlLayout->addSpacing(kMediumPaddingPx);

    m_play = new PlayPauseControl(controls);
    m_play->setObjectName(QStringLiteral("play_pause"));
    m_play->setFixedSize(kPlayPauseSizePx, kPlayPauseSizePx);
    controlLayout->addWidget(m_play);
    controlLayout->setStretch(controlLayout->count() - 1, 3);
    controlLayout->addSpacing(kMediumPaddingPx);

    m_next = new NextControl(controls);
    m_next->setObjectName(QStringLiteral("next"));
    m_next->setFixedSize(kControlSizePx, kControlSizePx);
    m_next->setToolTip(QStringLiteral("Next"));
    m_next->setAccessibleName(QStringLiteral("Next"));
    controlLayout->addWidget(m_next);
    controlLayout->setStretch(controlLayout->count() - 1, 3);
    controlLayout->addSpacing(kSmallPaddingPx);

    m_repeat = iconButton(QStringLiteral("playerview_repeat_all.png"),
                          QSize(48, 48),
                          QStringLiteral("Set repeat all songs"), controls);
    m_repeat->setObjectName(QStringLiteral("repeat"));
    controlLayout->addWidget(m_repeat);
    controlLayout->setStretch(controlLayout->count() - 1, 3);
    paddedLayout->addWidget(controls);

    // @id/loading — ProgressBar invisible di dalam album_art_container (APK: MusicProgressBarSmall).
    m_loading = new QProgressBar(artContainer);
    m_loading->setObjectName(QStringLiteral("loading"));
    m_loading->setRange(0, 0); // indeterminate
    m_loading->setTextVisible(false);
    // D-B03-17: MusicProgressBarStyleLarge -> Widget.ProgressBar.Large 76dip (AOSP styles.xml).
    m_loading->setFixedSize(76 * kPxPerDp, 76 * kPxPerDp);
    m_loading->hide();
    // APK PlayerFragment: SHOW_LOADING_PROGRESS_DELAY=750, fade alpha in/out.
    m_loadingOpacity = new QGraphicsOpacityEffect(m_loading);
    m_loadingOpacity->setOpacity(0.0);
    m_loading->setGraphicsEffect(m_loadingOpacity);
    m_loadingFade = new QPropertyAnimation(m_loadingOpacity, "opacity", this);
    m_loadingFade->setDuration(250);
    connect(m_loadingFade, &QPropertyAnimation::finished, this, [this]() {
        if (m_loading && !m_loadingVisible) m_loading->hide();
    });
    m_loadingDelayTimer = new QTimer(this);
    m_loadingDelayTimer->setSingleShot(true);
    m_loadingDelayTimer->setInterval(750); // SHOW_LOADING_PROGRESS_DELAY
    connect(m_loadingDelayTimer, &QTimer::timeout, this, [this]() {
        if (!m_loading) return;
        m_loading->show();
        m_loadingFade->stop();
        m_loadingFade->setStartValue(m_loadingOpacity->opacity());
        m_loadingFade->setEndValue(1.0);
        m_loadingFade->start();
    });

    // playindicator.xml (<merge>) — overlay indikator pada art_pager.
    m_playIndicator = new QWidget(m_art);
    m_playIndicator->setObjectName(QStringLiteral("playindicator"));
    m_playIndicator->hide();
    m_playIndicatorSpinner = new QProgressBar(m_playIndicator);
    m_playIndicatorSpinner->setObjectName(QStringLiteral("playindicator_spinner"));
    m_playIndicatorSpinner->setRange(0, 0);
    m_playIndicatorSpinner->setTextVisible(false);
    m_playIndicatorSpinner->setFixedSize(32, 32); // PlayqueueProgressSpinner 16dp*2
    m_playIndicatorSpinner->hide();

    swipeLayout->addWidget(padded);
    root->addWidget(swipe);

    applyTrack(0);
    refreshElapsed();
    refreshTransportIcons();
    updateMetadataPosition();
    updateArtOverlaysGeometry();

    // ADR-004 Fase 4: perintah diteruskan ke PlaybackController; state visual
    // di-update dari sinyal controller melalui slot setPlaying/setShuffle/...
    connect(m_play, &QPushButton::clicked, this, &PlayerView::playPauseRequested);
    connect(m_previous, &QPushButton::clicked, this, &PlayerView::previousRequested);
    connect(m_next, &QPushButton::clicked, this, &PlayerView::nextRequested);
    connect(m_shuffle, &QPushButton::clicked, this, [this]() {
        emit shuffleToggled(!m_shuffleOn);
    });
    connect(m_repeat, &QPushButton::clicked, this, &PlayerView::repeatCycled);
    // APK SeekHandler: tracking overlay, jangan override posisi saat user tracking.
    connect(m_seek, &QSlider::sliderPressed, this, [this]() {
        m_tracking = true;
        if (m_trackingText) {
            m_trackingText->show();
            if (m_trackingTextFade && m_trackingTextOpacity) {
                m_trackingTextFade->stop();
                m_trackingTextFade->setStartValue(m_trackingTextOpacity->opacity());
                m_trackingTextFade->setEndValue(1.0);
                m_trackingTextFade->start();
            }
        }
        updateTrackingText(m_seek->value());
    });
    connect(m_seek, &QSlider::sliderMoved, this, [this](int value) {
        updateTrackingText(value);
        m_elapsed->setText(formatElapsed(progressToPlaybackPosition(value) / 1000));
    });
    connect(m_seek, &QSlider::sliderReleased, this, [this]() {
        const int value = m_seek->value();
        const qint64 pos = static_cast<qint64>(progressToPlaybackPosition(value));
        m_tracking = false;
        if (m_trackingTextFade && m_trackingTextOpacity) {
            m_trackingTextFade->stop();
            m_trackingTextFade->setStartValue(m_trackingTextOpacity->opacity());
            m_trackingTextFade->setEndValue(0.0);
            m_trackingTextFade->start();
        } else if (m_trackingText) {
            m_trackingText->hide();
        }
        emit seekRequested(pos);
        m_playbackPositionMs = pos;
        refreshElapsed();
    });
    connect(m_seek, &QSlider::valueChanged, this, [this](int value) {
        if (m_tracking) {
            updateTrackingText(value);
        }
        refreshElapsed();
    });

    m_shuffle->installEventFilter(this);
    m_repeat->installEventFilter(this);
    m_seek->installEventFilter(this);
}

void PlayerView::applyTrack(int index)
{
    m_trackIndex = index;
    // APK ArtPagerView: 3 child slots, position/userPosition/bitmap change.
    if (m_art) {
        const int count = qMax(kArtCount, m_swipe ? m_swipe->currentIndex() + 1 : kArtCount);
        m_art->setCount(qMax(m_art->count(), count));
        QPixmap artPx;
        if (!m_artPath.isEmpty() && QFileInfo(m_artPath).isAbsolute() && QFileInfo(m_artPath).exists())
            artPx = QPixmap(m_artPath);
        if (artPx.isNull()) {
            // APK GawUtils default album art from name (EditMusicInfoUtils.getDefaultAlbumArt).
            // Fallback only when no real album art; does not override real art.
            const QString albumName = m_albumText.trimmed();
            const QString titleName = m_titleText.trimmed();
            const bool albumKnown = !albumName.isEmpty()
                && albumName != QStringLiteral("Unknown album")
                && albumName != QStringLiteral("music_library_unknown_album_txt");
            const bool titleKnown = !titleName.isEmpty()
                && titleName != QStringLiteral("Unknown song");
            if (albumKnown)
                artPx = GeneratedArtwork::generate(albumName, 512);
            else if (titleKnown)
                artPx = GeneratedArtwork::generate(titleName, 512);
        }
        if (artPx.isNull())
            artPx = AssetManager::pixmap(QString::fromLatin1(kArt[index % kArtCount]));
        if (artPx.isNull())
            artPx = AssetManager::pixmap(QStringLiteral("landing_album_default.png"));
        m_art->setCurrentPixmap(index, artPx);
        m_art->setUserPosition(static_cast<qreal>(index));
        if (m_backPlate) m_backPlate->setImage(artPx, true); // APK BackPlate crossfade (ADAPTED blur)
    }
    m_title->setText(QStringLiteral("Unknown song"));   // music_unknown_track
    m_artist->setText(QStringLiteral("Unknown artist")); // music_library_unknown_artist_txt
    m_album->setText(QStringLiteral("Unknown album"));   // music_library_unknown_album_txt
    if (m_metadataOpacity) m_metadataOpacity->setOpacity(1.0);
    m_playbackPositionMs = 0;
    m_tracking = false;
    if (m_trackingTextFade && m_trackingTextOpacity) { m_trackingTextFade->stop(); m_trackingTextFade->setStartValue(m_trackingTextOpacity->opacity()); m_trackingTextFade->setEndValue(0.0); m_trackingTextFade->start(); } else if (m_trackingText) { m_trackingText->hide(); }
    {
        const QSignalBlocker blocker(m_seek);
        m_seek->setValue(0);
    }
}

void PlayerView::refreshTransportIcons()
{
    // APK PlayPauseButton.setPlaying(playing, animate): morph animation 350ms.
    // A-01 resolved: uses PlayPauseControl, not widget_play/pause_normal.png.
    if (m_play) {
        m_play->setPlaying(m_playing, true);
    }
}

void PlayerView::refreshShuffleIcon()
{
    // APK: music_playview_shuffle_on/off_selector.xml
    // focused -> playerview_shuffle_on/off_focused, default -> playerview_shuffle_on/off
    const bool focused = m_shuffle && m_shuffle->hasFocus();
    const QString asset = m_shuffleOn
        ? (focused ? QStringLiteral("playerview_shuffle_on_focused.png")
                   : QStringLiteral("playerview_shuffle_on.png"))
        : (focused ? QStringLiteral("playerview_shuffle_off_focused.png")
                   : QStringLiteral("playerview_shuffle_off.png"));
    m_shuffle->setIcon(QIcon(AssetManager::pixmap(asset)));
    m_shuffle->setToolTip(m_shuffleOn ? QStringLiteral("Turn off shuffle")
                                      : QStringLiteral("Turn on shuffle"));
}

void PlayerView::refreshRepeatIcon()
{
    // APK MediaPlaybackConstants/RepeatModes: OFF=0, ALL=1, ONE=2.
    // APK RepeatButton: OFF->repeat_off+"Set repeat all", ALL->repeat_all+"Set repeat one", ONE->repeat_one+"Set repeat off"
    // Qt controller (PlaybackController.h): RepeatAll=0, RepeatOne=1, RepeatOff=2 (pre-existing contract).
    // Mapping UI dari mode controller ke presentasi APK:
    const int apkMode = (m_repeatMode == 0) ? 1 /*ALL*/ : (m_repeatMode == 1) ? 2 /*ONE*/ : 0 /*OFF*/;
    const bool focused = m_repeat && m_repeat->hasFocus();
    static const char *assets[] = {
        "playerview_repeat_off.png",  // APK OFF
        "playerview_repeat_all.png",  // APK ALL
        "playerview_repeat_one.png"   // APK ONE
    };
    static const char *focusedAssets[] = {
        "playerview_repeat_off_focused.png",
        "playerview_repeat_all_focused.png",
        "playerview_repeat_one_focused.png"
    };
    static const char *tips[] = {
        "Set repeat all songs",  // OFF -> next ALL
        "Set repeat this song",  // ALL -> next ONE
        "Set repeat off"         // ONE -> next OFF
    };
    m_repeat->setIcon(QIcon(AssetManager::pixmap(QString::fromLatin1(
        focused ? focusedAssets[apkMode] : assets[apkMode]))));
    m_repeat->setToolTip(QString::fromLatin1(tips[apkMode]));
}

int PlayerView::progressToPlaybackPosition(int progress) const
{
    // APK SeekHandler.progressToPlaybackPosition: progress/SEEKBAR_MAX * duration
    if (m_durationMs <= 0) return 0;
    return static_cast<int>((static_cast<qint64>(qBound(0, progress, 1000)) * m_durationMs) / 1000);
}

void PlayerView::updateTrackingText(int progress)
{
    if (!m_trackingText) return;
    const int secs = progressToPlaybackPosition(progress) / 1000;
    m_trackingText->setText(formatElapsed(secs));
    updateArtOverlaysGeometry();
}

void PlayerView::updateMetadataForUserPosition(qreal userPosition)
{
    // APK MetadataView.java:130-190 — alpha/translation/text neighbor crossfade.
    if (!m_metadataWidget) return;
    const qreal f = userPosition;
    const int iFloorRaw = static_cast<int>(std::floor(f));
    const qreal f3 = f - static_cast<qreal>(iFloorRaw);
    qreal alpha = 1.0;
    qreal translateX = 0.0;
    int displayIndex = m_trackIndex;
    const qreal translateLength = (m_metadataContainer ? m_metadataContainer->width() : m_metadataWidget->width()) * 0.05;
    if (f == static_cast<qreal>(iFloorRaw)) {
        alpha = 1.0;
        translateX = 0.0;
        displayIndex = m_trackIndex;
    } else if (f3 < 0.5) {
        alpha = 1.0 - (f3 * 2.0);
        translateX = (-f3) * 2.0 * translateLength;
        displayIndex = m_trackIndex;
    } else {
        // APK: switch to neighbor iFloor+1
        const int count = m_libraryModel ? m_libraryModel->rowCount() : 0;
        const int neighbor = (count > 0) ? ((iFloorRaw + 1) % count + count) % count : m_trackIndex;
        displayIndex = neighbor;
        alpha = (f3 - 0.5) * 2.0;
        translateX = translateLength * (1.0 - f3) * 2.0;
    }
    alpha = qBound(0.0, alpha, 1.0);

    // D-B03-09b: neighbor text crossfade (read-only LibraryModel)
    if (m_libraryModel && displayIndex != m_trackIndex && displayIndex >= 0
        && displayIndex < m_libraryModel->rowCount()) {
        const QModelIndex idx = m_libraryModel->index(displayIndex, 0);
        auto t = m_libraryModel->data(idx, LibraryModel::TitleRole).toString();
        auto ar = m_libraryModel->data(idx, LibraryModel::ArtistRole).toString();
        auto al = m_libraryModel->data(idx, LibraryModel::AlbumRole).toString();
        m_title->setText(t.isEmpty() ? QStringLiteral("Unknown song") : t);
        m_artist->setText(ar.isEmpty() ? QStringLiteral("Unknown artist") : ar);
        m_album->setText(al.isEmpty() ? QStringLiteral("Unknown album") : al);
    } else {
        m_title->setText(m_titleText.isEmpty() ? QStringLiteral("Unknown song") : m_titleText);
        m_artist->setText(m_artistText.isEmpty() ? QStringLiteral("Unknown artist") : m_artistText);
        m_album->setText(m_albumText.isEmpty() ? QStringLiteral("Unknown album") : m_albumText);
    }

    if (m_metadataOpacity) m_metadataOpacity->setOpacity(alpha);
    m_metadataTranslateX = translateX; // D-B03-09a
    updateMetadataPosition();
}

void PlayerView::refreshElapsed()
{
    const int secs = m_tracking
        ? progressToPlaybackPosition(m_seek->value()) / 1000
        : static_cast<int>(qMax<qint64>(0, m_playbackPositionMs) / 1000);
    m_elapsed->setText(formatElapsed(secs));
}



void PlayerView::updateMetadataPosition()
{
    if (!m_metadataContainer || !m_metadataWidget) return;
    const int w = m_metadataContainer->width();
    if (w <= 0) return;
    m_metadataWidget->setFixedWidth(w);
    const int h = m_metadataWidget->sizeHint().height();
    m_metadataContainer->setFixedHeight(h);
    m_metadataWidget->setGeometry(qRound(m_metadataTranslateX), 0, w, h);
}
void PlayerView::updateArtOverlaysGeometry()
{
    if (!m_artContainer) return;
    const QRect area = m_artContainer->rect();
    // T-B03-NEW-01: loading layout_gravity=center (full_player.xml:9)
    if (m_loading) {
        const QSize ls = m_loading->size();
        m_loading->move(area.center().x() - ls.width() / 2, area.center().y() - ls.height() / 2);
        m_loading->raise();
    }
    // T-B03-NEW-02: tracking_text layout_gravity=center overlay (full_player.xml:10)
    if (m_trackingText) {
        m_trackingText->adjustSize();
        const QSize ts = m_trackingText->size();
        m_trackingText->move(area.center().x() - ts.width() / 2, area.center().y() - ts.height() / 2);
        m_trackingText->raise();
    }
}
void PlayerView::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_backPlate && m_swipe) {
        m_backPlate->setGeometry(m_swipe->rect());
        m_backPlate->lower();
    }
    if (m_artContainer) {
        const int w = m_artContainer->width();
        if (w > 0) m_artContainer->setFixedHeight(w); // APK: square art 720x720 @720 width
    }
    updateArtOverlaysGeometry();
}

bool PlayerView::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_artContainer && (event->type() == QEvent::Resize || event->type() == QEvent::Show)) {
        updateArtOverlaysGeometry();
    }
    if (watched == m_metadataContainer && (event->type() == QEvent::Resize || event->type() == QEvent::Show)) {
        updateMetadataPosition();
    }
    if (watched == m_shuffle || watched == m_repeat) {
        if (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut) {
            if (watched == m_shuffle) refreshShuffleIcon();
            if (watched == m_repeat) refreshRepeatIcon();
        }
    }
    // APK SeekHandler: key/focus tracking on seekbar (left/right), commit on release/focus loss.
    if (watched == m_seek) {
        if (event->type() == QEvent::KeyPress) {
            auto *ke = static_cast<QKeyEvent *>(event);
            if (ke->key() == Qt::Key_Left || ke->key() == Qt::Key_Right) {
                if (!m_tracking) {
                    m_tracking = true;
                    if (m_trackingText) {
                        m_trackingText->show();
                        if (m_trackingTextFade && m_trackingTextOpacity) {
                            m_trackingTextFade->stop();
                            m_trackingTextFade->setStartValue(m_trackingTextOpacity->opacity());
                            m_trackingTextFade->setEndValue(1.0);
                            m_trackingTextFade->start();
                        }
                    }
                }
                updateTrackingText(m_seek->value());
            }
        } else if (event->type() == QEvent::KeyRelease) {
            auto *ke = static_cast<QKeyEvent *>(event);
            if ((ke->key() == Qt::Key_Left || ke->key() == Qt::Key_Right) && m_tracking) {
                m_tracking = false;
                if (m_trackingTextFade && m_trackingTextOpacity) {
            m_trackingTextFade->stop();
            m_trackingTextFade->setStartValue(m_trackingTextOpacity->opacity());
            m_trackingTextFade->setEndValue(0.0);
            m_trackingTextFade->start();
        } else if (m_trackingText) {
            m_trackingText->hide();
        }
                const qint64 pos = static_cast<qint64>(progressToPlaybackPosition(m_seek->value()));
                m_playbackPositionMs = pos;
                emit seekRequested(pos);
                refreshElapsed();
            }
        } else if (event->type() == QEvent::FocusOut) {
            if (m_tracking) {
                m_tracking = false;
                if (m_trackingTextFade && m_trackingTextOpacity) {
            m_trackingTextFade->stop();
            m_trackingTextFade->setStartValue(m_trackingTextOpacity->opacity());
            m_trackingTextFade->setEndValue(0.0);
            m_trackingTextFade->start();
        } else if (m_trackingText) {
            m_trackingText->hide();
        }
                const qint64 pos = static_cast<qint64>(progressToPlaybackPosition(m_seek->value()));
                m_playbackPositionMs = pos;
                emit seekRequested(pos);
                refreshElapsed();
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}


void PlayerView::setLibraryModel(LibraryModel *model)
{
    m_libraryModel = model; // D-B03-09b: read-only neighbor lookup
}

void PlayerView::setTrackInfo(int index, const QString &title, const QString &artist,
                              const QString &album, const QString &path,
                              const QString &artPath)
{
    Q_UNUSED(path)
    m_trackIndex = qMax(0, index);
    m_artPath = artPath;
    m_titleText = title.isEmpty() ? QStringLiteral("Unknown song") : title;
    m_artistText = artist.isEmpty() ? QStringLiteral("Unknown artist") : artist;
    m_albumText = album.isEmpty() ? QStringLiteral("Unknown album") : album;
    applyTrack(m_trackIndex % kArtCount);
    m_title->setText(m_titleText);
    m_artist->setText(m_artistText);
    m_album->setText(m_albumText);
    // APK MetadataView.java:169-184: add_to_playlist/favorite VISIBLE untuk MediaStore/local URI.
    // Desktop: track LibraryModel adalah lokal -> tampilkan. Action click BLOCKED BAG-9 (ADR-008, legacy BAG-09 backend).
    const bool localTrack = !path.isEmpty() || index >= 0;
    if (m_favoriteButton) m_favoriteButton->setVisible(localTrack);
    if (m_addToPlaylistButton) m_addToPlaylistButton->setVisible(localTrack);
    m_metadataTranslateX = 0.0;
    if (m_metadataOpacity) m_metadataOpacity->setOpacity(1.0);
    updateMetadataPosition();
    m_seek->setValue(0);
    if (m_swipe) m_swipe->setCurrentIndex(m_trackIndex);
}

void PlayerView::setTrackCount(int count)
{
    if (m_swipe) m_swipe->setCount(count);
    if (m_art) m_art->setCount(count);
}

void PlayerView::setPlaying(bool playing)
{
    m_playing = playing;
    refreshTransportIcons();
}

void PlayerView::setPosition(qint64 positionMs)
{
    m_playbackPositionMs = qMax<qint64>(0, positionMs);
    if (m_tracking) {
        return; // APK SeekHandler: jangan ganggu saat user tracking
    }
    int value = 0;
    if (m_durationMs > 0) {
        value = static_cast<int>((m_playbackPositionMs * 1000) / m_durationMs);
        value = qBound(0, value, 1000);
    }
    if (m_seek->value() != value) {
        const QSignalBlocker blocker(m_seek);
        m_seek->setValue(value);
    }
    refreshElapsed();
}

void PlayerView::setDuration(qint64 durationMs)
{
    m_durationMs = qMax<qint64>(0, durationMs);
    m_seek->setRange(0, 1000);
    if (m_durationLabel) {
        m_durationLabel->setText(formatElapsed(static_cast<int>(m_durationMs / 1000)));
    }
    // re-sync posisi ke skala 1000
    if (!m_tracking) {
        setPosition(m_playbackPositionMs);
    }
}

void PlayerView::setShuffle(bool enabled)
{
    m_shuffleOn = enabled;
    refreshShuffleIcon();
}

void PlayerView::setRepeat(int mode)
{
    if (mode >= 0 && mode <= 2) {
        m_repeatMode = mode;
        refreshRepeatIcon();
    }
}

void PlayerView::setLoading(bool loading)
{
    // APK PlayerFragment.updateLoadingProgress: delay 750ms, fade alpha.
    if (!m_loading || !m_loadingDelayTimer || !m_loadingFade || !m_loadingOpacity) return;
    if (loading) {
        if (!m_loadingVisible) {
            m_loadingVisible = true;
            m_loadingOpacity->setOpacity(0.0);
            m_loading->show();
            m_loadingDelayTimer->start();
        }
    } else {
        m_loadingDelayTimer->stop();
        if (m_loadingVisible) {
            m_loadingVisible = false;
            m_loadingFade->stop();
            m_loadingFade->setStartValue(m_loadingOpacity->opacity());
            m_loadingFade->setEndValue(0.0);
            m_loadingFade->start();
        }
    }
}

void PlayerView::setPlayIndicatorVisible(bool visible, bool showSpinner)
{
    // APK playindicator.xml: ImageView#playindicator + ProgressBar#playindicator_spinner
    if (m_playIndicator) m_playIndicator->setVisible(visible);
    if (m_playIndicatorSpinner) m_playIndicatorSpinner->setVisible(visible && showSpinner);
}
