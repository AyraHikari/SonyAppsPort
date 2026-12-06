#pragma once
#include <QAbstractListModel>
#include <QVector>

class LibraryModel;

// Padanan cursor per halaman MyLibrary (Page.java / MyLibraryFragment.java).
// LibraryModel (legacy BAG-09 pra-ADR-008, data/backend; TODO: konfirmasi padanan ADR-008) tetap menjadi sumber data; model ini hanya memetakan
// baris kategori + sourceRow untuk diputar oleh controller.
class LibraryCategoryModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Page { Playlists = 0, Artists = 1, Albums = 2, Songs = 3, Genres = 4, PageCount = 5 };

    explicit LibraryCategoryModel(QObject *parent = nullptr);

    void setSource(LibraryModel *source);
    void setPage(int page);
    // PlaylistsLoader.java:40-44 — mode kelola memakai ALL_INCLUDING_HIDDEN.
    void setIncludeHiddenPlaylists(bool enabled);
    // DBUtils.PlaylistSortOrder: ALPHABETICAL=0, RECENT=1 (SortOrderDialog.java:46-47).
    void setPlaylistSortOrder(int order);
    int playlistSortOrder() const { return m_playlistSortOrder; }
    // 02f drill-down: tampilkan track yang cocok dengan artist/album/genre.
    void setDetailFilter(int pageKind, const QString &key, const QString &artistName = QString());
    // APK ArtistFragment: root detail = header + All songs + Albums; tracks mode = flat tracks.
    void setArtistTracksDetail(const QString &artist);
    void clearDetail();
    bool inDetail() const { return m_inDetail; }
    bool artistDetailShowsTracks() const { return m_artistDetailTracks; }
    QString artistName() const { return m_artistName; }
    QString detailKey() const { return m_detailKey; }
    int page() const { return m_page; }
    int sourceRow(int row) const;
    int detailTrackCount() const;
    int detailAlbumCount() const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

private slots:
    void rebuild();

private:
    struct Entry {
        QString title;
        QString subtitle;
        int sourceRow = -1;
        QString path; // identitas baris playlist untuk mode kelola.
        QString art;  // drawable playlist pintar / default.
        bool isHeader = false; // PlaylistsFragment.java:458-474 section headers.
    };

    LibraryModel *m_source = nullptr;
    int m_page = Songs;
    bool m_includeHiddenPlaylists = false;
    int m_playlistSortOrder = 0; // 0=Alphabetical, 1=Recent (DBUtils.PlaylistSortOrder)
    bool m_inDetail = false;
    bool m_artistDetailTracks = false;
    int m_detailPageKind = -1;
    QString m_detailKey;
    QString m_artistName;        // NEW: artist name for album detail subtitle
    int m_detailTrackCount = 0;  // NEW: track count for album detail
    QVector<Entry> m_entries;
};
