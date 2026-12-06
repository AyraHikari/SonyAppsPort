#pragma once

#include <QString>
#include <QVector>

// Data-only model for APK-faithful toolbar/menu merge (ADR/AGENTS audit 2026-12-02).
// Source: docs/audit/TOOLBAR_SEARCH_MENU_AUDIT_2026_12_02.md
// Wired to runtime UI in Fix 2+ (LibraryToolbarActionsController).

namespace ToolbarMenu {

enum class ItemId {
    MediaRoute,
    Search,
    Refresh,
    SortPlaylists,
    ManagePlaylists,
    ManagePlaylistsSave,
    ChangeAlbumView,
    PlayQueue,
    Visualizer,
    SleepTimer,
    Artist,
    Album,
    Share,
    EditMeta,
    Infinite,
};

enum class ShowAsAction {
    Always,
    IfRoom,
    Never,
    CollapseActionViewIfRoom,
};

struct ItemState {
    ItemId id = ItemId::Search;
    ShowAsAction showAsAction = ShowAsAction::Never;
    bool visible = false;
    bool enabled = true;
    bool actionViewExpanded = false;
};

enum class PageKind {
    HomeLanding,
    MyLibrary,
    Search,
    Player,
    Other,
};

enum class MyLibraryTab {
    None,
    Playlists,
    Artists,
    Albums,
    Songs,
    Genres,
    Folders,
};

struct Context {
    PageKind page = PageKind::Other;
    MyLibraryTab myLibraryTab = MyLibraryTab::None;
    bool searchExpanded = false;
    bool launchPlayerByContentUri = false;
    bool playlistsManageMode = false;
    bool albumsSupportsGridLayout = false;
    bool castVisible = false;        // simplified runtime condition
    bool playerLocalTrack = false;
    bool playerVisualizerAvailable = false;
    bool playerInfiniteAvailable = false;
};

QVector<ItemState> buildMenu(const Context &ctx);

} // namespace ToolbarMenu
