#include "LibraryToolbarActionsController.h"

#include "ui/library/LibraryPager.h"
#include "model/library/LibraryCategoryModel.h"
#include "ui/shell/ToolbarMenuModel.h"

#include <QLabel>
#include <QAction>
#include <QMenu>
#include <QPushButton>
#include <QStackedWidget>
#include <QWidget>

LibraryToolbarActionsController::LibraryToolbarActionsController(QObject *parent)
    : QObject(parent)
{
}

void LibraryToolbarActionsController::setWidgets(const Widgets &w)
{
    m = w;
    if (m.overflowButton && !m_overflowMenu) {
        m_overflowMenu = new QMenu(m.overflowButton);
    }
}

void LibraryToolbarActionsController::setupConnections()
{
    if (m.overflowButton && m_overflowMenu) {
        connect(m.overflowButton, &QPushButton::clicked, this, [this]() {
            if (m_overflowMenu && !m_overflowMenu->isEmpty()) {
                m_overflowMenu->exec(m.overflowButton->mapToGlobal(
                    QPoint(0, m.overflowButton->height())));
            }
        });
    }
    if (m.sortButton) {
        connect(m.sortButton, &QPushButton::clicked, this, [this]() {
            // PlaylistsFragment.java:625,638-644 — sort_order_dialog_title.
            if (m.libraryPager && m.libraryPager->currentSourcePage() == LibraryCategoryModel::Playlists) {
                m.libraryPager->openPlaylistSortDialog(m.parentWindow ? m.parentWindow : m.overflowButton);
            }
        });
    }
    if (m.manageSaveButton) {
        connect(m.manageSaveButton, &QPushButton::clicked, this, [this]() {
            // PlaylistsFragment.java:630-633.
            if (m.libraryPager) m.libraryPager->savePlaylistManageMode();
            update();
        });
    }
}

void LibraryToolbarActionsController::update()
{
    const bool onLibrary = m.stack && m.stack->currentIndex() == 1; // PageLibrary
    const bool onSearchPage = m.stack && m.stack->currentIndex() == 2; // PageSearch
    const bool onQueue = m.stack && m.stack->currentIndex() == 3; // PageQueue
    const bool onPlayer = m.stack && m.stack->currentIndex() == 4; // PagePlayer / Full Player
    const bool onFolders = m.stack && m.stack->currentIndex() == 6; // PageFolders
    const int srcPage = (onLibrary && m.libraryPager) ? m.libraryPager->currentSourcePage() : -1;
    const bool onPlaylists = srcPage == LibraryCategoryModel::Playlists;
    const bool onAlbums = srcPage == LibraryCategoryModel::Albums;
    const bool manageMode = onPlaylists && m.libraryPager && m.libraryPager->playlistManageMode();

    // Build APK menu state (data-only source of truth for visibility decisions).
    ToolbarMenu::Context ctx;
    const int stackIdx = m.stack ? m.stack->currentIndex() : -1;
    if (onPlayer) ctx.page = ToolbarMenu::PageKind::Player;
    else if (onLibrary) ctx.page = ToolbarMenu::PageKind::MyLibrary;
    else if (onSearchPage) { ctx.page = ToolbarMenu::PageKind::Search; ctx.searchExpanded = true; }
    else if (stackIdx == 0) ctx.page = ToolbarMenu::PageKind::HomeLanding;
    else ctx.page = ToolbarMenu::PageKind::Other;
    switch (srcPage) {
    case LibraryCategoryModel::Playlists: ctx.myLibraryTab = ToolbarMenu::MyLibraryTab::Playlists; break;
    case LibraryCategoryModel::Artists:   ctx.myLibraryTab = ToolbarMenu::MyLibraryTab::Artists; break;
    case LibraryCategoryModel::Albums:    ctx.myLibraryTab = ToolbarMenu::MyLibraryTab::Albums; break;
    case LibraryCategoryModel::Songs:     ctx.myLibraryTab = ToolbarMenu::MyLibraryTab::Songs; break;
    case LibraryCategoryModel::Genres:    ctx.myLibraryTab = ToolbarMenu::MyLibraryTab::Genres; break;
    default: break;
    }
    ctx.playlistsManageMode = manageMode;
    ctx.albumsSupportsGridLayout = true; // APK: albums supports grid/list toggle
    ctx.launchPlayerByContentUri = m.launchPlayerByContentUri; // APK MusicActivity.isLaunchPlayerByContentURI
    ctx.playerLocalTrack = true; // ADAPTED: desktop local library; refine when track metadata wired
    const auto menu = ToolbarMenu::buildMenu(ctx);
    auto hasItem = [&](ToolbarMenu::ItemId id) {
        for (const auto &it : menu) if (it.id == id && it.visible) return true;
        return false;
    };

    if (m.appBarTitle) {
        m.appBarTitle->setVisible(onLibrary || onQueue || onFolders);
        if (onQueue)
            m.appBarTitle->setText(QStringLiteral("Play queue")); // @string/playqueue_header
        else if (onFolders)
            m.appBarTitle->setText(QStringLiteral("Folders")); // tile_folders
        else if (onLibrary)
            m.appBarTitle->setText(manageMode ? QStringLiteral("Manage playlists")
                                              : QStringLiteral("My Library"));
        else
            m.appBarTitle->setText(QString());
    }

    if (m.searchButton) {
        // APK base menu_option_search: visible on base pages; hidden in content-URI player.
        // On search expanded page, action view is hosted separately (SearchToolbarHost).
        m.searchButton->setVisible(!onSearchPage && hasItem(ToolbarMenu::ItemId::Search));
    }
    if (m.sortButton) {
        m.sortButton->setVisible(hasItem(ToolbarMenu::ItemId::SortPlaylists));
    }
    if (m.manageSaveButton) {
        m.manageSaveButton->setVisible(hasItem(ToolbarMenu::ItemId::ManagePlaylistsSave));
    }
    if (m.playQueueButton) {
        m.playQueueButton->setVisible(hasItem(ToolbarMenu::ItemId::PlayQueue));
    }
    if (m_overflowMenu) {
        m_overflowMenu->clear();
        if (onPlayer) {
            // APK player_options.xml overflow; blocked=disabled (BAG-9 ADR-008, legacy BAG-09 backend/feature).
            auto addDisabled = [this](const QString &text) {
                QAction *a = m_overflowMenu->addAction(text);
                a->setEnabled(false);
                return a;
            };
            addDisabled(QStringLiteral("Visualizer"));
            addDisabled(QStringLiteral("Sleep timer"));
            if (ctx.playerLocalTrack) addDisabled(QStringLiteral("Go to artist"));
            if (ctx.playerLocalTrack) addDisabled(QStringLiteral("Go to album"));
            if (ctx.playerLocalTrack) addDisabled(QStringLiteral("Share"));
            if (ctx.playerLocalTrack) addDisabled(QStringLiteral("Edit music info"));
            if (ctx.playerInfiniteAvailable) addDisabled(QStringLiteral("More about this"));
        } else if (onLibrary && !manageMode) {
            if (hasItem(ToolbarMenu::ItemId::ManagePlaylists) || (onPlaylists && !manageMode)) {
                m_overflowMenu->addAction(QStringLiteral("Manage playlists"), this, [this]() {
                    if (m.libraryPager) m.libraryPager->enterPlaylistManageMode();
                    update();
                });
            }
            if (hasItem(ToolbarMenu::ItemId::ChangeAlbumView)) {
                const bool grid = m.libraryPager && m.libraryPager->albumsGridMode();
                m_overflowMenu->addAction(grid ? QStringLiteral("Show list")
                                               : QStringLiteral("Show grid"),
                                          this, [this]() {
                    if (m.libraryPager) m.libraryPager->toggleAlbumsGridMode();
                    update();
                });
            }
        }
    }
    if (m.overflowButton) {
        const bool showOverflow = m_overflowMenu && !m_overflowMenu->isEmpty();
        m.overflowButton->setVisible(showOverflow);
    }
}
