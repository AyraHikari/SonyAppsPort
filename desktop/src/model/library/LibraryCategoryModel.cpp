#include "LibraryCategoryModel.h"

#include "model/library/LibraryModel.h"
#include "assets/AssetManager.h"
#include "ui/common/GeneratedArtwork.h"

#include <QHash>
#include <QSet>
#include <QStringList>

#include <algorithm>

LibraryCategoryModel::LibraryCategoryModel(QObject *parent)
    : QAbstractListModel(parent),
      m_artistName(),
      m_detailTrackCount(0)
{
}

void LibraryCategoryModel::setSource(LibraryModel *source)
{
    if (m_source == source) {
        return;
    }
    if (m_source) {
        disconnect(m_source, nullptr, this, nullptr);
    }
    m_source = source;
    if (m_source) {
        connect(m_source, &QAbstractItemModel::modelReset, this, &LibraryCategoryModel::rebuild);
        connect(m_source, &QAbstractItemModel::rowsInserted, this, &LibraryCategoryModel::rebuild);
        connect(m_source, &LibraryModel::playlistsChanged, this, &LibraryCategoryModel::rebuild);
    }
    rebuild();
}

void LibraryCategoryModel::setPage(int page)
{
    if (m_page == page || page < 0 || page >= PageCount) {
        return;
    }
    m_page = page;
    rebuild();
}

void LibraryCategoryModel::setIncludeHiddenPlaylists(bool enabled)
{
    if (m_includeHiddenPlaylists == enabled) {
        return;
    }
    m_includeHiddenPlaylists = enabled;
    rebuild();
}

void LibraryCategoryModel::setPlaylistSortOrder(int order)
{
    if (m_playlistSortOrder == order) {
        return;
    }
    m_playlistSortOrder = order;
    if (m_page == Playlists) {
        rebuild();
    }
}

void LibraryCategoryModel::setDetailFilter(int pageKind, const QString &key, const QString &artistName)
{
    m_inDetail = true;
    m_artistDetailTracks = false;
    m_detailPageKind = pageKind;
    m_detailKey = key;
    m_artistName = artistName;  // NEW: store artist name for subtitle
    rebuild();
}

void LibraryCategoryModel::setArtistTracksDetail(const QString &artist)
{
    m_inDetail = true;
    m_artistDetailTracks = true;
    m_detailPageKind = Artists;
    m_detailKey = artist;
    rebuild();
}

void LibraryCategoryModel::clearDetail()
{
    if (!m_inDetail) return;
    m_inDetail = false;
    m_artistDetailTracks = false;
    m_detailPageKind = -1;
    m_detailKey.clear();
    rebuild();
}

int LibraryCategoryModel::sourceRow(int row) const
{
    if (row < 0 || row >= m_entries.size()) {
        return -1;
    }
    return m_entries.at(row).sourceRow;
}

int LibraryCategoryModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QVariant LibraryCategoryModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size()) {
        return QVariant();
    }
    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
        return entry.title; // Accessibility/AT-SPI tetap melihat judul item.
    case LibraryModel::TitleRole:
        return entry.title;
    case LibraryModel::ArtistRole:
        if (!entry.subtitle.isEmpty()) return entry.subtitle;
        if (m_source && entry.sourceRow >= 0)
            return m_source->data(m_source->index(entry.sourceRow, 0), LibraryModel::ArtistRole);
        return entry.subtitle;
    case LibraryModel::AlbumRole:
        if (m_page == Albums && !m_inDetail) return entry.title; // album category row
        if (m_inDetail && m_detailPageKind == Albums) return m_detailKey;
        if (m_source && entry.sourceRow >= 0)
            return m_source->data(m_source->index(entry.sourceRow, 0), LibraryModel::AlbumRole);
        return m_page == Albums ? entry.title : QString();
    case LibraryModel::PathRole:
        if (!entry.path.isEmpty()) {
            return entry.path; // playlist: identitas path (PlaylistsAdapter.java:338-359).
        }
        if (m_source && entry.sourceRow >= 0) {
            return m_source->data(m_source->index(entry.sourceRow, 0), LibraryModel::PathRole);
        }
        return QVariant();
    case Qt::DecorationRole: {
        if (entry.art.isEmpty()) return QVariant();
        if (entry.art.startsWith(QStringLiteral("gaw:"))) {
            return QVariant::fromValue(GeneratedArtwork::generate(entry.art.mid(4), 256));
        }
        // Real file path (album art) or asset name.
        QPixmap px(entry.art);
        if (!px.isNull()) return QVariant::fromValue(px);
        return QVariant::fromValue(AssetManager::pixmap(entry.art));
    }
    case LibraryModel::DurationRole:
        if (m_source && entry.sourceRow >= 0) {
            return m_source->data(m_source->index(entry.sourceRow, 0), LibraryModel::DurationRole);
        }
        return QVariant();
    default:
        return QVariant();
    }
}

int LibraryCategoryModel::detailTrackCount() const
{
    if (!m_source || !m_inDetail) return 0;
    int count = 0;
    const int rows = m_source->rowCount();
    for (int i = 0; i < rows; ++i) {
        const QString artist = m_source->data(m_source->index(i, 0), LibraryModel::ArtistRole).toString();
        const QString album = m_source->data(m_source->index(i, 0), LibraryModel::AlbumRole).toString();
        const QString genre = m_source->data(m_source->index(i, 0), LibraryModel::GenreRole).toString();
        bool match = false;
        if (m_detailPageKind == Artists) match = (artist == m_detailKey);
        else if (m_detailPageKind == Albums) match = (album == m_detailKey);
        else if (m_detailPageKind == Genres) match = (genre == m_detailKey);
        if (match) ++count;
    }
    return count;
}

int LibraryCategoryModel::detailAlbumCount() const
{
    if (!m_source || !m_inDetail || m_detailPageKind != Artists) return 0;
    QSet<QString> albums;
    const int rows = m_source->rowCount();
    for (int i = 0; i < rows; ++i) {
        const QString artist = m_source->data(m_source->index(i, 0), LibraryModel::ArtistRole).toString();
        if (artist != m_detailKey) continue;
        const QString album = m_source->data(m_source->index(i, 0), LibraryModel::AlbumRole).toString();
        if (!album.isEmpty()) albums.insert(album);
    }
    return albums.size();
}

QHash<int, QByteArray> LibraryCategoryModel::roleNames() const
{
    return {
        { LibraryModel::TitleRole, "title" },
        { LibraryModel::ArtistRole, "artist" },
        { LibraryModel::AlbumRole, "album" },
        { LibraryModel::PathRole, "path" },
        { LibraryModel::DurationRole, "duration" }
    };
}

void LibraryCategoryModel::rebuild()
{
    beginResetModel();
    m_entries.clear();

    if (m_source) {
        const int rows = m_source->rowCount();
        if (m_inDetail) {
            if (m_detailPageKind == Playlists) {
                const QStringList members = m_source->playlistMembers(m_detailKey);
                QHash<QString, int> pathToRow;
                for (int i = 0; i < rows; ++i) {
                    pathToRow.insert(m_source->data(m_source->index(i, 0), LibraryModel::PathRole).toString(), i);
                }
                for (const QString &path : members) {
                    const int i = pathToRow.value(path, -1);
                    if (i < 0) continue;
                    const QString art = m_source->data(m_source->index(i, 0), LibraryModel::ArtPathRole).toString();
                    m_entries.append({ m_source->data(m_source->index(i, 0), LibraryModel::TitleRole).toString(),
                                       m_source->data(m_source->index(i, 0), LibraryModel::ArtistRole).toString(),
                                       i, path, art });
                }
            } else if (m_detailPageKind == Artists && !m_artistDetailTracks) {
                // APK ArtistFragment.java:420-457 — header + "All songs" + "Albums" divider + album rows.
                // Track list is a separate screen (ArtistTracksFragment), opened via All songs.
                QHash<QString, Entry> albums;
                int trackCount = 0;
                for (int i = 0; i < rows; ++i) {
                    const QString artist = m_source->data(m_source->index(i, 0), LibraryModel::ArtistRole).toString();
                    if (artist != m_detailKey) continue;
                    ++trackCount;
                    const QString album = m_source->data(m_source->index(i, 0), LibraryModel::AlbumRole).toString();
                    if (album.isEmpty() || albums.contains(album)) continue;
                    const QString artPath = m_source->data(m_source->index(i, 0), LibraryModel::ArtPathRole).toString();
                    const QString art = artPath.isEmpty() ? (QStringLiteral("gaw:") + album) : artPath;
                    // subtitle: show artist name (year not available in model; ADAPTED)
                    albums.insert(album, { album, artist, i, QStringLiteral("artist_album:") + album, art, false });
                }
                // "All songs" row (frag_artist_all_tracks_header.xml / artist_all_tracks)
                m_entries.append({ QStringLiteral("All songs"),
                                   trackCount == 1 ? QStringLiteral("1 song") : QStringLiteral("%1 songs").arg(trackCount),
                                   -1, QStringLiteral("action:artist_all_songs"), QString(), false });
                // Albums divider (listitem_divider_text.xml + music_artist_albums="Albums")
                QStringList albumKeys = albums.keys();
                std::sort(albumKeys.begin(), albumKeys.end(), [](const QString &a, const QString &b) {
                    return a.compare(b, Qt::CaseInsensitive) < 0;
                });
                if (!albumKeys.isEmpty()) {
                    m_entries.append({ QStringLiteral("Albums"), QString(), -1, QStringLiteral("header:albums"), QString(), true });
                    for (const QString &key : albumKeys) {
                        m_entries.append(albums.value(key));
                    }
                }
                // counts for header subtitle (used by view via roles? handled in view)
            } else {
                // NEW: Collect artist name and track count for album detail subtitle
                if (m_detailPageKind == Albums) {
                    QString albumArtist;
                    int albumTrackCount = 0;
                    for (int i = 0; i < rows; ++i) {
                        const QString artist = m_source->data(m_source->index(i, 0), LibraryModel::ArtistRole).toString();
                        const QString album = m_source->data(m_source->index(i, 0), LibraryModel::AlbumRole).toString();
                        if (album == m_detailKey) {
                            albumArtist = artist;
                            ++albumTrackCount;
                        }
                    }
                    m_artistName = albumArtist;
                    m_detailTrackCount = albumTrackCount;
                }

                int trackNo = 0;
                for (int i = 0; i < rows; ++i) {
                    const QString artist = m_source->data(m_source->index(i, 0), LibraryModel::ArtistRole).toString();
                    const QString album = m_source->data(m_source->index(i, 0), LibraryModel::AlbumRole).toString();
                    const QString genre = m_source->data(m_source->index(i, 0), LibraryModel::GenreRole).toString();
                    bool match = false;
                    if (m_detailPageKind == Artists) match = (artist == m_detailKey);
                    else if (m_detailPageKind == Albums) match = (album == m_detailKey);
                    else if (m_detailPageKind == Genres) match = (genre == m_detailKey);
                    if (!match) continue;
                    ++trackNo;
                    QString title = m_source->data(m_source->index(i, 0), LibraryModel::TitleRole).toString();
                    if (m_detailPageKind == Albums) {
                        // APK AlbumTracksAdapter shows track number; metadata track# not in model (ADAPTED: sequential).
                        title = QStringLiteral("%1. %2").arg(trackNo).arg(title);
                    }
                    const QString art = m_source->data(m_source->index(i, 0), LibraryModel::ArtPathRole).toString();
                    m_entries.append({ title, artist, i, QString(), art });
                }
            }
        } else if (m_page == Songs) {
            for (int i = 0; i < rows; ++i) {
                const QString art = m_source->data(m_source->index(i, 0), LibraryModel::ArtPathRole).toString();
                m_entries.append({ m_source->data(m_source->index(i, 0), LibraryModel::TitleRole).toString(),
                                   m_source->data(m_source->index(i, 0), LibraryModel::ArtistRole).toString(),
                                   i, QString(), art });
            }
        } else if (m_page == Albums || m_page == Artists || m_page == Genres) {
            QHash<QString, Entry> seen;
            for (int i = 0; i < rows; ++i) {
                const QString key = m_source->data(m_source->index(i, 0),
                                                   m_page == Albums ? LibraryModel::AlbumRole
                                                   : (m_page == Genres ? LibraryModel::GenreRole
                                                                       : LibraryModel::ArtistRole)).toString();
                if (key.isEmpty() || seen.contains(key)) {
                    continue;
                }
                QString subtitle;
                if (m_page == Albums) {
                    subtitle = m_source->data(m_source->index(i, 0), LibraryModel::ArtistRole).toString();
                } else {
                    subtitle = QStringLiteral("1 song"); // strings.xml:605
                }
                QString art;
                if (m_page == Artists) {
                    art = QStringLiteral("gaw:") + key; // APK GawUtils default artist art from name
                } else if (m_page == Albums) {
                    // Prefer real album art from track; fallback to generated artwork from album name.
                    const QString trackArt = m_source->data(m_source->index(i, 0), LibraryModel::ArtPathRole).toString();
                    art = trackArt.isEmpty() ? (QStringLiteral("gaw:") + key) : trackArt;
                } else if (m_page == Genres) {
                    art = QStringLiteral("list_genre_icn.png"); // APK GenresAdapter default/fallback
                }
                seen.insert(key, { key, subtitle, i, QString(), art });
            }
            if (m_page == Artists || m_page == Genres) {
                for (int i = 0; i < rows; ++i) {
                    const QString value = m_source->data(m_source->index(i, 0),
                                                         m_page == Genres ? LibraryModel::GenreRole
                                                                          : LibraryModel::ArtistRole).toString();
                    auto it = seen.find(value);
                    if (value.isEmpty() || it == seen.end() || it->sourceRow != i) {
                        continue;
                    }
                    int count = 0;
                    for (int j = 0; j < rows; ++j) {
                        const QString v2 = m_source->data(m_source->index(j, 0),
                                                          m_page == Genres ? LibraryModel::GenreRole
                                                                           : LibraryModel::ArtistRole).toString();
                        if (v2 == value) ++count;
                    }
                    it->subtitle = count == 1 ? QStringLiteral("1 song")
                                              : QStringLiteral("%1 songs").arg(count); // strings.xml:604
                }
            }
            QStringList keys = seen.keys();
            // 02c: LibraryArtistsQueryParams.java:12,51-52 dan
            // LibraryAlbumsQueryParams.java:14,40 mengurutkan COLLATE NOCASE.
            // QHash::keys() tidak berurutan, jadi diurutkan eksplisit.
            std::sort(keys.begin(), keys.end(), [](const QString &a, const QString &b) {
                return a.compare(b, Qt::CaseInsensitive) < 0;
            });
            for (const QString &key : keys) {
                m_entries.append(seen.value(key));
            }
        } else if (m_page == Playlists && m_source) {
            // PlaylistsLoader.java:40-44: ALL_INCLUDING_HIDDEN saat mode kelola,
            // ALL_NON_HIDDEN saat normal. SmartPlaylistUtils.java:19-23 (ID 4-7).
            QVector<Entry> smart;
            QVector<Entry> user;
            for (int i = 0; i < m_source->playlistCount(); ++i) {
                if (!m_includeHiddenPlaylists && m_source->playlistHiddenAt(i)) {
                    continue;
                }
                // APK PlaylistsAdapter.java:176-188:
                // Favourites/user => count/Empty playlist (count belum tersedia di Qt model).
                // Smart lain => "Smart playlist".
                const QString path = m_source->playlistPathAt(i);
                const bool isSmart = m_source->isSmartPlaylistAt(i);
                const bool isFavourites = (path == QStringLiteral("smart:4"));
                QString subtitle;
                if (isSmart && !isFavourites) {
                    subtitle = QStringLiteral("Smart playlist"); // strings.xml:821
                } else {
                    // Count member belum tersedia (ADAPTED: belum ada playlist member store).
                    subtitle = QString();
                }
                Entry e{ m_source->playlistNameAt(i), subtitle, -1,
                         path, m_source->playlistArtAt(i), false };
                if (isSmart) {
                    smart.append(e);
                } else {
                    user.append(e);
                }
            }
            // SortOrderDialog.java:46-47 — ALPHABETICAL/RECENT. Smart tetap urutan APK.
            if (m_playlistSortOrder == 0) {
                std::sort(user.begin(), user.end(), [](const Entry &a, const Entry &b) {
                    return a.title.compare(b.title, Qt::CaseInsensitive) < 0;
                });
            }
            // RECENT(1): ADAPTED — tanpa timestamp playlist, pertahankan urutan simpan.
            // APK PlaylistsFragment.java:458-474 menambah section header "My playlists"/"Smart playlists"
            // sebagai list header view. Qt adaptation: header section belum dirender sebagai row non-klik
            // (butuh refactor delegate/view); saat ini hanya urutan smart+user dan subtitle diperbaiki.
            for (const Entry &e : smart) m_entries.append(e);
            for (const Entry &e : user) m_entries.append(e);
        }
        // Genres: APK GenresCursorLoader groups by MediaStore genre. Qt adaptation:
        // group from scanned track tag (genre role) when available.
    }
    endResetModel();
}
