#include "LibraryView.h"
#include "assets/AssetManager.h"
#include "ui/common/GeneratedArtwork.h"
#include "model/library/LibraryCategoryModel.h"
#include "model/library/LibraryModel.h"
#include "ui/common/SonyTheme.h"

#include <QAbstractItemModel>
#include <QApplication>
#include <QClipboard>
#include <QGuiApplication>
#include <QColor>
#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QIcon>
#include <QImage>
#include <QListView>
#include <QMenu>
#include <QLabel>
#include <QModelIndex>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QPushButton>
#include <QSize>
#include <QStackedWidget>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QVBoxLayout>
#include <QVariant>
#include <QSettings>

namespace {

static QString formatTrackDuration(qint64 ms)
{
    // D-ADR008-DURATION-03: canonical StringUtils formatter in SonyTheme;
    // <=0 (unknown, model sentinel -1) stays hidden in library rows.
    if (ms <= 0) return QString();
    return sony::formatDuration(static_cast<int>(ms / 1000));
}

// QAbstractScrollArea::setViewportMargins adalah protected; ekspos agar padding
// frag_library_list.xml / album_grid.xml bisa diterapkan tanpa mengubah delegate.
class PaddedListView : public QListView
{
public:
    explicit PaddedListView(QWidget *parent = nullptr) : QListView(parent) {}
    using QListView::setViewportMargins;
};

// ADR-003: 360x640 dp @2x → 1dp/1sp = 2px.
constexpr int kDp = 2;

// res/values/dimens.xml:226 @dimen/listitem_standard_padding = 16.0dip
// frag_library_image_header.xml paddingStart/paddingEnd.
constexpr int kHeaderPadding = 16 * kDp;
// res/values/dimens.xml:197 @dimen/header_view_art_size = 136.0dip
// frag_library_image_header.xml @id/details minHeight (juga dipakai sebagai sisi grid).
constexpr int kHeaderArt = 136 * kDp;
// res/values/dimens.xml:225 @dimen/listitem_narrow_padding = 8.0dip
// frag_library_image_header.xml @id/details layout_marginStart.
constexpr int kNarrowPadding = 8 * kDp;
// res/values/dimens.xml:198 @dimen/header_view_font_size = 20.0sp
// frag_library_image_header.xml @id/header_title textSize (ADR-006: tema pusat).
constexpr int kHeaderFontSize = sony::kTextHeaderSp * sony::kPxPerSp;
// res/values/dimens.xml:97 @dimen/default_list_vertical_padding = 8.0dip
// frag_library_list.xml @id/list paddingTop/paddingBottom.
constexpr int kListVerticalPadding = 8 * kDp;
// res/values/dimens.xml:96 @dimen/default_list_item_spacing = 2.0dip
// frag_library_list.xml ListView dividerHeight (divider="@null" => gap transparan).
constexpr int kDefaultListItemSpacing = 2 * kDp;
// res/values/dimens.xml:226 @dimen/listitem_standard_padding = 16.0dip
constexpr int kListItemStandardPadding = 16 * kDp;
// res/values/dimens.xml:323 @dimen/search_info_padding = 20.0dip
constexpr int kSearchInfoPadding = 20 * kDp;
// res/values/dimens.xml:220 @dimen/listitem_height = 64.0dip
// listitem_tracks_list.xml / listitem_artists_list.xml / listitem_image_two_textlines.xml @id/image.
constexpr int kListItemHeight = 64 * kDp;
// res/values/dimens.xml:78 @dimen/albums_grid_text_pane_height = 54.0dip
// griditem_album.xml @id/info_backplate layout_height.
constexpr int kGridTextPane = 54 * kDp;
// res/values/dimens.xml:95 @dimen/default_icon_size_small = 24.0dip (toggle mode).
constexpr int kIconSmall = 24 * kDp;
// res/values/dimens.xml:94 @dimen/context_menu_icon_padding = 24.0dip
// listitem_* @id/context_menu_icon paddingEnd.
constexpr int kContextIconPadding = 24 * kDp;
// album_grid.xml GridView paddingStart/paddingEnd/paddingTop/paddingBottom = 4.0dip.
constexpr int kGridPadding = 4 * kDp;
// res/values/integers.xml:5 @integer/albums_grid_columns = 2 (portrait 360dp).
constexpr int kGridColumns = 2;
// album_grid.xml horizontalSpacing="1.0dip"; verticalSpacing="0.0dip".
constexpr int kGridHorizontalSpacing = 1 * kDp;

// Theme-aware (ThemeColor.themeSwitch / active mode).
inline QColor kTextPrimary() { return sony::activePrimaryText(); }   // :105/:53
inline QColor kTextSecondary() { return sony::activeSecondaryText(); } // :109/:57
inline QColor kWindowBackground() { return sony::activeMaterialPrimary2(); } // :104/:52

// res/values/strings.xml:611 @string/music_my_library = "My Library".
const QString kLibraryTitle = QStringLiteral("My Library");
// res/values/strings.xml:604 @string/music_library_nbr_of_tracks_txt = "%1$d songs".
const QString kTrackCountTemplate = QStringLiteral("%1 songs");
// res/values/strings.xml:766 @string/music_your_content_will_appear_here_txt.
// LibraryListFragment.java:134 memakai string ini; music_library_empty_txt
// (strings.xml:598) dipakai widget (MusicWidgetManager.java:90), bukan library.
const QString kLibraryEmpty = QStringLiteral("Your content will appear here");
// res/values/strings.xml:622-623, AlbumsFragment.java:174-175.
const QString kShowGrid = QStringLiteral("Show grid");
const QString kShowList = QStringLiteral("Show list");
// res/menu/mymusic.xml:5-6 + strings.xml:624,194,892.
const QString kManagePlaylists = QStringLiteral("Manage playlists");
const QString kDone = QStringLiteral("Done");
// res/values/strings.xml:677 music_playlist_new_playlist_txt.
const QString kCreatePlaylist = QStringLiteral("Create new playlist");
// PlaylistsAdapter.java:303-316: accent / secondaryText dari ThemeColor.
inline QColor kAccent() { return sony::activeMaterialAccent(); } // colors.xml:98/46 via ThemeColor.themeSwitch
inline QColor kCheckboxOff() { return sony::activeSecondaryText(); } // secondaryText light/dark

void setTextColor(QLabel *label, const QColor &color)
{
    QPalette palette = label->palette();
    palette.setColor(QPalette::WindowText, color);
    label->setPalette(palette);
}

void drawCover(QPainter *painter, const QRect &rect, const QPixmap &art)
{
    if (rect.isEmpty()) {
        return;
    }
    painter->fillRect(rect, kWindowBackground());
    if (art.isNull()) {
        return;
    }
    // cover art: @drawable/music_list_default_album.png bila model tidak memberiDecorationRole.
    const QPixmap scaled = art.scaled(rect.size(), Qt::KeepAspectRatioByExpanding,
                                      Qt::SmoothTransformation);
    painter->save();
    painter->setClipRect(rect);
    painter->drawPixmap(rect.left() + (rect.width() - scaled.width()) / 2,
                        rect.top() + (rect.height() - scaled.height()) / 2, scaled);
    painter->restore();
}

// PlaylistsAdapter.java:303-316 mengganti buttonDrawable dengan drawable
// visible/invisible yang diwarnai ThemeColor.accent / secondaryText.
QPixmap tintedPixmap(const QPixmap &source, const QColor &color)
{
    if (source.isNull()) {
        return QPixmap();
    }
    QImage image = source.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QRgb pixel = image.pixel(x, y);
            image.setPixel(x, y, qRgba(color.red(), color.green(), color.blue(),
                                       qAlpha(pixel)));
        }
    }
    return QPixmap::fromImage(image);
}

QPixmap coverFor(const QModelIndex &index)
{
    QPixmap art = qvariant_cast<QPixmap>(index.data(Qt::DecorationRole));
    if (art.isNull()) {
        // res/drawable-nodpi/music_list_default_album.png (@drawable/music_list_default_album).
        art = AssetManager::pixmap(QStringLiteral("music_list_default_album.png"));
    }
    return art;
}

void drawTwoLines(QPainter *painter, const QRect &rect, const QString &first,
                  const QString &second, const QFont &font)
{
    if (rect.isEmpty()) {
        return;
    }
    QRect top = rect;
    top.setHeight(rect.height() / 2);
    QRect bottom = rect;
    bottom.setTop(top.bottom());

    painter->setFont(font);
    painter->setPen(kTextPrimary()); // ?android:textColorPrimary pada @id/text1.
    painter->drawText(top, Qt::AlignLeft | Qt::AlignVCenter,
                      QFontMetrics(font).elidedText(first, Qt::ElideRight, top.width()));

    painter->setPen(kTextSecondary()); // ?android:textColorSecondary pada @id/text2.
    painter->drawText(bottom, Qt::AlignLeft | Qt::AlignVCenter,
                      QFontMetrics(font).elidedText(second, Qt::ElideRight, bottom.width()));
}

// Item delegate memetakan:
//  - list:  listitem_tracks_list.xml / listitem_artists_list.xml /
//           listitem_image_two_textlines.xml (@id/image 64dip + @id/text1 + @id/text2)
//  - grid:  griditem_album.xml (@id/image square + @id/info_backplate 54dip +
//           @id/text1 + @id/text2 + @id/context_menu_touch_area 32dip)
class LibraryItemDelegate : public QStyledItemDelegate
{
public:
    explicit LibraryItemDelegate(bool grid, QObject *parent = nullptr)
        : QStyledItemDelegate(parent), m_grid(grid)
    {
    }

    // PlaylistsAdapter.java:395-400 setIsManageMode() + :189-192 bind per path.
    void setManageMode(bool enabled, const QSet<QString> &checkedPaths)
    {
        m_manageMode = enabled;
        m_checkedPaths = checkedPaths;
    }
    void setShowDuration(bool enabled) { m_showDuration = enabled; }
    void setGridCellSize(const QSize &size) { m_gridCellSize = size; }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const QString path = index.data(LibraryModel::PathRole).toString();
        if (path.startsWith(QStringLiteral("header:"))) {
            return QSize(option.rect.width(), 40 * kDp); // listitem_divider_text.xml
        }
        if (m_grid) {
            // album_grid.xml: lebar item = lebar kolom GridView, bukan 136dip tetap.
            return m_gridCellSize.isValid()
                       ? m_gridCellSize
                       : QSize(kHeaderArt, kHeaderArt + kGridTextPane);
        }
        return QSize(option.rect.width(), kListItemHeight);
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        if (!index.isValid()) {
            return;
        }

        const QString path = index.data(LibraryModel::PathRole).toString();
        const bool isSectionHeader = path.startsWith(QStringLiteral("header:"));

        QStyleOptionViewItem styleOption(option);
        initStyleOption(&styleOption, index);
        styleOption.text.clear();
        styleOption.icon = QIcon();
        styleOption.features &= ~(QStyleOptionViewItem::HasDisplay |
                                  QStyleOptionViewItem::HasDecoration);
        if (isSectionHeader) {
            styleOption.state &= ~QStyle::State_MouseOver;
            styleOption.state &= ~QStyle::State_Selected;
            styleOption.state &= ~QStyle::State_HasFocus;
        }
        // ?selectableItemBackground / selector latar milik tema, bukan warna buatan.
        QApplication::style()->drawControl(QStyle::CE_ItemViewItem, &styleOption,
                                           painter, styleOption.widget);

        const QString title = index.data(LibraryModel::TitleRole).toString();
        QString subtitle = index.data(LibraryModel::ArtistRole).toString();
        const QPixmap art = coverFor(index);
        if (m_showDuration && !m_grid && !isSectionHeader) {
            const qint64 dur = index.data(LibraryModel::DurationRole).toLongLong();
            const QString ds = formatTrackDuration(dur);
            if (!ds.isEmpty()) subtitle = subtitle.isEmpty() ? ds : (subtitle + QStringLiteral(" • ") + ds);
        }

        if (isSectionHeader) {
            painter->save();
            QFont font = option.font;
            font.setPixelSize(sony::kTextBodySp * sony::kPxPerSp);
            font.setBold(false);
            painter->setFont(font);
            painter->setPen(kTextSecondary());
            const QRect textRect = option.rect.adjusted(kListItemStandardPadding, 0, -kListItemStandardPadding, 0);
            painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, title);
            painter->restore();
            return;
        }

        painter->save();
        if (m_grid) {
            const QRect cell = option.rect;
            const QRect cover(cell.left(), cell.top(), cell.width(),
                              qMax(0, cell.height() - kGridTextPane));
            drawCover(painter, cover, art);

            const QRect pane(cell.left(), cover.bottom(), cell.width(), kGridTextPane);
            painter->fillRect(pane, kWindowBackground());
            // griditem_album.xml @id/context_menu_touch_area layout_width=32.0dip.
            const int contextArea = 16 * kDp;
            const QRect text = pane.adjusted(kNarrowPadding, 0,
                                             -(contextArea + kNarrowPadding), 0);
            drawTwoLines(painter, text, title, subtitle, option.font);
            // griditem_album.xml:14-15 context_menu_icon + touch area (alignParentEnd).
            // Desktop: ikon digambar; trigger menu tetap right-click (customContextMenuRequested).
            const QRect iconRect(pane.right() - kNarrowPadding - kIconSmall,
                                 pane.center().y() - kIconSmall / 2,
                                 kIconSmall, kIconSmall);
            if (m_manageMode) {
                const QString path = index.data(LibraryModel::PathRole).toString();
                const bool checked = m_checkedPaths.contains(path);
                const QPixmap raw = AssetManager::pixmap(
                    checked ? QStringLiteral("visible.png") : QStringLiteral("invisible.png"));
                const QPixmap mark = tintedPixmap(raw, checked ? kAccent() : kCheckboxOff());
                if (!mark.isNull())
                    painter->drawPixmap(iconRect, mark.scaled(iconRect.size(),
                                         Qt::KeepAspectRatio, Qt::SmoothTransformation));
            } else {
                const QPixmap more = AssetManager::pixmap(QStringLiteral("ic_more_vertical.png"));
                if (!more.isNull()) {
                    const QPixmap scaled = more.scaled(iconRect.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
                    const QPixmap tinted = tintedPixmap(scaled, sony::activeIconColor()); // ContextMenuIconView: black54 light / white70 dark
                    painter->drawPixmap(iconRect, tinted.isNull() ? scaled : tinted);
                }
            }
            // @id/high_res_indicator (griditem_album.xml) visibility=gone → tidak digambar.
        } else {
            const QRect row = option.rect;
            const QRect image(row.left(), row.top() + (row.height() - kListItemHeight) / 2,
                              kListItemHeight, kListItemHeight);
            drawCover(painter, image, art);

            // listitem_tracks_list.xml/listitem_artists_list.xml: text toStartOf context_menu_icon.
            // context_menu_icon paddingStart=16dp + icon 24dp + paddingEnd=24dp; touch area 64dp.
            const int textLeft = image.right() + kNarrowPadding;
            const int contextAreaWidth = kListItemHeight; // 64dp, matches context_menu_touch_area
            const QRect text(textLeft, row.top(),
                             qMax(0, row.right() - contextAreaWidth - textLeft),
                             row.height());
            drawTwoLines(painter, text, title, subtitle, option.font);

            const QRect icon(row.right() - kContextIconPadding - kIconSmall,
                             row.center().y() - kIconSmall / 2, kIconSmall, kIconSmall);
            if (m_manageMode) {
                // listitem_image_two_textlines_checkbox.xml:11 @id/checkbox,
                // PlaylistsAdapter.java:189-192,303-316. Identitas = path
                // (PlaylistsAdapter.java:338-359).
                const QString path = index.data(LibraryModel::PathRole).toString();
                const bool checked = m_checkedPaths.contains(path);
                const QPixmap raw = AssetManager::pixmap(checked
                    ? QStringLiteral("visible.png") : QStringLiteral("invisible.png"));
                const QPixmap mark = tintedPixmap(
                    raw, checked ? kAccent() : kCheckboxOff());
                if (!mark.isNull()) {
                    painter->drawPixmap(icon, mark.scaled(icon.size(), Qt::KeepAspectRatio,
                                                          Qt::SmoothTransformation));
                }
            } else {
                // @id/context_menu_icon — res/drawable-xhdpi/ic_more_vertical.png.
                const QPixmap more = AssetManager::pixmap(QStringLiteral("ic_more_vertical.png"));
                if (!more.isNull()) {
                    const QPixmap scaled = more.scaled(icon.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
                    const QPixmap tinted = tintedPixmap(scaled, sony::activeIconColor()); // ContextMenuIconView: black54 light / white70 dark
                    painter->drawPixmap(icon, tinted.isNull() ? scaled : tinted);
                }
            }
        }
        painter->restore();
    }

private:
    bool m_grid;
    bool m_manageMode = false;
    bool m_showDuration = false;
    // album_grid.xml: ukuran item mengikuti lebar kolom GridView, bukan 136dip tetap.
    QSize m_gridCellSize;
    QSet<QString> m_checkedPaths;
};

} // namespace

LibraryView::LibraryView(QWidget *parent)
    : QWidget(parent),
      m_pages(nullptr),
      m_listView(nullptr),
      m_gridView(nullptr),
      m_viewToggle(nullptr),
      m_title(nullptr),
      m_subtitle(nullptr),
      m_subtitle2(nullptr),
      m_model(nullptr)
{
    setObjectName(QStringLiteral("LibraryView"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0); // FrameLayout sumber memenuhi viewport.
    root->setSpacing(0);

    // ---- frag_library_image_header.xml ----
    m_header = new QWidget(this);
    m_header->setObjectName(QStringLiteral("libraryImageHeader"));
    auto *headerLayout = new QHBoxLayout(m_header);
    headerLayout->setContentsMargins(kHeaderPadding, 0, kHeaderPadding, 0);
    headerLayout->setSpacing(kNarrowPadding); // @id/details layout_marginStart=8.0dip.

    // 02a: frag_library_image_header.xml HANYA dipakai fragment drill-down
    // (AlbumFragment.java:146, ArtistFragment.java:209, GenreFragment.java:194).
    // LibraryListFragment.java:286-288 memberi getHeaderView() = null pada
    // 5 tab tingkat atas → gambar m_header disembunyikan, objek tetap ada untuk
    // traceability (§5).
    m_headerArt = new QLabel(m_header);
    m_headerArt->setObjectName(QStringLiteral("defaultImage"));
    m_headerArt->setVisible(false);
    m_headerArt->setFixedSize(kHeaderArt, kHeaderArt);
    // res/drawable-nodpi/music_lib_playlist_favourites.jpg (GUI_PART_VERIFICATION.md).
    QPixmap headerArt = AssetManager::pixmap(QStringLiteral("music_lib_playlist_favourites.jpg"));
    if (headerArt.isNull()) {
        // res/drawable-nodpi/album_default.png (@drawable/album_default).
        headerArt = AssetManager::pixmap(QStringLiteral("album_default.png"));
    }
    if (!headerArt.isNull()) {
        m_headerArt->setPixmap(headerArt.scaled(kHeaderArt, kHeaderArt, Qt::KeepAspectRatioByExpanding,
                                        Qt::SmoothTransformation));
    }
    headerLayout->addWidget(m_headerArt, 0, Qt::AlignTop);

    auto *details = new QWidget(m_header);
    details->setObjectName(QStringLiteral("details")); // @id/details.
    // 02a: tinggi 136dip berlaku pada fragment drill-down. Tab atas memakai
    // baris judul ringkas (tiada m_header gambar).
    details->setMinimumHeight(0);
    auto *detailsLayout = new QVBoxLayout(details);
    detailsLayout->setContentsMargins(0, 0, 0, 0);
    detailsLayout->setSpacing(0);

    m_title = new QLabel(details);
    m_title->setObjectName(QStringLiteral("header_title")); // @id/header_title.
    m_title->setText(kLibraryTitle);                        // @string/music_my_library.
    QFont titleFont = m_title->font();
    titleFont.setPixelSize(kHeaderFontSize);                // @dimen/header_view_font_size 20.0sp.
    m_title->setFont(titleFont);
    setTextColor(m_title, kTextPrimary());                    // ?android:textColorPrimary.
    detailsLayout->addWidget(m_title);

    m_subtitle = new QLabel(details);
    m_subtitle->setObjectName(QStringLiteral("subtitle1")); // @id/subtitle1.
    // 02a: hitungan lagu ada di per-baris adapter (ArtistsAdapter.java:92-100),
    // bukan subtitle m_header pada tab tingkat atas.
    m_subtitle->setVisible(false);
    setTextColor(m_subtitle, kTextSecondary());
    detailsLayout->addWidget(m_subtitle);

    m_subtitle2 = new QLabel(details);
    m_subtitle2->setObjectName(QStringLiteral("subtitle2")); // @id/subtitle2.
    m_subtitle2->setVisible(false);                          // visibility=gone pada sumber.
    setTextColor(m_subtitle2, kTextSecondary());             // style library_header_subtitle.
    detailsLayout->addWidget(m_subtitle2);

    // ---- res/menu/mymusic.xml:7 @id/menu_option_change_album_view ----
    // Satu item pengalih tampilan (keputusan C2 legacy BAG-02, ADR-008 BAG-2 library). Judul berganti
    // Show grid / Show list sesuai AlbumsFragment.java:174-175. Tanpa ikon:
    // ic_sort.png pada mymusic.xml:4 adalah item sort_order_option, bukan ini.
    auto *viewToggleLayout = new QHBoxLayout();
    viewToggleLayout->setContentsMargins(0, 0, 0, 0);
    viewToggleLayout->setSpacing(kNarrowPadding);
    m_viewToggle = new QPushButton(details);
    m_viewToggle->setObjectName(QStringLiteral("menu_option_change_album_view"));
    // res/menu/mymusic.xml:5-6 — item masuk/keluar mode kelola playlist.
    // C2: ditampilkan sebagai tombol inline (bukan overflow menu).
    m_manageToggleBtn = new QPushButton(details);
    m_manageToggleBtn->setObjectName(QStringLiteral("menu_option_manage_playlists"));
    m_manageToggleBtn->setText(kManagePlaylists); // strings.xml:624.
    m_manageToggleBtn->setVisible(false);
    viewToggleLayout->addWidget(m_manageToggleBtn);
    m_manageSaveBtn = new QPushButton(details);
    m_manageSaveBtn->setObjectName(QStringLiteral("menu_option_manage_playlists_save"));
    m_manageSaveBtn->setText(kDone); // strings.xml:194.
    m_manageSaveBtn->setVisible(false);
    viewToggleLayout->addWidget(m_manageSaveBtn);
    viewToggleLayout->addWidget(m_viewToggle);
    viewToggleLayout->addStretch(1);
    detailsLayout->addStretch(1);
    detailsLayout->addLayout(viewToggleLayout);
    headerLayout->addWidget(details, 1);
    root->addWidget(m_header);

    // ---- res/layout/listitem_shuffle.xml:2-6 (hanya tab Songs) ----
    // TracksFragment.java:114-118 memasang m_header ini; @string/music_shuffle_all_txt
    // (strings.xml:742) = "Shuffle all".
    m_shuffleHeader = new QPushButton(this);
    m_shuffleHeader->setObjectName(QStringLiteral("listitem_shuffle"));
    m_shuffleHeader->setFlat(true);
    m_shuffleHeader->setAccessibleName(QStringLiteral("Shuffle all"));
    m_shuffleHeader->setFixedHeight(kListItemHeight);
    m_shuffleHeader->setStyleSheet(QStringLiteral("QPushButton { text-align: left; border: 0; background: transparent; }"));
    auto *shuffleLayout = new QHBoxLayout(m_shuffleHeader);
    shuffleLayout->setContentsMargins(kNarrowPadding, 0, kNarrowPadding, 0);
    shuffleLayout->setSpacing(kNarrowPadding);
    auto *shuffleImage = new QLabel(m_shuffleHeader);
    shuffleImage->setObjectName(QStringLiteral("image"));
    const QPixmap shuffleIcon = AssetManager::pixmap(QStringLiteral("music_library_shuffle.png"));
    if (!shuffleIcon.isNull()) {
        const QPixmap scaled = shuffleIcon.scaled(kIconSmall, kIconSmall,
                                                  Qt::KeepAspectRatio, Qt::SmoothTransformation);
        const QPixmap tinted = tintedPixmap(scaled, sony::activeControlNormal()); // listitem_shuffle.xml tint ?colorControlNormal
        shuffleImage->setPixmap(tinted.isNull() ? scaled : tinted);
    }
    shuffleLayout->addWidget(shuffleImage);
    auto *shuffleText = new QLabel(QStringLiteral("Shuffle all"), m_shuffleHeader);
    shuffleText->setObjectName(QStringLiteral("text1"));
    setTextColor(shuffleText, kTextPrimary());
    shuffleLayout->addWidget(shuffleText);
    shuffleLayout->addStretch(1);
    connect(m_shuffleHeader, &QPushButton::clicked, this, &LibraryView::shuffleAllRequested);
    m_shuffleHeader->setVisible(false);
    root->addWidget(m_shuffleHeader);

    // ---- res/layout/listitem_create_playlist.xml:4-5 (hanya tab Playlists) ----
    // PlaylistsFragment.java:472-473 addHeader(getCreateNewPlaylistHeaderView(),
    // !mIsManageMode, -2); klik :483-486 → PlaylistActions.java:91-94.
    // Bukan item menu: ini m_header baris di dalam list.
    m_createPlaylistHeader = new QPushButton(this);
    m_createPlaylistHeader->setObjectName(QStringLiteral("listitem_create_playlist"));
    m_createPlaylistHeader->setAccessibleName(kCreatePlaylist); // AT-SPI/verify.
    m_createPlaylistHeader->setFixedHeight(kListItemHeight);
    auto *createLayout = new QHBoxLayout(m_createPlaylistHeader);
    createLayout->setContentsMargins(kNarrowPadding, 0, kNarrowPadding, 0);
    createLayout->setSpacing(kNarrowPadding);
    auto *createImage = new QLabel(m_createPlaylistHeader);
    createImage->setObjectName(QStringLiteral("image"));
    const QPixmap createIcon = AssetManager::pixmap(QStringLiteral("dialog_add_to.png"));
    if (!createIcon.isNull()) {
        const QPixmap scaled = createIcon.scaled(kIconSmall, kIconSmall,
                                                 Qt::KeepAspectRatio, Qt::SmoothTransformation);
        const QPixmap tinted = tintedPixmap(scaled, sony::activeControlNormal()); // listitem_create_playlist.xml tint ?colorControlNormal
        createImage->setPixmap(tinted.isNull() ? scaled : tinted);
    }
    createLayout->addWidget(createImage);
    auto *createText = new QLabel(kCreatePlaylist, m_createPlaylistHeader);
    createText->setObjectName(QStringLiteral("text1"));
    setTextColor(createText, kTextPrimary());
    createLayout->addWidget(createText);
    createLayout->addStretch(1);
    m_createPlaylistHeader->setVisible(false);
    root->addWidget(m_createPlaylistHeader);

    // ---- res/layout/listitem_no_content.xml:2-4 ----
    // LibraryListFragment.java:105-106 memasang View ini sebagai m_header list;
    // teks dari getNoContentText() (":133-135" → strings.xml:766).
    m_emptyState = new QWidget(this);
    m_emptyState->setObjectName(QStringLiteral("listitem_no_content"));
    auto *emptyLayout = new QVBoxLayout(m_emptyState);
    // listitem_no_content.xml:2-4 paddingStart/End=16dp, text paddingTop=20dp.
    emptyLayout->setContentsMargins(kListItemStandardPadding, kSearchInfoPadding,
                                    kListItemStandardPadding, kListVerticalPadding);
    m_emptyText = new QLabel(m_emptyState);
    m_emptyText->setObjectName(QStringLiteral("text")); // @id/text.
    m_emptyText->setAlignment(Qt::AlignCenter);
    m_emptyText->setWordWrap(true);
    QFont emptyFont = m_emptyText->font();
    emptyFont.setPixelSize(16 * kDp); // TextAppearance.AppCompat.Subhead.
    m_emptyText->setFont(emptyFont);
    setTextColor(m_emptyText, kTextPrimary()); // listitem_no_content.xml TextAppearance.AppCompat.Subhead (default primary)
    // listitem_no_content.xml:4 android:maxLines="2"
    m_emptyText->setMaximumHeight(QFontMetrics(emptyFont).lineSpacing() * 2);
    emptyLayout->addWidget(m_emptyText);
    m_emptyState->setVisible(false);
    root->addWidget(m_emptyState, 1);

    // ---- frag_library_list.xml / album_grid.xml ----
    m_pages = new QStackedWidget(this);

    // griditem_album.xml:2 foreground="?selectableItemBackground" -> controlHighlight family.
    const QString gridSelectorStyle = QStringLiteral(
        "QListView { background: transparent; outline: 0; }"
        "QListView::item { background: transparent; }"
        "QListView::item:hover { background: %1; }"
        "QListView::item:selected { background: %1; }"
        "QListView::item:pressed { background: %1; }")
        .arg(sony::activeControlHighlight().name(QColor::HexArgb));

    // frag_library_list.xml ListView uses theme listChoiceBackgroundIndicator
    // (abc_list_selector_holo_light/dark). ADAPTED to Qt item states using APK 9-patch assets.
    const QString pressedAsset = sony::isDarkTheme()
        ? QStringLiteral("abc_list_pressed_holo_dark.9.png")
        : QStringLiteral("abc_list_pressed_holo_light.9.png");
    const QString focusedAsset = QStringLiteral("abc_list_focused_holo.9.png");
    const QString pressedPath = AssetManager::findDrawable(pressedAsset);
    const QString focusedPath = AssetManager::findDrawable(focusedAsset);
    const auto itemBgRule = [](const QString &state, const QString &path, const QColor &fallback) {
        if (!path.isEmpty()) {
            return QStringLiteral("QListView::item:%1 { border-image: url(%2) 0 0 0 0 stretch stretch; }").arg(state, path);
        }
        return QStringLiteral("QListView::item:%1 { background: %2; }").arg(state, fallback.name(QColor::HexArgb));
    };
    const QColor listPressedFallback = sony::isDarkTheme() ? sony::white30Pct() : sony::activeControlHighlight();
    const QColor listFocusedFallback = sony::activeControlHighlight();
    const QString listSelectorStyle = QStringLiteral(
        "QListView { background: transparent; outline: 0; }"
        "QListView::item { background: transparent; }")
        + itemBgRule(QStringLiteral("hover"), focusedPath, listFocusedFallback)
        + itemBgRule(QStringLiteral("selected"), pressedPath, listPressedFallback)
        + itemBgRule(QStringLiteral("pressed"), pressedPath, listPressedFallback);

    m_listView = new PaddedListView(m_pages);
    m_listView->setObjectName(QStringLiteral("libraryList")); // @id/list frag_library_list.xml.
    m_listDelegate = new LibraryItemDelegate(false, m_listView);
    m_listView->setItemDelegate(m_listDelegate);
    static_cast<PaddedListView *>(m_listView)->setViewportMargins(
        0, kListVerticalPadding, 0, kListVerticalPadding);
    // frag_library_list.xml:4 divider="@null" dividerHeight=2dp => gap transparan.
    m_listView->setSpacing(kDefaultListItemSpacing);
    m_listView->setStyleSheet(listSelectorStyle);

    m_gridView = new PaddedListView(m_pages);
    m_gridView->setObjectName(QStringLiteral("albumGrid")); // @id/list album_grid.xml.
    m_gridView->setViewMode(QListView::IconMode);
    m_gridView->setMovement(QListView::Static);
    m_gridView->setResizeMode(QListView::Adjust);
    m_gridView->setWrapping(true);
    m_gridView->setSpacing(0);
    // GridView item diletakkan di kiri sel grid; sisa horizontalSpacing menjadi gap.
    m_gridView->setItemAlignment(Qt::AlignLeft | Qt::AlignTop);
    static_cast<PaddedListView *>(m_gridView)->setViewportMargins(
        kGridPadding, kGridPadding, kGridPadding, kGridPadding);
    m_gridDelegate = new LibraryItemDelegate(true, m_gridView);
    m_gridView->setItemDelegate(m_gridDelegate);
    m_gridView->viewport()->installEventFilter(this);
    updateGridMetrics();
    m_gridView->setStyleSheet(gridSelectorStyle); // griditem_album.xml foreground=?selectableItemBackground (ADAPTED)

    m_pages->addWidget(m_listView);
    m_pages->addWidget(m_gridView);
    root->addWidget(m_pages, 1);

    // Baris digambar LibraryItemDelegate; placeholder menjaga traceability @id
    // dari frag_library_list.xml / griditem_album.xml / listitem_*_list.xml.
    auto *traceRow = new QWidget(this);
    traceRow->setFixedSize(0, 0);
    traceRow->hide();
    const QString rowIds[] = {
        QStringLiteral("list"), QStringLiteral("item_container"),
        QStringLiteral("info_backplate"), QStringLiteral("text1"), QStringLiteral("text2"),
        QStringLiteral("context_menu_icon"), QStringLiteral("context_menu_container"),
        QStringLiteral("indicator_wrapper"), QStringLiteral("high_res_indicator_spacing")
    };
    for (const QString &rowId : rowIds) {
        auto *trace = new QLabel(traceRow);
        trace->setObjectName(rowId);
    }

    connect(m_viewToggle, &QPushButton::clicked, this, [this]() {
        if (m_pages->currentWidget() == m_listView) {
            showGridMode();
        } else {
            showListMode();
        }
    });
    // PlaylistsFragment.java:476-519 + PlaylistsAdapter.java:291-301 —
    // klik baris pada mode kelola = toggle centang; baris dikenali oleh path.
    const auto togglePlaylistRow = [this](const QModelIndex &index) {
        if (!m_playlistManageMode || !index.isValid() || !m_model) {
            return;
        }
        const QString path = index.data(LibraryModel::PathRole).toString();
        if (path.isEmpty() || path.startsWith(QStringLiteral("header:"))) {
            return;
        }
        if (m_playlistCheckedPaths.contains(path)) {
            m_playlistCheckedPaths.remove(path);
        } else {
            m_playlistCheckedPaths.insert(path);
        }
        updatePlaylistManageUi();
    };
    connect(m_manageToggleBtn, &QPushButton::clicked, this,
            &LibraryView::onManagePlaylistsClicked);
    connect(m_manageSaveBtn, &QPushButton::clicked, this,
            &LibraryView::onManagePlaylistsSaveClicked);
    connect(m_createPlaylistHeader, &QPushButton::clicked, this,
            &LibraryView::createPlaylistRequested);

    const auto activate = [this, togglePlaylistRow](const QModelIndex &index, bool fromDoubleClick) {
        if (!index.isValid()) return;
        const QString pathRole = index.data(LibraryModel::PathRole).toString();
        if (pathRole.startsWith(QStringLiteral("header:"))) return; // APK section header row
        if (m_playlistManageMode) {
            if (!fromDoubleClick) togglePlaylistRow(index);
            return;
        }
        const bool isCategoryDrill = !m_inDetail
            && (m_pageKind == LibraryCategoryModel::Artists
                || m_pageKind == LibraryCategoryModel::Albums
                || m_pageKind == LibraryCategoryModel::Genres
                || m_pageKind == LibraryCategoryModel::Playlists);
        if (isCategoryDrill) {
            if (fromDoubleClick) return; // single click drills down
            auto *cat = qobject_cast<LibraryCategoryModel *>(m_model);
            if (!cat) return;
            const QString key = (m_pageKind == LibraryCategoryModel::Playlists)
                ? cat->data(index, LibraryModel::PathRole).toString()
                : cat->data(index, LibraryModel::TitleRole).toString();
            const QString title = cat->data(index, LibraryModel::TitleRole).toString();
            if (key.isEmpty()) return;
            m_inDetail = true;
            m_detailKey = key;
            cat->setDetailFilter(m_pageKind, key);
            // Drill-down memakai header gambar seperti frag_library_image_header.xml (02f ADAPTED)
            if (m_header) m_header->setVisible(true);
            if (m_title) m_title->setText(title.isEmpty() ? key : title);
            if (m_subtitle) m_subtitle->setText(QString());
            updateHeaderDetails();
            return;
        }
        // APK ArtistFragment: root detail shows All songs + Albums; click opens sub-screen.
        if (m_inDetail && m_pageKind == LibraryCategoryModel::Artists) {
            auto *cat = qobject_cast<LibraryCategoryModel *>(m_model);
            const bool tracksMode = cat && cat->artistDetailShowsTracks();
            if (!tracksMode) {
                if (fromDoubleClick) return;
                const QString p = pathRole;
                if (p == QStringLiteral("action:artist_all_songs")) {
                    if (cat) cat->setArtistTracksDetail(m_detailKey);
                    if (m_title) m_title->setText(QStringLiteral("All songs"));
                    if (m_subtitle) m_subtitle->setText(m_detailKey);
                    updateHeaderDetails();
                    return;
                }
                if (p.startsWith(QStringLiteral("artist_album:"))) {
                    const QString albumName = p.mid(QStringLiteral("artist_album:").size());
                    if (!albumName.isEmpty()) {
                        emit navigateToCategoryDetail(LibraryCategoryModel::Albums, albumName);
                    }
                    return;
                }
                return;
            }
            // tracksMode: fall through to track activation
        }
        if (fromDoubleClick || m_inDetail || m_pageKind == LibraryCategoryModel::Songs) {
            emit trackActivated(index.row());
        }
    };
    connect(m_listView, &QAbstractItemView::clicked, this, [activate](const QModelIndex &idx){ activate(idx,false); });
    connect(m_gridView, &QAbstractItemView::clicked, this, [activate](const QModelIndex &idx){ activate(idx,false); });
    connect(m_listView, &QAbstractItemView::doubleClicked, this, [activate](const QModelIndex &idx){ activate(idx,true); });
    connect(m_gridView, &QAbstractItemView::doubleClicked, this, [activate](const QModelIndex &idx){ activate(idx,true); });

    const auto showCtx = [this](QListView *view, const QPoint &pos) {
        if (m_playlistManageMode) return;
        QModelIndex idx = view->indexAt(pos);
        if (!idx.isValid()) return;
        if (idx.data(LibraryModel::PathRole).toString().startsWith(QStringLiteral("header:"))) return;
        auto *cat = qobject_cast<LibraryCategoryModel *>(m_model);
        QMenu menu(view);
        const bool isCategoryRow = cat && !m_inDetail
            && (m_pageKind == LibraryCategoryModel::Artists
                || m_pageKind == LibraryCategoryModel::Albums
                || m_pageKind == LibraryCategoryModel::Genres
                || m_pageKind == LibraryCategoryModel::Playlists);
        const bool isArtistCategoryRow = cat && !m_inDetail
            && m_pageKind == LibraryCategoryModel::Artists;
        if (isCategoryRow && !isArtistCategoryRow) {
            // APK context menus: Open/View untuk kategori/playlist (non-artist).
            menu.addAction(QStringLiteral("Open"), this, [this, idx]() {
                auto *c = qobject_cast<LibraryCategoryModel *>(m_model);
                if (!c) return;
                const QString key = (m_pageKind == LibraryCategoryModel::Playlists)
                    ? c->data(idx, LibraryModel::PathRole).toString()
                    : c->data(idx, LibraryModel::TitleRole).toString();
                const QString title = c->data(idx, LibraryModel::TitleRole).toString();
                if (key.isEmpty()) return;
                m_inDetail = true; m_detailKey = key;
                c->setDetailFilter(m_pageKind, key);
                if (m_header) m_header->setVisible(true);
                if (m_title) m_title->setText(title.isEmpty() ? key : title);
                updateHeaderDetails();
                updatePlaylistManageUi();
            });
        } else if (!isCategoryRow) {
            menu.addAction(QStringLiteral("Play"), this, [this, idx]() { emit trackActivated(idx.row()); });
        }
        // APK MenuUtils.getArtistMenuBuilder (ArtistsFragment row, z=true):
        // Send + DeleteFromStorage(z) + Enqueue only when in play-queue mode.
        // OpenText set but Open option NOT enabled by builder (setOpenOption not called).
        // Desktop GUI-safe: Share only. Delete/Enqueue deferred (backend/destructive).
        if (isArtistCategoryRow) {
            const QString artistName = idx.data(LibraryModel::TitleRole).toString();
            menu.addAction(QStringLiteral("Share"), this, [artistName]() {
                if (auto *cb = QGuiApplication::clipboard()) cb->setText(artistName);
            });
        }
        // Album category row: GUI-safe Share (name). APK album menu has richer actions; deferred.
        if (isCategoryRow && m_pageKind == LibraryCategoryModel::Albums) {
            const QString albumName = idx.data(LibraryModel::TitleRole).toString();
            menu.addAction(QStringLiteral("Share"), this, [albumName]() {
                if (auto *cb = QGuiApplication::clipboard()) cb->setText(albumName);
            });
        }
        // 02f-slice A1 (APK): Go to artist / Go to album (labels: music_artist_option/music_album_option).
        // options_album_menu.xml menu_option_artist (@string/music_artist_option="Artist")
        // ContextMenuBuilder.setGoToArtist/setGoToAlbum (MenuUtils track/album builders).
        const QString artist = idx.data(LibraryModel::ArtistRole).toString();
        const QString album = idx.data(LibraryModel::AlbumRole).toString();
        const bool isTrackRow = (m_pageKind == LibraryCategoryModel::Songs) || m_inDetail;
        const bool canGoArtist = !artist.isEmpty()
            && !(m_inDetail && m_pageKind == LibraryCategoryModel::Artists && m_detailKey == artist);
        const bool canGoAlbum = isTrackRow && !album.isEmpty()
            && !(m_inDetail && m_pageKind == LibraryCategoryModel::Albums && m_detailKey == album);
        if (canGoArtist) {
            menu.addAction(QStringLiteral("Artist"), this, [this, artist]() {
                emit navigateToCategoryDetail(LibraryCategoryModel::Artists, artist);
            });
        }
        if (canGoAlbum) {
            menu.addAction(QStringLiteral("Album"), this, [this, album]() {
                emit navigateToCategoryDetail(LibraryCategoryModel::Albums, album);
            });
        }
        // 02f-slice A2: options_playlist_menu.xml — Rename/Delete user playlist only.
        // MenuUtils.getPlaylistMenuBuilder: smart/type!=null -> no Delete/Edit/Rename.
        if (m_pageKind == LibraryCategoryModel::Playlists && !m_inDetail) {
            const QString plPath = idx.data(LibraryModel::PathRole).toString();
            const QString plName = idx.data(LibraryModel::TitleRole).toString();
            if (plPath.startsWith(QStringLiteral("user:"))) {
                menu.addAction(QStringLiteral("Rename"), this, [this, plPath, plName]() {
                    emit playlistRenameRequested(plPath, plName);
                });
                menu.addAction(QStringLiteral("Delete"), this, [this, plPath, plName]() {
                    emit playlistDeleteRequested(plPath, plName);
                });
            }
        }
        // Add to playlist (APK: MenuUtils.setAddTo). Minimal desktop: add track path to user playlist.
        if (isTrackRow) {
            const QString trackPath = idx.data(LibraryModel::PathRole).toString();
            if (!trackPath.isEmpty()) {
                QMenu *addMenu = menu.addMenu(QStringLiteral("Add to playlist"));
                QSettings pls(QStringLiteral("SonyMusic"), QStringLiteral("Desktop"));
                const QStringList names = pls.value(QStringLiteral("playlists/user")).toStringList();
                if (names.isEmpty()) {
                    QAction *none = addMenu->addAction(QStringLiteral("(No user playlist)"));
                    none->setEnabled(false);
                } else {
                    for (const QString &name : names) {
                        const QString plPath = QStringLiteral("user:") + name;
                        addMenu->addAction(name, this, [this, plPath, trackPath]() {
                            emit addTrackToPlaylistRequested(plPath, trackPath);
                        });
                    }
                }
            }
        }
        // T-B02-NEW-12 / D-B02-44: music_share_media_option="Share" (ADAPTED desktop).
        // APK share intent -> desktop: salin path ke clipboard.
        // APK: Artist/Album/Playlist(user)/Track punya Share/Send; Genre/Smart/Folder tidak.
        {
            const QString sharePath = idx.data(LibraryModel::PathRole).toString();
            const bool isSmartOrUserPlaylist = (m_pageKind == LibraryCategoryModel::Playlists && !m_inDetail);
            const bool playlistShareOk = isSmartOrUserPlaylist && sharePath.startsWith(QStringLiteral("user:"));
            const bool isCategoryNonTrackRow = !m_inDetail
                && (m_pageKind == LibraryCategoryModel::Artists
                    || m_pageKind == LibraryCategoryModel::Albums
                    || m_pageKind == LibraryCategoryModel::Genres);
            const bool nonPlaylistShareOk = !isSmartOrUserPlaylist
                && !isCategoryNonTrackRow
                && (m_pageKind == LibraryCategoryModel::Songs
                    || m_inDetail); // track rows
            const bool shareAllowed = !sharePath.isEmpty() && (playlistShareOk || nonPlaylistShareOk)
                && m_pageKind != LibraryCategoryModel::Genres;
            if (shareAllowed) {
                menu.addAction(QStringLiteral("Share"), this, [sharePath]() {
                    if (auto *cb = QGuiApplication::clipboard()) cb->setText(sharePath);
                });
            }
        }
        menu.exec(view->viewport()->mapToGlobal(pos));
    };
    m_listView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_gridView->setContextMenuPolicy(Qt::CustomContextMenu);
    // APK: context_menu_touch_area click shows context menu. Desktop: left-click on 3-dots area.
    const auto maybeContextOrActivate = [this, activate, showCtx](QListView *view, const QModelIndex &idx) {
        if (idx.isValid() && !m_playlistManageMode
            && !idx.data(LibraryModel::PathRole).toString().startsWith(QStringLiteral("header:"))) {
            const QPoint pos = view->viewport()->mapFromGlobal(QCursor::pos());
            const QRect vr = view->visualRect(idx);
            // APK context_menu_touch_area: list 64dp (listitem_*), grid 32dp (griditem_album.xml).
            const int iconAreaWidth = (view == m_gridView) ? (16 * kDp) : kListItemHeight;
            const QRect touch(vr.right() - iconAreaWidth, vr.top(), iconAreaWidth, vr.height());
            if (touch.contains(pos)) {
                showCtx(view, pos);
                return;
            }
        }
        activate(idx, false);
    };
    // Replace single-click activation to also handle 3-dots icon click.
    disconnect(m_listView, &QAbstractItemView::clicked, nullptr, nullptr);
    disconnect(m_gridView, &QAbstractItemView::clicked, nullptr, nullptr);
    connect(m_listView, &QAbstractItemView::clicked, this, [maybeContextOrActivate, this](const QModelIndex &idx){
        maybeContextOrActivate(m_listView, idx);
    });
    connect(m_gridView, &QAbstractItemView::clicked, this, [maybeContextOrActivate, this](const QModelIndex &idx){
        maybeContextOrActivate(m_gridView, idx);
    });
    connect(m_listView, &QWidget::customContextMenuRequested, this, [showCtx,this](const QPoint &p){ showCtx(m_listView,p); });
    connect(m_gridView, &QWidget::customContextMenuRequested, this, [showCtx,this](const QPoint &p){ showCtx(m_gridView,p); });

    showListMode();
    updateHeaderDetails();
    updatePlaylistManageUi();
}

void LibraryView::setModel(QAbstractItemModel *model)
{
    if (m_model && m_model != model) {
        disconnect(m_model, nullptr, this, nullptr);
    }
    m_model = model;
    // Setiap halaman memakai model kategorinya sendiri (MyLibraryFragment.java:204-205).
    m_listView->setModel(model);
    m_gridView->setModel(model);

    if (model) {
        connect(model, &QAbstractItemModel::modelReset,
                this, &LibraryView::updateHeaderDetails);
        connect(model, &QAbstractItemModel::rowsInserted,
                this, &LibraryView::updateHeaderDetails);
    }
    updateHeaderDetails();
}

void LibraryView::setPageTitle(const QString &title)
{
    // MyLibraryNavigationMenuItem.java:21 + strings.xml:611 — judul fragment
    // library tetap "My Library"; Page.getPageTitleResId() adalah judul TAB
    // (SlidingTabLayout.java:129), bukan judul m_header.
    setObjectName(QStringLiteral("page_%1").arg(title));
    updatePlaylistManageUi();
}

void LibraryView::setSupportsGrid(bool enabled)
{
    m_supportsGrid = enabled;
    // BAG-2 (ADR-008, legacy BAG-02/02p library): Show list/grid pindah ke overflow toolbar (mymusic.xml:7).
    if (m_viewToggle) m_viewToggle->setVisible(false);
    if (!enabled) {
        showListMode();
    }
}

void LibraryView::setHeaderVisible(bool visible)
{
    if (m_header) {
        m_header->setVisible(visible);
    }
}

void LibraryView::setPageKind(int kind)
{
    m_pageKind = kind;
}

void LibraryView::enterDetail(const QString &key)
{
    if (key.isEmpty()) return;
    auto *cat = qobject_cast<LibraryCategoryModel *>(m_model);
    if (!cat) return;
    m_inDetail = true;
    m_detailKey = key;
    cat->setDetailFilter(m_pageKind, key);
    if (m_header) m_header->setVisible(true);
    if (m_title) m_title->setText(key);
    if (m_subtitle) m_subtitle->setText(QString());
    updateHeaderDetails();
    updatePlaylistManageUi();
}

void LibraryView::backFromDetail()
{
    if (!m_inDetail) return;
    auto *cat = qobject_cast<LibraryCategoryModel *>(m_model);
    // APK: ArtistTracksFragment back -> ArtistFragment (root). Root back -> Artists list.
    if (cat && m_pageKind == LibraryCategoryModel::Artists && cat->artistDetailShowsTracks()) {
        cat->setDetailFilter(LibraryCategoryModel::Artists, m_detailKey);
        if (m_title) m_title->setText(m_detailKey);
        if (m_subtitle) m_subtitle->setText(QString());
        updateHeaderDetails();
        updatePlaylistManageUi();
        return;
    }
    if (cat) cat->clearDetail();
    m_inDetail = false;
    m_detailKey.clear();
    if (m_header) m_header->setVisible(false); // tab pages keep header hidden
    updateHeaderDetails();
    updatePlaylistManageUi();
}

bool LibraryView::gridMode() const
{
    return m_pages->currentWidget() == m_gridView;
}

void LibraryView::setGridMode(bool grid)
{
    if (!m_supportsGrid && grid) {
        return;
    }
    if (grid) {
        showGridMode();
    } else {
        showListMode();
    }
}

void LibraryView::setShuffleHeader(bool enabled)
{
    if (m_shuffleHeader) {
        m_shuffleHeader->setVisible(enabled); // TracksFragment.java:114-118.
    }
}

// ---- BAG-2 (ADR-008, legacy BAG-02 library): mode kelola playlist (PlaylistsFragment.java:199-225,627-660) ----

void LibraryView::setPlaylistManagePage(bool enabled)
{
    m_playlistManagePage = enabled;
    if (!enabled && m_playlistManageMode) {
        // Pindah tab = keluar mode + buang perubahan (:611-617,652-660).
        m_playlistManageMode = false;
        m_playlistCheckedPaths.clear();
    }
    updatePlaylistManageUi();
}

void LibraryView::setPlaylistCheckedPaths(const QSet<QString> &paths)
{
    m_playlistCheckedPaths = paths; // state awal dari is_hidden == 0 (:546-556).
    updatePlaylistManageUi();
}

void LibraryView::resetPlaylistManageChanges()
{
    m_playlistCheckedPaths.clear(); // reloadPlaylistsFragment(false, true).
    updatePlaylistManageUi();
}

void LibraryView::setPlaylistManageMode(bool enabled)
{
    if (!m_playlistManagePage || m_playlistManageMode == enabled) {
        return;
    }
    m_playlistManageMode = enabled;
    // PlaylistsFragment.java:209 — judul toolbar berganti saat mode kelola.
    updatePlaylistManageUi();
}

void LibraryView::onManagePlaylistsClicked()
{
    // PlaylistsFragment.java:627-629 → reloadPlaylistsFragment(true, false).
    setPlaylistManageMode(true);
    emit playlistManageEntered();
}

void LibraryView::onManagePlaylistsSaveClicked()
{
    // PlaylistsFragment.java:630-633 → persistChanges(); reload(false, false).
    // DEFERRED: legacy BAG-09 (pra-ADR-008, backend/data) beku, tidak ada DB/is_hidden; state in-memory saja. TODO: konfirmasi padanan ADR-008.
    emit playlistManageSaved();
    setPlaylistManageMode(false);
}

void LibraryView::triggerEnterPlaylistManage()
{
    onManagePlaylistsClicked();
}

void LibraryView::triggerSavePlaylistManage()
{
    onManagePlaylistsSaveClicked();
}

void LibraryView::updatePlaylistManageUi()
{
    // BAG-2 (ADR-008, legacy BAG-02/02p library): Manage/Done pindah ke toolbar shell (mymusic.xml:5-6,
    // showAsAction never/always). Tombol inline C2 disembunyikan.
    if (m_manageToggleBtn) {
        m_manageToggleBtn->setVisible(false);
    }
    if (m_manageSaveBtn) {
        m_manageSaveBtn->setVisible(false);
    }
    if (m_viewToggle) {
        m_viewToggle->setVisible(false); // mymusic.xml:7 — showAsAction=never, overflow.
    }
    if (m_createPlaylistHeader) {
        // PlaylistsFragment.java:473 — m_header disembunyikan saat mode kelola.
        // Saat detail playlist (screen berbeda di APK), jangan tampilkan header create.
        m_createPlaylistHeader->setVisible(m_playlistManagePage && !m_playlistManageMode && !m_inDetail);
    }
    if (m_title) {
        // D-ADR008-BAG3-02: in detail the header title is the detail key
        // (artist/album name, set by enterDetail()); do not overwrite it here.
        m_title->setText(m_playlistManageMode ? kManagePlaylists
                           : (m_inDetail ? m_detailKey : kLibraryTitle));
    }
    // PlaylistsAdapter.java:189-200 — ganti ikon menu dengan checkbox per baris.
    if (m_listDelegate) {
        static_cast<LibraryItemDelegate *>(m_listDelegate)
            ->setManageMode(m_playlistManageMode, m_playlistCheckedPaths);
        m_listView->viewport()->update();
    }
    if (m_gridDelegate) {
        static_cast<LibraryItemDelegate *>(m_gridDelegate)
            ->setManageMode(m_playlistManageMode && m_playlistManagePage,
                            m_playlistCheckedPaths);
        m_gridView->viewport()->update();
    }
}

void LibraryView::showListMode()
{
    m_pages->setCurrentWidget(m_listView);
    m_viewToggle->setText(kShowGrid);
    emit gridModeChanged(false);
}

void LibraryView::showGridMode()
{
    m_pages->setCurrentWidget(m_gridView);
    m_viewToggle->setText(kShowList);
    emit gridModeChanged(true);
}

void LibraryView::updateGridMetrics()
{
    if (!m_gridView) return;
    // album_grid.xml: paddingStart/paddingEnd=4.0dip (viewport margins), numColumns=2,
    // horizontalSpacing=1.0dip. Qt membungkus item bila 2*gridSize >= viewport, jadi
    // gridWidth harus benar-benar < viewport/numColumns: pakai rumus APK
    // (available - spacing*(n-1)) / n, bukan available / n (yang pas dan tetap wrap).
    const int available = m_gridView->viewport()->width();
    const int gridWidth = qMax(1, (available - (kGridColumns - 1) * kGridHorizontalSpacing) / kGridColumns);
    const int itemWidth = qMax(1, gridWidth - kGridHorizontalSpacing);
    const QSize cell(itemWidth, itemWidth + kGridTextPane);
    m_gridView->setGridSize(QSize(gridWidth, itemWidth + kGridTextPane));
    if (auto *gridDelegate = static_cast<LibraryItemDelegate *>(m_gridDelegate)) {
        gridDelegate->setGridCellSize(cell);
    }
}

bool LibraryView::eventFilter(QObject *watched, QEvent *event)
{
    if (m_gridView && watched == m_gridView->viewport() &&
        (event->type() == QEvent::Resize || event->type() == QEvent::Show)) {
        updateGridMetrics();
    }
    return QWidget::eventFilter(watched, event);
}

void LibraryView::updateHeaderDetails()
{
    const int count = m_model ? m_model->rowCount() : 0;
    // APK: @id/subtitle2 diisi AlbumFragment (jumlah lagu) dan ArtistFragment
    // (jumlah lagu; ArtistFragment.java:214,425-434). Sembunyikan lebih dulu agar
    // tidak ada teks stale saat pindah detail/halaman; cabang Albums/Artists
    // akan menampilkannya kembali bila relevan.
    if (m_subtitle2) {
        m_subtitle2->clear();
        m_subtitle2->setVisible(false);
    }
    // @string/music_library_nbr_of_tracks_txt (@id/subtitle1) /
    // @string/music_your_content_will_appear_here_txt (LibraryListFragment.java:134).
    // strings.xml:604-605 — music_library_nbr_of_tracks_txt / music_library_one_track_txt.
    if (m_inDetail && m_pageKind == LibraryCategoryModel::Artists) {
        auto *cat = qobject_cast<LibraryCategoryModel *>(m_model);
        if (cat && !cat->artistDetailShowsTracks()) {
            // APK ArtistFragment.java:213-214,406-411,425-434: subtitle1 = jumlah album
            // (@string/artistview_album_count / artistview_one_album, strings.xml:50-51),
            // subtitle2 = jumlah lagu (@string/music_library_nbr_of_tracks_txt,
            // strings.xml:604), gone bila 0.
            const int albums = cat->detailAlbumCount();
            const int tracks = cat->detailTrackCount();
            const QString albumsText = (albums == 1) ? QStringLiteral("1 album")
                                                     : QStringLiteral("%1 albums").arg(albums);
            const QString tracksText = (tracks == 1) ? QStringLiteral("1 song")
                                                     : QStringLiteral("%1 songs").arg(tracks);
            if (m_subtitle) {
                m_subtitle->setText(albumsText);
                m_subtitle->setVisible(true);
            }
            if (m_subtitle2 && tracks > 0) {
                m_subtitle2->setText(tracksText);
                m_subtitle2->setVisible(true);
            }
            if (m_headerArt) {
                QPixmap artPx = GeneratedArtwork::generate(m_detailKey, 256);
                if (artPx.isNull()) artPx = AssetManager::pixmap(QStringLiteral("music_list_default_artist.png"));
                if (!artPx.isNull()) m_headerArt->setPixmap(artPx.scaled(kHeaderArt, kHeaderArt, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
                m_headerArt->setVisible(true);
            }
        } else {
            // ArtistTracksFragment / tracks mode: song count.
            if (count <= 0) m_subtitle->setText(kLibraryEmpty);
            else if (count == 1) m_subtitle->setText(QStringLiteral("1 song"));
            else m_subtitle->setText(kTrackCountTemplate.arg(count));
            if (m_subtitle) m_subtitle->setVisible(true);
            if (m_headerArt) {
                QPixmap artPx = GeneratedArtwork::generate(m_detailKey, 256);
                if (artPx.isNull()) artPx = AssetManager::pixmap(QStringLiteral("music_list_default_artist.png"));
                if (!artPx.isNull()) m_headerArt->setPixmap(artPx.scaled(kHeaderArt, kHeaderArt, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
                m_headerArt->setVisible(true);
            }
        }
    } else if (m_inDetail && m_pageKind == LibraryCategoryModel::Albums) {
        // APK AlbumFragment.java:549-567: title album, subtitle1 artist, subtitle2 track count.
        auto *cat = qobject_cast<LibraryCategoryModel *>(m_model);
        QPixmap artPx;
        if (cat && cat->rowCount() > 0) {
            const QVariant dec = cat->index(0,0).data(Qt::DecorationRole);
            if (dec.canConvert<QPixmap>()) artPx = dec.value<QPixmap>();
        }
        if (m_headerArt) {
            if (artPx.isNull()) artPx = AssetManager::pixmap(QStringLiteral("album_default.png"));
            if (!artPx.isNull()) m_headerArt->setPixmap(artPx.scaled(kHeaderArt, kHeaderArt, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
            m_headerArt->setVisible(true);
        }
        // APK AlbumFragment.java:559-572: subtitle1 = artist, subtitle2 = jumlah lagu.
        // StringUtils.java:71-73 mengganti null/"<unknown>" dengan "Unknown artist".
        // Model Qt tidak membedakan null vs empty: empty diperlakukan unknown (ADAPTED).
        const QString artistName = cat ? cat->artistName() : QString();
        const QString artistText = (artistName.isEmpty() || artistName == QStringLiteral("<unknown>"))
                                       ? QStringLiteral("Unknown artist")
                                       : artistName;
        const int detailTrackCount = cat ? cat->detailTrackCount() : 0;
        const QString tracksText = (detailTrackCount == 1) ? QStringLiteral("1 song")
                                                          : QStringLiteral("%1 songs").arg(detailTrackCount);
        if (m_subtitle) {
            m_subtitle->setText(artistText);
            m_subtitle->setVisible(true);
        }
        if (m_subtitle2) {
            m_subtitle2->setText(tracksText);
            m_subtitle2->setVisible(true);
        }
    } else if (m_inDetail && m_pageKind == LibraryCategoryModel::Genres) {
        // APK GenreFragment: header title genre, subtitle track count, default genre art.
        if (m_headerArt) {
            QPixmap artPx = AssetManager::pixmap(QStringLiteral("genre_default.png"));
            if (artPx.isNull()) artPx = AssetManager::pixmap(QStringLiteral("list_genre_icn.png"));
            if (!artPx.isNull()) m_headerArt->setPixmap(artPx.scaled(kHeaderArt, kHeaderArt, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
            m_headerArt->setVisible(true);
        }
        if (m_subtitle) {
            if (count <= 0) m_subtitle->setText(kLibraryEmpty);
            else if (count == 1) m_subtitle->setText(QStringLiteral("1 song"));
            else m_subtitle->setText(kTrackCountTemplate.arg(count));
            m_subtitle->setVisible(true);
        }
    } else {
        if (count <= 0) {
            m_subtitle->setText(kLibraryEmpty);
        } else if (count == 1) {
            m_subtitle->setText(QStringLiteral("1 song"));
        } else {
            m_subtitle->setText(kTrackCountTemplate.arg(count));
        }
        // Top-level tabs: subtitle tetap hidden (02a). Detail lain: tampilkan.
        if (m_subtitle) m_subtitle->setVisible(m_inDetail);
        if (m_headerArt) m_headerArt->setVisible(m_inDetail);
    }
    // APK: AlbumFragment/ArtistTracksFragment adds shuffle header when tracks exist.
    bool showShuffle = false;
    bool showDuration = (m_pageKind == LibraryCategoryModel::Songs);
    if (m_inDetail && count > 0) {
        if (m_pageKind == LibraryCategoryModel::Albums) { showShuffle = true; showDuration = true; }
        if (m_pageKind == LibraryCategoryModel::Genres) { showShuffle = true; showDuration = true; }
        if (m_pageKind == LibraryCategoryModel::Playlists) { showDuration = true; }
        if (m_pageKind == LibraryCategoryModel::Artists) {
            auto *cat = qobject_cast<LibraryCategoryModel *>(m_model);
            showShuffle = cat && cat->artistDetailShowsTracks();
            showDuration = cat && cat->artistDetailShowsTracks();
        }
    }
    if (m_shuffleHeader) m_shuffleHeader->setVisible(showShuffle);
    if (m_listDelegate) static_cast<LibraryItemDelegate *>(m_listDelegate)->setShowDuration(showDuration);

    // 02a: empty state dipindah ke layout listitem_no_content milik list,
    // bukan lagi subtitle m_header (LibraryListFragment.java:105-106,133-135).
    const bool empty = count <= 0;
    if (m_emptyState) {
        m_emptyText->setText(kLibraryEmpty);
        m_emptyState->setVisible(empty);
    }
    if (m_pages) {
        m_pages->setVisible(!empty);
    }
}
