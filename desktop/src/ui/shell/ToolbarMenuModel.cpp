#include "ToolbarMenuModel.h"

namespace ToolbarMenu {
namespace {

ItemState make(ItemId id, ShowAsAction saa, bool visible, bool enabled = true, bool expanded = false)
{
    ItemState it;
    it.id = id;
    it.showAsAction = saa;
    it.visible = visible;
    it.enabled = enabled;
    it.actionViewExpanded = expanded;
    return it;
}

void appendBase(QVector<ItemState> &out, const Context &ctx)
{
    // options_base_menu.xml: mediaroute(always,hidden), search(collapseActionView|ifRoom), refresh(always,hidden)
    const bool hideSearchForContentUri = (ctx.page == PageKind::Player && ctx.launchPlayerByContentUri);
    out.push_back(make(ItemId::MediaRoute, ShowAsAction::Always, ctx.castVisible, ctx.castVisible));
    out.push_back(make(ItemId::Search, ShowAsAction::CollapseActionViewIfRoom,
                       !hideSearchForContentUri, true, ctx.searchExpanded));
    out.push_back(make(ItemId::Refresh, ShowAsAction::Always, false));
}

void appendMyMusic(QVector<ItemState> &out, const Context &ctx)
{
    // mymusic.xml: all default hidden; dynamic per tab/fragment.
    const bool playlists = ctx.myLibraryTab == MyLibraryTab::Playlists;
    const bool manage = ctx.playlistsManageMode;
    const bool albums = ctx.myLibraryTab == MyLibraryTab::Albums;
    out.push_back(make(ItemId::SortPlaylists, ShowAsAction::IfRoom, playlists && !manage));
    out.push_back(make(ItemId::ManagePlaylists, ShowAsAction::Never, playlists && !manage));
    out.push_back(make(ItemId::ManagePlaylistsSave, ShowAsAction::Always, playlists && manage));
    out.push_back(make(ItemId::ChangeAlbumView, ShowAsAction::Never, albums && ctx.albumsSupportsGridLayout));
}

void appendPlayer(QVector<ItemState> &out, const Context &ctx)
{
    // player_options.xml: playqueue always visible when inflated; others conditional.
    if (ctx.launchPlayerByContentUri) return; // PlayerFragment skips inflate in content-URI mode
    out.push_back(make(ItemId::PlayQueue, ShowAsAction::Always, true));
    out.push_back(make(ItemId::Visualizer, ShowAsAction::Never, ctx.playerVisualizerAvailable));
    out.push_back(make(ItemId::SleepTimer, ShowAsAction::Never, true));
    out.push_back(make(ItemId::Artist, ShowAsAction::Never, ctx.playerLocalTrack));
    out.push_back(make(ItemId::Album, ShowAsAction::Never, ctx.playerLocalTrack));
    out.push_back(make(ItemId::Share, ShowAsAction::Never, ctx.playerLocalTrack));
    out.push_back(make(ItemId::EditMeta, ShowAsAction::Never, ctx.playerLocalTrack));
    out.push_back(make(ItemId::Infinite, ShowAsAction::Never, ctx.playerInfiniteAvailable));
}

} // namespace

QVector<ItemState> buildMenu(const Context &ctx)
{
    QVector<ItemState> out;
    out.reserve(16);
    appendBase(out, ctx);

    switch (ctx.page) {
    case PageKind::HomeLanding:
        break;
    case PageKind::MyLibrary:
        appendMyMusic(out, ctx);
        // PlaylistsFragment.java:407-410: search visible when !mIsManageMode.
        if (ctx.myLibraryTab == MyLibraryTab::Playlists && ctx.playlistsManageMode) {
            for (auto &it : out) if (it.id == ItemId::Search) it.visible = false;
        }
        break;
    case PageKind::Search:
        // SearchFragment uses base search item; hides other menu items while expanded.
        if (ctx.searchExpanded) {
            QVector<ItemState> expanded;
            expanded.reserve(2);
            for (const ItemState &it : out) {
                if (it.id == ItemId::Search) expanded.push_back(it);
            }
            return expanded;
        }
        break;
    case PageKind::Player:
        appendPlayer(out, ctx);
        break;
    case PageKind::Other:
        break;
    }
    return out;
}

} // namespace ToolbarMenu
