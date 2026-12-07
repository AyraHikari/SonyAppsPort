#pragma once
#include <QAbstractListModel>
#include <QHash>
#include <QVector>

// T1-09 Source: MusicInfoProvider, smali/com/sonyericsson/music/metadata/*
// ADR-004 Fase 4: backend nyata. Pemindaian direktori + ID3v1/v2 implementasi
// sendiri (tanpa dependensi tag pihak ketiga), memakai API model yang sama
// seperti yang dipakai GUI sejak fase kerangka.
class LibraryModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role {
        TitleRole = Qt::UserRole + 1,
        ArtistRole,
        AlbumRole,
        PathRole,
        DurationRole,
        ArtPathRole,
        GenreRole
    };
    Q_ENUM(Role)

    explicit LibraryModel(QObject *parent = nullptr);

    // Direktori kosong → QStandardPaths::MusicLocation + $HOME/Music bila ada.
    // Bisa diisi dari env SONY_MUSIC_SCAN_DIRS (dipisah ':' pada Unix).
    void scan(const QStringList &directories);

    // BAG-2 (ADR-008, legacy BAG-02 library) / legacy BAG-09 (pra-ADR-008, data/backend; TODO: konfirmasi padanan ADR-008): 4 playlist pintar (SmartPlaylistUtils.java:19-23, ID 4-7)
    // + playlist buatan pengguna. filter ALL_NON_HIDDEN = PlaylistsLoader.java:43.
    int playlistCount() const;
    QString playlistNameAt(int row) const;
    QString playlistPathAt(int row) const;
    QString playlistArtAt(int row) const;
    bool playlistHiddenAt(int row) const;
    bool isSmartPlaylistAt(int row) const;
    void setPlaylistHidden(const QString &path, bool hidden);
    QString createPlaylist(const QString &name);
    bool renamePlaylist(const QString &path, const QString &newName); // 02f-slice A2, user playlist only
    bool deletePlaylist(const QString &path); // 02f-slice A2, user playlist only
    QStringList playlistMembers(const QString &playlistPath) const;
    bool addToPlaylist(const QString &playlistPath, const QString &trackPath);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    QString pathAt(int row) const;
    qint64 durationAt(int row) const;

signals:
    void scanFinished(int count);
    // D-B09-NEW-08: track list reset (scan) vs playlist-only mutation.
    // PlaybackController/QueueView must not stop playback on playlist-only changes.
    void tracksReset();
    void playlistsChanged();

private:
    struct Track {
        QString title;
        QString artist;
        QString album;
        QString genre;
        QString path;
        QString artPath; // APK: AlbumArtUtils.getAlbumArtUri(artist,album) -> MusicInfoStore; desktop: folder/embedded heuristic
        qint64 durationMs = -1; // D-ADR008-DURATION-02: -1 = unknown (APK MediaStore), 0 is a real duration
    };
    QVector<Track> m_tracks;

    struct Playlist {
        QString name;
        QString path;   // identitas untuk mode kelola (PlaylistsAdapter.java:338-359)
        QString art;
        bool hidden = false; // IS_HIDDEN (PlaylistsAdapter.java:473-477)
        bool smart = false;
    };
    QVector<Playlist> m_playlists;
    void loadPlaylists();
    void persistPlaylists();
};
