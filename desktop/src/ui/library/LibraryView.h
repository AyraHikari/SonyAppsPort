#pragma once
#include <QSet>
#include <QString>
#include <QWidget>

class LibraryModel;
class QAbstractItemModel;
class QLabel;
class QListView;
class QPushButton;
class QStyledItemDelegate;
class QStackedWidget;
class QWidget;

// T1-02 — struktur sumber (res/ hasil dekompilasi):
//   res/layout/frag_library_list.xml        -> @id/list (ListView + padding 8dip)
//   res/layout/frag_library_image_header.xml -> @id/image, @id/defaultImage, @id/details,
//                                                @id/header_title, @id/subtitle1, @id/subtitle2
//   res/layout/album_grid.xml               -> @id/list (GridView + padding 4dip)
//   res/layout/griditem_album.xml           -> @id/image, @id/text1, @id/text2,
//                                                @id/info_backplate, @id/context_menu_icon
//   res/layout/listitem_tracks_list.xml, listitem_artists_list.xml,
//   res/layout/listitem_image_two_textlines.xml -> @id/image, @id/text1, @id/text2
//   res/layout/listitem_image_two_textlines_checkbox.xml -> @id/checkbox
//     (PlaylistsAdapter.java:126-143 mode kelola hide/show playlist)
//
// ADR-003: viewport 720x1280 px = 360x640 dp @2x (1dp = 2px).
// ADR-004 Fase 4: data berasal dari LibraryModel hasil pemindaian backend.
class LibraryView : public QWidget
{
    Q_OBJECT
public:
    explicit LibraryView(QWidget *parent = nullptr);
    void setModel(QAbstractItemModel *model);
    // Page.java:77-79 getPageTitleResId() — judul header per halaman.
    void setPageTitle(const QString &title);
    // AlbumsFragment.java:80-90 — hanya halaman Albums mendukung grid.
    void setSupportsGrid(bool enabled);
    bool supportsGrid() const { return m_supportsGrid; }
    bool gridMode() const;
    // ActivityProcessPreferenceUtils.java:472-485 —— mode tersimpan.
    void setGridMode(bool grid);
    // TracksFragment.java:114-118 + listitem_shuffle.xml — header Songs.
    void setShuffleHeader(bool enabled);

    // BAG-2 (ADR-008, legacy BAG-02 library) / Playlists — mode kelola hide/show (PlaylistsFragment.java:199-225,627-633).
    // DEFERRED: tidak ada playlist DB di legacy BAG-09 (pra-ADR-008, backend/data; TODO: konfirmasi padanan ADR-008) → state in-memory; "Done" tidak persist.
    void setPlaylistManageMode(bool enabled);
    bool playlistManageMode() const { return m_playlistManageMode; }
    void setPlaylistManagePage(bool enabled);
    void setPlaylistCheckedPaths(const QSet<QString> &paths);
    QSet<QString> playlistCheckedPaths() const { return m_playlistCheckedPaths; }
    void resetPlaylistManageChanges();
    // BAG-2 (ADR-008, legacy BAG-02/02p library): toolbar shell memicu aksi yang sama dengan tombol inline lama.
    void triggerEnterPlaylistManage();
    void triggerSavePlaylistManage();
    // Fase A: tab My Library tidak punya frag_library_image_header; judul di toolbar.
    void setHeaderVisible(bool visible);
    // 02f: drill-down detail
    void setPageKind(int kind); // LibraryCategoryModel::Page
    bool inDetail() const { return m_inDetail; }
    void enterDetail(const QString &key); // 02f-slice A1: navigasi lintas page
    void backFromDetail();
signals:
    void trackActivated(int row);
    void gridModeChanged(bool grid);
    void playlistManageEntered();
    void playlistManageSaved();
    // PlaylistsFragment.java:473,483-486 + listitem_create_playlist.xml.
    void createPlaylistRequested();
    // TracksFragment.java:144-159 click shuffle header -> handlePlayAllTracks(3,0,true).
    void shuffleAllRequested();
    // 02f-slice A2: options_playlist_menu.xml Rename/Delete (user playlist only).
    void playlistRenameRequested(const QString &path, const QString &currentName);
    void playlistDeleteRequested(const QString &path, const QString &name);
    // 02f-slice A1: APK GoToArtist/GoToAlbum (ContextMenuBuilder, options_album_menu.xml menu_option_artist).
    void navigateToCategoryDetail(int pageKind, const QString &key);
    void addTrackToPlaylistRequested(const QString &playlistPath, const QString &trackPath);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    // Padanan Qt untuk dua layout Sony: daftar dan grid.
    void showListMode();
    void showGridMode();
    void onManagePlaylistsClicked();
    void onManagePlaylistsSaveClicked();

private:
    void updateHeaderDetails();
    void updatePlaylistManageUi();
    // album_grid.xml: hitung lebar kolom = (viewport - spacing) / albums_grid_columns.
    void updateGridMetrics();

    QStackedWidget *m_pages;
    QListView *m_listView;
    QListView *m_gridView;
    QStyledItemDelegate *m_listDelegate = nullptr;
    QStyledItemDelegate *m_gridDelegate = nullptr;
    QPushButton *m_viewToggle;
    QPushButton *m_manageToggleBtn = nullptr;
    QPushButton *m_manageSaveBtn = nullptr;
    QLabel *m_title;
    QLabel *m_subtitle;
    QLabel *m_subtitle2 = nullptr; // @id/subtitle2 (frag_library_image_header.xml:9)
    QLabel *m_headerArt = nullptr;
    QPushButton *m_shuffleHeader = nullptr;
    QPushButton *m_createPlaylistHeader = nullptr; // listitem_create_playlist.xml
    // 02a: LibraryListFragment.java:105-106 + listitem_no_content.xml:2-4.
    QWidget *m_header = nullptr; // frag_library_image_header.xml (drill-down); disembunyikan pada tab page
    QWidget *m_emptyState = nullptr;
    QLabel *m_emptyText = nullptr;
    bool m_supportsGrid = true;
    bool m_playlistManagePage = false;
    bool m_playlistManageMode = false;
    bool m_inDetail = false;
    int m_pageKind = 3; // Songs default
    QString m_detailKey;
    QSet<QString> m_playlistCheckedPaths;
    QAbstractItemModel *m_model;
};
