#pragma once
#include <QColor>
#include <QIcon>
#include <QList>
#include <QMainWindow>
#include <QPoint>

#include "ui/common/TouchGestureFilter.h"
#include "SearchToolbarHost.h"

class LibraryPager;
class SearchView;
class QCloseEvent;
class QKeyEvent;
class QLabel;
class QMenu;
class QPushButton;
class QStackedWidget;
class QSystemTrayIcon;
class QTabBar;

// T1-01 Source: MusicActivity, res/layout/music.xml (layout-v21),
//               frag_navigation_drawer.xml, app_bar.xml, sliding_tab_layout.xml,
//               navigation_drawer_item.xml, navigation_drawer_top_item.xml
// Warna/dimensi/string di-resolve dari res/values/{colors,dimens,styles,strings}.xml
// sesuai AppTheme pada AndroidManifest.xml; aset diambil lewat AssetManager (ADR-003).
// ADR-006: lapisan sentuhan mouse + navigasi back tanpa mengubah hierarki widget.
class FoldersView;
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    // ADR-008 BAG-6: padanan container MusicFragmentManager (ADAPTED ke QStackedWidget).
    // 0 LandingPageFragment, 1 MyLibraryFragment, 2 SearchFragment,
    // 3 Playqueue/Queue UI, 4 PlayerFragment (full screen), 5 Settings (desktop).
    enum StackPage {
        PageLanding  = 0,
        PageLibrary  = 1,
        PageSearch   = 2,
        PageQueue    = 3,
        PagePlayer   = 4,
        PageSettings = 5,
        PageFolders  = 6
    };

    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    void handleSwipe(TouchGestureFilter::SwipeDirection direction,
                     QPoint start, QPoint end);
    // BAG-1 (ADR-008, legacy BAG-01 01i landing header scroll) / D-B01-13/15: LandingPageFragment.TransparentHeaderToolbarScroller.
    // MW-D1: toolbar scroll/colorize diekstrak ke ToolbarScrollController.

private:
    void navigateBack();
    // ADR-008 BAG-6/BAG-5: padanan navigasi terpusat.
    // APK: MusicUtils.openPlayerFragment (MusicUtils.java:157,160,164) -> buka PlayerFragment.
    // APK: MusicFragmentManager mengganti container content/content_full_screen + back stack.
    // Qt adaptation: QStackedWidget page index + simple history stack.
    void navigateToPage(int pageIndex, bool recordHistory = true);
    void openLanding();
    void openPlayer();
    void openSearch();
    void openPlayQueue();
    void openFolders();

    TouchGestureFilter *m_gesture = nullptr;
    QWidget *m_appBar = nullptr;               // @id/app_bar_wrap (overlay, D-B01-13)
    QWidget *m_appBarPlaceholder = nullptr;    // reserve flow space; no reflow on hide
    class ToolbarScrollController *m_toolbarScroll = nullptr; // MW-D1 Qt adaptation
    SearchToolbarHost m_searchToolbarHost;                   // MW-D5 Qt adaptation
    class LibraryToolbarActionsController *m_libraryToolbar = nullptr; // MW-D3 Qt adaptation
    class PlaybackUiCoordinator *m_playbackUi = nullptr; // MW-D4 Qt adaptation
    QSystemTrayIcon *m_trayIcon = nullptr; // Desktop adaptation: close-to-tray, bukan APK parity
    FoldersView *m_foldersView = nullptr;
#ifdef SONY_MUSIC_HAVE_MPRIS
    class MprisController *m_mprisController = nullptr; // Desktop adaptation: MPRIS server milik app
    qint64 m_mprisPositionMs = 0;
    qint64 m_mprisDurationMs = 0;
#endif
    void updateLibraryToolbarActions();
    void setupTrayIcon();

    QStackedWidget *m_stack = nullptr;
    QList<int> m_navHistory; // ADR-008 BAG-6: simple back stack (adaptasi MusicFragmentManager)
    QTabBar *m_tabs = nullptr;
    QWidget *m_drawer = nullptr;
    class NavigationDrawerController *m_navDrawer = nullptr; // MW-D2 / 02m
    QPushButton *m_menuButton = nullptr; // 02m: hamburger/close toggle
    QIcon m_hamburgerIcon;
    bool m_toolbarPlayerTintActive = false;
    QMetaObject::Connection m_manageCloseConnection;
    LibraryPager *m_libraryPager = nullptr;
    SearchView *m_searchView = nullptr;
    QLabel *m_appBarTitle = nullptr;            // MyLibraryFragment.java:116 -> setActionBarTitle
    QPushButton *m_sortButton = nullptr;        // mymusic.xml:4 menu_option_sort_playlists
    QPushButton *m_overflowButton = nullptr;    // abc_ic_menu_overflow_material
    QPushButton *m_manageSaveButton = nullptr;  // mymusic.xml:6 menu_option_manage_playlists_save
    QPushButton *m_playQueueButton = nullptr;   // player_options.xml:4 menu_option_playqueue (N15 overlap izin)
};
