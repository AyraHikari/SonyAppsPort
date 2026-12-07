#pragma once
#include <QStackedWidget>
#include <QVector>

class LibraryCategoryModel;
class LibraryModel;
class LibraryView;

// Padanan MyLibraryFragment + ViewPager adapter (MyLibraryFragment.java:58-72,
// 204-221). Setiap tab memiliki halaman/widget sendiri.
class LibraryPager : public QStackedWidget
{
    Q_OBJECT
public:
    explicit LibraryPager(QWidget *parent = nullptr);

    // Page.java:89-104 + ActivityProcessPreferenceUtils.java:35-36,450-465.
    // Tanpa preferensi: urutan enum Page. Preferensi CSV = page yang diaktifkan.
    static QStringList pageTitles();
    static int pageFromTitle(const QString &title);

    void setModel(LibraryModel *model);
    int count() const;
    int currentPage() const;
    void setPage(int index);
    int indexOfTitle(const QString &title) const;
    int sourceRow(int pageIndex, int row) const;

    // BAG-2 (ADR-008, legacy BAG-02/02p library): state untuk toolbar shell (MainWindow).
    int currentSourcePage() const;
    bool playlistManageMode() const;
    bool albumsGridMode() const;
    void enterPlaylistManageMode();
    void savePlaylistManageMode();
    void cancelPlaylistManageMode(); // 02m: close indicator discards (PlaylistsFragment reload false,true)
    void toggleAlbumsGridMode();
    void openPlaylistSortDialog(QWidget *parent);
    bool handleBack(); // 02f: back from drill-down detail
    // D-ADR008-BAG3-02: open a category detail by key. Shared by the
    // navigateToCategoryDetail signal path and by Search activation in
    // MainWindow (APK SearchFragment.openAlbum/openArtist open the specific
    // AlbumFragment/ArtistFragment detail, not just the category tab).
    void openCategoryDetail(int pageKind, const QString &key);

signals:
    void pageChanged(int index);
    void trackActivated(int pageIndex, int row);
    void manageModeChanged(bool manage);
    void gridModeChanged(bool grid);
    void shuffleAllRequested();

private:
    LibraryView *playlistsView() const;
    LibraryView *albumsView() const;

    LibraryModel *m_source = nullptr;
    QVector<LibraryView *> m_views;
    QVector<LibraryCategoryModel *> m_models;
    QVector<int> m_pageOfIndex;
    QVector<QString> m_titles;
};
