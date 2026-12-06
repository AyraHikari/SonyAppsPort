#include "MprisWidget.h"

#include "assets/AssetManager.h"
#include "backend/mpris/MprisController.h"
#include "ui/common/SonyTheme.h"

#include <QDir>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QSize>
#include <QSizePolicy>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace {

// APK home widget (musicwidget.xml) visual — ADAPTED for in-app desktop MPRIS widget.
// Not Android RemoteViews/AppWidget parity; layout metrics/sizing are desktop-adapted.
inline QString kTextPrimary() { return sony::widgetTextColor().name(QColor::HexArgb); }   // APK widget_text_color #ffffffff (WidgetTextStyle)
inline QString kTextSecondary() { return sony::widgetTextColor().name(QColor::HexArgb); } // APK widget_text_color #ffffffff (WidgetTextStyle title/artist)
// Status connected/disconnected: tidak ada token warna APK; warna hardcode dihapus.

QLabel *makeLabel(const QString &text, const QString &color, int sp,
                  QFont::Weight weight = QFont::Normal, QWidget *parent = nullptr)
{
    auto *l = new QLabel(text, parent);
    l->setWordWrap(false);
    l->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    QFont f = sony::font(sp, weight);
    l->setFont(f);
    l->setStyleSheet(QStringLiteral("QLabel { color: %1; background: transparent; }").arg(color));
    return l;
}

QPixmap cropNinePatchMarkers(const QPixmap &px)
{
    // ADAPTED: AssetManager loads .9.png as raster including 1px stretch/padding markers.
    // For simple background use we crop markers; not full 9-patch stretch rendering.
    if (px.isNull() || px.width() <= 2 || px.height() <= 2)
        return px;
    return px.copy(1, 1, px.width() - 2, px.height() - 2);
}

QString widgetPlateStyleSheet()
{
    // APK: android:background="@drawable/widget_plate" (drawable-nodpi/widget_plate.9.png)
    AssetManager::ResolveResult rr;
    const QPixmap raw = AssetManager::pixmapFor(QStringLiteral("widget_plate"), AssetManager::RenderOptions{}, &rr);
    if (raw.isNull())
        return QStringLiteral("QFrame#widgetPlate { background: transparent; }"); // ADAPTED fallback (no APK token)

    QPixmap plate = rr.kind == AssetManager::ResourceKind::NinePatch ? cropNinePatchMarkers(raw) : raw;
    QString tmpDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    if (tmpDir.isEmpty())
        tmpDir = QStringLiteral("/tmp");
    QDir().mkpath(tmpDir);
    const QString tmpPath = tmpDir + QStringLiteral("/sony-music-widget_plate.png");
    if (plate.save(tmpPath, "PNG")) {
        return QStringLiteral(
                   "QFrame#widgetPlate { border-image: url(%1) 6 6 6 6 stretch stretch; background: transparent; }")
            .arg(tmpPath);
    }
    return QStringLiteral("QFrame#widgetPlate { background: transparent; }");
}

QIcon widgetSelectorIcon(const QString &selectorName)
{
    // APK widget selectors (widget_*_buttons.xml): pressed/focused/[enabled=false loading]/normal.
    // ADAPTED: desktop has no MPRIS loading state. Do not map Disabled to selector
    // enabled=false (APK loading PNG); let Qt derive a disabled look from Normal when
    // controls are unavailable (no connection/canControl).
    QIcon icon;
    auto add = [&](QIcon::Mode mode, QIcon::State state, bool enabled, bool pressed, bool focused) {
        AssetManager::RenderOptions opt;
        opt.enabled = enabled;
        opt.pressed = pressed;
        opt.focused = focused;
        const QPixmap px = AssetManager::pixmapFor(selectorName, opt);
        if (!px.isNull())
            icon.addPixmap(px, mode, state);
    };

    add(QIcon::Normal, QIcon::Off, true, false, false);
    add(QIcon::Active, QIcon::Off, true, true, false);    // pressed
    add(QIcon::Selected, QIcon::Off, true, false, true);  // focused
    // No explicit Disabled pixmap: avoids APK loading PNG for desktop "not controllable".

    if (icon.isNull())
        icon = AssetManager::icon(selectorName);
    return icon;
}

QPushButton *makeWidgetButton(const QIcon &icon, const QString &accessibleName,
                              const QSize &iconSize, QWidget *parent = nullptr)
{
    auto *b = new QPushButton(parent);
    b->setIcon(icon);
    b->setIconSize(iconSize);
    b->setFixedSize(iconSize + QSize(12, 12));
    b->setCursor(Qt::PointingHandCursor);
    b->setFlat(true);
    b->setAccessibleName(accessibleName);
    b->setToolTip(accessibleName);
    // ADAPTED: APK ImageButton uses @null background + selector src; Qt uses flat button.
    b->setStyleSheet(QStringLiteral(
        "QPushButton { border: 0; background: transparent; padding: 6px; }"
        "QPushButton:pressed:!disabled { background: %1; border-radius: 4px; }"
        "QPushButton:disabled { background: transparent; }")
        .arg(sony::black12Pct().name(QColor::HexArgb))); // APK control_highlight colors.xml:14/100
    return b;
}

QPixmap albumArtFallback()
{
    // APK: musicwidget.xml widget_default_album_art src="@drawable/musicplayer_library_default_album"
    QPixmap art = AssetManager::pixmap(QStringLiteral("musicplayer_library_default_album"));
    return art;
}

} // namespace

MprisWidget::MprisWidget(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    refreshConnection();
    refreshPlayback();
    refreshMetadata();
    refreshCapabilities();
}

void MprisWidget::buildUi()
{
    setObjectName(QStringLiteral("mprisWidget"));
    setStyleSheet(QStringLiteral("QWidget#mprisWidget { background: transparent; }"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(4);

    // APK musicwidget.xml: LinearLayout horizontal, background @drawable/widget_plate
    auto *plate = new QFrame(this);
    plate->setObjectName(QStringLiteral("widgetPlate"));
    plate->setStyleSheet(widgetPlateStyleSheet());
    plate->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    auto *plateRow = new QHBoxLayout(plate);
    plateRow->setContentsMargins(0, 0, 0, 0);
    plateRow->setSpacing(0);

    // Left: album art container (APK: FrameLayout wrap width, fill height;
    // widget_default_album_art fitCenter adjustViewBounds). ADAPTED fixed square size.
    m_artLabel = new QLabel(plate);
    m_artLabel->setObjectName(QStringLiteral("mprisArt"));
    m_artLabel->setFixedSize(96, 96);
    m_artLabel->setAlignment(Qt::AlignCenter);
    m_artLabel->setStyleSheet(QStringLiteral("QLabel#mprisArt { background: transparent; }"));
    {
        const QPixmap art = albumArtFallback();
        if (!art.isNull())
            m_artLabel->setPixmap(art.scaled(m_artLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        m_artLabel->setToolTip(QStringLiteral("Album art (APK fallback: musicplayer_library_default_album)"));
    }

    // Right: song/control container (APK: vertical LinearLayout weight=1)
    auto *right = new QVBoxLayout();
    right->setContentsMargins(8, 6, 8, 6);
    right->setSpacing(2);

    // Top info row (APK: widget_source_and_song). ADAPTED: no source image, title+artist only.
    auto *infoRow = new QHBoxLayout();
    infoRow->setContentsMargins(0, 0, 0, 0);
    infoRow->setSpacing(6);

    m_trackLabel = makeLabel(QString(), kTextPrimary(), 12, QFont::DemiBold, plate);
    m_artistLabel = makeLabel(QString(), kTextSecondary(), 11, QFont::Normal, plate);
    m_trackLabel->setToolTip(QString());
    m_artistLabel->setToolTip(QString());

    infoRow->addWidget(m_trackLabel, 1);
    infoRow->addWidget(m_artistLabel, 1);

    // Bottom buttons row (APK: widget_buttons, weightSum, prev/start/next)
    // Assets: widget_previous_buttons, widget_play_buttons/widget_pause_buttons, widget_next_buttons
    auto *buttonsRow = new QHBoxLayout();
    buttonsRow->setContentsMargins(0, 0, 0, 0);
    buttonsRow->setSpacing(0);

    const QIcon prevIcon = widgetSelectorIcon(QStringLiteral("widget_previous_buttons"));
    const QIcon playIcon = widgetSelectorIcon(QStringLiteral("widget_play_buttons"));
    const QIcon nextIcon = widgetSelectorIcon(QStringLiteral("widget_next_buttons"));

    // Icon size ADAPTED to desktop; APK uses wrap/fill with ImageButton src drawables.
    const QSize btnIconSize(48, 48);
    m_prevBtn = makeWidgetButton(prevIcon, QStringLiteral("Previous"), btnIconSize, plate);
    m_playPauseBtn = makeWidgetButton(playIcon, QStringLiteral("Play"), btnIconSize, plate);
    m_nextBtn = makeWidgetButton(nextIcon, QStringLiteral("Next"), btnIconSize, plate);

    buttonsRow->addStretch(1);
    buttonsRow->addWidget(m_prevBtn);
    buttonsRow->addStretch(1);
    buttonsRow->addWidget(m_playPauseBtn);
    buttonsRow->addStretch(1);
    buttonsRow->addWidget(m_nextBtn);
    buttonsRow->addStretch(1);

    right->addLayout(infoRow);
    right->addStretch(1);
    right->addLayout(buttonsRow);

    plateRow->addWidget(m_artLabel, 0, Qt::AlignVCenter);
    plateRow->addLayout(right, 1);

    // Desktop adaptation: compact status line (not in musicwidget.xml). Keeps MPRIS status visible.
    m_statusLabel = makeLabel(QString(), kTextSecondary(), 9, QFont::Normal, this);
    m_connectionLabel = makeLabel(QString(), kTextSecondary(), 9, QFont::Normal, this);

    root->addWidget(plate);
    root->addWidget(m_statusLabel);
    root->addWidget(m_connectionLabel);

    connect(m_prevBtn, &QPushButton::clicked, this, &MprisWidget::previousRequested);
    connect(m_playPauseBtn, &QPushButton::clicked, this, &MprisWidget::playPauseRequested);
    connect(m_nextBtn, &QPushButton::clicked, this, &MprisWidget::nextRequested);
}

void MprisWidget::setController(MprisController *controller)
{
    if (m_controller == controller)
        return;
    if (m_controller)
        disconnect(m_controller, nullptr, this, nullptr);
    m_controller = controller;
    if (m_controller) {
        connect(m_controller, &MprisController::connectionChanged, this, &MprisWidget::refreshConnection);
        connect(m_controller, &MprisController::playbackStatusChanged, this, &MprisWidget::refreshPlayback);
        connect(m_controller, &MprisController::metadataChanged, this, &MprisWidget::refreshMetadata);
        connect(m_controller, &MprisController::positionChanged, this, &MprisWidget::refreshMetadata);
        connect(m_controller, &MprisController::capabilitiesChanged, this, &MprisWidget::refreshCapabilities);
    }
    refreshConnection();
    refreshPlayback();
    refreshMetadata();
    refreshCapabilities();
}

QString MprisWidget::statusText() const
{
    if (!m_controller)
        return QStringLiteral("Disconnected");
    return m_controller->isConnected() ? QStringLiteral("Connected") : QStringLiteral("Disconnected");
}

void MprisWidget::refreshConnection()
{
    const bool connected = m_controller && m_controller->isConnected();
    m_connectionLabel->setText(QStringLiteral("MPRIS: %1 — %2")
                                   .arg(statusText(),
                                        connected ? m_controller->serviceName()
                                                  : QStringLiteral("(not registered)")));
    m_connectionLabel->setStyleSheet(QStringLiteral("QLabel { color: %1; background: transparent; }")
                                         .arg(kTextSecondary())); // no APK status token; use secondary text token
    updateControlButtons();
}

void MprisWidget::refreshPlayback()
{
    updateControlButtons();
    refreshMetadata();
}

void MprisWidget::refreshMetadata()
{
    if (!m_controller) {
        m_trackLabel->setText(QStringLiteral("No track"));
        m_artistLabel->setText(QStringLiteral("-"));
        m_trackLabel->setToolTip(m_trackLabel->text());
        m_artistLabel->setToolTip(m_artistLabel->text());
        m_statusLabel->setText(QStringLiteral("Disconnected"));
        if (m_artLabel) {
            const QPixmap art = albumArtFallback();
            if (!art.isNull())
                m_artLabel->setPixmap(art.scaled(m_artLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
        return;
    }

    const QString title = m_controller->currentTitle().isEmpty()
                              ? QStringLiteral("No track")
                              : m_controller->currentTitle();
    const QString artist = m_controller->currentArtist().isEmpty()
                               ? QStringLiteral("-")
                               : m_controller->currentArtist();
    const QString status = m_controller->playbackStatus();
    const qint64 posMs = m_controller->positionUs() / 1000;
    const qint64 durMs = m_controller->durationUs() / 1000;
    auto fmt = [](qint64 ms) {
        if (ms <= 0) return QStringLiteral("-");
        const qint64 s = ms / 1000;
        return QStringLiteral("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QLatin1Char('0'));
    };

    m_trackLabel->setText(title);
    m_trackLabel->setToolTip(title);
    m_artistLabel->setText(artist);
    m_artistLabel->setToolTip(artist);
    m_statusLabel->setText(QStringLiteral("%1  %2 / %3").arg(status, fmt(posMs), fmt(durMs)));

    // Album art: MprisController has no art-url getter (desktop adaptation boundary).
    // Fallback to APK default: musicplayer_library_default_album.
    if (m_artLabel) {
        const QPixmap art = albumArtFallback();
        if (!art.isNull())
            m_artLabel->setPixmap(art.scaled(m_artLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

void MprisWidget::refreshCapabilities()
{
    updateControlButtons();
}

void MprisWidget::updateControlButtons()
{
    const bool connected = m_controller && m_controller->isConnected();
    const bool canControl = connected && m_controller->canControl();
    const bool playing = connected && m_controller->playbackStatus() == QStringLiteral("Playing");

    m_prevBtn->setEnabled(canControl);
    m_nextBtn->setEnabled(canControl);
    m_playPauseBtn->setEnabled(canControl);

    // APK musicwidget: widget_start_button src toggles widget_play_buttons / widget_pause_buttons.
    // ADAPTED: single Qt button swaps icon by playback state.
    const QIcon playPauseIcon = widgetSelectorIcon(
        playing ? QStringLiteral("widget_pause_buttons")
                : QStringLiteral("widget_play_buttons"));
    if (!playPauseIcon.isNull())
        m_playPauseBtn->setIcon(playPauseIcon);
    m_playPauseBtn->setAccessibleName(playing ? QStringLiteral("Pause") : QStringLiteral("Play"));
    m_playPauseBtn->setToolTip(playing ? QStringLiteral("Pause") : QStringLiteral("Play"));

    if (!connected) {
        m_prevBtn->setEnabled(false);
        m_nextBtn->setEnabled(false);
        m_playPauseBtn->setEnabled(false);
        m_playPauseBtn->setAccessibleName(QStringLiteral("Play/Pause"));
        m_playPauseBtn->setToolTip(QStringLiteral("Play/Pause"));
    }
}
