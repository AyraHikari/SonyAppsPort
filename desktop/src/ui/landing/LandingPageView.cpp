#include "LandingPageView.h"
#include "assets/AssetManager.h"
#include "ui/common/GeneratedArtwork.h"
#include "ui/common/SonyTheme.h"

#include <QAbstractAnimation>
#include <QDebug>
#include <QDesktopServices>
#include <QDialog>
#include <QUrl>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QGridLayout>
#include <QHash>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLayout>
#include <QModelIndex>
#include <QPair>
#include <QPixmap>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QSet>
#include <QSettings>
#include <QTimer>
#include <QSize>
#include <QStringList>
#include <QVariantAnimation>
#include <QVector>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QLinearGradient>
#include <QEasingCurve>
#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <algorithm>
#include <cmath>

namespace {

// ADR-003: viewport tetap 720x1280 px = 360x640 dp @2x, jadi 1 dp/dip/sp = 2 px.
constexpr int kDpToPx = 2;
constexpr int dp(int value) { return value * kDpToPx; }
constexpr int kViewportWidthPx = 720;
constexpr int kViewportHeightPx = 1280;

// Token pusat via SonyTheme (sumber: res/values/colors.xml) - theme-aware (ThemeColor.themeSwitch).
inline QString kCardBackground() { return sony::activeMaterialPrimary2().name(QColor::HexArgb); } // :104/:52
inline QString kPrimaryText() { return sony::activePrimaryText().name(QColor::HexArgb); }         // :18/105,:53
inline QString kSecondaryText() { return sony::activeSecondaryText().name(QColor::HexArgb); }     // :17/109,:57
inline QString kCategoryText() {
    // APK: CategoryWithTitleViewHolder.setCategoryTitleColor() + !UIUtils.isUseDarkTheme()
    // light -> landing_page_category_name_text_color_dark (#de000000, colors.xml:90)
    // dark  -> landing_page_category_name_text_color_light (#ffffffff, colors.xml:91)
    return sony::isDarkTheme() ? sony::white100().name(QColor::HexArgb)
                               : sony::primaryTextLight().name(QColor::HexArgb);
}
const QString kSelectorBackground = sony::transparent().name(QColor::HexArgb);        // carditem_selector (state normal)
// playQueueOpenSelector: light styles.xml:107 -> play_queue_open_background (light_theme_material_accent_color)
// dark styles.xml:143 -> play_queue_open_background_inverse (dark_theme_material_accent_color)
static QString playQueueOpenBackground() {
    // APK: play_queue_open_background(_inverse).xml resolves by theme (light/dark accent).
    return sony::activeMaterialAccent().name(QColor::HexArgb);
}
const QString kHeaderFilter = sony::headerImageFilter().name(QColor::HexArgb);        // :87 header_image_filter
const QString kDriveCardBackground = sony::googleDriveCardBackground().name(QColor::HexArgb); // :86 google_drive_card_background

// String (res/values/strings.xml).
const QString kPlayQueue = QStringLiteral("Play queue");            // music_landing_page_category_play_queue
const QString kRecentlyPlayed = QStringLiteral("Recently played");  // music_landing_page_category_recently_played
const QString kNewlyAdded = QStringLiteral("Newly added");          // music_landing_page_category_newly_added
const QString kUnknownAlbum = QStringLiteral("Unknown album");      // strings.xml:607 music_library_unknown_album_txt
const QString kAlbumType = QStringLiteral("Album");                 // strings.xml:498 music_album_type
const QString kSongType = QStringLiteral("Song");                   // strings.xml:746 music_song_type
const QString kOpen = QStringLiteral("Open");                       // play_queue_open
const QString kSongs = QStringLiteral("Songs");                     // music_landing_page_category_item_songs_title
const QString kNoContentTitle = QStringLiteral("No music");         // music_landingpage_title_no_content_on_device
const QString kNoContentText = QStringLiteral("No music was found on this device"); // ..._text_...
const QString kAlbums = QStringLiteral("Albums");                   // tile_albums
const QString kArtists = QStringLiteral("Artists");                 // tile_artists
const QString kShuffleAll = QStringLiteral("Shuffle all songs");    // quick_play_shuffle_all_tracks
const QString kCardNoContentTitle = QStringLiteral("Get your music here"); // music_landingpage_card_title_no_content
const QString kCardNoContentText = QStringLiteral("Transfer your music collection from an old device or computer"); // ..._text_no_content
const QString kCardDriveTitle = QStringLiteral("Your music on the cloud"); // music_landingpage_card_title_google_drive
const QString kCardDriveText = QStringLiteral("Never lose your music! Sign in to your Google Drive account to access all your songs"); // ..._text_google_drive
const QString kCardUpdateTitle = QStringLiteral("Application update"); // music_landingpage_card_title_new_version
const QString kCardUpdateText = QStringLiteral("There is a newer version of Music available. Do you want to update?"); // ..._text_new_version
const QString kCardPersonalTitle = QStringLiteral("We need your help"); // music_personal_data_collection_title
const QString kCardPersonalText = QStringLiteral("Help us make the Music application better."); // ..._card_text
const QString kGotIt = QStringLiteral("GOT IT");                     // music_landingpage_card_button_got_it
const QString kShowMe = QStringLiteral("SHOW ME");                   // music_landingpage_card_button_show_me
const QString kUpdate = QStringLiteral("UPDATE");                    // music_landingpage_card_button_update
const QString kNotNow = QStringLiteral("NOT NOW");                   // music_landingpage_card_button_not_now
const QString kTellMeMore = QStringLiteral("TELL ME MORE");          // music_landingpage_card_button_tell_me_more

// Drawable (diambil langsung dari res/ lewat AssetManager, ADR-003).
const QString kHeroImage = QStringLiteral("landingpage_category_default_header_image.jpg"); // drawable-nodpi
const QString kRecentlyPlayedArt = QStringLiteral("music_lib_recently_played_playlist.jpg"); // drawable-nodpi
const QString kNewlyAddedArt = QStringLiteral("music_lib_newly_added_playlist.jpg");         // drawable-nodpi
const QString kAlbumDefault = QStringLiteral("landing_album_default.png");                   // drawable-nodpi
const QString kArtistDefault = QStringLiteral("landing_artist_default.png");                 // drawable-nodpi
const QString kQueuePlay = QStringLiteral("ic_queue_play.png");                              // drawable-xhdpi
const QString kQueuePause = QStringLiteral("ic_queue_pause.png");                            // drawable-xhdpi
const QString kHiResIndicator = QStringLiteral("hr_indicator_landingpage.png");              // drawable-xhdpi
const QString kQuickPlayShuffle = QStringLiteral("quick_play_shuffle.png");                  // drawable-xhdpi
const QString kCardTransfer = QStringLiteral("landingpage_card_transfer.png");               // drawable-xhdpi
const QString kCardDrive = QStringLiteral("landingpage_card_drive.png");                     // drawable-xhdpi
const QString kCardUpdate = QStringLiteral("card_update_icn.png");                           // drawable-xhdpi
const QString kCardPersonal = QStringLiteral("landingpage_card_personal_data_collection.png"); // drawable-xhdpi

// Dimensi (res/values/dimens.xml + layout).
constexpr int kTopPaddingDp = 175;            // landing_page_top_padding
constexpr int kStandardPaddingDp = 16;        // listitem_standard_padding
constexpr int kListItemHeightDp = 64;         // listitem_height
constexpr int kIndicatorSizeDp = 16;          // landingpage_indicator_icon_size
constexpr int kIndicatorMarginDp = 4;         // landing_page_play_indicator.xml layout_marginEnd
constexpr int kPlayingIndicatorDp = 20;       // LandingPageItemView.java:179 mDefaultIconSize = dp(20)
constexpr int kCardTitleSp = 20;              // card_title_size
constexpr int kCardTextSp = 14;               // card_text_size
constexpr int kLandingTitleSp = 15;           // LandingPageItemView.java:186 sp(15.0f)
constexpr int kLandingSubtitleSp = 12;        // LandingPageItemView.java:191 sp(12.0f)
constexpr int kLandingTextSpacingDp = 4;      // LandingPageItemView.java:182 dp(4.0f)
constexpr int kCategoryTitleDip = 20;         // landing_category_title.xml @id/category_title
constexpr int kOpenTextDip = 12;              // landing_category_title.xml @id/open_button
constexpr int kOpenMinWidthDip = 45;          // landing_category_title.xml @id/open_button
constexpr int kCardImageWidthDp = 100;        // landing_page_card.xml @id/card_image_background
constexpr int kCardTextMarginTopDp = 12;      // landing_page_card.xml @id/card_text
constexpr int kCardButtonsMarginDp = 8;       // spacing_8dp
constexpr int kCardButtonsMarginBottomDp = 8; // landing_page_card.xml layout_marginBottom baris tombol
constexpr int kButtonMinWidthDp = 64;         // Widget.Music.Button.Flat.Card
constexpr int kButtonPaddingDp = 8;           // Widget.Music.Button.Flat.Card
constexpr int kGridPaddingStartDp = 2;        // grid_padding_start
constexpr int kGridPaddingEndDp = 17;         // grid_padding_end
constexpr int kGridSpacingDp = 0;             // LandingPageCategory.java:86-88 getGridSpacing() -> grid_item_spacing (dimens.xml:193 = 0.0dip)
constexpr int kGridItemPaddingDp = 4;         // landing_page_card_item_padding
constexpr int kSmallTextSp = 12;              // semc_text_size_extra_small
constexpr int kHeaderTopMarginDp = 10;        // landing_category_title.xml layout_marginTop
constexpr int kFabSizeDp = 56;                // design_fab_size_normal
constexpr int kFabMarginDp = 16;              // values-v21/dimens.xml fab_margin
constexpr int kGridColumns = 3;               // LandingPageCategory#getColumnCount()
// Sumber tunggal jarak antar kartu: LandingPageCategory.java:86-88
// -> getGridSpacing() = R.dimen.grid_item_spacing (0.0dip). Not grid_horizontal_spacing.
constexpr int gridSpacingPx() { return dp(kGridSpacingDp); }
// LandingPageCategory.java:26-31,64-82 — normal portrait (360dp, is_tablet=false):
constexpr int kRecentlyPlayedLimit = 6;       // getItemLimit(false) = 6
constexpr int kNewlyAddedLimit = 12;          // getItemLimit(z=true) = 6 * 2 = 12
// PersonalDataCollectionCard.java:15 — MINIMUM_INTERACTION_COUNT = 15.
constexpr int kPersonalCardInteractionLimit = 15;

QLabel *makeText(const QString &value, const QString &color, int sizePx, QWidget *parent)
{
    auto *label = new QLabel(value, parent);
    label->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: %2px; }")
                             .arg(color).arg(sizePx));
    return label;
}

static QPixmap tintPixmap(const QPixmap &src, const QColor &color)
{
    // APK: LandingPageItemView.java:322,326,329 uses white tint (-1 / 0xFFFFFFFF).
    // Token padanan: white_100_pct (colors.xml:170 #ffffffff) => sony::white100().
    if (src.isNull()) return src;
    QPixmap out(src.size());
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.drawPixmap(0, 0, src);
    p.setCompositionMode(QPainter::CompositionMode_SourceIn);
    p.fillRect(out.rect(), color);
    p.end();
    return out;
}

void setAsset(QLabel *label, const QString &asset, int width, int height,
              Qt::AspectRatioMode mode = Qt::KeepAspectRatioByExpanding,
              const QColor &tint = QColor())
{
    QPixmap pixmap = AssetManager::pixmap(asset);
    if (pixmap.isNull()) return;
    if (tint.isValid()) {
        pixmap = tintPixmap(pixmap, tint);
    }
    label->setPixmap(pixmap.scaled(width, height, mode, Qt::SmoothTransformation));
}

// LandingPageCategory.java:113-117 — lebar sel = (lebar - spacing*(kolom-1))/kolom.
int gridCellWidth()
{
    return (kViewportWidthPx - dp(kGridPaddingStartDp) - dp(kGridPaddingEndDp)
            - (kGridColumns - 1) * gridSpacingPx()) / kGridColumns;
}

// LandingPagePlayQueueCategory.java:224 — satu halaman = getColumnCount() sel.
int gridPageWidth()
{
    return kGridColumns * gridCellWidth() + (kGridColumns - 1) * gridSpacingPx();
}

// Jarak antar awal halaman = lebar halaman + spacing antar grid.
int gridPageStride()
{
    return gridPageWidth() + gridSpacingPx();
}

// landing_category_title.xml (include dari landing_page_*_category.xml).
QWidget *makeCategoryTitle(const QString &title, const QString &openText,
                           QWidget *parent, QPushButton **openOut = nullptr,
                           QObject *eventFilter = nullptr)
{
    auto *wrap = new QWidget(parent);
    wrap->setObjectName(QStringLiteral("category_title_wrap"));
    wrap->setAttribute(Qt::WA_StyledBackground, true);
    if (eventFilter) wrap->installEventFilter(eventFilter);
    auto *row = new QHBoxLayout(wrap);
    row->setContentsMargins(dp(kStandardPaddingDp), dp(kHeaderTopMarginDp),
                            dp(kStandardPaddingDp), dp(kStandardPaddingDp));
    row->setSpacing(dp(kStandardPaddingDp));

    auto *name = makeText(title, kCategoryText(), dp(kCategoryTitleDip), wrap);
    name->setObjectName(QStringLiteral("category_title"));
    name->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: %2px; font-weight: 500; }")
                            .arg(kCategoryText()).arg(dp(kCategoryTitleDip)));
    row->addWidget(name, 1);

    if (!openText.isEmpty()) {
        // textAllCaps/minWidth/paddingTop=5dip/paddingBottom=6dip dari XML;
        // background=?playQueueOpenSelector → play_queue_open_background.xml.
        auto *open = new QPushButton(openText.toUpper(), wrap);
        open->setObjectName(QStringLiteral("open_button"));
        open->setFixedWidth(dp(kOpenMinWidthDip));
        open->setCursor(Qt::PointingHandCursor);
        open->setStyleSheet(QStringLiteral(
            "QPushButton { color: %1; background: %2; border-radius: %3px; "
            "font-size: %4px; font-weight: 500; min-width: %5px; "
            "padding-top: %6px; padding-bottom: %7px; "
            "padding-left: %8px; padding-right: %8px; text-align: center; }")
                .arg(sony::landingPageCategoryNameTextColorLight().name(QColor::HexArgb)) // APK: OPEN text stays light; only title switches
                .arg(playQueueOpenBackground()).arg(dp(2))
                .arg(dp(kOpenTextDip)).arg(dp(kOpenMinWidthDip))
                .arg(dp(5)).arg(dp(6)).arg(dp(8)));
        row->addWidget(open);
        if (openOut) {
            *openOut = open;
        }
    }

    // carditem_selector = transparan pada state normal (tanpa border eksplisit).
    wrap->setStyleSheet(QStringLiteral("#category_title_wrap { background: %1; }")
                            .arg(kSelectorBackground));
    return wrap;
}

// LandingPageCategoryAdapter.java:159-164 → LandingPageItemView judul + subtitle.
struct GridItem {
    QString art;
    QString title;
    QString subtitle;
    // APK LandingPageCategoryItemArt.getGenerativeArtworkString(); hanya dipakai
    // bila art asli gagal dimuat (ArtDecoder.java:233-255).
    QString artSeed;
    // BAG-1: identitas baris LibraryModel untuk klik->play (pengganti containerUri APK).
    // -1 = item tidak bisa diputar (mis. kartu promo).
    int sourceRow = -1;
};

// LandingPageItemView.java:269-277,474-476 — TextUtils.ellipsize.
static QString elideText(const QString &value, int sizePx, int widthPx)
{
    QFont font;
    font.setPixelSize(sizePx);
    return QFontMetrics(font).elidedText(value, Qt::ElideRight, widthPx);
}

// B06-C07: custom drawing incremental mendekati LandingPageItemView.java
// (art, shadow, now-playing/hires, title/subtitle, context 3-dot, ripple/touch).
class LandingItemCell : public QWidget {
public:
    LandingItemCell(const GridItem &item, int cellWidth, QWidget *parent,
                    bool nowPlaying, bool playing, bool hiRes)
        : QWidget(parent), m_item(item), m_cellWidth(cellWidth),
          m_nowPlaying(nowPlaying), m_playing(playing), m_hiRes(hiRes)
    {
        setObjectName(QStringLiteral("item_container"));
        setAttribute(Qt::WA_StyledBackground, true);
        setMouseTracking(true);
        setStyleSheet(QStringLiteral("#item_container { background: %1; }").arg(kCardBackground()));
        // APK cardElevation=2dp (landingpage_list_item.xml) -> shadow platform; no APK color token.
        // Shadow Qt dihapus karena tidak ada token warna APK.
        m_cardPad = dp(2);
        m_artSize = cellWidth - 2 * m_cardPad;
        m_backPlateVPad = dp(8);
        m_backPlateHPad = dp(8);
        m_textSpacing = dp(4);
        m_dotR = dp(1); // strokeWidth 2dp => radius ~1dp
        setFixedWidth(cellWidth);
        updateMetrics();
        m_artPixmap = resolveArt();
        if (m_nowPlaying) {
            m_indicator = new QLabel(this);
            m_indicator->setObjectName(QStringLiteral("now_playing"));
            m_indicator->setFixedSize(dp(kPlayingIndicatorDp), dp(kPlayingIndicatorDp));
            // APK: LandingPageItemView.java:322,326 tint play/pause white (-1).
            // Token padanan: white_100_pct (colors.xml:170 #ffffffff) => sony::white100().
            setAsset(m_indicator, m_playing ? kQueuePause : kQueuePlay,
                     dp(kPlayingIndicatorDp), dp(kPlayingIndicatorDp), Qt::KeepAspectRatio,
                     sony::white100());
            m_indicator->move(m_cardPad + dp(2), m_cardPad + m_artSize - dp(kPlayingIndicatorDp) - dp(2));
            m_indicator->show();
        }
    }

    QLabel *indicatorLabel() const { return m_indicator; }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        const QRect artRect(m_cardPad, m_cardPad, m_artSize, m_artSize);
        // art / default bg (LandingPageItemView.java:441-446).
        // Urutan APK: decode art asli -> generated artwork -> default.
        const QPixmap &art = m_artPixmap;
        if (!art.isNull()) {
            p.drawPixmap(artRect, art.scaled(artRect.size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
        } else {
            // APK: LandingPageItemView.java:189-201,441-446
            // mDefaultBackgroundPaint.setColor(ThemeColor.primaryText(ctx) & 654311423); // 0x26FFFFFF
            // dispatchDraw(): when album art null -> drawRect(mAlbumArtRect, mDefaultBackgroundPaint).
            const QColor pt(kPrimaryText()); // primary text token (black_87_pct in light)
            p.fillRect(artRect, QColor(pt.red(), pt.green(), pt.blue(),
                                       static_cast<int>(static_cast<unsigned>(pt.alpha()) & 0x26u)));
        }
        // album art shadow bottom 2/3 (LandingPageItemView.java:406-409,447-449)
        // APK: ExpLinearShadow(mGradientBaseColor=0x59000000, direction=TOP_TO_BOTTOM)
        // ExpLinearShadow.java:57-63, 10 samples, AccelerateDecelerateInterpolator.
        if (m_nowPlaying) {
            QLinearGradient g(0, artRect.top() + m_artSize * 2 / 3, 0, artRect.bottom());
            const int baseAlpha = sony::landingItemShadowBase().alpha(); // 0x59 (APK)
            for (int i = 0; i < 10; ++i) {
                const qreal t = i / 9.0;
                const qreal eased = 0.5 * (1.0 - std::cos(3.14159265358979323846 * qBound<qreal>(0.0, t, 1.0)));
                g.setColorAt(t, QColor(0, 0, 0, static_cast<int>(baseAlpha * eased)));
            }
            p.fillRect(QRect(artRect.left(), artRect.top() + m_artSize * 2 / 3, m_artSize, m_artSize / 3), g);
        }
        // playing state icon: QLabel overlay untuk updatePlayState (LandingPageItemView.java:450-453,519-531)
        // QLabel child m_indicator dipakai agar LandingPageView::updatePlayState tetap bekerja.
        // hi-res icon (LandingPageItemView.java:454-457,503-517)
        if (m_hiRes) {
            const QPixmap hr = AssetManager::pixmap(kHiResIndicator);
            if (!hr.isNull()) {
                const int s = dp(kIndicatorSizeDp);
                const QRect r(artRect.right() - s - dp(2), artRect.top() + dp(2), s, s);
                p.drawPixmap(r, hr.scaled(r.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
            }
        }
        // text (LandingPageItemView.java:458-469, 426-435) - left-aligned in backplate
        const int textLeft = artRect.left() + m_backPlateHPad;
        const int textRight = artRect.right() - m_backPlateHPad - dp(20); // ruang 3-dot (context)
        const int textW = qMax(0, textRight - textLeft);
        QFont tf; tf.setPixelSize(dp(kLandingTitleSp));
        QFont sf; sf.setPixelSize(dp(kLandingSubtitleSp));
        QFontMetrics tfm(tf); QFontMetrics sfm(sf);
        p.setFont(tf);
        p.setPen(QColor(kPrimaryText()));
        const QString title = tfm.elidedText(m_item.title, Qt::ElideRight, textW);
        const QRect titleRect(textLeft, artRect.bottom() + m_backPlateVPad, textW, tfm.height());
        p.drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter, title);
        if (!m_item.subtitle.isEmpty()) {
            p.setFont(sf);
            p.setPen(QColor(kSecondaryText()));
            const QString sub = sfm.elidedText(m_item.subtitle, Qt::ElideRight, textW);
            const int subTop = artRect.bottom() + m_backPlateVPad + tfm.height() + m_textSpacing;
            const QRect subRect(textLeft, subTop, textW, sfm.height());
            p.drawText(subRect, Qt::AlignLeft | Qt::AlignVCenter, sub);
        }
        // context ripple/press feedback (LandingPageItemView.java:199,425,470,536-551)
        // APK source is ?attr/selectableItemBackgroundBorderless (stateful drawable).
        // Theme-aware control highlight (light black_12_pct / dark white_12_pct).
        const QRect contextBounds(m_dotCenter.x() - dp(24), m_cardPad + m_artSize,
                                  dp(48), m_backPlateHeight);
        if (m_contextPressed) {
            p.setPen(Qt::NoPen);
            p.setBrush(sony::activeControlHighlight());
            p.drawRect(contextBounds);
        }
        // 3-dot context menu (LandingPageItemView.java:471,412-424)
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(kSecondaryText()));
        for (int i = -1; i <= 1; ++i) {
            const QPointF c(m_dotCenter.x(), m_dotCenter.y() + i * (dp(2) + dp(2)));
            p.drawEllipse(c, m_dotR, m_dotR);
        }
    }

    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton) {
            // APK: LandingPageItemView.java:214-229,412-425 (context touch area/state).
            const QRect contextBounds(m_dotCenter.x() - dp(24), m_cardPad + m_artSize,
                                      dp(48), m_backPlateHeight);
            m_contextPressed = contextBounds.contains(e->pos());
            // eventFilter LandingPageView membaca ini lebih dulu pada MouseButtonRelease
            // (filter dipanggil sebelum handler widget), agar 3-dot tidak memicu play.
            setProperty("contextPressed", m_contextPressed);
            update();
        }
        QWidget::mousePressEvent(e);
    }
    void mouseReleaseEvent(QMouseEvent *e) override
    {
        m_contextPressed = false;
        setProperty("contextPressed", false);
        update();
        QWidget::mouseReleaseEvent(e);
    }
    void leaveEvent(QEvent *e) override
    {
        m_contextPressed = false;
        setProperty("contextPressed", false);
        update();
        QWidget::leaveEvent(e);
    }

private:
    void updateMetrics()
    {
        QFont tf; tf.setPixelSize(dp(kLandingTitleSp));
        QFont sf; sf.setPixelSize(dp(kLandingSubtitleSp));
        const int th = QFontMetrics(tf).height();
        const int sh = QFontMetrics(sf).height();
        m_backPlateHeight = m_backPlateVPad + th + m_textSpacing + sh + m_backPlateVPad;
        const int totalH = m_cardPad + m_artSize + m_backPlateHeight + m_cardPad;
        setFixedHeight(totalH);
        const int dotX = m_cardPad + m_artSize - m_backPlateHPad - dp(2);
        const int dotY = m_cardPad + m_artSize + m_backPlateHeight / 2;
        m_dotCenter = QPointF(dotX, dotY);
    }

    QPixmap resolveArt() const
    {
        QPixmap art;
        if (!m_item.art.isEmpty()) {
            const QFileInfo info(m_item.art);
            if (info.isAbsolute() && info.exists()) {
                art = QPixmap(m_item.art);
            }
        }
        // ArtDecoder.java:233-255: generated artwork hanya bila decode art asli null.
        if (art.isNull() && !m_item.artSeed.isEmpty()) {
            art = GeneratedArtwork::generate(m_item.artSeed, m_artSize);
        }
        if (art.isNull() && !m_item.art.isEmpty()) {
            art = AssetManager::pixmap(m_item.art);
        }
        return art;
    }

    GridItem m_item;
    QPixmap m_artPixmap;
    int m_cellWidth = 0;
    bool m_nowPlaying = false;
    bool m_playing = false;
    bool m_hiRes = false;
    int m_cardPad = 0;
    int m_artSize = 0;
    int m_backPlateVPad = 0;
    int m_backPlateHPad = 0;
    int m_textSpacing = 0;
    int m_backPlateHeight = 0;
    int m_dotR = 1;
    QPointF m_dotCenter;
    bool m_contextPressed = false;
    QLabel *m_indicator = nullptr;
};

// landing_page_list_item.xml → LandingPageItemView: sel yang sama dipakai grid
// dan Play queue (LandingPageCategoryAdapter.java:129-134).
QWidget *makeGridCell(const GridItem &item, int cellWidth, QWidget *parent,
                      bool nowPlaying = false, bool playing = false,
                      bool hiRes = false, QVector<QLabel *> *indicatorsOut = nullptr,
                      QObject *eventFilter = nullptr)
{
    auto *cell = new LandingItemCell(item, cellWidth, parent, nowPlaying, playing, hiRes);
    // BAG-1: bawa identitas trek ke eventFilter untuk klik->play.
    cell->setProperty("sourceRow", item.sourceRow);
    if (eventFilter) cell->installEventFilter(eventFilter);
    if (nowPlaying && indicatorsOut) indicatorsOut->append(cell->indicatorLabel());
    return cell;
}

// landing_page_grid_category.xml: include landing_category_title + RecyclerView @id/grid_items.
void addGridCategory(QVBoxLayout *layout, QWidget *content, const QString &title,
                     const QVector<GridItem> &items,
                     const QVector<bool> &activeFlags = {},
                     bool playing = false,
                     QVector<QLabel *> *indicatorsOut = nullptr,
                     QObject *receiver = nullptr)
{
    layout->addWidget(makeCategoryTitle(title, QString(), content, nullptr,
                                        receiver ? receiver : content->window()));

    auto *gridWidget = new QWidget(content);
    gridWidget->setObjectName(QStringLiteral("grid_items"));
    gridWidget->setFixedWidth(kViewportWidthPx);
    auto *grid = new QGridLayout(gridWidget);
    grid->setContentsMargins(dp(kGridPaddingStartDp), 0, dp(kGridPaddingEndDp), 0);
    grid->setHorizontalSpacing(gridSpacingPx());
    grid->setVerticalSpacing(gridSpacingPx());

    const int cellWidth = gridCellWidth();
    for (int i = 0; i < items.size(); ++i) {
        const bool active = (i < activeFlags.size()) ? activeFlags.at(i) : false;
        grid->addWidget(makeGridCell(items.at(i), cellWidth, gridWidget,
                                     active, playing, false, indicatorsOut,
                                     receiver ? receiver : gridWidget->window()),
                        i / kGridColumns, i % kGridColumns);
    }
    layout->addWidget(gridWidget);
}

// landing_page_card.xml + mapping dari smali/.../landingpage/card/.
struct CardSpec {
    QString title;
    QString text;
    QString asset;
    QString negative;
    QString positive;
    bool driveCard;
};

// LandingPageAdapter.java:24-26 — kartu dipasang di adapter index 1.
enum CardKind {
    EmptyCard = 0,     // LandingPageEmptyCard
    DriveCard = 1,     // LandingPageGoogleDriveCard
    UpdateCard = 2,    // LandingPageUpdateCard
    PersonalCard = 3   // PersonalDataCollectionCard
};

CardSpec specForCard(int kind)
{
    switch (kind) {
    case EmptyCard:
        return {kCardNoContentTitle, kCardNoContentText, kCardTransfer, kGotIt, QString(), false};
    case DriveCard:
        return {kCardDriveTitle, kCardDriveText, kCardDrive, kGotIt, kShowMe, true};
    case UpdateCard:
        return {kCardUpdateTitle, kCardUpdateText, kCardUpdate, kNotNow, kUpdate, false};
    case PersonalCard:
        return {kCardPersonalTitle, kCardPersonalText, kCardPersonal, kNotNow, kTellMeMore, false};
    default:
        return {};
    }
}

QString cardName(int kind)
{
    switch (kind) {
    case EmptyCard: return QStringLiteral("empty");
    case DriveCard: return QStringLiteral("drive");
    case UpdateCard: return QStringLiteral("update");
    case PersonalCard: return QStringLiteral("personal");
    default: return QStringLiteral("none");
    }
}

QWidget *makePromoCard(const CardSpec &spec, QWidget *parent)
{
    auto *card = new QWidget(parent);
    card->setObjectName(QStringLiteral("landingCard"));
    card->setStyleSheet(QStringLiteral("#landingCard { background: %1; border-radius: 0px; }")
                            .arg(kCardBackground()));
    // B06-C02: APK landing_page_card.xml cardElevation=2.0dip (platform shadow; no APK color token).
    // Shadow Qt dihapus karena tidak ada token warna APK.
    auto *outer = new QHBoxLayout(card);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    auto *imagePanel = new QFrame(card);
    imagePanel->setObjectName(QStringLiteral("card_image_background"));
    imagePanel->setFixedWidth(dp(kCardImageWidthDp));
    imagePanel->setStyleSheet(
        QStringLiteral("#card_image_background { background: %1; }")
            .arg(spec.driveCard ? kDriveCardBackground : kCardBackground()));
    auto *panelLayout = new QVBoxLayout(imagePanel);
    panelLayout->setContentsMargins(0, 0, 0, 0);
    auto *image = new QLabel(imagePanel);
    image->setObjectName(QStringLiteral("card_img"));
    setAsset(image, spec.asset, dp(kCardImageWidthDp), dp(kCardImageWidthDp),
             Qt::KeepAspectRatio);
    panelLayout->addWidget(image, 0, Qt::AlignCenter);
    outer->addWidget(imagePanel);

    auto *details = new QVBoxLayout;
    details->setContentsMargins(dp(kStandardPaddingDp), dp(kStandardPaddingDp),
                                dp(kStandardPaddingDp), dp(kStandardPaddingDp));
    details->setSpacing(0);
    auto *title = makeText(spec.title, kPrimaryText(), dp(kCardTitleSp), card);
    title->setObjectName(QStringLiteral("card_title"));
    details->addWidget(title);

    auto *text = makeText(spec.text, kSecondaryText(), dp(kCardTextSp), card);
    text->setObjectName(QStringLiteral("card_text"));
    text->setWordWrap(true);
    // B06-C01: APK landing_page_card.xml:10 layout_weight=1, marginBottom=16dip
    text->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: %2px; margin-top: %3px; margin-bottom: %4px; }")
                            .arg(kSecondaryText()).arg(dp(kCardTextSp))
                            .arg(dp(kCardTextMarginTopDp))
                            .arg(dp(16)));
    details->addWidget(text, 1);

    auto *buttons = new QHBoxLayout;
    buttons->setContentsMargins(dp(kCardButtonsMarginDp), 0, dp(kCardButtonsMarginDp),
                                dp(kCardButtonsMarginBottomDp));
    buttons->setSpacing(dp(kCardButtonsMarginDp)); // divider @drawable/spacing_8dp
    auto addButton = [card, buttons](const QString &label, const QString &sonyId) {
        auto *button = new QPushButton(label, card);
        button->setObjectName(sonyId);
        button->setFlat(true);
        button->setStyleSheet(
            QStringLiteral("QPushButton { color: %1; background: transparent; border: 0; "
                           "font-size: %2px; min-width: %3px; padding: %4px %5px; }")
                // APK: Widget.Music.Button.Flat.Card (Borderless.Colored) uses theme accent (light/dark).
                .arg(playQueueOpenBackground()).arg(dp(kCardTextSp))
                .arg(dp(kButtonMinWidthDp)).arg(0).arg(dp(kButtonPaddingDp)));
        buttons->addWidget(button);
    };
    if (!spec.negative.isEmpty()) {
        addButton(spec.negative, QStringLiteral("card_negative_button"));
    }
    if (!spec.positive.isEmpty()) {
        addButton(spec.positive, QStringLiteral("card_positive_button"));
    }
    details->addLayout(buttons);
    outer->addLayout(details, 1);
    return card;
}

void clearLayout(QLayout *layout)
{
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            widget->deleteLater();
        }
        delete item;
    }
}

} // namespace

namespace {

// APK LandingPageArtistView.java:190-218,277-279 — gradient overlay + filter.
// Top: 20 sample landingpageArtistViewTopColor (AccelerateDecelerate alpha), dibalik.
// Middle: 10 sample transparent white.
// Bottom: 30 sample window background (AccelerateDecelerate alpha).
// Overlay ini terpisah dari image alpha (APK: alphaPaint hanya untuk bitmap).
class HeroGradientOverlay : public QWidget
{
public:
    explicit HeroGradientOverlay(QWidget *parent = nullptr) : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        const int h = height();
        if (h <= 0) return;

        // APK: imageFilterPaint = #20000000 (header_image_filter, values/colors.xml:87).
        p.fillRect(rect(), sony::headerImageFilter());

        // APK ThemeColor.window/landingpageArtistViewTopColor (ThemeColor.java:50-64).
        // window: light=#ffefefef, dark=#ff1c1c1c (values/colors.xml:94,42).
        // top: dark_header_image_top=#30000000; light_header_image_top=#30000000
        //      (values/colors.xml:41,93), v23 override @color/white_30_pct=#4dffffff
        //      (values-v23/colors.xml:4, values/colors.xml:172).
        // Qt ADAPTED: deteksi dark dari window palette lightness; warna diambil dari
        // nilai resource APK untuk tema tersebut (bukan hardcode light-only).
        const QWidget *themeSource = window() ? window() : this;
        const QColor win = themeSource->palette().color(QPalette::Window);
        const bool darkTheme = win.lightness() < 128;
        const QColor bottomColor = darkTheme ? sony::windowBackgroundDark()
                                             : sony::windowBackgroundLight();
        const QColor topColor = darkTheme ? sony::headerImageTop()
                                          : sony::white30Pct();

        auto accelDecel = [](qreal t) {
            constexpr qreal kPi = 3.14159265358979323846;
            t = qBound<qreal>(0.0, t, 1.0);
            return 0.5 * (1.0 - std::cos(kPi * t)); // AccelerateDecelerateInterpolator
        };
        auto sampleAlpha = [&](const QColor &c, int i, int n) {
            const qreal t = (n <= 1) ? 1.0 : (static_cast<qreal>(i) / (n - 1));
            QColor out = c;
            out.setAlpha(qRound(c.alpha() * accelDecel(t)));
            return out;
        };

        QVector<QColor> stops;
        stops.reserve(60);
        // top 20: reversed (full -> transparent)
        QVector<QColor> topSamples;
        topSamples.reserve(20);
        for (int i = 0; i < 20; ++i) topSamples.push_back(sampleAlpha(topColor, i, 20));
        for (int i = topSamples.size() - 1; i >= 0; --i) stops.push_back(topSamples[i]);
        // middle 10: transparent white
        // APK: LandingPageArtistView.java:186-190 Color.argb(0,255,255,255)
        for (int i = 0; i < 10; ++i) stops.push_back(QColor(255, 255, 255, 0));
        // bottom 30: transparent -> full window
        for (int i = 0; i < 30; ++i) stops.push_back(sampleAlpha(bottomColor, i, 30));

        QLinearGradient grad(0, 0, 0, h);
        const int n = stops.size();
        for (int i = 0; i < n; ++i) {
            grad.setColorAt(static_cast<qreal>(i) / (n - 1), stops[i]);
        }
        grad.setSpread(QGradient::PadSpread);
        p.fillRect(rect(), grad);
    }
};

} // namespace

LandingPageView::LandingPageView(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("LandingPageView"));

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    auto *scroll = new QScrollArea(this);
    scroll->setObjectName(QStringLiteral("landing_page_parent_list"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidgetResizable(true);
    scroll->setStyleSheet(QStringLiteral(
        "QScrollArea#landing_page_parent_list { background: transparent; border: 0; }"
        "QScrollArea#landing_page_parent_list > QWidget { background: transparent; }"
        "QScrollArea#landing_page_parent_list > QWidget > QWidget { background: transparent; }"));
    scroll->viewport()->setAutoFillBackground(false);
    scroll->viewport()->setStyleSheet(QStringLiteral("background: transparent;"));
    m_landingScroll = scroll;
    scroll->viewport()->installEventFilter(this);

    auto *content = new QWidget(scroll);
    content->setFixedWidth(kViewportWidthPx);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    m_contentLayout = layout;

    // @id/header_img + landing_page_top_padding.xml (175dip).
    // APK frag_landing_page.xml:4,9 — header_img sibling DI BELAKANG RecyclerView;
    // top_padding 175dp adalah item transparan pertama di list. Qt ADAPTED: hero
    // + filter sebagai layer belakang LandingPageView (bukan child in-flow 175dp), spacer
    // top_padding di dalam scroll content.
    auto *hero = new QLabel(this);
    m_headerImage = hero;  // BAG-1 (ADR-008, legacy BAG-01 01i / BAG-06 landing header): padanan ArtistImageBehavior
    hero->setObjectName(QStringLiteral("header_img"));
    hero->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    auto *heroOpacity = new QGraphicsOpacityEffect(hero);
    heroOpacity->setOpacity(m_viewAlpha * m_fadeAlpha);
    hero->setGraphicsEffect(heroOpacity);
    setAsset(hero, kHeroImage, kViewportWidthPx, qMax(dp(kTopPaddingDp), kViewportWidthPx));
    m_heroBasePixmap = hero->pixmap();
    // APK LandingPageArtistView.startFadeInAnimation (LandingPageArtistView.java:249-258):
    // ValueAnimator.ofFloat(0, DEFAULT_SCALE_FACTOR) durasi 1500ms -> setFadeAlpha;
    // alpha akhir = mViewAlpha * mFadeAlpha. Port: QPropertyAnimation pada
    // QGraphicsOpacityEffect::opacity (Q_PROPERTY). Fade in dimulai setelah asset
    // header dimuat (setAsset), sebelum alpha dinamis di-update lewat updateAlpha().
    // APK: mFadeAlpha=1.0 default, startFadeInAnimation() -> ValueAnimator 0..1, 1500ms.
    m_fadeAlpha = 0.0f;
    updateAlpha();
    auto *heroFade = new QVariantAnimation(this);
    heroFade->setDuration(1500);
    heroFade->setStartValue(0.0);
    heroFade->setEndValue(1.0);
    connect(heroFade, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_fadeAlpha = v.toFloat();
        updateAlpha();
    });
    connect(heroFade, &QVariantAnimation::finished, this, [this]() {
        m_fadeAlpha = 1.0f;
        updateAlpha();
    });
    heroFade->start(QAbstractAnimation::DeleteWhenStopped);
    // APK LandingPageArtistView.startZoomOutAnimation (LandingPageArtistView.java:101-126):
    // ValueAnimator.ofFloat(DEFAULT_SCALE_FACTOR=1.0, 0.0).setDuration(ZOOM_DURATION_MS=3000)
    //   -> setZoomedMatrix(f): scale = f*ZOOM_FACTOR + DEFAULT_SCALE_FACTOR = f*0.1+1.0,
    //   interpolator DecelerateInterpolator. f(t)=1-(1-t)^2, t=elapsed/3000.
    // Port: QTimer-driven zoom (QPropertyAnimation tidak punya property scale di QLabel).
    m_heroZoomTimer = new QTimer(this);
    m_heroZoomTimer->setInterval(16);
    QObject::connect(m_heroZoomTimer, &QTimer::timeout, this, [this]() { stepHeroZoom(); });
    m_heroZoomClock.start();
    m_heroZoomTimer->start();

    // APK LandingPageArtistView: imageFilterPaint + gradientPaint dilukis di atas bitmap.
    // Qt ADAPTED: HeroGradientOverlay melukis filter+gradient sebagai layer terpisah.
    m_filter = new HeroGradientOverlay(this);
    m_filter->setObjectName(QStringLiteral("header_image_filter"));
    m_filter->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_filter->setGeometry(0, 0, kViewportWidthPx, qMax(dp(kTopPaddingDp), kViewportWidthPx));

    // Hero di belakang scroll; scroll transparan di atasnya.
    // Urutan: hero < filter < scroll.
    hero->stackUnder(scroll);
    m_filter->stackUnder(scroll);

    // Spacer in-flow padanan landing_page_top_padding.xml (175dp, transparan).
    auto *heroFrame = new QFrame(content);
    m_heroFrame = heroFrame; // D-B06-13 click target / kompatibilitas
    heroFrame->setObjectName(QStringLiteral("top_padding"));
    heroFrame->setFixedHeight(dp(kTopPaddingDp));
    heroFrame->setStyleSheet(QStringLiteral("QFrame#top_padding { background: transparent; }"));
    heroFrame->setAttribute(Qt::WA_StyledBackground, true);
    heroFrame->installEventFilter(this);

    // @id/menu_option_search — fokus D-pad ke search (seperti APK's
    // android:nextFocusUp="@id/menu_option_search pada landing_page_top_padding.xml).
    // Di target, topPadding adalah spacer in-flow (transparan); fokus D-pad
    // mengikuti Qt focus chain. Status: ADAPTED.

    // @id/no_content — frag_landing_page.xml:5-7.
    m_noContent = new QWidget(content);
    m_noContent->setObjectName(QStringLiteral("no_content"));
    auto *noLayout = new QVBoxLayout(m_noContent);
    noLayout->setContentsMargins(0, 0, 0, 0);
    noLayout->setSpacing(dp(kStandardPaddingDp));
    m_noContentTitle = makeText(kNoContentTitle, kPrimaryText(),
                                dp(kCategoryTitleDip), m_noContent);
    m_noContentTitle->setObjectName(QStringLiteral("no_content_title"));
    m_noContentTitle->setAlignment(Qt::AlignCenter);
    m_noContentText = makeText(kNoContentText, kSecondaryText(),
                               dp(kCardTextSp), m_noContent);
    m_noContentText->setObjectName(QStringLiteral("no_content_text"));
    m_noContentText->setAlignment(Qt::AlignCenter);
    noLayout->addStretch(1);
    noLayout->addWidget(m_noContentTitle);
    noLayout->addWidget(m_noContentText);
    noLayout->addStretch(1);
    m_noContent->hide();

    // @id/quick_play_fab — frag_landing_page.xml:10.
    m_quickPlayFab = new QPushButton(this);
    m_quickPlayFab->setObjectName(QStringLiteral("quick_play_fab"));
    m_quickPlayFab->setFixedSize(dp(kFabSizeDp), dp(kFabSizeDp));
    positionQuickPlayFab();
    m_quickPlayFab->setToolTip(kShuffleAll);
    m_quickPlayFab->setCursor(Qt::PointingHandCursor);
    const QPixmap shufflePixmap = AssetManager::pixmap(kQuickPlayShuffle);
    if (!shufflePixmap.isNull()) {
        m_quickPlayFab->setIcon(QIcon(shufflePixmap.scaled(dp(24), dp(24),
                                                          Qt::KeepAspectRatio,
                                                          Qt::SmoothTransformation)));
        m_quickPlayFab->setIconSize(QSize(dp(24), dp(24)));
    }
    // APK frag_landing_page.xml: quick_play_fab uses backgroundTint="?colorAccent" + src drawable.
    // No APK evidence for explicit foreground/text color on FAB.
    m_quickPlayFab->setStyleSheet(QStringLiteral(
        "QPushButton { background: %1; border-radius: %2px; border: none; }")
            .arg(playQueueOpenBackground()).arg(dp(kFabSizeDp / 2)));
    connect(m_quickPlayFab, &QPushButton::clicked, this,
            [this]() { emit quickPlayRequested(); });
    m_quickPlayFab->hide();

    // @id/now_playing (dibuat ulang bersama baris antrean saat ada trek).
    auto *nowPlaying = new QWidget(content);
    nowPlaying->setObjectName(QStringLiteral("now_playing"));
    nowPlaying->setFixedSize(0, 0);
    nowPlaying->hide();

    layout->addWidget(heroFrame);

    m_categoriesHost = new QWidget(content);
    m_categoriesHost->setObjectName(QStringLiteral("landing_categories"));
    m_categoriesHost->setFixedWidth(kViewportWidthPx);
    m_categoryLayout = new QVBoxLayout(m_categoriesHost);
    m_categoryLayout->setContentsMargins(0, 0, 0, 0);
    m_categoryLayout->setSpacing(0);
    layout->addWidget(m_categoriesHost);
    layout->addWidget(m_noContent);

    scroll->setWidget(content);
    outer->addWidget(scroll);

    // BAG-1 (ADR-008; legacy BAG-01 01i / BAG-06 landing, tumpang tindih AGENTS.md §19.6):
    // ArtistImageBehavior.java:99-112 -> paralaks 0.4x + sinyal toolbar.
    m_landingScrollBar = scroll->verticalScrollBar();
    connect(m_landingScrollBar, &QScrollBar::valueChanged,
            this, &LandingPageView::handleLandingScroll);
    m_scrollIdleTimer = new QTimer(this);
    m_scrollIdleTimer->setSingleShot(true);
    m_scrollIdleTimer->setInterval(120);  // delayUntilAtRest: LandingPageFragment.java:976-979
    connect(m_scrollIdleTimer, &QTimer::timeout, this, [this]() {
        emit landingScrollIdle(m_landingScrollBar ? m_landingScrollBar->value() : 0);
    });
    // APK AIB:120-160 — recovery dipicu transisi scroll state DRAGGING->IDLE/SETTLING
    // saat paddingTop>0. Qt mouse: MouseButtonRelease (setara DRAGGING->IDLE).
    // Qt wheel/touchpad: tidak ada scroll state RecyclerView; timer idle 150ms
    // dipakai sebagai aproksimasi desktop (ADAPTED, batasan framework).
    m_overscrollRecoverTimer = new QTimer(this);
    m_overscrollRecoverTimer->setSingleShot(true);
    m_overscrollRecoverTimer->setInterval(150);
    connect(m_overscrollRecoverTimer, &QTimer::timeout, this, [this]() {
        if (!m_overscrollMouseDown && m_overscrollPaddingTop > 0) {
            m_overscrollDragging = false;
            startOverscrollRecovery();
        }
    });
}

// APK LandingPageArtistView.updateAlpha():183-184,277-279
// mAlphaPaint.setAlpha(mViewAlpha*mFadeAlpha*255) diterapkan ke bitmap;
// mImageFilterPaint (#20000000) tetap terpisah. Di target: opacity effect
// pada header_img, filter overlay tetap konstan.
void LandingPageView::updateAlpha() {
    const qreal alpha = qBound<qreal>(0.0, m_viewAlpha * m_fadeAlpha, 1.0);
    if (m_headerImage) {
        if (auto *fx = qobject_cast<QGraphicsOpacityEffect *>(m_headerImage->graphicsEffect())) {
            fx->setOpacity(alpha);
        }
    }
    // APK updateAlpha hanya setAlpha pada alphaPaint bitmap; filter/gradient paint tidak diubah.
}

// APK LandingPageArtistView.setZoomedMatrix (LandingPageArtistView.java:94-99):
// f2 = f * ZOOM_FACTOR + DEFAULT_SCALE_FACTOR; mCompositeMatrix.setScale(f2, f2, w/2, h/2);
// ValueAnimator f: DEFAULT_SCALE_FACTOR=1.0 -> 0.0, durasi ZOOM_DURATION_MS=3000,
// interpolator DecelerateInterpolator -> f(t) = 1 - (1-t)^2. t = elapsed/3000.
void LandingPageView::stepHeroZoom()
{
    const qreal t = m_heroZoomClock.elapsed() / 3000.0; // ZOOM_DURATION_MS = 3000
    const qreal f = 1.0 - std::pow(1.0 - qBound<qreal>(0.0, t, 1.0), 2.0);
    m_heroZoomScale = f * 0.1 + 1.0; // ZOOM_FACTOR = 0.1, DEFAULT_SCALE_FACTOR = 1.0
    updateHeroLayout(m_landingScrollBar ? m_landingScrollBar->value() : 0);
    if (t >= 1.0) {
        m_heroZoomTimer->stop();
    }
}

void LandingPageView::updateHeroLayout(int scrollY)
{
    if (!m_headerImage || !m_heroFrame) return;
    const int topPaddingPx = dp(kTopPaddingDp);
    // Hero image harus lebih tinggi dari top padding agar tampak di belakang
    // area kategori transparan saat scroll (APK: header_img sibling di belakang
    // RecyclerView, frag_landing_page.xml:4,9). Base minimum = lebar viewport.
    const int heroImageHeight = qMax(topPaddingPx, kViewportWidthPx);
    if (m_contentLayout) {
        m_contentLayout->setContentsMargins(0, m_overscrollPaddingTop, 0, 0);
    }

    // ArtistImageBehavior.java:100-113 — parallax saat paddingTop == 0.
    // y = (getY() - dy*0.4f) - topMargin; setTranslationY((dy>=0||y<=0)?y:0).
    // APK onScrolled hanya meng-update translationY saat paddingTop==0; ia tidak
    // mereset translationY saat paddingTop>0. Visual translation tetap berlaku.
    // APK tidak punya clamp bawah buatan; hero boleh keluar layar saat scroll jauh.
    // Qt ADAPTED: simpan translationY inkremental (m_heroTranslationY) dan terapkan
    // sebagai offset geometri hero (layer belakang sibling scroll). View.setTranslationY
    // adalah float; Qt setGeometry integer, jadi qRound dipakai untuk kedekatan.
    const int offset = qRound(m_heroTranslationY);
    m_headerImage->setGeometry(0, offset, kViewportWidthPx, heroImageHeight);

    // LandingPageArtistView.java:281-290 — overscroll scale.
    const int listHeight = m_landingScroll ? m_landingScroll->viewport()->height() : topPaddingPx;
    qreal overscrollScale = 1.0;
    if (m_overscrollIncreasingSize < 0.0f && listHeight > 0) {
        overscrollScale = 1.0 - (static_cast<qreal>(m_overscrollIncreasingSize) * 0.3 / listHeight);
    }
    const qreal combinedScale = m_heroZoomScale * overscrollScale;
    if (!m_heroBasePixmap.isNull()) {
        const QSize baseSize(kViewportWidthPx, heroImageHeight);
        const QSize scaled(qMax(1, qRound(baseSize.width() * combinedScale)),
                           qMax(1, qRound(baseSize.height() * combinedScale)));
        QPixmap pm = m_heroBasePixmap.scaled(scaled, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        m_headerImage->setPixmap(pm);
        // APK View scale pivot default center.
        const int x = (kViewportWidthPx - scaled.width()) / 2;
        const int y = offset + (heroImageHeight - scaled.height()) / 2;
        m_headerImage->setGeometry(x, y, scaled.width(), scaled.height());
    }
    if (m_filter) {
        m_filter->setGeometry(m_headerImage->geometry());
    }
    updateAlpha();
}

void LandingPageView::applyOverscrollDelta(float delta, int listHeight)
{
    // LandingPageArtistView.java:281-290
    m_overscrollIncreasingSize += delta;
    m_overscrollIncreasingSize = qMin(m_overscrollIncreasingSize, 0.0f);
    Q_UNUSED(listHeight);
}

void LandingPageView::startOverscrollRecovery()
{
    // ArtistImageBehavior.java:116-158 (RecyclerViewScrollerListener) — saat transisi
    // DRAGGING->IDLE/SETTLING dan paddingTop>0: ValueAnimator.ofInt(paddingTop,0)
    // (default 300ms, default AccelerateDecelerateInterpolator) + animate().translationY(0).
    if (m_overscrollPaddingTop <= 0) {
        m_overscrollIncreasingSize = 0.0f;
        return;
    }
    if (m_overscrollAnimator) {
        m_overscrollAnimator->stop();
        m_overscrollAnimator->deleteLater();
        m_overscrollAnimator = nullptr;
    }
    const int startPadding = m_overscrollPaddingTop;
    const float startTransY = m_heroTranslationY;
    m_overscrollAnimator = new QVariantAnimation(this);
    m_overscrollAnimator->setDuration(300);
    // APK ValueAnimator default = AccelerateDecelerateInterpolator (cosine S-curve).
    // Qt QEasingCurve::InOutSine matches that curve; InOutQuad (sebelumnya) berbeda.
    m_overscrollAnimator->setEasingCurve(QEasingCurve::InOutSine);
    m_overscrollAnimator->setStartValue(startPadding);
    m_overscrollAnimator->setEndValue(0);
    connect(m_overscrollAnimator, &QVariantAnimation::valueChanged, this,
            [this, startPadding, startTransY](const QVariant &v) {
                const int iIntValue = v.toInt();
                const int paddingTop2 = m_overscrollPaddingTop;
                const float f = (paddingTop2 - iIntValue) / 0.4f; // AIB:138
                m_overscrollPaddingTop = iIntValue;
                // AIB:154-155 — animate translationY to 0 in parallel (same 300ms).
                const float progress = (startPadding > 0)
                    ? (1.0f - (static_cast<float>(iIntValue) / static_cast<float>(startPadding)))
                    : 1.0f;
                m_heroTranslationY = startTransY * (1.0f - progress);
                if (iIntValue == 0) {
                    // AIB:141 — onBehaviorScaleScrolling(Float.MAX_VALUE, height)
                    m_overscrollIncreasingSize = 0.0f;
                    m_heroTranslationY = 0.0f;
                } else {
                    applyOverscrollDelta(f, m_landingScroll ? m_landingScroll->viewport()->height() : 1);
                }
                updateHeroLayout(m_landingScrollBar ? m_landingScrollBar->value() : 0);
            });
    connect(m_overscrollAnimator, &QVariantAnimation::finished, this, [this]() {
        m_overscrollPaddingTop = 0;
        m_overscrollIncreasingSize = 0.0f;
        m_heroTranslationY = 0.0f;
        m_overscrollAnimator = nullptr;
        updateHeroLayout(m_landingScrollBar ? m_landingScrollBar->value() : 0);
    });
    m_overscrollAnimator->start(QAbstractAnimation::DeleteWhenStopped);
}

void LandingPageView::handleLandingScroll(int value)
{
    const int dy = value - m_lastLandingScrollY;
    m_lastLandingScrollY = value;

    // D-B01-14/D-B06-12: ArtistImageBehavior.java:66-88,99-113
    if (m_overscrollPaddingTop == 0) {
        // AIB:102-104 — consume mRemoveDiff sebagai delta parallax saat paddingTop == 0.
        int parallaxDy = dy;
        if (m_overscrollRemoveDiff != 0) {
            parallaxDy = m_overscrollRemoveDiff;
            m_overscrollRemoveDiff = 0;
        }
        // AIB:110-111 — y = (getY() - dy*0.4f) - topMargin; clamp naik ke 0.
        if (parallaxDy != 0) {
            const float y = m_heroTranslationY - (static_cast<float>(parallaxDy) * 0.4f);
            m_heroTranslationY = (parallaxDy >= 0 || y <= 0.0f) ? y : 0.0f;
        }
        updateHeroLayout(value);
    } else {
        // paddingTop > 0: hero translationY dibekukan (AIB onScrolled no-op),
        // layout margin content menangani push.
        updateHeroLayout(value);
    }

    handleQuickPlayScroll(value);
    emit landingPageScrolled(dy, value);
    if (m_scrollIdleTimer) {
        m_scrollIdleTimer->start();
    }
}

bool LandingPageView::eventFilter(QObject *watched, QEvent *event)
{
    // D-B06-13 slice 1: klik hero -> artist header state (emit; wiring cross-BAG BLOCKED).
    if (m_heroFrame && watched == m_heroFrame) {
        if (event->type() == QEvent::MouseButtonRelease) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton && !m_heroArtistName.isEmpty()) {
                emit artistHeaderClicked(m_heroArtistName);
            }
        }
        return false;
    }
    // B06-C04: APK carditem_selector.xml (pressed=item_pressed, focused=item_focused, normal transparent)
    if (auto *w = qobject_cast<QWidget *>(watched)) {
        if (w->objectName() == QStringLiteral("category_title_wrap")) {
            // APK carditem_selector.xml: pressed=item_pressed (white30%), focused=item_focused (blue).
            // Desktop adaptation: hover/focus biru dimatikan (sesuai permintaan user) -> tanpa biru sama sekali.
            const auto setBg = [w](const QColor &color) {
                w->setStyleSheet(QStringLiteral("#category_title_wrap { background: %1; }").arg(color.name(QColor::HexArgb)));
            };
            if (event->type() == QEvent::MouseButtonPress) {
                setBg(sony::white30Pct()); // item_pressed.9.png nodpi 1x1 rgba(255,255,255,77)
            } else if (event->type() == QEvent::MouseButtonRelease
                       || event->type() == QEvent::Leave
                       || event->type() == QEvent::Enter
                       || event->type() == QEvent::FocusIn
                       || event->type() == QEvent::FocusOut) {
                w->setStyleSheet(QStringLiteral("#category_title_wrap { background: %1; }").arg(kSelectorBackground));
            }
        }
        // B06-C03: foreground ?selectableItemBackground (landing_page_list_item.xml:2) — ADAPTED (no Android ripple).
        // Qt: controlHighlight overlay state (theme-aware) sebagai padanan selectableItemBackground.
        if (w->objectName() == QStringLiteral("item_container")) {
            const QString normal = QStringLiteral("#item_container { background: %1; }").arg(kCardBackground());
            const QString highlight = QStringLiteral("#item_container { background: %1; }")
                                          .arg(sony::activeControlHighlight().name(QColor::HexArgb));
            if (event->type() == QEvent::MouseButtonPress
                || event->type() == QEvent::Enter
                || event->type() == QEvent::FocusIn) {
                w->setStyleSheet(highlight);
            } else if (event->type() == QEvent::MouseButtonRelease) {
                w->setStyleSheet(normal);
                // BAG-1:LandingPageCategoryAdapter.java:521-528.onItemClicked -> onCategoryItemClick.
                // Klik area 3-dot (contextPressed) tidak memutar, sama seperti APK onContextMenuClicked.
                auto *me = static_cast<QMouseEvent *>(event);
                if (me->button() == Qt::LeftButton && !w->property("contextPressed").toBool()) {
                    const int sourceRow = w->property("sourceRow").toInt();
                    if (sourceRow >= 0) emit itemActivated(sourceRow);
                }
            } else if (event->type() == QEvent::Leave
                       || event->type() == QEvent::FocusOut) {
                w->setStyleSheet(normal);
            }
        }
    }
    if (m_landingScroll && watched == m_landingScroll->viewport()) {
        const int scrollY = m_landingScrollBar ? m_landingScrollBar->value() : 0;
        const int listHeight = m_landingScroll->viewport()->height();

        if (event->type() == QEvent::Wheel) {
            auto *we = static_cast<QWheelEvent *>(event);
            const int dy = -we->angleDelta().y() / 8; // pixel-ish: positive = scroll down content
            if (m_overscrollAnimator && (dy != 0)) { m_overscrollAnimator->stop(); m_overscrollAnimator = nullptr; }
            // APK i4<0 overscroll: pulling down at top (dy < 0) with scrollY==0
            if (scrollY == 0 && dy < 0) {
                m_overscrollDragging = true;
                const float i4 = static_cast<float>(dy); // negative
                applyOverscrollDelta(i4, listHeight);
                m_overscrollPaddingTop = qMax(0, m_overscrollPaddingTop - qRound(i4 * 0.4f));
                updateHeroLayout(scrollY);
                if (m_overscrollRecoverTimer) m_overscrollRecoverTimer->start();
                return true;
            }
            // APK i2>0, paddingTop>0, dragging: consume padding
            if (m_overscrollPaddingTop > 0 && dy > 0) {
                applyOverscrollDelta(static_cast<float>(dy), listHeight);
                int i5 = m_overscrollPaddingTop - dy;
                if (i5 < 0) m_overscrollRemoveDiff = i5;
                m_overscrollPaddingTop = qMax(i5, 0);
                if (m_overscrollPaddingTop == 0) {
                    // AIB:77-86 — onNestedScroll hanya update padding/scale/removeDiff;
                    // TIDAK reset mIncreasingSize ke 0 saat padding habis. Reset scale
                    // hanya di recovery (AIB:141 Float.MAX_VALUE). AIB:102-104 konsumsi
                    // mRemoveDiff sebagai parallax saat paddingTop == 0.
                    if (m_overscrollRemoveDiff != 0) {
                        const int pd = m_overscrollRemoveDiff;
                        m_overscrollRemoveDiff = 0;
                        const float y = m_heroTranslationY - (static_cast<float>(pd) * 0.4f);
                        m_heroTranslationY = (pd >= 0 || y <= 0.0f) ? y : 0.0f;
                    }
                } else if (m_overscrollRecoverTimer) {
                    m_overscrollRecoverTimer->start();
                }
                updateHeroLayout(scrollY);
                return true;
            }
        } else if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton) {
                m_overscrollMouseDown = true;
                m_overscrollDragging = true;
                m_overscrollMouseLast = me->pos();
                if (m_overscrollAnimator) { m_overscrollAnimator->stop(); m_overscrollAnimator = nullptr; }
            }
        } else if (event->type() == QEvent::MouseMove) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (m_overscrollMouseDown) {
                const int dy = m_overscrollMouseLast.y() - me->pos().y(); // positive = scroll down content
                m_overscrollMouseLast = me->pos();
                if (scrollY == 0 && dy < 0 && m_overscrollPaddingTop >= 0) {
                    const float i4 = static_cast<float>(dy);
                    applyOverscrollDelta(i4, listHeight);
                    m_overscrollPaddingTop = qMax(0, m_overscrollPaddingTop - qRound(i4 * 0.4f));
                    updateHeroLayout(scrollY);
                    return true;
                }
                if (m_overscrollPaddingTop > 0 && dy > 0) {
                    applyOverscrollDelta(static_cast<float>(dy), listHeight);
                    int i5 = m_overscrollPaddingTop - dy;
                    if (i5 < 0) m_overscrollRemoveDiff = i5;
                    m_overscrollPaddingTop = qMax(i5, 0);
                    if (m_overscrollPaddingTop == 0) {
                        // AIB:77-86 — onNestedScroll hanya update padding/scale/removeDiff;
                        // TIDAK reset mIncreasingSize ke 0 saat padding habis. Reset scale
                        // hanya di recovery (AIB:141 Float.MAX_VALUE). AIB:102-104 konsumsi
                        // mRemoveDiff sebagai parallax saat paddingTop == 0.
                        if (m_overscrollRemoveDiff != 0) {
                            const int pd = m_overscrollRemoveDiff;
                            m_overscrollRemoveDiff = 0;
                            const float y = m_heroTranslationY - (static_cast<float>(pd) * 0.4f);
                            m_heroTranslationY = (pd >= 0 || y <= 0.0f) ? y : 0.0f;
                        }
                    }
                    updateHeroLayout(scrollY);
                    return true;
                }
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton && m_overscrollMouseDown) {
                m_overscrollMouseDown = false;
                m_overscrollDragging = false;
                if (m_overscrollPaddingTop > 0) {
                    startOverscrollRecovery();
                }
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void LandingPageView::updateQuickPlayFab()
{
    if (!m_quickPlayFab) {
        return;
    }
    // APK LandingPageFragment.java:643-661 updateQuickPlayButton.
    QSettings prefs;
    const QString type = prefs.value(QStringLiteral("pref_key_quick_play_type"),
                                     QStringLiteral("all_tracks")).toString();
    m_quickPlayType = type.isEmpty() ? QStringLiteral("all_tracks") : type;
    const bool hideByType = (m_quickPlayType == QStringLiteral("hide_button"));
    const bool typeVisible = !hideByType && m_localTracksCount > 0;

    const QString contentDescription =
        hideByType ? QString()
                   : (m_quickPlayType == QStringLiteral("all_tracks")
                          ? QStringLiteral("Shuffle play all songs")
                          : QStringLiteral("Shuffle play playlist"));
    m_quickPlayFab->setToolTip(contentDescription);
    m_quickPlayFab->setAccessibleName(contentDescription);

    // QuickPlayUtils.Type: semua tipe visible memakai R.drawable.quick_play_shuffle.
    const QPixmap shufflePixmap = AssetManager::pixmap(kQuickPlayShuffle);
    if (!shufflePixmap.isNull()) {
        m_quickPlayFab->setIcon(QIcon(shufflePixmap.scaled(dp(24), dp(24),
            Qt::KeepAspectRatio, Qt::SmoothTransformation)));
        m_quickPlayFab->setIconSize(QSize(dp(24), dp(24)));
    }

    if (!typeVisible) {
        m_quickPlayScrollHidden = false;
        m_quickPlayFab->hide();
        return;
    }
    // ScrollAwareFABBehavior: jika disembunyikan oleh scroll, jangan paksa tampil.
    m_quickPlayFab->setVisible(!m_quickPlayScrollHidden);
    m_quickPlayFab->raise();
}

void LandingPageView::handleQuickPlayScroll(int scrollY)
{
    // APK ScrollAwareFABBehavior.java: handleFabVisibility
    if (!m_quickPlayFab) {
        return;
    }
    const bool typeVisible =
        m_quickPlayType != QStringLiteral("hide_button") && m_localTracksCount > 0;
    if (!typeVisible) {
        m_quickPlayScrollHidden = false;
        return;
    }
    const int dy = scrollY - m_lastFabScrollY;
    m_lastFabScrollY = scrollY;
    if (dy > 0 && m_quickPlayFab->isVisible()) {
        m_quickPlayScrollHidden = true;
        m_quickPlayFab->hide(); // APK FAB.hide() + onHidden -> INVISIBLE
    } else if (dy < 0 && !m_quickPlayFab->isVisible()) {
        m_quickPlayScrollHidden = false;
        m_quickPlayFab->show();
        m_quickPlayFab->raise();
    }
}

void LandingPageView::positionQuickPlayFab()
{
    if (!m_quickPlayFab) {
        return;
    }
    // FAB di-anchor ke end|bottom dari landing_page_parent_list, bukan ke
    // seluruh viewport: app bar + tab strip berada di atas LandingPageView.
    const int x = width() - dp(kFabMarginDp) - dp(kFabSizeDp);
    const int y = height() - dp(kFabMarginDp) - dp(kFabSizeDp);
    m_quickPlayFab->setGeometry(x, y, dp(kFabSizeDp), dp(kFabSizeDp));
    m_quickPlayFab->raise();
}

void LandingPageView::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    positionQuickPlayFab();
}

void LandingPageView::setModel(LibraryModel *model)
{
    if (m_model == model) {
        return;
    }
    if (m_model) {
        disconnect(m_model, nullptr, this, nullptr);
    }
    m_model = model;
    if (m_model) {
        connect(m_model, &LibraryModel::scanFinished, this, &LandingPageView::refreshFromModel);
    }
    refreshFromModel();
}

void LandingPageView::setNowPlaying(bool playing)
{
    if (m_playing == playing) {
        return;
    }
    m_playing = playing;
    for (QLabel *indicator : m_nowPlayingIndicators) {
        if (indicator) {
            // APK: LandingPageItemView.java:322,326 tint play/pause white (-1).
            // Token padanan: white_100_pct (colors.xml:170 #ffffffff) => sony::white100().
            setAsset(indicator, playing ? kQueuePause : kQueuePlay,
                     dp(kIndicatorSizeDp), dp(kIndicatorSizeDp), Qt::KeepAspectRatio,
                     sony::white100());
        }
    }
}

void LandingPageView::saveRecentlyPlayed() const
{
    QSettings s;
    QStringList paths;
    if (m_model) {
        for (int idx : m_recentIndices) {
            if (idx < 0 || idx >= m_localTracksCount) continue;
            const QString path = m_model->data(m_model->index(idx, 0), LibraryModel::PathRole).toString();
            if (!path.isEmpty()) paths.append(path);
        }
    }
    s.setValue(QStringLiteral("landing/recentPaths"), paths);
}

void LandingPageView::restoreRecentlyPlayed()
{
    if (!m_model) return;
    QSettings s;
    const QStringList paths = s.value(QStringLiteral("landing/recentPaths")).toStringList();
    if (paths.isEmpty()) return;
    QHash<QString, int> pathToIndex;
    pathToIndex.reserve(m_localTracksCount);
    for (int row = 0; row < m_localTracksCount; ++row) {
        const QString path = m_model->data(m_model->index(row, 0), LibraryModel::PathRole).toString();
        if (!path.isEmpty()) pathToIndex.insert(path, row);
    }
    QVector<int> restored;
    restored.reserve(qMin(paths.size(), kRecentlyPlayedLimit));
    for (const QString &path : paths) {
        const auto it = pathToIndex.constFind(path);
        if (it == pathToIndex.constEnd()) continue;
        if (restored.contains(it.value())) continue;
        restored.append(it.value());
        if (restored.size() >= kRecentlyPlayedLimit) break;
    }
    if (!restored.isEmpty()) {
        m_recentIndices = restored;
    }
}

void LandingPageView::setCurrentTrack(int index)
{
    // D-B06-05: BAG-9 (ADR-008, legacy BAG-09 backend) frozen → riwayat disimpan di sisi UI dari sinyal
    // PlaybackController::trackChanged, bukan cursor MediaStore.
    m_currentTrackIndex = index;
    if (index < 0 || index >= m_localTracksCount) {
        return;
    }
    m_recentIndices.removeAll(index);
    m_recentIndices.prepend(index);
    if (m_recentIndices.size() > kRecentlyPlayedLimit) {
        m_recentIndices.resize(kRecentlyPlayedLimit);
    }
    saveRecentlyPlayed();
    // D-B06-09: proksi MediaPlaybackWrapper.incrementInteractionCount
    // (player/MediaPlaybackWrapper.java:31,41,51,61,172,275-283).
    QSettings prefs;
    if (prefs.value(QStringLiteral("personal_data_collection_card_dismissed"), false).toBool()) {
        m_interactionCount = 0;
    } else {
        m_interactionCount =
            prefs.value(QStringLiteral("pref_key_interaction_count"), 0).toInt() + 1;
    }
    prefs.setValue(QStringLiteral("pref_key_interaction_count"), m_interactionCount);
    prefs.sync();
    rebuildCategories();
}

void LandingPageView::handleCardAction(int kind, bool positive)
{
    // Kunci preference meniru ActivityProcessPreferenceUtils.java:39,44,57-58,71.
    QSettings prefs;
    switch (kind) {
    case EmptyCard:
        if (!positive) {
            prefs.setValue(QStringLiteral("empty_card_dismissed"), true);
        }
        break;
    case DriveCard:
        // D-B06-08: tidak ada Google Sign-In/Drive pada desktop.
        if (!positive) {
            prefs.setValue(QStringLiteral("google_drive_card_dismissed"), true);
        }
        break;
    case UpdateCard:
        // D-B06-08: tidak ada Play Store/remote config pada desktop.
        if (!positive) {
            prefs.setValue(QStringLiteral("update_card_dismissed"), 1);
        }
        break;
    case PersonalCard:
        if (positive) {
            // B06-C05: APK PersonalDataCollectionCard.java:61-68 membuka PersonalDataCollectionActivity.
            // Desktop adaptation: QDialog dengan konten APK (personal_data_collection_activity*.xml + dialog).
            QDialog dlg(this);
            dlg.setWindowTitle(QStringLiteral("We need your help"));
            auto *lay = new QVBoxLayout(&dlg);
            lay->setContentsMargins(24, 24, 24, 24);
            auto *img = new QLabel(&dlg);
            img->setAlignment(Qt::AlignCenter);
            const QPixmap px = AssetManager::pixmap(QStringLiteral("personal_data_collection.png"));
            if (!px.isNull()) img->setPixmap(px.scaled(120, 120, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            lay->addWidget(img);
            auto *title = new QLabel(QStringLiteral("We need your help"), &dlg); // music_personal_data_collection_title
            title->setAlignment(Qt::AlignCenter);
            title->setStyleSheet(QStringLiteral("font-size:24px; color:%1;").arg(kPrimaryText()));
            lay->addWidget(title);
            auto *text = new QLabel(QStringLiteral("Help us make the Music application better by sharing your listening habits with Sony Mobile."), &dlg); // personal_data_collection_screen_text
            text->setWordWrap(true);
            text->setAlignment(Qt::AlignCenter);
            text->setStyleSheet(QStringLiteral("font-size:14px; color:%1; margin-top:16px;").arg(kPrimaryText()));
            lay->addWidget(text);
            // personal_data_collection_screen_fine_print: link entrance://personaldata -> dialog
            auto *fine = new QLabel(&dlg);
            fine->setTextFormat(Qt::RichText);
            fine->setTextInteractionFlags(Qt::TextBrowserInteraction);
            fine->setOpenExternalLinks(false);
            fine->setWordWrap(true);
            fine->setAlignment(Qt::AlignCenter);
            fine->setStyleSheet(QStringLiteral("font-size:12px; color:%1; margin-top:16px;").arg(kSecondaryText()));
            fine->setText(QStringLiteral("Sony Mobile will collect and combine your <a href=\"entrance://personaldata\">personal data</a> in order to improve the service. Sony Mobile will handle your data as per our <a href=\"https://www.sonymobile.com/privacy\">Privacy Policy</a>"));
            lay->addWidget(fine);
            connect(fine, &QLabel::linkActivated, &dlg, [&](const QString &link) {
                if (link == QStringLiteral("entrance://personaldata")) {
                    // APK personal_data_collection_dialog.xml
                    QDialog detail(&dlg);
                    detail.setWindowTitle(QStringLiteral("Personal data")); // personal_data_collection_dialog_title
                    auto *dl = new QVBoxLayout(&detail);
                    dl->setContentsMargins(24, 20, 24, 20);
                    auto addRow = [&](const QString &icon, const QString &label) {
                        auto *row = new QWidget(&detail);
                        auto *hl = new QHBoxLayout(row);
                        hl->setContentsMargins(0, 0, 0, 0);
                        hl->setSpacing(10);
                        auto *ic = new QLabel(row);
                        ic->setFixedSize(24, 24);
                        const QPixmap ip = AssetManager::pixmap(icon);
                        if (!ip.isNull()) ic->setPixmap(ip.scaled(24, 24, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                        auto *lb = new QLabel(label, row);
                        lb->setWordWrap(true);
                        lb->setStyleSheet(QStringLiteral("font-size:16px; color:%1;").arg(kPrimaryText()));
                        hl->addWidget(ic);
                        hl->addWidget(lb, 1);
                        row->setMinimumHeight(48);
                        dl->addWidget(row);
                    };
                    addRow(QStringLiteral("ic_legal_device_id.png"), QStringLiteral("Device IDs")); // personal_data_collection_dialog_device_ids_item
                    addRow(QStringLiteral("ic_legal_crash_report.png"), QStringLiteral("Crash reports (Crash events, location, etc.)"));
                    addRow(QStringLiteral("ic_legal_metadata.png"), QStringLiteral("Song info (artist)"));
                    addRow(QStringLiteral("ic_legal_listening_activities.png"), QStringLiteral("Listening activities (time, duration, etc.)"));
                    addRow(QStringLiteral("ic_legal_location.png"), QStringLiteral("Location"));
                    auto *sub = new QLabel(QStringLiteral("Shared with partners:"), &detail); // personal_data_collection_dialog_shared_with_partners_subtitle
                    sub->setStyleSheet(QStringLiteral("font-size:16px; font-weight:bold; color:%1; padding-top:20px;").arg(kPrimaryText()));
                    sub->setMinimumHeight(48);
                    dl->addWidget(sub);
                    addRow(QStringLiteral("ic_legal_device_id.png"), QStringLiteral("Device IDs (Android ID, Android Advertising ID, etc.)"));
                    addRow(QStringLiteral("ic_legal_crash_report.png"), QStringLiteral("Crash reports (Crash events, location, etc.)"));
                    auto *ok = new QPushButton(QStringLiteral("OK"), &detail); // personal_data_collection_dialog_ok_button
                    dl->addSpacing(8);
                    dl->addWidget(ok, 0, Qt::AlignRight);
                    connect(ok, &QPushButton::clicked, &detail, &QDialog::accept);
                    detail.exec();
                } else {
                    QDesktopServices::openUrl(QUrl(link));
                }
            });
            lay->addSpacing(16);
            auto *btnPos = new QPushButton(QStringLiteral("I AGREE"), &dlg); // personal_data_collection_screen_button_positive
            auto *btnNeg = new QPushButton(QStringLiteral("NOT NOW"), &dlg); // personal_data_collection_screen_button_negative
            lay->addWidget(btnPos);
            lay->addWidget(btnNeg);
            connect(btnPos, &QPushButton::clicked, &dlg, [&]() {
                QSettings p;
                p.setValue(QStringLiteral("pref_key_personal_data_collection_consent"), 1);
                p.sync();
                m_activeCardKind = -1;
                dlg.accept();
                rebuildCategories();
            });
            connect(btnNeg, &QPushButton::clicked, &dlg, [&]() {
                QSettings p;
                p.setValue(QStringLiteral("personal_data_collection_card_dismissed"), true);
                p.setValue(QStringLiteral("pref_key_personal_data_collection_consent"), 0);
                p.setValue(QStringLiteral("pref_key_interaction_count"), 0);
                p.sync();
                m_personalCardShown = true;
                m_interactionCount = 0;
                m_activeCardKind = -1;
                dlg.accept();
                rebuildCategories();
            });
            dlg.exec();
            return;
        }
        prefs.setValue(QStringLiteral("personal_data_collection_card_dismissed"), true);
        prefs.setValue(QStringLiteral("pref_key_personal_data_collection_consent"), 0);
        m_personalCardShown = true;
        m_interactionCount = 0;
        prefs.setValue(QStringLiteral("pref_key_interaction_count"), 0);
        break;
    default:
        return;
    }
    prefs.sync();
    if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
        qDebug().noquote() << QStringLiteral("CARD=dismiss KIND=%1 POSITIVE=%2")
                                  .arg(cardName(kind))
                                  .arg(positive ? QStringLiteral("yes")
                                                : QStringLiteral("no"));
    }
    m_activeCardKind = -1;
    rebuildCategories();
}

bool LandingPageView::handlePlayQueueSwipe(const QPoint &homeLocalPos, int delta)
{
    if (!m_playQueueStrip || !m_playQueueStrip->isVisible() || delta == 0) {
        return false;
    }
    const QPoint stripPos = m_playQueueStrip->mapFrom(this, homeLocalPos);
    if (!m_playQueueStrip->rect().contains(stripPos)) {
        return false;
    }
    // smoothScrollToPosition(..., getColumnCount()) — LandingPagePlayQueueCategory.java:224.
    // Satu langkah = satu halaman 3 sel (tidak mengubah mekanisme slide).
    QScrollBar *bar = m_playQueueStrip->horizontalScrollBar();
    const int stride = gridPageStride();
    const int target = qBound(0, bar->value() - delta * stride, bar->maximum());
    if (target != bar->value()) {
        auto *animation = new QPropertyAnimation(bar, "value", this);
        animation->setDuration(200);
        animation->setStartValue(bar->value());
        animation->setEndValue(target);
        animation->start(QAbstractAnimation::DeleteWhenStopped);
    }
    if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
        qDebug().noquote() << QStringLiteral("PLAYQUEUE=slide FROM=%1 TO=%2 MAX=%3 "
                                            "VIEW=%4 CONTENT=%5 STRIP=%6")
                                  .arg(bar->value()).arg(target).arg(bar->maximum())
                                  .arg(m_playQueueStrip->viewport()->width())
                                  .arg(m_playQueueStrip->widget()
                                           ? m_playQueueStrip->widget()->width() : -1)
                                  .arg(m_playQueueStrip->width());
    }
    return true;
}

void LandingPageView::refreshFromModel()
{
    m_localTracksCount = m_model ? m_model->rowCount() : 0;
    if (m_recentIndices.isEmpty() && m_localTracksCount > 0) {
        restoreRecentlyPlayed();
    }
    updateQuickPlayFab();
    rebuildCategories();
    // APK LandingPageFragment.java:808-838,855-857: no_content visible hanya jika
    // localTracksCount == 0 && !categoriesAvailable(). Categories dapat tetap tampil
    // meski localTracksCount == 0.
    const bool showNoContent = (m_localTracksCount == 0 && !m_categoriesAvailable);
    m_noContent->setVisible(showNoContent);
    m_categoriesHost->setVisible(m_categoriesAvailable);
}

void LandingPageView::setHeroArtistInfo(const QString &artistName, const QString &artistArt)
{
    m_heroArtistName = artistName;
    m_heroArtistArt = artistArt;
    const QString asset = artistArt.isEmpty() ? kHeroImage : artistArt;
    if (m_headerImage) {
        setAsset(m_headerImage, asset, kViewportWidthPx, qMax(dp(kTopPaddingDp), kViewportWidthPx));
        if (artistArt.isEmpty()) {
            m_heroBasePixmap = m_headerImage->pixmap();
        }
    }
}

void LandingPageView::rebuildCategories()
{
    clearLayout(m_categoryLayout);
    m_nowPlayingIndicators.clear();
    m_playQueueStrip = nullptr;
    m_categoriesAvailable = false;
    if (!m_model || m_localTracksCount <= 0) {
        return;
    }

    // PlayqueueCategoryAdapter.java:62-80 — judul trek, subtitle artist/"Song".
    QVector<GridItem> queue;
    for (int row = 0; row < m_localTracksCount; ++row) {
        const QModelIndex modelIndex = m_model->index(row, 0);
        const QString artistValue = m_model->data(modelIndex, LibraryModel::ArtistRole).toString();
        const QString albumValue = m_model->data(modelIndex, LibraryModel::AlbumRole).toString();
        const QString art = m_model->data(modelIndex, LibraryModel::ArtPathRole).toString();
        // PlayqueueCategoryAdapter.java:112-124: seed generated art = nama album.
        const QString artSeed = albumValue.isEmpty() ? kUnknownAlbum : albumValue;
        queue.append({
            art.isEmpty() ? kAlbumDefault : art,
            m_model->data(modelIndex, LibraryModel::TitleRole).toString(),
            artistValue.isEmpty() ? kSongType : artistValue,
            artSeed,
            // APK PlayQueueCategory.java:180 setTracksPosition(itemViewPosition) -> playPQTrack.
            row
        });
    }

    // landing_page_playqueue_category.xml → @id/pq_items.
    // PlayqueueLinearLayoutManager(ctx, 0, false) = horizontal (APK :104).
    QPushButton *openButton = nullptr;
    m_categoryLayout->addWidget(
        makeCategoryTitle(kPlayQueue, kOpen, m_categoriesHost, &openButton, this));
    if (openButton) {
        connect(openButton, &QPushButton::clicked, this,
                [this]() { emit openPlayQueueRequested(); });
    }

    m_playQueueStrip = new QScrollArea(m_categoriesHost);
    m_playQueueStrip->setObjectName(QStringLiteral("pq_items"));
    m_playQueueStrip->setFrameShape(QFrame::NoFrame);
    m_playQueueStrip->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_playQueueStrip->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_playQueueStrip->setWidgetResizable(false);
    m_playQueueStrip->setFixedHeight(dp(kListItemHeightDp));
    m_playQueueStrip->setStyleSheet(QStringLiteral(
        "QScrollArea#pq_items { background: transparent; border: 0; }"));

    auto *inner = new QWidget(m_playQueueStrip);
    inner->setObjectName(QStringLiteral("pq_items_viewport"));
    auto *pagesLayout = new QHBoxLayout(inner);
    pagesLayout->setContentsMargins(dp(kGridPaddingStartDp), 0,
                                    dp(kGridPaddingEndDp), 0);
    // Jarak antarhalaman = spacing grid yang sama dengan 3 sel lock
    // (LandingPageRecentlyPlayedCategory.java:67 GridItemSpacingDecoration).
    pagesLayout->setSpacing(gridSpacingPx());

    const int cellWidth = gridCellWidth();
    const int pageWidth = gridPageWidth();
    const int pageCount = qMax(1, (queue.size() + kGridColumns - 1) / kGridColumns);
    for (int page = 0; page < pageCount; ++page) {
        auto *pageWidget = new QWidget(inner);
        pageWidget->setObjectName(QStringLiteral("pq_page"));
        pageWidget->setFixedWidth(pageWidth);
        auto *pageRow = new QHBoxLayout(pageWidget);
        pageRow->setContentsMargins(0, 0, 0, 0);
        pageRow->setSpacing(gridSpacingPx());
        for (int col = 0; col < kGridColumns; ++col) {
            const int index = page * kGridColumns + col;
            if (index >= queue.size()) {
                break;
            }
            const bool active = index == m_currentTrackIndex;
            pageRow->addWidget(
                makeGridCell(queue.at(index), cellWidth, pageWidget, active, m_playing,
                             false, &m_nowPlayingIndicators, this));
        }
        // Halaman terakhir: sisa 1/2 sel menempel kiri (bukan tersebar).
        pageRow->addStretch(1);
        pagesLayout->addWidget(pageWidget);
    }
    inner->adjustSize();
    m_playQueueStrip->setFixedHeight(inner->height());
    m_playQueueStrip->setWidget(inner);
    m_categoryLayout->addWidget(m_playQueueStrip);
    // D-B06-18: PlayQueueCategory.setNowPlayingInfo smoothScrollToPosition ke now playing.
    if (m_currentTrackIndex >= 0 && m_currentTrackIndex < m_localTracksCount) {
        const int page = m_currentTrackIndex / kGridColumns;
        const int x = page * (gridPageWidth() + gridSpacingPx());
        m_playQueueStrip->horizontalScrollBar()->setValue(x);
    }

    // Baru diputar: type 0 = trek; judul apa adanya, subtitle null
    // (RecentlyPlayedCategoryAdapter.java:30-43,47-52). D-B06-05 tetap berlaku.
    QString currentAlbum;
    QString currentArtist;
    if (m_model && m_currentTrackIndex >= 0 && m_currentTrackIndex < m_localTracksCount) {
        const QModelIndex cur = m_model->index(m_currentTrackIndex, 0);
        currentAlbum = m_model->data(cur, LibraryModel::AlbumRole).toString().trimmed().toLower();
        currentArtist = m_model->data(cur, LibraryModel::ArtistRole).toString().trimmed().toLower();
    }
    QVector<GridItem> recent;
    QVector<bool> recentActive;
    for (int index : m_recentIndices) {
        if (index < 0 || index >= m_localTracksCount ||
            recent.size() >= kRecentlyPlayedLimit) {
            continue;
        }
        const QModelIndex modelIndex = m_model->index(index, 0);
        const QString art = m_model->data(modelIndex, LibraryModel::ArtPathRole).toString();
        const QString titleValue = m_model->data(modelIndex, LibraryModel::TitleRole).toString();
        // RecentlyPlayedCategoryAdapter.java:192: seed generated art = item title.
        recent.append({
            art.isEmpty() ? kAlbumDefault : art,
            titleValue,
            QString(),
            titleValue,
            // APK RecentlyPlayedCategory.java:104-105 openAndPlayContent(uri, pos=0).
            index
        });
        // D-B06-17: RecentlyPlayedCategoryAdapter.isNowPlayingItem match by sourceUri.
        // Desktop proxy: track index == current track.
        recentActive.append(index == m_currentTrackIndex);
    }

    // Baru ditambahkan: ALBUM (NewlyAddedCategoryAdapter.java:24-53,104-120).
    // APK menampilkan album/playlist baru ditambah; desktop: dedupe album dari
    // track scan, urut dari yang terakhir ditemukan (proxy newly added), limit 12.
    QVector<GridItem> newly;
    QVector<bool> newlyActive;
    // APK NewlyAddedCategory.java:99-100 openAndPlayContent(containerUri, pos=0):
    // konten album diputar dari trek pertama, bukan dari entri grid yang diklik.
    QHash<QString, int> firstRowByAlbum;
    for (int row = 0; row < m_localTracksCount; ++row) {
        const QModelIndex mi = m_model->index(row, 0);
        const QString key = m_model->data(mi, LibraryModel::AlbumRole).toString().trimmed().toLower()
                          + QLatin1Char('|')
                          + m_model->data(mi, LibraryModel::ArtistRole).toString().trimmed().toLower();
        if (!firstRowByAlbum.contains(key)) firstRowByAlbum.insert(key, row);
    }
    {
        QSet<QString> seenAlbums;
        for (int row = m_localTracksCount - 1; row >= 0 && newly.size() < kNewlyAddedLimit; --row) {
            const QModelIndex modelIndex = m_model->index(row, 0);
            const QString albumValue = m_model->data(modelIndex, LibraryModel::AlbumRole).toString();
            const QString artistValue = m_model->data(modelIndex, LibraryModel::ArtistRole).toString();
            const QString art = m_model->data(modelIndex, LibraryModel::ArtPathRole).toString();
            const QString key = albumValue.trimmed().toLower() + QLatin1Char('|') + artistValue.trimmed().toLower();
            if (seenAlbums.contains(key)) continue;
            seenAlbums.insert(key);
            newly.append({
                art.isEmpty() ? kAlbumDefault : art,
                albumValue.isEmpty() ? kUnknownAlbum : albumValue,
                artistValue.isEmpty() ? kAlbumType : artistValue,
                // NewlyAddedCategoryAdapter.java:74,82: seed = nama album.
                albumValue.isEmpty() ? kUnknownAlbum : albumValue,
                firstRowByAlbum.value(key, row)
            });
            // D-B06-17: NewlyAddedCategoryAdapter.isNowPlayingItem match by album/artist.
            const bool active = !currentAlbum.isEmpty() &&
                                currentAlbum == albumValue.trimmed().toLower() &&
                                currentArtist == artistValue.trimmed().toLower();
            newlyActive.append(active);
        }
        std::reverse(newly.begin(), newly.end()); // tampilkan urutan lama->baru stabil
        std::reverse(newlyActive.begin(), newlyActive.end());
    }

    // landing_page_grid_category.xml → @id/grid_items (3 kolom).
    addGridCategory(m_categoryLayout, m_categoriesHost, kRecentlyPlayed, recent,
                    recentActive, m_playing, &m_nowPlayingIndicators, this);
    addGridCategory(m_categoryLayout, m_categoriesHost, kNewlyAdded, newly,
                    newlyActive, m_playing, &m_nowPlayingIndicators, this);

    // VIEW_TYPE_CARD (LandingPageAdapter.java:26) → landing_page_card.xml.
    // addCard() (:308-326) menyisipkan kartu di adapter index 1, sebelum
    // kategori. NBR_OF_CARD_CONCURRENTLY_VISIBLE = 1 (:25): sisanya antre.
    QSettings prefs;
    QVector<int> candidates;
    if (m_localTracksCount <= 15 &&
        !prefs.value(QStringLiteral("empty_card_dismissed"), false).toBool()) {
        candidates.append(EmptyCard);
    }
    // D-B06-08: Drive/Update tidak tersedia (Play Services/remote config/Play Store).
    if (m_interactionCount > kPersonalCardInteractionLimit &&
        prefs.value(QStringLiteral("pref_key_personal_data_collection_consent"), -1).toInt() != 1 &&
        !prefs.value(QStringLiteral("personal_data_collection_card_dismissed"), false).toBool() &&
        !m_personalCardShown) {
        candidates.append(PersonalCard);
    }
    if (!candidates.contains(m_activeCardKind)) {
        m_activeCardKind = candidates.isEmpty() ? -1 : candidates.first();
    }
    if (m_activeCardKind >= 0) {
        if (m_activeCardKind == PersonalCard) {
            m_personalCardShown = true;
        }
        QWidget *card = makePromoCard(specForCard(m_activeCardKind), m_categoriesHost);
        const int activeKind = m_activeCardKind;
        QPushButton *negative =
            card->findChild<QPushButton *>(QStringLiteral("card_negative_button"));
        QPushButton *positive =
            card->findChild<QPushButton *>(QStringLiteral("card_positive_button"));
        if (negative) {
            connect(negative, &QPushButton::clicked, this,
                    [this, activeKind]() { handleCardAction(activeKind, false); });
        }
        if (positive) {
            connect(positive, &QPushButton::clicked, this,
                    [this, activeKind]() { handleCardAction(activeKind, true); });
        }
        // index 0 dari m_categoryLayout = adapter index 1 (setelah top_padding).
        // LandingPageItemDecoration.java:19-21, dimens.xml:212: card top padding
        // 4.0dip hanya bila childLayoutPosition != 1; posisi 1 = tanpa offset.
        const int insertIndex = 0;
        const int cardTopPad = (insertIndex != 0) ? dp(4) : 0;
        auto *cardWrap = new QWidget(m_categoriesHost);
        auto *cardWrapLayout = new QVBoxLayout(cardWrap);
        cardWrapLayout->setContentsMargins(0, cardTopPad, 0, 0);
        cardWrapLayout->setSpacing(0);
        cardWrapLayout->addWidget(card);
        m_categoryLayout->insertWidget(insertIndex, cardWrap);
        if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
            QStringList queue;
            for (int kind : candidates) {
                if (kind != m_activeCardKind) {
                    queue.append(cardName(kind));
                }
            }
            qDebug().noquote() << QStringLiteral("CARD=active:%1 queue:%2")
                                      .arg(cardName(m_activeCardKind))
                                      .arg(queue.join(QLatin1Char(',')));
        }
    }
    m_categoryLayout->addStretch(1);
    m_categoriesAvailable = true;
}
