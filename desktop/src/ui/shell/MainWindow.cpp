#include "MainWindow.h"
#include "ToolbarScrollController.h"
#include "LibraryToolbarActionsController.h"
#include "NavigationDrawerController.h"
#include "PlaybackUiCoordinator.h"
#ifdef SONY_MUSIC_HAVE_MPRIS
#include "backend/mpris/MprisController.h"
#endif
#include "assets/AssetManager.h"
#include "backend/playback/PlaybackController.h"
#include "ui/landing/LandingPageView.h"
#include "ui/library/LibraryView.h"
#include "ui/library/FoldersView.h"
#include "ui/library/LibraryPager.h"
#include "ui/miniplayer/MiniPlayer.h"
#include "model/library/LibraryCategoryModel.h"
#include "ui/player/PlayerView.h"
#include "ui/queue/QueueView.h"
#include "ui/search/SearchView.h"
#include "ui/settings/SettingsView.h"
#include "model/library/LibraryModel.h"
#include "ui/common/SonyTheme.h"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QColor>
#include <QCoreApplication>
#include <QDebug>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QIcon>
#include <QImage>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMessageBox>
#include <QModelIndex>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QSize>
#include <QStackedWidget>
#include <QString>
#include <QSystemTrayIcon>
#include <QUrl>
#include <memory>
#include <QStringList>
#include <QTabBar>
#include <QSettings>
#include <QTimer>
#include <QVector>
#include <QVBoxLayout>

namespace {
QIcon loadSonyAppIcon()
{
    // Multi-size app icon dari mipmap Sony nyata (ADR-003/ADR-007). Ukuran
    // diverifikasi: hdpi=72, xhdpi=96, xxhdpi=144, xxxhdpi=192.
    QIcon icon;
    const QString resDir = QStringLiteral(SONY_MUSIC_RES_DIR);
    const struct {
        const char *dir;
        int size;
    } mipmaps[] = {
        {"mipmap-hdpi", 72},
        {"mipmap-xhdpi", 96},
        {"mipmap-xxhdpi", 144},
        {"mipmap-xxxhdpi", 192},
    };
    for (const auto &m : mipmaps) {
        const QString path = resDir + QStringLiteral("/") + QString::fromLatin1(m.dir)
            + QStringLiteral("/music_app_icon.png");
        if (QFile::exists(path)) {
            icon.addFile(path, QSize(m.size, m.size));
        }
    }
    // Pastikan ada pixmap konkret (fallback proven) agar titlebar/KDE selalu punya icon.
    const QPixmap px = AssetManager::pixmap(QStringLiteral("music_app_icon.png"));
    if (!px.isNull()) {
        icon.addPixmap(px);
    }
    if (icon.isNull()) {
        icon = QIcon::fromTheme(QStringLiteral("com.sonyericsson.music"));
    }
    return icon;
}

// ADR-003: 720x1280 px = 360x640 dp @2x, jadi 1 dp = 2 px.
constexpr int kDp = 2;
constexpr int kViewportWidth = 720;
constexpr int kViewportHeight = 1280;

// Dimensi ASLI dari resource Sony.
constexpr int kDrawerWidth = 288 * kDp;             // @dimen/navigation_drawer_width
constexpr int kActionBarSize = 56 * kDp;            // ?actionBarSize -> @dimen/abc_action_bar_default_height_material (app_bar.xml)
constexpr int kLandingTopPaddingDp = 175;            // @dimen/landing_page_top_padding (landing_page_top_padding.xml)
constexpr int kTopPaddingPx = kLandingTopPaddingDp * kDp;  // top_paddingView.getBottom() = 350px
constexpr int kToolbarSnapMs = 300;                  // default ViewPropertyAnimator (ToolbarControl.java:334-343)
constexpr int kHideThreshold = kTopPaddingPx - kActionBarSize;  // getPaddingOffset() <= 0 (238px)
constexpr int kColorizeMs = 400;                     // ToolbarControl.java:25
constexpr int kShadowMs = 600;                       // ShadowLayout.java:15
constexpr int kShadowBlurPx = 8 * kDp;               // @dimen/app_bar_shadow_height = 8dip
constexpr int kShadowOffsetPx = 4 * kDp;             // shadow gradient 8dip, tengah 4dip
constexpr int kToolbarInsetStart = 72 * kDp;        // @dimen/toolbar_content_inset_start (app_bar.xml app:contentInsetStart)
constexpr int kDrawerIconSize = 24 * kDp;           // @dimen/design_navigation_icon_size
constexpr int kDrawerItemHeight = 48 * kDp;         // @dimen/abc_action_button_min_height_material
constexpr int kDrawerItemPadding = 16 * kDp;        // @dimen/design_navigation_item_horizontal_padding
constexpr int kDrawerMargin = 16 * kDp;             // frag_navigation_drawer.xml: layout_marginStart/End=16.0dip
constexpr int kDrawerTopSpacing = 8 * kDp;          // @dimen/navigation_space_between_content_areas (navigation_drawer_top_item.xml)
constexpr int kTabHeight = 48 * kDp;                // @dimen/abc_action_bar_stacked_max_height (tab tinggi)
constexpr int kTabMinWidth = 80 * kDp;              // style Base.Widget.AppCompat.ActionBar.TabView: minWidth=80.0dip — TIDAK dipakai tab SlidingTabLayout (lihat bawah)
constexpr int kTabTextSize = 14 * kDp;              // SlidingTabLayout.java:95 — TextView 14sp (bukan MusicPagerTab 15sp)
constexpr int kDividerHeight = 1 * kDp;             // frag_navigation_drawer.xml: View layout_height=1.0dip (?listDividerColor)

// Warna light-default APK: UIUtils.smali:723-756 memakai
// pref_theme_value_light sebagai default; styles.xml:75-110 memetakan
// ?colorPrimary/?textColorPrimary/?colorAccent ke token light_theme_*.
// Nilai dari sony:: token pusat (sumber: res/values/colors.xml).
inline QString kColorWindow() { return sony::activeWindowBackground().name(QColor::HexArgb); }       // colors.xml:94/42
inline QString kColorPrimary() { return sony::activeMaterialPrimary().name(QColor::HexArgb); }      // colors.xml:102/50
inline QString kTextPrimary() { return sony::activePrimaryText().name(QColor::HexArgb); }           // colors.xml:18/105, 53
inline QString kTextSecondary() { return sony::activeSecondaryText().name(QColor::HexArgb); }       // colors.xml:17/109, 57
inline QString kColorAccent() { return sony::activeMaterialAccent().name(QColor::HexArgb); } // colors.xml:98/46 via ThemeColor.themeSwitch
inline QString kDrawerOverlay() { return sony::activeDrawerOverlay().name(QColor::HexArgb); }       // colors.xml:114/62
inline QString kDrawerSelected() { return sony::activeDrawerSelected().name(QColor::HexArgb); }     // colors.xml:116/64
inline QString kDrawerPressed() { return sony::activeDrawerPressed().name(QColor::HexArgb); }       // colors.xml:115/63
inline QString kTabTextColor() { return sony::activeSecondaryText().name(QColor::HexArgb); }        // SlidingTabLayout.java:51,93,152 -> secondaryText
inline QString kTabTextSelectedColor() { return sony::activePrimaryText().name(QColor::HexArgb); }  // SlidingTabLayout.java:50,160 -> primaryText
inline QString kListDivider() { return sony::activeListDivider().name(QColor::HexArgb); }           // colors.xml:96/44

struct DrawerItem {
    QString label;
    QString icon;           // nama drawable asli di res/ (diambil lewat AssetManager)
    int stackPage = -1;     // indeks QStackedWidget
    int libraryPage = -1;   // indeks tab LibraryPager (-1 = bukan MyLibrary page)
    bool divider = false;
    bool visible = true;
};

// DrawerItemView.java:247-254 setIcon(Drawable, boolean z):
// if (z && UIUtils.isUseDarkTheme(getContext())) DrawableCompat.setTint(icon, -1);
// Light theme default: tidak tint, ikon digambar apa adanya.
static bool isDarkTheme()
{
    const QColor w = qApp ? qApp->palette().color(QPalette::Window) : QColor(Qt::white);
    return w.lightness() < 128;
}

QIcon tintedIcon(const QPixmap &source, const QColor &color)
{
    if (source.isNull()) {
        return QIcon();
    }
    QImage image = source.toImage().convertToFormat(QImage::Format_ARGB32);
    QPainter painter(&image);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(image.rect(), color);
    painter.end();
    return QIcon(QPixmap::fromImage(image));
}
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // ADR-003: viewport mobile tetap, backend desktop native.
    setFixedSize(kViewportWidth, kViewportHeight);
    // @string/music_app_name_txt = "Music"
    setWindowTitle(QStringLiteral("Music"));
    const QIcon appIcon = loadSonyAppIcon();
    if (!appIcon.isNull()) {
        setWindowIcon(appIcon);
    }

    auto *root = new QWidget(this);
    // @id/drawer_layout — com.sonyericsson.music.ui.MusicLayout (res/layout-v21/music.xml).
    root->setObjectName(QStringLiteral("drawer_layout"));
    // APK music.xml root/content tidak punya background; window bg dari theme defaultWindowBackgroundColor.
    root->setStyleSheet(QStringLiteral("#drawer_layout { background: %1; }").arg(kColorWindow()));
    setCentralWidget(root);

    auto *layout = new QVBoxLayout(root);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // ---- app_bar.xml: app_bar_wrap > status_bar_color + toolbar_wrap > music_toolbar ----
    auto *appBar = new QWidget(root);
    appBar->setObjectName(QStringLiteral("app_bar_wrap"));
    m_appBar = appBar;  // BAG-1 (ADR-008, legacy BAG-01 01i landing header) / D-B01-13 overlay
    // Tinggi tetap; hide/show via translationY (ToolbarControl.animateTo).
    appBar->setFixedHeight(kActionBarSize);
    appBar->setAttribute(Qt::WA_StyledBackground, true);
    appBar->setAutoFillBackground(false);
    appBar->setStyleSheet(QStringLiteral(
        "QWidget#app_bar_wrap, QWidget#app_bar_wrap QWidget { background: transparent; border: none; }"
        "QWidget#app_bar_wrap QTabBar#slidingTabLayout { background: %1; border: none; }")
        .arg(kColorPrimary()));

    auto *barLayout = new QVBoxLayout(appBar);
    barLayout->setContentsMargins(0, 0, 0, 0);
    barLayout->setSpacing(0);

    // @id/status_bar_color: View dengan layout_height=0.0dip (app_bar.xml).
    auto *statusBarColor = new QWidget(appBar);
    statusBarColor->setObjectName(QStringLiteral("status_bar_color"));
    statusBarColor->setFixedHeight(0);
    statusBarColor->hide();
    barLayout->addWidget(statusBarColor);

    auto *toolbarWrap = new QWidget(appBar);
    toolbarWrap->setObjectName(QStringLiteral("toolbar_wrap"));
    toolbarWrap->setAttribute(Qt::WA_StyledBackground, true);
    toolbarWrap->setAutoFillBackground(false);
    toolbarWrap->setStyleSheet(QStringLiteral("QWidget#toolbar_wrap { background: transparent; }"));
    auto *toolLayout = new QVBoxLayout(toolbarWrap); // APK app_bar.xml: ReverseDrawingOrderLinearLayout vertical
    toolLayout->setContentsMargins(0, 0, 0, 0);
    toolLayout->setSpacing(0);

    auto *musicToolbar = new QWidget(toolbarWrap);
    musicToolbar->setObjectName(QStringLiteral("music_toolbar"));
    musicToolbar->setFixedHeight(kActionBarSize);
    musicToolbar->setAttribute(Qt::WA_StyledBackground, true);
    musicToolbar->setAutoFillBackground(false);
    musicToolbar->setStyleSheet(QStringLiteral("QWidget#music_toolbar { background: transparent; }"));
    auto *toolbarLayout = new QHBoxLayout(musicToolbar);
    toolbarLayout->setContentsMargins(0, 0, 0, 0);
    toolbarLayout->setSpacing(0);

    auto *menuButton = new QPushButton(musicToolbar);
    menuButton->setObjectName(QStringLiteral("menuButton"));
    menuButton->setFixedSize(kActionBarSize, kActionBarSize);
    menuButton->setFlat(true);
    // BAG-6 (ADR-008, legacy BAG-01b drawer/shell): ActionBarDrawerToggle (NavigationDrawerFragment.java:353) →
    // DrawerArrowDrawable (ActionBarDrawerToggle.java:89) menggambar tiga garis.
    // styles.xml:1148-1158: drawableSize=24dip, barLength=18dip,
    // gapBetweenBars=3dip, thickness=2dip; color=?colorControlNormal →
    // black_87_pct (#de000000). Tidak ada aset PNG hamburger di res/.
    QPixmap menuIcon(kDrawerIconSize, kDrawerIconSize);
    menuIcon.fill(Qt::transparent);
    QPainter iconPainter(&menuIcon);
    iconPainter.setRenderHint(QPainter::Antialiasing, true);
    iconPainter.setPen(QPen(QColor(kTextPrimary()), 2 * kDp, Qt::SolidLine, Qt::FlatCap));
    constexpr int kBarLength = 18 * kDp;
    constexpr int kBarGap = 3 * kDp;
    constexpr int kBarThickness = 2 * kDp;
    const int barX = (kDrawerIconSize - kBarLength) / 2;
    const int stackHeight = 3 * kBarThickness + 2 * kBarGap;
    const int firstY = (kDrawerIconSize - stackHeight) / 2;
    for (int i = 0; i < 3; ++i) {
        const int y = firstY + i * (kBarThickness + kBarGap) + kBarThickness / 2;
        iconPainter.drawLine(barX, y, barX + kBarLength, y);
    }
    iconPainter.end();
    menuButton->setIcon(QIcon(menuIcon));
    menuButton->setIconSize(QSize(kDrawerIconSize, kDrawerIconSize));
    // @string/navigation_drawer_open = "Open navigation menu"
    menuButton->setAccessibleName(QStringLiteral("Open navigation menu"));
    m_menuButton = menuButton;
    m_hamburgerIcon = menuButton->icon();

    // BAG-6 (ADR-008, legacy BAG-01/01a shell toolbar): ToolbarControl.java:175-181 setTitle() — judul toolbar.
    // LandingPageFragment.java:218,271: setTitle(...,0) -> alpha 0 di Home.
    // MyLibraryFragment.java:116 -> "My Library" (strings.xml:611).
    // Izin pengguna 2026-11-30 membuka A-01 untuk posisi judul toolbar.
    m_appBarTitle = new QLabel(musicToolbar);
    m_appBarTitle->setObjectName(QStringLiteral("appBarTitle"));
    // APK ToolbarControl.smali:157-159 setTitle(0x7f100127) => strings.xml:500 music_app_name_txt="Music"
    m_appBarTitle->setText(QStringLiteral("Music"));
    QFont titleFont = m_appBarTitle->font();
    titleFont.setPixelSize(20 * kDp); // action bar title, 20sp (header_view_font_size) — ADAPTED
    m_appBarTitle->setFont(titleFont);
    m_appBarTitle->setStyleSheet(QStringLiteral("QLabel#appBarTitle { color: %1; background: transparent; }")
                                     .arg(kTextPrimary()));
    m_appBarTitle->setVisible(false); // Home: alpha 0 / tidak tampil

    toolbarLayout->addWidget(menuButton);
    // app:contentInsetStart=72dip, tombol navigasi standar=56dip -> sisa 16dip.
    toolbarLayout->addSpacing(kToolbarInsetStart - kActionBarSize);
    toolbarLayout->addWidget(m_appBarTitle, 1);
    toolbarLayout->addStretch(0);

    // @id/menu_option_search (action bar Sony, title @string/menu_search = "Search").
    auto *searchButton = new QPushButton(musicToolbar);
    searchButton->setObjectName(QStringLiteral("menu_option_search"));
    searchButton->setFixedSize(kActionBarSize, kActionBarSize);
    searchButton->setFlat(true);
    const QPixmap searchIcon = AssetManager::pixmap(QStringLiteral("ic_search.png"));
    if (!searchIcon.isNull()) {
        searchButton->setIcon(QIcon(searchIcon));
    }
    searchButton->setIconSize(QSize(kDrawerIconSize, kDrawerIconSize));
    searchButton->setAccessibleName(QStringLiteral("Search"));
    toolbarLayout->addWidget(searchButton);

    // BAG-2 (ADR-008, legacy BAG-02/02p library) + BAG-6 (ADR-008, legacy BAG-01/01a shell toolbar): mymusic.xml (LibraryBaseFragment.java:88-91).
    // Home/LandingPageFragment tidak punya onCreateOptionsMenu -> tombol ini
    // disembunyikan saat bukan halaman Library. Judul Library tetap ADAPTED di
    // header konten (A-01, PART_REPORT_BAG01.md legacy pra-ADR-008:388-393); tidak dipindah ke toolbar.
    m_sortButton = new QPushButton(musicToolbar);
    m_sortButton->setObjectName(QStringLiteral("menu_option_sort_playlists"));
    m_sortButton->setFixedSize(kActionBarSize, kActionBarSize);
    m_sortButton->setFlat(true);
    m_sortButton->setIcon(QIcon(AssetManager::pixmap(QStringLiteral("ic_sort.png"))));
    m_sortButton->setIconSize(QSize(kDrawerIconSize, kDrawerIconSize));
    m_sortButton->setAccessibleName(QStringLiteral("Sort order")); // strings.xml:889
    m_sortButton->setVisible(false);
    toolbarLayout->addWidget(m_sortButton);

    m_manageSaveButton = new QPushButton(musicToolbar);
    m_manageSaveButton->setObjectName(QStringLiteral("menu_option_manage_playlists_save"));
    m_manageSaveButton->setFixedSize(kActionBarSize, kActionBarSize);
    m_manageSaveButton->setFlat(true);
    m_manageSaveButton->setText(QStringLiteral("Done")); // strings.xml:194 gui_done_txt
    m_manageSaveButton->setAccessibleName(QStringLiteral("Done"));
    m_manageSaveButton->setVisible(false);
    toolbarLayout->addWidget(m_manageSaveButton);

    // B05-N15/N15-player: APK player_options.xml:4 menu_option_playqueue ic_queue, showAsAction=always.
    m_playQueueButton = new QPushButton(musicToolbar);
    m_playQueueButton->setObjectName(QStringLiteral("menu_option_playqueue"));
    m_playQueueButton->setFixedSize(kActionBarSize, kActionBarSize);
    m_playQueueButton->setFlat(true);
    m_playQueueButton->setIcon(QIcon(AssetManager::pixmap(QStringLiteral("ic_queue.png"))));
    m_playQueueButton->setIconSize(QSize(kDrawerIconSize, kDrawerIconSize));
    m_playQueueButton->setAccessibleName(QStringLiteral("View play queue")); // strings.xml option_view_play_queue
    m_playQueueButton->setVisible(false);
    toolbarLayout->addWidget(m_playQueueButton);

    m_overflowButton = new QPushButton(musicToolbar);
    m_overflowButton->setObjectName(QStringLiteral("menu_overflow"));
    m_overflowButton->setFixedSize(kActionBarSize, kActionBarSize);
    m_overflowButton->setFlat(true);
    {
        QPixmap overflow = AssetManager::pixmap(QStringLiteral("abc_ic_menu_overflow_material.png"));
        if (overflow.isNull()) {
            // ADAPTED: fallback titik tiga (APK memakai abc_ic_menu_overflow_material.xml).
            overflow = QPixmap(kDrawerIconSize, kDrawerIconSize);
            overflow.fill(Qt::transparent);
            QPainter p(&overflow);
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setBrush(QColor(kTextPrimary()));
            p.setPen(Qt::NoPen);
            const int cx = kDrawerIconSize / 2;
            const int r = 2 * kDp;
            for (int i = -1; i <= 1; ++i) {
                p.drawEllipse(QPoint(cx, kDrawerIconSize / 2 + i * 6 * kDp), r, r);
            }
        }
        m_overflowButton->setIcon(QIcon(overflow));
    }
    m_overflowButton->setIconSize(QSize(kDrawerIconSize, kDrawerIconSize));
    m_overflowButton->setAccessibleName(QStringLiteral("More options"));
    m_overflowButton->setVisible(false);
    toolbarLayout->addWidget(m_overflowButton);

    // MW-D3: library toolbar actions diekstrak ke LibraryToolbarActionsController.

    toolLayout->addWidget(musicToolbar);
    barLayout->addWidget(toolbarWrap);

    // MW-D1: toolbar scroll/colorize didelegasikan ke ToolbarScrollController (Qt adaptation).
    m_toolbarScroll = new ToolbarScrollController(m_appBar, this);

    // ---- sliding_tab_layout.xml: tab strip di bawah app bar ----
    // APK: MyLibraryFragment.setAppBarFooter(slidingTabLayout) -> ToolbarControl.addView to toolbar_wrap (footer).
    auto *tabs = new QTabBar(toolbarWrap);
    tabs->setObjectName(QStringLiteral("slidingTabLayout"));
    m_tabs = tabs;
    tabs->setFixedHeight(kTabHeight);
    tabs->setVisible(false); // hanya PageLibrary; hindari tampil di Home saat init
    tabs->setAutoFillBackground(true);
    {
        QPalette tp = tabs->palette();
        tp.setColor(QPalette::Window, QColor(kColorPrimary()));
        tp.setColor(QPalette::Base, QColor(kColorPrimary()));
        tabs->setPalette(tp);
    }
    // APK tidak punya tombol panah tab: sliding_tab_layout.xml:2-3 hanya
    // SlidingTabLayout; SlidingTabLayout.java:205-214 klik tab → ViewPager,
    // dan pindah halaman lewat swipe ViewPager (MyLibraryFragment.java:58-89).
    // QTabBar::Scroll Left/Right adalah artefak Qt → dimatikan. Navigasi tetap
    // lewat klik tab + TouchGestureFilter::swipe (MainWindow.cpp:720-782).
    tabs->setUsesScrollButtons(false);
    // SlidingTabLayout.java:88-104 membuat TextView programatik: 14sp,
    // padding 16dip, TANPA weight/minWidth. Style ActionBar.TabView
    // (styles.xml:1054-1062 minWidth=80dip/weight=1) tidak dipakai tab ini,
    // sehingga min-width Qt dihapus: lebar mengikuti sizeHint intrinsic.
    tabs->setStyleSheet(QStringLiteral(
        "QTabBar#slidingTabLayout { background: %1; }"
        "QTabBar::tab { height: %2px; padding: 0 %3px; "
        "font-size: %4px; color: %5; background: %1; border: 0; }"
        "QTabBar::tab:selected { color: %7; border-bottom: %8px solid %6; }")
        .arg(kColorPrimary())
        .arg(kTabHeight)
        .arg(kDrawerItemPadding)
        .arg(kTabTextSize)           // SlidingTabLayout.java:95 = 14sp
        .arg(kTabTextColor())          // unselected: ThemeColor.secondaryText()
        .arg(kColorAccent())           // indikator: MyLibraryFragment.java:81-85 ThemeColor.accent()
        .arg(kTabTextSelectedColor())  // selected: ThemeColor.primaryText()
        .arg(3 * kDp));              // SlidingTabStrip.java:26 SELECTED_INDICATOR_THICKNESS_DIPS=3; MyLibraryFragment.java:76 divider=0
    // SlidingTabLayout.java:108-133 — label berasal dari adapter.getPageTitle(i).
    // Page.java:77-79 + strings.xml: tab_header_playlists/artists/albums/tracks/genres.
    // tab_header_folders (strings.xml:897) dipakai drawer
    // (NavigationDrawerFragment.java:241), bukan tab (keputusan C1 legacy BAG-02, ADR-008 BAG-2 library).
    const QStringList tabLabels = LibraryPager::pageTitles();
    for (const QString &label : tabLabels) {
        tabs->addTab(label);
    }

    // ---- music.xml: @id/content_group (RelativeLayout) ----
    auto *contentGroup = new QWidget(root);
    contentGroup->setObjectName(QStringLiteral("content_group"));
    auto *contentLayout = new QVBoxLayout(contentGroup);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);

    // ---- music.xml: @id/content (TouchInterceptLayout) -> QStackedWidget ----
    auto *stack = new QStackedWidget(contentGroup);
    stack->setObjectName(QStringLiteral("content"));
    m_stack = stack;
    // ADR-004 Fase 4: model hasil pemindaian backend dipakai GUI tanpa ubah struktur.
    auto *libraryModel = new LibraryModel(contentGroup);
    // ADR-004 Fase 4: backend nyata memakai model yang sama dengan GUI.
    auto *controller = new PlaybackController(contentGroup);
    controller->setModel(libraryModel);
    // MyLibraryFragment.java:58-72,204-221 — satu pager berisi 5 halaman.
    auto *libraryPager = new LibraryPager(stack);
    libraryPager->setModel(libraryModel);
    m_libraryPager = libraryPager;
    m_searchView = new SearchView(stack);
    m_searchView->setModel(libraryModel);
    connect(m_searchView, &SearchView::trackActivated, this, [this, controller](int sourceRow) {
        if (controller) controller->playIndex(sourceRow);
        openPlayer(); // ADR-008 BAG-5: MusicUtils.openPlayerFragment padanan
    });
    // D-ADR008-BAG3-02: APK SearchFragment.openArtist/openAlbum opens the
    // specific detail (ArtistFragment/AlbumFragment.newInstance), not just
    // the category tab. Empty key keeps the previous tab-only fallback.
    connect(m_searchView, &SearchView::artistActivated, this, [this, libraryPager, tabs](const QString &artist) {
        navigateToPage(PageLibrary); // ADR-008 BAG-2: MyLibraryFragment navigation
        if (!artist.isEmpty()) {
            libraryPager->openCategoryDetail(LibraryCategoryModel::Artists, artist);
        } else {
            libraryPager->setPage(libraryPager->indexOfTitle(QStringLiteral("Artists")));
            if (tabs) tabs->setCurrentIndex(libraryPager->indexOfTitle(QStringLiteral("Artists")));
        }
    });
    connect(m_searchView, &SearchView::albumActivated, this, [this, libraryPager, tabs](const QString &album) {
        navigateToPage(PageLibrary); // ADR-008 BAG-2: MyLibraryFragment navigation
        if (!album.isEmpty()) {
            libraryPager->openCategoryDetail(LibraryCategoryModel::Albums, album);
        } else {
            libraryPager->setPage(libraryPager->indexOfTitle(QStringLiteral("Albums")));
            if (tabs) tabs->setCurrentIndex(libraryPager->indexOfTitle(QStringLiteral("Albums")));
        }
    });
    auto *queueView = new QueueView(stack);
    queueView->setModel(libraryModel);
    // B05-N04: overlap izin - wiring ke controller existing, tidak ubah BAG-9 (ADR-008, legacy BAG-09 backend).
    // APK PlayqueueFragment.java:292-330: same track -> pause/play; else -> setPlayQueuePosition/play.
    connect(queueView, &QueueView::trackActivated, this, [controller](int row) {
        if (!controller) return;
        if (controller->currentIndex() == row) {
            controller->togglePlayback();
        } else {
            controller->playIndex(row);
        }
    });
    // D-ADR008-BAG4-02 (partial): Go to artist/album from the queue row menu
    // opens the specific detail, same handlers as Search activation above.
    connect(queueView, &QueueView::artistActivated, this, [this, libraryPager, tabs](const QString &artist) {
        navigateToPage(PageLibrary); // ADR-008 BAG-2: MyLibraryFragment navigation
        if (!artist.isEmpty()) {
            libraryPager->openCategoryDetail(LibraryCategoryModel::Artists, artist);
        } else {
            libraryPager->setPage(libraryPager->indexOfTitle(QStringLiteral("Artists")));
            if (tabs) tabs->setCurrentIndex(libraryPager->indexOfTitle(QStringLiteral("Artists")));
        }
    });
    connect(queueView, &QueueView::albumActivated, this, [this, libraryPager, tabs](const QString &album) {
        navigateToPage(PageLibrary); // ADR-008 BAG-2: MyLibraryFragment navigation
        if (!album.isEmpty()) {
            libraryPager->openCategoryDetail(LibraryCategoryModel::Albums, album);
        } else {
            libraryPager->setPage(libraryPager->indexOfTitle(QStringLiteral("Albums")));
            if (tabs) tabs->setCurrentIndex(libraryPager->indexOfTitle(QStringLiteral("Albums")));
        }
    });
    // A06/B05-N02: receiver orphan diperbaiki dengan stub jujur (BAG-9 ADR-008, legacy BAG-09 backend/ADR-004 BLOCKED).
    // Tidak ada save backend/persist; jangan klaim save.
    connect(queueView, &QueueView::saveQueueRequested, this, [this]() {
        QMessageBox::information(this,
                                 QStringLiteral("Play queue"),
                                 QStringLiteral("Save play queue is not implemented yet (BLOCKED: ADR-004; legacy BAG-09, ADR-008 BAG-9)."));
    });
    auto *playerView = new PlayerView(stack);

    auto *homeView = new LandingPageView(stack);
    homeView->setModel(libraryModel);           // BAG-1 ↔ BAG-9 (ADR-008; legacy BAG-06 ↔ BAG-09): baca model, tanpa edit backend
    stack->addWidget(homeView);                 // 0
    stack->addWidget(libraryPager);              // 1
    stack->addWidget(m_searchView);              // 2
    stack->addWidget(queueView);                 // 3
    stack->addWidget(playerView);                // 4
    auto *settingsView = new SettingsView(stack);
    stack->addWidget(settingsView);              // 5
    auto *foldersView = new FoldersView(stack);
    foldersView->setModel(libraryModel);
    m_foldersView = foldersView;
    stack->addWidget(foldersView);               // 6
    connect(foldersView, &FoldersView::trackActivated, this, [controller](int sourceRow) {
        if (controller && sourceRow >= 0) controller->playIndex(sourceRow);
    });
    connect(foldersView, &FoldersView::folderActivated, this, [this, foldersView]() {
        updateLibraryToolbarActions();
        if (foldersView->inFolderDetail() && m_appBarTitle)
            m_appBarTitle->setText(foldersView->currentFolderName());
    });
    connect(settingsView, &SettingsView::rescanRequested, this, [libraryModel]() {
        if (libraryModel) libraryModel->scan({});
    });

    // BAG-1 (ADR-008, legacy BAG-01 01i landing scroll) / MW-D1: hubungkan scroll landing ke ToolbarScrollController.
    // LandingPageFragment.java:337-338,792-794 + ToolbarControl.java:334-343.
    if (m_toolbarScroll) {
        connect(homeView, &LandingPageView::landingPageScrolled,
                m_toolbarScroll, &ToolbarScrollController::handleLandingScroll);
        connect(homeView, &LandingPageView::landingScrollIdle,
                m_toolbarScroll, &ToolbarScrollController::handleLandingScrollIdle);
        connect(stack, &QStackedWidget::currentChanged,
                m_toolbarScroll, &ToolbarScrollController::syncForStackPage);
    }

    // ---- music.xml: nav_bar_spacer > MiniplayerWrap > mini_player_fragment ----
    auto *navBarSpacer = new QWidget(contentGroup);
    navBarSpacer->setObjectName(QStringLiteral("nav_bar_spacer"));
    auto *spacerLayout = new QVBoxLayout(navBarSpacer);
    spacerLayout->setContentsMargins(0, 0, 0, 0);
    spacerLayout->setSpacing(0);

    auto *miniWrap = new QWidget(navBarSpacer);
    miniWrap->setObjectName(QStringLiteral("miniplayer_wrap"));
    auto *miniWrapLayout = new QVBoxLayout(miniWrap);
    miniWrapLayout->setContentsMargins(0, 0, 0, 0);
    miniWrapLayout->setSpacing(0);

    auto *miniFragment = new QWidget(miniWrap);
    miniFragment->setObjectName(QStringLiteral("mini_player_fragment"));
    auto *miniFragmentLayout = new QVBoxLayout(miniFragment);
    miniFragmentLayout->setContentsMargins(0, 0, 0, 0);
    miniFragmentLayout->setSpacing(0);
    auto *miniPlayer = new MiniPlayer(miniFragment);
    miniFragmentLayout->addWidget(miniPlayer);
    miniWrapLayout->addWidget(miniFragment);
    spacerLayout->addWidget(miniWrap);

    // @id/nav_bar_shade: FrameLayout 0x0 dengan background=@drawable/bg_navbar.
    auto *navShade = new QWidget(contentGroup);
    navShade->setObjectName(QStringLiteral("nav_bar_shade"));
    navShade->setFixedSize(0, 0);
    navShade->hide();

    // @id/content_full_screen: FrameLayout fill_parent (overlay, tidak dipakai fase GUI).
    auto *fullScreen = new QWidget(contentGroup);
    fullScreen->setObjectName(QStringLiteral("content_full_screen"));
    fullScreen->setGeometry(0, 0, kViewportWidth, kViewportHeight);
    fullScreen->hide();

    // @id/version_overlay: VerticalTextView 8.0sp merah, visibility=gone,
    // tanpa android:text di res/layout-v21/music.xml:14 — teks sengaja kosong.
    // Warna merah APK tidak punya token colors.xml; overlay disembunyikan (gone).
    auto *versionOverlay = new QLabel(contentGroup);
    versionOverlay->setObjectName(QStringLiteral("version_overlay"));
    versionOverlay->setStyleSheet(QStringLiteral(
        "QLabel#version_overlay { font-size: %1px; }").arg(8 * kDp));
    versionOverlay->hide();

    // D-B01-13: app_bar_wrap adalah overlay (music.xml v21: include setelah
    // content_full_screen). Toolbar hide/show memakai translationY, bukan
    // maximumHeight, agar konten tidak reflow.
    auto *appBarPlaceholder = new QWidget(contentGroup);
    appBarPlaceholder->setObjectName(QStringLiteral("app_bar_placeholder"));
    appBarPlaceholder->setFixedHeight(kActionBarSize);
    appBarPlaceholder->setAttribute(Qt::WA_StyledBackground, true);
    appBarPlaceholder->setAutoFillBackground(false);
    appBarPlaceholder->setStyleSheet(QStringLiteral("background: transparent;"));
    m_appBarPlaceholder = appBarPlaceholder;
    contentLayout->addWidget(appBarPlaceholder);

    toolLayout->addWidget(tabs); // APK: ToolbarControl.setAppBarFooter() -> toolbar_wrap child 1
    contentLayout->addWidget(stack, 1);
    contentLayout->addWidget(navBarSpacer);
    // D-B03-08 (CRITICAL, bukti kode APK, AGENTS §23): PlayerFragment.java:264/313
    // updateMiniPlayerVisibility(false) saat full player aktif, (true) saat destroy.
    // MusicFragmentManager.java:152-160: show=true => removeCallbacks+VISIBLE immediate;
    // show=false => postDelayed(mHideMiniPlayerRunnable, 500ms) lalu GONE.
    // Desktop adaptation: Settings (page 5) menyembunyikan mini player karena APK
    // SettingsActivity.java adalah Activity terpisah (AndroidManifest.xml), bukan
    // fragment di MusicActivity yang menampung MiniPlayerFragment.
    auto *hideMiniPlayerTimer = new QTimer(navBarSpacer);
    hideMiniPlayerTimer->setSingleShot(true);
    hideMiniPlayerTimer->setInterval(500);
    QObject::connect(hideMiniPlayerTimer, &QTimer::timeout, navBarSpacer,
                     [navBarSpacer, stack]() {
        if (stack->currentIndex() == PagePlayer) navBarSpacer->setVisible(false);
    });
    QObject::connect(stack, &QStackedWidget::currentChanged, navBarSpacer,
                     [navBarSpacer, hideMiniPlayerTimer, lastPage = stack->currentIndex()](int index) mutable {
        const int prev = lastPage;
        lastPage = index;
        if (index == PagePlayer) {
            // APK PlayerFragment.onCreateView -> updateMiniPlayerVisibility(false):
            // removeCallbacks + postDelayed(hide, 500)
            hideMiniPlayerTimer->stop();
            hideMiniPlayerTimer->start();
        } else if (prev == PagePlayer) {
            // APK PlayerFragment.onDestroyView -> updateMiniPlayerVisibility(true):
            // removeCallbacks + visible immediately.
            hideMiniPlayerTimer->stop();
            navBarSpacer->setVisible(index != 5);
        } else if (index == 5) {
            // Desktop adaptation (Settings Activity terpisah di APK): hide immediately.
            hideMiniPlayerTimer->stop();
            navBarSpacer->setVisible(false);
        } else {
            hideMiniPlayerTimer->stop();
            navBarSpacer->setVisible(true);
        }
    });
    const int initialPage = stack->currentIndex();
    if (initialPage == PagePlayer) {
        // Padanan PlayerFragment aktif saat start.
        hideMiniPlayerTimer->start();
    } else {
        navBarSpacer->setVisible(initialPage != 5);
    }
    layout->addWidget(contentGroup);

    // Overlay: appBar di atas content, tidak ikut layout flow.
    appBar->setParent(contentGroup);
    appBar->setGeometry(0, 0, kViewportWidth, kActionBarSize);
    appBar->raise();

    // ---- MW-D2: navigation drawer diekstrak ke NavigationDrawerController ----
    auto *navDrawer = new NavigationDrawerController(root, menuButton, stack, tabs, libraryPager, this,
        [this](int pageIndex) { navigateToPage(pageIndex); });
    m_navDrawer = navDrawer;
    m_drawer = navDrawer->drawer();

    // SlidingTabLayout.java:205-216 — klik tab → ViewPager.setCurrentItem(i).
    QObject::connect(tabs, &QTabBar::tabBarClicked, stack,
                     [this, libraryPager](int index) {
        navigateToPage(PageLibrary); // ADR-008 BAG-2: LibraryView
        libraryPager->setPage(index);
    });
    // ADR-006: swipe tab juga mengarah ke page yang dipilih.
    QObject::connect(tabs, &QTabBar::currentChanged, stack,
                     [this, libraryPager](int index) {
        navigateToPage(PageLibrary);
        libraryPager->setPage(index);
    });
    // MyLibraryFragment.java:99-114 — perubahan page sinkron dengan tab strip.
    QObject::connect(libraryPager, &LibraryPager::pageChanged, tabs,
                     [tabs](int index) {
        if (tabs->currentIndex() != index) {
            tabs->setCurrentIndex(index);
        }
    });

    // MW-D3: library toolbar actions controller (state tetap di LibraryPager).
    m_libraryToolbar = new LibraryToolbarActionsController(this);
    m_libraryToolbar->setWidgets({
        m_stack, m_libraryPager, m_appBarTitle,
        findChild<QPushButton *>(QStringLiteral("menu_option_search")),
        m_sortButton, m_manageSaveButton, m_playQueueButton, m_overflowButton,
        this,
        false // launchPlayerByContentUri: no Qt runtime detection yet (APK MusicActivity.isLaunchPlayerByContentURI)
    });
    m_libraryToolbar->setupConnections();

    // legacy BAG-01d (pra-ADR-008, shell/library tabs; TODO: konfirmasi padanan ADR-008 BAG-6/BAG-2): sliding_tab_layout.xml di-inflate hanya oleh
    // MyLibraryFragment.java:72 dan StorePagerFragment.java:54.
    // LandingPageFragment (Home) tidak memuat SlidingTabLayout → tab tidak
    // boleh tampil di Home. Sembunyikan kecuali Library (stack index 1).
    // Routing swipe/back (legacy BAG-01e, pra-ADR-008; TODO: konfirmasi padanan ADR-008 BAG-6 shell) sengaja tidak diubah.
    m_searchToolbarHost.setWidgets({
        findChild<QWidget *>(QStringLiteral("music_toolbar")),
        findChild<QPushButton *>(QStringLiteral("menu_option_search")),
        m_appBarTitle, m_sortButton, m_overflowButton, m_manageSaveButton, m_searchView,
        [this]() { updateLibraryToolbarActions(); }
    });
    const auto syncTabsForPage = [tabs, this](int page) {
        const bool libraryActive = (page == PageLibrary);
        tabs->setVisible(libraryActive); // APK: setAppBarFooter add/remove on MyLibrary
        if (m_appBar) m_appBar->setFixedHeight(libraryActive ? (kActionBarSize + kTabHeight) : kActionBarSize);
        m_searchToolbarHost.setExpanded(page == PageSearch);
        // D-ADR008-BAG3-05: APK SearchFragment.java:551-553 drawer indicator
        // BACK while search is shown + closeAndLockDrawer on expand (:319).
        // The menu button becomes Back (click handled below) and the drawer
        // stays locked; leaving Search restores hamburger/manage Close icon.
        {
            const bool searchActive = (page == PageSearch);
            const bool managing = m_libraryPager && m_libraryPager->playlistManageMode();
            if (m_navDrawer) m_navDrawer->setDrawerLocked(searchActive || managing);
            if (m_menuButton) {
                if (searchActive) {
                    const QPixmap backPx = AssetManager::pixmap(QStringLiteral("ic_arrow_back.png"));
                    if (!backPx.isNull()) m_menuButton->setIcon(QIcon(backPx));
                    m_menuButton->setAccessibleName(QStringLiteral("Back"));
                } else if (managing) {
                    const QPixmap closePx = AssetManager::pixmap(QStringLiteral("ic_close.png"));
                    if (!closePx.isNull()) m_menuButton->setIcon(QIcon(closePx));
                    m_menuButton->setAccessibleName(QStringLiteral("Close"));
                } else {
                    m_menuButton->setIcon(m_hamburgerIcon);
                    m_menuButton->setAccessibleName(QStringLiteral("Open navigation menu"));
                }
            }
        }
        // D-B03-20-rev layout fix: Full Player full screen di bawah appBar overlay transparan.
        // Placeholder disembunyikan pada page==4 agar stack/art bisa naik ke top (APK PlayerView full screen).
        // D-B06/HOME overlay (2026-12-03, izin eksplisit): Home/page==0 juga full-screen di bawah
        // appBar overlay agar hero landing (header_img/top_padding 175dp) tampil di bawah toolbar
        // transparan, sesuai music.xml (app_bar overlay) + frag_landing_page.xml. Halaman lain tetap
        // pakai placeholder (no reflow) sampai diaudit per halaman.
        const bool playerActive = (page == PagePlayer);
        const bool homeOverlay = (page == PageLanding);
        const bool hidePlaceholder = playerActive || homeOverlay;
        if (m_appBar) m_appBar->setVisible(true);
        if (m_appBarPlaceholder) {
            m_appBarPlaceholder->setVisible(!hidePlaceholder);
            m_appBarPlaceholder->setFixedHeight(hidePlaceholder ? 0 : (libraryActive ? (kActionBarSize + kTabHeight) : kActionBarSize));
        }

        if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
            auto dumpW = [](const char *name, QWidget *w) {
                if (!w) { qDebug().noquote() << QStringLiteral("DBG_%1=null").arg(QLatin1String(name)); return; }
                qDebug().noquote() << QStringLiteral("DBG_%1 vis=%2 h=%3 minH=%4 maxH=%5 geo=%6,%7,%8,%9 bg=%10")
                    .arg(QLatin1String(name))
                    .arg(w->isVisible())
                    .arg(w->height()).arg(w->minimumHeight()).arg(w->maximumHeight())
                    .arg(w->geometry().x()).arg(w->geometry().y()).arg(w->geometry().width()).arg(w->geometry().height())
                    .arg(w->styleSheet().left(60));
            };
            qDebug().noquote() << QStringLiteral("DBG_PAGE=%1 playerActive=%2").arg(page).arg(playerActive);
            dumpW("appBarPlaceholder", m_appBarPlaceholder);
            dumpW("appBar", m_appBar);
            dumpW("tabs", m_tabs);
            dumpW("stack", m_stack);
            QWidget *player = m_stack ? m_stack->widget(4) : nullptr;
            dumpW("playerView", player);
        }

        // Tint toolbar icons for player (MusicWhiteControlsTheme / Dark.ActionBar over art).
        // Guard: hindari repaint ikon berulang yang bisa memicu ghosting.
        if (m_toolbarPlayerTintActive != playerActive) {
            m_toolbarPlayerTintActive = playerActive;
            // APK player controls use light/white foreground over dark player (MusicWhiteControlsTheme / Dark.ActionBar overlay).
            const QColor iconColor = playerActive ? sony::white100() : QColor(kTextPrimary());
            auto tintPixmap = [](const QPixmap &src, const QColor &color) {
                if (src.isNull()) return src;
                QPixmap out(src.size());
                out.fill(Qt::transparent);
                QPainter p(&out);
                p.drawPixmap(0, 0, src);
                p.setCompositionMode(QPainter::CompositionMode_SourceIn);
                p.fillRect(out.rect(), color);
                p.end();
                return out;
            };
            if (m_menuButton) {
                QPixmap menuIcon(kDrawerIconSize, kDrawerIconSize);
                menuIcon.fill(Qt::transparent);
                QPainter iconPainter(&menuIcon);
                iconPainter.setRenderHint(QPainter::Antialiasing, true);
                iconPainter.setPen(QPen(iconColor, 2 * kDp, Qt::SolidLine, Qt::FlatCap));
                constexpr int kBarLength = 18 * kDp;
                constexpr int kBarGap = 3 * kDp;
                constexpr int kBarThickness = 2 * kDp;
                const int barX = (kDrawerIconSize - kBarLength) / 2;
                const int stackHeight = 3 * kBarThickness + 2 * kBarGap;
                const int firstY = (kDrawerIconSize - stackHeight) / 2;
                for (int i = 0; i < 3; ++i) {
                    const int y = firstY + i * (kBarThickness + kBarGap) + kBarThickness / 2;
                    iconPainter.drawLine(barX, y, barX + kBarLength, y);
                }
                iconPainter.end();
                m_menuButton->setIcon(QIcon(menuIcon));
            }
            auto setBtnIcon = [&](QPushButton *btn, const QString &asset, bool drawOverflowFallback = false) {
                if (!btn) return;
                QPixmap px = AssetManager::pixmap(asset);
                if (px.isNull() && drawOverflowFallback) {
                    px = QPixmap(kDrawerIconSize, kDrawerIconSize);
                    px.fill(Qt::transparent);
                    QPainter p(&px);
                    p.setRenderHint(QPainter::Antialiasing, true);
                    p.setBrush(iconColor);
                    p.setPen(Qt::NoPen);
                    const int cx = kDrawerIconSize / 2;
                    const int r = 2 * kDp;
                    for (int i = -1; i <= 1; ++i) p.drawEllipse(QPoint(cx, kDrawerIconSize / 2 + i * 6 * kDp), r, r);
                }
                if (!px.isNull()) btn->setIcon(QIcon(tintPixmap(px, iconColor)));
            };
            setBtnIcon(findChild<QPushButton *>(QStringLiteral("menu_option_search")), QStringLiteral("ic_search.png"));
            setBtnIcon(m_sortButton, QStringLiteral("ic_sort.png"));
            setBtnIcon(m_playQueueButton, QStringLiteral("ic_queue.png"));
            setBtnIcon(m_overflowButton, QStringLiteral("abc_ic_menu_overflow_material.png"), true);
            if (m_appBarTitle) m_appBarTitle->setStyleSheet(QStringLiteral("QLabel#appBarTitle { color: %1; background: transparent; }").arg(iconColor.name(QColor::HexArgb)));
        }

        updateLibraryToolbarActions();
    };
    QObject::connect(stack, &QStackedWidget::currentChanged, root, syncTabsForPage);
    QObject::connect(stack, &QStackedWidget::currentChanged, root, [this]() {
        updateLibraryToolbarActions();
        if (m_stack && m_stack->currentIndex() == PageFolders && m_foldersView && m_foldersView->inFolderDetail() && m_appBarTitle)
            m_appBarTitle->setText(m_foldersView->currentFolderName());
    });
    syncTabsForPage(stack->currentIndex());
    updateLibraryToolbarActions();
    // D-ADR008-BAG3-05: while Search is active the menu button is Back
    // (APK SearchFragment.java:402-404 home collapses the search action view
    // -> closeFragment pops "search_result"). Drawer toggle is locked in
    // this state (syncTabsForPage), so this handler effectively owns it.
    QObject::connect(m_menuButton, &QPushButton::clicked, this, [this]() {
        if (m_stack && m_stack->currentIndex() == PageSearch) navigateBack();
    });

    QObject::connect(libraryPager, &LibraryPager::pageChanged, this,
                     [this](int) { updateLibraryToolbarActions(); });
    QObject::connect(libraryPager, &LibraryPager::manageModeChanged, this,
                     [this](bool managing) {
        updateLibraryToolbarActions();
        // 02m: PlaylistsFragment.java:2472,2509 closeAndLockDrawer/unlockDrawer;
        // DrawerIndicator.CLOSE (ic_close.png) + nav click exits manage mode.
        if (m_navDrawer) m_navDrawer->setDrawerLocked(managing || (m_stack && m_stack->currentIndex() == PageSearch)); // D-ADR008-BAG3-05: stay locked while Search active
        if (m_menuButton) {
            if (managing) {
                const QPixmap closePx = AssetManager::pixmap(QStringLiteral("ic_close.png"));
                if (!closePx.isNull()) m_menuButton->setIcon(QIcon(closePx));
                m_menuButton->setAccessibleName(QStringLiteral("Close"));
                QObject::disconnect(m_manageCloseConnection);
                m_manageCloseConnection = QObject::connect(m_menuButton, &QPushButton::clicked, this, [this]() {
                    if (m_libraryPager) m_libraryPager->cancelPlaylistManageMode();
                });
            } else {
                m_menuButton->setIcon(m_hamburgerIcon);
                m_menuButton->setAccessibleName(QStringLiteral("Open navigation menu"));
                QObject::disconnect(m_manageCloseConnection);
            }
        }
    });
    QObject::connect(libraryPager, &LibraryPager::gridModeChanged, this,
                     [this](bool) { updateLibraryToolbarActions(); });

    QObject::connect(miniPlayer, &MiniPlayer::openPlayerRequested, this, [this]() {
        openPlayer(); // ADR-008 BAG-5: MiniPlayer -> PlayerFragment (full screen container)
    });

    QObject::connect(musicToolbar->findChild<QPushButton *>(
                         QStringLiteral("menu_option_search")),
                     &QPushButton::clicked, this, [this]() {
        openSearch(); // ADR-008 BAG-3: SearchFragment open path
    });
    if (m_playQueueButton) {
        QObject::connect(m_playQueueButton, &QPushButton::clicked, this, [this]() {
            openPlayQueue(); // ADR-008 BAG-4: Playqueue/Queue UI
        });
    }
    // BAG-1 (ADR-008, legacy BAG-06 landing) @id/open_button / category_title_wrap → Play queue (BAG-4 ADR-008, legacy BAG-05 playqueue).
    QObject::connect(homeView, &LandingPageView::openPlayQueueRequested, this,
                     [this]() { openPlayQueue(); });


    // ---- MW-D4: Playback UI wiring diekstrak ke PlaybackUiCoordinator ----
    m_playbackUi = new PlaybackUiCoordinator(this);
    m_playbackUi->setup({controller, miniPlayer, playerView, homeView, queueView, libraryModel, libraryPager, stack});

#ifdef SONY_MUSIC_HAVE_MPRIS
    // Desktop adaptation (MPRIS server milik app) — bukan parity APK Sony.
    // Service MPRIS milik app agar hilang saat app ditutup; backend playback tetap Audacious/audtool.
    m_mprisController = new MprisController(this);
    m_mprisController->setIdentity(QStringLiteral("Sony Music"));
    m_mprisController->setDesktopEntry(QStringLiteral("com.sonyericsson.music"));

    m_mprisPositionMs = 0;
    m_mprisDurationMs = 0;

    QObject::connect(controller, &PlaybackController::trackChanged, this,
                     [this, libraryModel](int index, const QString &title, const QString &artist,
                            const QString &album, const QString &path) {
        if (!m_mprisController) return;
        m_mprisDurationMs = 0;
        m_mprisPositionMs = 0;
        // Step 3 (ADAPTED): kirim art path nyata ke MPRIS sebagai file:// URL.
        // Fallback default album art ditangani MprisController saat artUrl kosong
        // (musicplayer_library_default_album, NotificationCreatorFromL.java:187).
        QString artUrl;
        if (libraryModel && index >= 0 && index < libraryModel->rowCount()) {
            const QString artPath =
                libraryModel->data(libraryModel->index(index, 0), LibraryModel::ArtPathRole).toString();
            if (!artPath.isEmpty() && QFileInfo::exists(artPath))
                artUrl = QUrl::fromLocalFile(QFileInfo(artPath).absoluteFilePath()).toString();
        }
        m_mprisController->updateTrack(title, artist, album, path, m_mprisDurationMs, artUrl);
        m_mprisController->updatePosition(m_mprisPositionMs);
        m_mprisController->updateCanPlay(!path.isEmpty() || !title.isEmpty());
    });
    QObject::connect(controller, &PlaybackController::durationChanged, this,
                     [this](qint64 durationMs) {
        m_mprisDurationMs = qMax<qint64>(0, durationMs);
        if (m_mprisController) m_mprisController->updateDuration(m_mprisDurationMs);
    });
    QObject::connect(controller, &PlaybackController::positionChanged, this,
                     [this](qint64 positionMs) {
        m_mprisPositionMs = qMax<qint64>(0, positionMs);
        if (m_mprisController) m_mprisController->updatePosition(m_mprisPositionMs);
    });
    QObject::connect(controller, &PlaybackController::playingChanged, this,
                     [this, controller](bool playing) {
        if (!m_mprisController) return;
        if (!playing && controller && controller->currentIndex() < 0) {
            m_mprisController->setStopped();
        } else {
            m_mprisController->updatePlaybackStatus(playing);
        }
    });
    QObject::connect(controller, &PlaybackController::trackCountChanged, this,
                     [this](int count) {
        if (!m_mprisController) return;
        const bool hasTracks = count > 0;
        m_mprisController->updateCanGoNext(hasTracks);
        m_mprisController->updateCanGoPrevious(hasTracks);
    });

    QObject::connect(m_mprisController, &MprisController::playRequested, this, [controller]() {
        if (controller && !controller->isPlaying()) controller->togglePlayback();
    });
    QObject::connect(m_mprisController, &MprisController::pauseRequested, this, [controller]() {
        if (controller && controller->isPlaying()) controller->togglePlayback();
    });
    QObject::connect(m_mprisController, &MprisController::playPauseRequested, this, [controller]() {
        if (controller) controller->togglePlayback();
    });
    QObject::connect(m_mprisController, &MprisController::stopRequested, this, [controller]() {
        if (controller && controller->isPlaying()) controller->togglePlayback();
    });
    QObject::connect(m_mprisController, &MprisController::nextRequested, this, [controller]() {
        if (controller) controller->next();
    });
    QObject::connect(m_mprisController, &MprisController::previousRequested, this, [controller]() {
        if (controller) controller->previous();
    });
    QObject::connect(m_mprisController, &MprisController::seekRequested, this,
                     [this, controller](qint64 offsetUs) {
        if (!controller) return;
        const qint64 dur = m_mprisDurationMs;
        const qint64 target = qBound<qint64>(0, m_mprisPositionMs + (offsetUs / 1000), dur > 0 ? dur : qMax<qint64>(0, m_mprisPositionMs + (offsetUs / 1000)));
        controller->seekTo(target);
    });
    QObject::connect(m_mprisController, &MprisController::setPositionRequested, this,
                     [controller](const QString & /*trackId*/, qint64 positionUs) {
        if (!controller) return;
        controller->seekTo(qMax<qint64>(0, positionUs / 1000));
    });
    QObject::connect(m_mprisController, &MprisController::raiseRequested, this, [this]() {
        show();
        raise();
        activateWindow();
    });
    QObject::connect(m_mprisController, &MprisController::quitRequested, this, []() {
        if (qApp) qApp->quit();
    });

    if (settingsView)
        settingsView->setMprisController(m_mprisController);
#endif

    // Desktop adaptation: close-to-tray agar playback tetap jalan saat window ditutup.
    setupTrayIcon();

    // ---- ADR-006: mouse -> touch + slide (APK TouchInterceptLayout / SwipeView) ----
    m_gesture = new TouchGestureFilter(this, this);
    QObject::connect(m_gesture, &TouchGestureFilter::swipe,
                     this, &MainWindow::handleSwipe);
    if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
        QObject::connect(m_gesture, &TouchGestureFilter::touched, this,
                         [](QPoint position, bool pressed) {
            if (pressed) {
                qDebug().noquote() << QStringLiteral("TOUCH_DOWN=%1,%2")
                                          .arg(position.x()).arg(position.y());
            }
        });
    }

    // Jejak tekstual untuk verifikasi interaksi; aktif hanya lewat env var.
    if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
        QObject::connect(stack, &QStackedWidget::currentChanged, this, [stack](int index) {
            QWidget *page = stack->widget(index);
            qDebug().noquote() << QStringLiteral("PAGE=%1 OBJECT=%2")
                                      .arg(index)
                                      .arg(page ? page->objectName() : QStringLiteral("none"));
        });
        QObject::connect(menuButton, &QPushButton::clicked, this, [this]() {
            qDebug().noquote() << QStringLiteral("DRAWER=%1")
                                      .arg(m_drawer && m_drawer->isVisible() ? QStringLiteral("open")
                                                                             : QStringLiteral("closed"));
        });
        QObject::connect(controller, &PlaybackController::trackChanged, this,
                         [](int index, const QString &title, const QString &artist,
                            const QString &, const QString &path) {
            qDebug().noquote() << QStringLiteral("TRACK=%1 TITLE=%2 ARTIST=%3 PATH=%4")
                                      .arg(index).arg(title, artist, path);
        });
        QObject::connect(controller, &PlaybackController::playingChanged, this,
                         [](bool playing) {
            qDebug().noquote() << QStringLiteral("PLAYING=%1").arg(playing);
        });
        QObject::connect(libraryModel, &LibraryModel::scanFinished, this, [](int count) {
            qDebug().noquote() << QStringLiteral("SCAN_FINISHED=%1").arg(count);
        });
    }

    // Single-instance companion: start fresh on Home and restore last played song (paused, position awal).
    stack->setCurrentIndex(PageLanding);
    {
        QSettings s;
        const QPoint savedPos = s.value(QStringLiteral("window/pos")).toPoint();
        if (!savedPos.isNull()) move(savedPos);
        const QString lastTitle = s.value(QStringLiteral("playback/lastTitle")).toString();
        const QString lastArtist = s.value(QStringLiteral("playback/lastArtist")).toString();
        const QString lastAlbum = s.value(QStringLiteral("playback/lastAlbum")).toString();
        const QString lastPath = s.value(QStringLiteral("playback/lastPath")).toString();
        const QString lastArt = s.value(QStringLiteral("playback/lastArtPath")).toString();
        if (!lastTitle.isEmpty() || !lastPath.isEmpty()) {
            if (playerView) playerView->setTrackInfo(-1, lastTitle, lastArtist, lastAlbum, lastPath, lastArt);
            if (miniPlayer) miniPlayer->setTrackInfo(lastTitle, lastArtist, lastArt);
            if (miniPlayer) miniPlayer->setControlsEnabled(!lastTitle.isEmpty() || !lastPath.isEmpty());
            if (playerView) playerView->setPosition(0);
            if (miniPlayer) miniPlayer->setProgress(0, 0);
        }
    }
    QObject::connect(controller, &PlaybackController::trackChanged, this,
                     [libraryModel](int index, const QString &title, const QString &artist,
                            const QString &album, const QString &path) {
        QString artPath;
        if (libraryModel && index >= 0)
            artPath = libraryModel->data(libraryModel->index(index, 0), LibraryModel::ArtPathRole).toString();
        QSettings s;
        s.setValue(QStringLiteral("playback/lastIndex"), index);
        s.setValue(QStringLiteral("playback/lastTitle"), title);
        s.setValue(QStringLiteral("playback/lastArtist"), artist);
        s.setValue(QStringLiteral("playback/lastAlbum"), album);
        s.setValue(QStringLiteral("playback/lastPath"), path);
        s.setValue(QStringLiteral("playback/lastArtPath"), artPath);
    });
}

void MainWindow::setupTrayIcon()
{
    // Desktop adaptation (bukan parity APK): APK Android tidak punya system tray.
    // User request: close menyembunyikan window, playback tetap jalan; tray icon
    // menyediakan minimize/maximize/show dan klik kanan Exit.
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        return;
    }

    QApplication::setQuitOnLastWindowClosed(false);

    const QIcon trayIcon = loadSonyAppIcon();
    m_trayIcon = new QSystemTrayIcon(trayIcon.isNull() ? windowIcon() : trayIcon, this);
    m_trayIcon->setToolTip(QStringLiteral("Music"));

    auto *menu = new QMenu(this);
    auto *showAction = menu->addAction(QStringLiteral("Show / Hide"));
    auto *minAction = menu->addAction(QStringLiteral("Minimize"));
    auto *maxAction = menu->addAction(QStringLiteral("Maximize"));
    menu->addSeparator();
    auto *exitAction = menu->addAction(QStringLiteral("Exit"));

    connect(showAction, &QAction::triggered, this, [this]() {
        if (isVisible() && !isMinimized()) {
            hide();
        } else {
            showNormal();
            raise();
            activateWindow();
        }
    });
    connect(minAction, &QAction::triggered, this, [this]() {
        showMinimized();
    });
    connect(maxAction, &QAction::triggered, this, [this]() {
        if (isVisible()) {
            showNormal();
            raise();
            activateWindow();
        } else {
            showNormal();
            raise();
            activateWindow();
        }
    });
    connect(exitAction, &QAction::triggered, this, [this]() {
        QSettings s;
        s.setValue(QStringLiteral("window/pos"), pos());
        if (m_trayIcon) m_trayIcon->hide();
        QApplication::quit();
    });
    connect(m_trayIcon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
            if (isVisible() && !isMinimized()) {
                hide();
            } else {
                showNormal();
                raise();
                activateWindow();
            }
        }
    });

    m_trayIcon->setContextMenu(menu);
    m_trayIcon->show();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    QSettings s;
    s.setValue(QStringLiteral("window/pos"), pos());
    if (m_trayIcon && m_trayIcon->isVisible()) {
        hide();
        event->ignore();
        return;
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::navigateToPage(int pageIndex, bool recordHistory)
{
    // ADR-008 BAG-6: padanan MusicFragmentManager container replace + back stack (ADAPTED).
    // Qt memakai QStackedWidget index + simple history stack.
    if (!m_stack) return;
    const int current = m_stack->currentIndex();
    if (current == pageIndex) return;
    if (recordHistory) {
        m_navHistory.append(current);
        if (m_navHistory.size() > 20) m_navHistory.removeFirst(); // batas sederhana
    }
    m_stack->setCurrentIndex(pageIndex);
}

void MainWindow::openLanding()
{
    // ADR-008 BAG-1: LandingPageFragment root/home.
    navigateToPage(PageLanding);
}

void MainWindow::openPlayer()
{
    // ADR-008 BAG-5: padanan MusicUtils.openPlayerFragment (MusicUtils.java:157,160,164).
    navigateToPage(PagePlayer); // PlayerView (full screen container)
}

void MainWindow::openSearch()
{
    // ADR-008 BAG-3: padanan SearchFragment open path.
    navigateToPage(PageSearch); // SearchView
}

void MainWindow::openPlayQueue()
{
    // ADR-008 BAG-4: padanan Playqueue/Queue UI open path.
    navigateToPage(PageQueue); // QueueView
}

void MainWindow::openFolders()
{
    // ADR-008 BAG-3/6: folder tab/page (FoldersFragment entry).
    navigateToPage(PageFolders);
}

void MainWindow::navigateBack()
{
    if (!m_stack || !m_drawer) {
        return;
    }
    if (m_drawer->isVisible()) {
        m_drawer->hide();
        return;
    }
    const int page = m_stack->currentIndex();
    if (page == PageLibrary && m_libraryPager && m_libraryPager->handleBack()) {
        return; // 02f: back dari drill-down
    }
    if (page == PageFolders && m_foldersView && m_foldersView->handleBack()) {
        updateLibraryToolbarActions();
        return;
    }
    if (page == PageLibrary && m_tabs && m_tabs->currentIndex() > 0) {
        m_tabs->setCurrentIndex(m_tabs->currentIndex() - 1);
        return;
    }
    // ADR-008 BAG-6: MusicFragmentManager root = LandingPageFragment (APK nyata).
    // Qt adaptation: simple back stack + LandingPageView (page 0) as root.
    while (!m_navHistory.isEmpty()) {
        const int prev = m_navHistory.takeLast();
        if (prev >= 0 && prev < m_stack->count() && prev != page) {
            m_stack->setCurrentIndex(prev);
            return;
        }
    }
    if (page != PageLanding) {
        m_stack->setCurrentIndex(PageLanding); // Home/Landing root
    }
}

void MainWindow::handleSwipe(TouchGestureFilter::SwipeDirection direction,
                             QPoint start, QPoint end)
{
    Q_UNUSED(end)
    if (!m_stack || !m_drawer || !m_tabs) {
        return;
    }
    const int page = m_stack->currentIndex();
    const int tab = m_tabs->currentIndex();

    // BAG-1 (ADR-008, legacy BAG-06 landing): geser pada strip Play Queue Home lebih dulu. APK memakai
    // PlayqueueLinearLayoutManager horizontal; jangan menggeser tab/drawer.
    if (page == PageLanding &&
        (direction == TouchGestureFilter::SwipeDirection::Left ||
         direction == TouchGestureFilter::SwipeDirection::Right)) {
        auto *home = qobject_cast<LandingPageView *>(m_stack->widget(0));
        const int delta = direction == TouchGestureFilter::SwipeDirection::Left ? -1 : 1;
        if (home && home->handlePlayQueueSwipe(home->mapFrom(this, start), delta)) {
            if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
                qDebug().noquote() << QStringLiteral("PLAYQUEUE=slide DIR=%1")
                                          .arg(delta < 0 ? QStringLiteral("left")
                                                         : QStringLiteral("right"));
            }
            return;
        }
    }

    switch (direction) {
    case TouchGestureFilter::SwipeDirection::Right:
        // Edge swipe dari kiri: buka drawer (TouchInterceptLayout di music.xml).
        if (start.x() <= 48 && !m_drawer->isVisible()) {
            m_drawer->show();
            m_drawer->raise();
            if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
                qDebug().noquote() << QStringLiteral("DRAWER=open SOURCE=edge-swipe");
            }
        } else if (page == PageLibrary && tab > 0) {
            m_tabs->setCurrentIndex(tab - 1);
        } else if (page > 0 && page != PagePlayer) {
            navigateToPage(page - 1); // ADR-008 BAG-6: swipe navigasi sederhana
        }
        break;
    case TouchGestureFilter::SwipeDirection::Left:
        if (m_drawer->isVisible()) {
            m_drawer->hide();
            if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
                qDebug().noquote() << QStringLiteral("DRAWER=closed SOURCE=swipe");
            }
        } else if (page == PageLibrary && tab < m_tabs->count() - 1) {
            m_tabs->setCurrentIndex(tab + 1);
        }
        break;
    case TouchGestureFilter::SwipeDirection::Down:
        // SwipeView.dispatchSwipeDown() pada full_player.xml: tutup player.
        if (page == PagePlayer) {
            navigateBack();
        }
        break;
    case TouchGestureFilter::SwipeDirection::Up:
        // Geser ke atas dari area mini player: buka full player.
        if (page != PagePlayer && start.y() >= kViewportHeight - 160) {
            openPlayer(); // ADR-008 BAG-5: MusicUtils.openPlayerFragment padanan
        }
        break;
    }

    if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
        const char *name = "unknown";
        switch (direction) {
        case TouchGestureFilter::SwipeDirection::Left:  name = "left";  break;
        case TouchGestureFilter::SwipeDirection::Right: name = "right"; break;
        case TouchGestureFilter::SwipeDirection::Up:    name = "up";    break;
        case TouchGestureFilter::SwipeDirection::Down:  name = "down";  break;
        }
        qDebug().noquote() << QStringLiteral("SWIPE=%1 PAGE=%2 TAB=%3")
                                  .arg(QString::fromLatin1(name))
                                  .arg(m_stack->currentIndex())
                                  .arg(m_tabs->currentIndex());
    }
}

// ---------------------------------------------------------------------------
// BAG-1 (ADR-008, legacy BAG-01 01i landing header scroll) — TransparentHeaderToolbarScroller (APK) -> Qt app shell.
// Sumber: LandingPageFragment.java:884-996, ToolbarControl.java:210-219,334-343.
// ---------------------------------------------------------------------------
void MainWindow::updateLibraryToolbarActions()
{
    if (m_libraryToolbar) m_libraryToolbar->update();
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    // Back system Android tidak digambar di viewport (D-12); dipetakan ke
    // Esc / Alt+Left untuk desktop.
    if (event->key() == Qt::Key_Escape ||
        (event->modifiers() & Qt::AltModifier && event->key() == Qt::Key_Left)) {
        navigateBack();
        event->accept();
        return;
    }
    QMainWindow::keyPressEvent(event);
}
