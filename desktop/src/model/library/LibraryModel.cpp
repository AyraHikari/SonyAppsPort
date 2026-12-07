#include "LibraryModel.h"
#include "assets/AssetManager.h"

#include <QByteArray>
#include <QDebug>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <QVariant>

#include <algorithm>

namespace {

constexpr int kId3v1Size = 128;

qint64 syncSafe(const QByteArray &bytes, int offset)
{
    qint64 value = 0;
    for (int i = 0; i < 4 && offset + i < bytes.size(); ++i) {
        value = (value << 7) | (static_cast<unsigned char>(bytes.at(offset + i)) & 0x7f);
    }
    return value;
}

QString decodeText(const QByteArray &raw)
{
    if (raw.isEmpty()) {
        return {};
    }
    const int encoding = static_cast<unsigned char>(raw.at(0));
    QByteArray body = raw.mid(1);
    while (body.size() >= 2 && body.endsWith('\0')) {
        body.chop(1);
    }
    QString text;
    switch (encoding) {
    case 0:
        text = QString::fromLatin1(body);
        break;
    case 1: {
        bool little = true;
        if (body.size() >= 2) {
            const unsigned char a = static_cast<unsigned char>(body.at(0));
            const unsigned char b = static_cast<unsigned char>(body.at(1));
            if (a == 0xfe && b == 0xff) {
                little = false;
                body.remove(0, 2);
            } else if (a == 0xff && b == 0xfe) {
                body.remove(0, 2);
            }
        }
        QString utf16 = QString::fromUtf16(reinterpret_cast<const char16_t *>(body.constData()),
                                           body.size() / 2);
        if (!little) {
            for (int i = 0; i < utf16.size(); ++i) {
                const ushort c = utf16.at(i).unicode();
                utf16[i] = QChar(static_cast<ushort>(((c & 0xff) << 8) | (c >> 8)));
            }
        }
        text = utf16;
        break;
    }
    case 2: {
        QString utf16 = QString::fromUtf16(reinterpret_cast<const char16_t *>(body.constData()),
                                           body.size() / 2);
        for (int i = 0; i < utf16.size(); ++i) {
            const ushort c = utf16.at(i).unicode();
            utf16[i] = QChar(static_cast<ushort>(((c & 0xff) << 8) | (c >> 8)));
        }
        text = utf16;
        break;
    }
    case 3:
        text = QString::fromUtf8(body);
        break;
    default:
        text = QString::fromLatin1(body);
        break;
    }
    text.remove(QLatin1Char('\r'));
    return text.trimmed();
}

struct Id3Result {
    QString title;
    QString artist;
    QString album;
    QString genre;
    QByteArray embeddedArt; // APIC/PIC frame
    QString embeddedArtMime;
    qint64 tagBytes = 0;
};

Id3Result readId3v2(QFile &file, const QByteArray &head)
{
    Id3Result result;
    const int version = static_cast<unsigned char>(head.at(3));
    result.tagBytes = 10 + syncSafe(head, 6);
    const qint64 bodySize = qMin<qint64>(result.tagBytes - 10, 8 * 1024 * 1024 - 10);
    if (bodySize <= 0) {
        return result;
    }
    const QByteArray body = file.read(bodySize);
    const bool v24 = version >= 4;
    int offset = 0;
    while (offset + 10 <= body.size()) {
        const QByteArray id = body.mid(offset, 4);
        if (id.isEmpty() || id.at(0) == '\0') {
            break;
        }
        const qint64 frameSize = v24 ? syncSafe(body, offset + 4)
                                     : (static_cast<unsigned char>(body.at(offset + 4)) << 24 |
                                        static_cast<unsigned char>(body.at(offset + 5)) << 16 |
                                        static_cast<unsigned char>(body.at(offset + 6)) << 8 |
                                        static_cast<unsigned char>(body.at(offset + 7)));
        if (frameSize <= 0 || offset + 10 + frameSize > body.size()) {
            break;
        }
        const QByteArray value = body.mid(offset + 10, static_cast<int>(frameSize));
        if (id == "TIT2" && result.title.isEmpty()) {
            result.title = decodeText(value);
        } else if (id == "TPE1" && result.artist.isEmpty()) {
            result.artist = decodeText(value);
        } else if (id == "TALB" && result.album.isEmpty()) {
            result.album = decodeText(value);
        } else if (id == "TCON" && result.genre.isEmpty()) {
            result.genre = decodeText(value);
        } else if (id == "APIC" && result.embeddedArt.isEmpty() && !value.isEmpty()) {
            // ID3v2 APIC: [encoding][mime\0][pic type][desc\0...][data]
            const unsigned char enc = static_cast<unsigned char>(value.at(0));
            int p2 = 1;
            int mimeEnd = value.indexOf('\0', p2);
            if (mimeEnd > p2) {
                result.embeddedArtMime = QString::fromLatin1(value.mid(p2, mimeEnd - p2));
                p2 = mimeEnd + 1;
                if (p2 < value.size()) {
                    p2++; // picture type
                    // description: null-terminated, encoding dependent (0/3 = 1 byte, 1/2 = 2 bytes)
                    if (enc == 1 || enc == 2) {
                        while (p2 + 1 < value.size()) { if (value.at(p2) == '\0' && value.at(p2+1) == '\0') { p2 += 2; break; } p2 += 2; }
                    } else {
                        int de = value.indexOf('\0', p2);
                        p2 = (de >= 0) ? de + 1 : p2;
                    }
                    if (p2 < value.size()) result.embeddedArt = value.mid(p2);
                }
            }
        }
        offset += 10 + static_cast<int>(frameSize);
    }
    return result;
}

void readId3v1(QFile &file, QString &title, QString &artist, QString &album, QString &genre)
{
    if (file.size() < kId3v1Size || !file.seek(file.size() - kId3v1Size)) {
        return;
    }
    const QByteArray tail = file.read(kId3v1Size);
    if (tail.size() != kId3v1Size || !tail.startsWith("TAG")) {
        return;
    }
    const auto field = [&tail](int offset, int length) {
        return QString::fromLatin1(tail.mid(offset, length)).trimmed();
    };
    if (title.isEmpty()) title = field(3, 30);
    if (artist.isEmpty()) artist = field(33, 30);
    if (album.isEmpty()) album = field(63, 30);
    (void)genre; // ID3v1 genre is numeric index; skip mapping for now.
}

// Estimasi CBR dari header frame MPEG pertama. VBR hanya aproksimasi;
// tetap lebih berguna daripada "00:00" untuk daftar antrean.
qint64 estimateMp3Duration(QFile &file, qint64 tagBytes)
{
    const qint64 limit = qMin<qint64>(file.size(), 4 * 1024 * 1024);
    file.seek(qMin(tagBytes, limit));
    QByteArray buffer = file.read(static_cast<int>(limit - qMin(tagBytes, limit)));
    static const int kBitrates[] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320};
    static const int kRates[] = {44100, 48000, 32000};
    for (int i = 0; i + 4 <= buffer.size(); ++i) {
        const unsigned char a = static_cast<unsigned char>(buffer.at(i));
        const unsigned char b = static_cast<unsigned char>(buffer.at(i + 1));
        if (a != 0xff || (b & 0xe0) != 0xe0) {
            continue;
        }
        const int bitrateIndex = (b >> 4) & 0x0f;
        const int rateIndex = (b >> 2) & 0x03;
        if (bitrateIndex <= 0 || bitrateIndex >= 15 || rateIndex == 3) {
            continue;
        }
        const int bitrate = kBitrates[bitrateIndex] * 1000;
        const int sampleRate = kRates[rateIndex];
        const qint64 payload = file.size() - tagBytes - kId3v1Size;
        if (payload > 0 && bitrate > 0 && sampleRate > 0) {
            // payload*8/bitrate is seconds; durationMs field is milliseconds
            // (found by runtime verification: all MP3 rows showed 00:00).
            return payload * 8 * 1000 / bitrate;
        }
        return 0;
    }
    return 0;
}

qint64 wavDuration(QFile &file)
{
    file.seek(0);
    const QByteArray head = file.read(44);
    if (head.size() < 44 || !head.startsWith("RIFF") || !head.mid(8, 4).startsWith("WAVE")) {
        return 0;
    }
    int byteRate = 0;
    int dataBytes = 0;
    for (int pos = 12; pos + 8 <= head.size(); pos += 8) {
        const QByteArray id = head.mid(pos, 4);
        const quint32 size = static_cast<unsigned char>(head.at(pos + 4)) |
                             (static_cast<unsigned char>(head.at(pos + 5)) << 8) |
                             (static_cast<unsigned char>(head.at(pos + 6)) << 16) |
                             (static_cast<unsigned char>(head.at(pos + 7)) << 24);
        if (id == "fmt " && pos + 16 <= head.size()) {
            byteRate = static_cast<unsigned char>(head.at(pos + 8)) |
                       (static_cast<unsigned char>(head.at(pos + 9)) << 8) |
                       (static_cast<unsigned char>(head.at(pos + 10)) << 16) |
                       (static_cast<unsigned char>(head.at(pos + 11)) << 24);
        } else if (id == "data") {
            dataBytes = static_cast<int>(size);
        }
    }
    return byteRate > 0 ? static_cast<qint64>(dataBytes) * 1000 / byteRate : 0;
}

qint64 flacDuration(QFile &file)
{
    file.seek(0);
    const QByteArray head = file.read(42);
    if (head.size() < 42 || !head.startsWith("fLaC")) {
        return 0;
    }
    const unsigned char b = static_cast<unsigned char>(head.at(4));
    if ((b & 0x7f) != 0) {
        return 0;
    }
    const qint64 blockLen = (static_cast<qint64>(static_cast<unsigned char>(head.at(5))) << 16) |
                            (static_cast<unsigned char>(head.at(6)) << 8) |
                            static_cast<unsigned char>(head.at(7));
    if (blockLen < 18 || head.size() < 8 + 18) {
        return 0;
    }
    const int sampleRate = (static_cast<unsigned char>(head.at(18)) << 12) |
                           (static_cast<unsigned char>(head.at(19)) << 4) |
                           ((static_cast<unsigned char>(head.at(20)) >> 4) & 0x0f);
    const qint64 samples = ((static_cast<qint64>(static_cast<unsigned char>(head.at(21)) & 0x0f) << 32) |
                            (static_cast<qint64>(static_cast<unsigned char>(head.at(22)) << 24)) |
                            (static_cast<qint64>(static_cast<unsigned char>(head.at(23)) << 16)) |
                            (static_cast<qint64>(static_cast<unsigned char>(head.at(24)) << 8)) |
                            static_cast<unsigned char>(head.at(25)));
    return sampleRate > 0 ? samples * 1000 / sampleRate : 0;
}

QString saveEmbeddedArt(const QString &audioPath, const QByteArray &data, const QString &mime)
{
    if (data.isEmpty()) return {};
    const QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/albumart");
    QDir().mkpath(cacheDir);
    QString ext = QStringLiteral(".jpg");
    const QString m = mime.toLower();
    if (m.contains("png")) ext = QStringLiteral(".png");
    else if (m.contains("webp")) ext = QStringLiteral(".webp");
    const QString hash = QString::fromLatin1(QCryptographicHash::hash(audioPath.toUtf8(), QCryptographicHash::Md5).toHex());
    const QString out = cacheDir + QLatin1Char('/') + hash + ext;
    if (QFileInfo::exists(out)) return out;
    QFile f(out);
    if (f.open(QIODevice::WriteOnly)) { f.write(data); f.close(); return out; }
    return {};
}

// APK: AlbumArtUtils.getAlbumArtUri(artist,album) -> MusicInfoStore.Albums content URI.
// Desktop adaptation: cari cover di folder yang sama (faithful to "album art" intent).
QString resolveAlbumArt(const QString &audioPath)
{
    const QDir dir = QFileInfo(audioPath).absoluteDir();
    const QStringList names = {
        QStringLiteral("cover"), QStringLiteral("folder"), QStringLiteral("album"),
        QStringLiteral("front"), QStringLiteral("AlbumArt"), QStringLiteral("albumart"),
        QStringLiteral("thumb")
    };
    const QStringList exts = { QStringLiteral(".jpg"), QStringLiteral(".jpeg"), QStringLiteral(".png"), QStringLiteral(".webp") };
    for (const QString &n : names) {
        for (const QString &e : exts) {
            const QString f = dir.filePath(n + e);
            if (QFileInfo::exists(f)) return f;
        }
    }
    // any image with "cover"/"album"/"folder" in name
    const QFileInfoList imgs = dir.entryInfoList({QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"), QStringLiteral("*.png"), QStringLiteral("*.webp")}, QDir::Files);
    for (const QFileInfo &fi : imgs) {
        const QString lower = fi.fileName().toLower();
        if (lower.contains("cover") || lower.contains("album") || lower.contains("folder") || lower.contains("front")) return fi.absoluteFilePath();
    }
    if (!imgs.isEmpty()) return imgs.first().absoluteFilePath();
    return {};
}

QStringList defaultDirectories()
{
    const QByteArray env = qgetenv("SONY_MUSIC_SCAN_DIRS");
    if (!env.isEmpty()) {
        QStringList result;
        for (const QByteArray &part : env.split(':')) {
            const QString dir = QString::fromLocal8Bit(part).trimmed();
            if (!dir.isEmpty()) {
                result.append(dir);
            }
        }
        return result;
    }
    QStringList result;
    for (const QString &dir : QStandardPaths::standardLocations(QStandardPaths::MusicLocation)) {
        if (!dir.isEmpty()) {
            result.append(dir);
        }
    }
    return result;
}

} // namespace

LibraryModel::LibraryModel(QObject *parent) : QAbstractListModel(parent)
{
    scan(defaultDirectories());
    loadPlaylists();
}

// BAG-2 (ADR-008, legacy BAG-02 library) / legacy BAG-09 (pra-ADR-008, data/backend; TODO: konfirmasi padanan ADR-008) — SmartPlaylistUtils.java:19-23 (ID 5/6/7/4). Nama dari
// strings.xml:693,678,673,674; art dari drawable-nodpi yang sama.
void LibraryModel::loadPlaylists()
{
    m_playlists.clear();
    m_playlists.append({ QStringLiteral("Recently played"), QStringLiteral("smart:5"),
                         QStringLiteral("music_lib_recently_played_playlist.jpg"), false, true });
    m_playlists.append({ QStringLiteral("Newly added"), QStringLiteral("smart:6"),
                         QStringLiteral("music_lib_newly_added_playlist.jpg"), false, true });
    m_playlists.append({ QStringLiteral("Most played"), QStringLiteral("smart:7"),
                         QStringLiteral("music_lib_most_played_playlist.jpg"), false, true });
    m_playlists.append({ QStringLiteral("Favorites"), QStringLiteral("smart:4"),
                         QStringLiteral("music_lib_playlist_favourites.jpg"), false, true });

    // ADAPTED: SQLite MusicInfoStore → QSettings (legacy BAG-09 pra-ADR-008 dibuka dengan izin
    // khusus 2026-11-30). Kunci merepresentasikan IS_HIDDEN & daftar playlist.
    const QSettings settings(QStringLiteral("SonyMusic"), QStringLiteral("Desktop"));
    const QStringList names = settings.value(QStringLiteral("playlists/user")).toStringList();
    for (const QString &name : names) {
        if (name.isEmpty()) {
            continue;
        }
        m_playlists.append({ name, QStringLiteral("user:") + name,
                             QStringLiteral("music_list_default_album.png"), false, false });
    }
    const QStringList hiddenList = settings.value(QStringLiteral("playlists/hidden")).toStringList();
    const QSet<QString> hidden(hiddenList.begin(), hiddenList.end());
    for (Playlist &playlist : m_playlists) {
        playlist.hidden = hidden.contains(playlist.path);
    }
}

void LibraryModel::persistPlaylists()
{
    QSettings settings(QStringLiteral("SonyMusic"), QStringLiteral("Desktop"));
    QStringList names;
    QStringList hidden;
    for (const Playlist &playlist : m_playlists) {
        if (!playlist.smart) {
            names.append(playlist.name);
        }
        if (playlist.hidden) {
            hidden.append(playlist.path);
        }
    }
    settings.setValue(QStringLiteral("playlists/user"), names);
    settings.setValue(QStringLiteral("playlists/hidden"), hidden);
}

int LibraryModel::playlistCount() const { return m_playlists.size(); }

QString LibraryModel::playlistNameAt(int row) const
{
    return (row >= 0 && row < m_playlists.size()) ? m_playlists.at(row).name : QString();
}

QString LibraryModel::playlistPathAt(int row) const
{
    return (row >= 0 && row < m_playlists.size()) ? m_playlists.at(row).path : QString();
}

QString LibraryModel::playlistArtAt(int row) const
{
    return (row >= 0 && row < m_playlists.size()) ? m_playlists.at(row).art : QString();
}

bool LibraryModel::playlistHiddenAt(int row) const
{
    return row >= 0 && row < m_playlists.size() && m_playlists.at(row).hidden;
}

bool LibraryModel::isSmartPlaylistAt(int row) const
{
    return row >= 0 && row < m_playlists.size() && m_playlists.at(row).smart;
}

void LibraryModel::setPlaylistHidden(const QString &path, bool hidden)
{
    bool changed = false;
    for (Playlist &playlist : m_playlists) {
        if (playlist.path == path && playlist.hidden != hidden) {
            playlist.hidden = hidden;
            changed = true;
        }
    }
    if (!changed) {
        return;
    }
    persistPlaylists();
    // D-B09-NEW-08: playlist-only mutation; tracks unchanged.
    // Out-of-scope playlist views must listen to playlistsChanged().
    emit playlistsChanged();
}

QString LibraryModel::createPlaylist(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }
    const QString path = QStringLiteral("user:") + trimmed;
    for (const Playlist &playlist : m_playlists) {
        if (playlist.path == path) {
            return path; // PlaylistNameDialog menolak nama duplikat.
        }
    }
    m_playlists.append({ trimmed, path, QStringLiteral("music_list_default_album.png"), false, false });
    persistPlaylists();
    emit playlistsChanged();
    return path;
}

bool LibraryModel::renamePlaylist(const QString &path, const QString &newName)
{
    const QString trimmed = newName.trimmed();
    if (trimmed.isEmpty() || !path.startsWith(QStringLiteral("user:"))) return false;
    const QString newPath = QStringLiteral("user:") + trimmed;
    if (newPath == path) return true;
    for (const Playlist &pl : m_playlists) {
        if (pl.path == newPath) return false; // duplikat
    }
    for (Playlist &pl : m_playlists) {
        if (pl.path == path && !pl.smart) {
            pl.name = trimmed;
            pl.path = newPath;
            persistPlaylists();
            emit playlistsChanged();
            return true;
        }
    }
    return false;
}

bool LibraryModel::deletePlaylist(const QString &path)
{
    if (!path.startsWith(QStringLiteral("user:"))) return false;
    for (int i = 0; i < m_playlists.size(); ++i) {
        if (m_playlists.at(i).path == path && !m_playlists.at(i).smart) {
            m_playlists.removeAt(i);
            persistPlaylists();
            QSettings settings(QStringLiteral("SonyMusic"), QStringLiteral("Desktop"));
            settings.remove(QStringLiteral("playlists/members/") + path);
            emit playlistsChanged();
            return true;
        }
    }
    return false;
}

QStringList LibraryModel::playlistMembers(const QString &playlistPath) const
{
    if (playlistPath.startsWith(QStringLiteral("smart:"))) {
        // SmartPlaylistUtils.java: Recently/Newly/Most/Favorites. ADAPTED: no playback history DB.
        if (playlistPath == QStringLiteral("smart:6")) {
            // Newly added: newest files by mtime (approx), limit 50.
            QList<QPair<qint64, QString>> items;
            for (const Track &t : m_tracks) {
                const qint64 mtime = QFileInfo(t.path).lastModified().toMSecsSinceEpoch();
                items.append({mtime, t.path});
            }
            std::sort(items.begin(), items.end(), [](const auto &a, const auto &b){ return a.first > b.first; });
            QStringList out;
            for (int i = 0; i < items.size() && i < 50; ++i) out.append(items.at(i).second);
            return out;
        }
        // smart:5 recently played, smart:7 most played, smart:4 favorites -> need history/favorites state.
        return {};
    }
    const QSettings settings(QStringLiteral("SonyMusic"), QStringLiteral("Desktop"));
    return settings.value(QStringLiteral("playlists/members/") + playlistPath).toStringList();
}

bool LibraryModel::addToPlaylist(const QString &playlistPath, const QString &trackPath)
{
    if (!playlistPath.startsWith(QStringLiteral("user:")) || trackPath.isEmpty()) return false;
    QSettings settings(QStringLiteral("SonyMusic"), QStringLiteral("Desktop"));
    const QString key = QStringLiteral("playlists/members/") + playlistPath;
    QStringList members = settings.value(key).toStringList();
    if (members.contains(trackPath)) return true;
    members.append(trackPath);
    settings.setValue(key, members);
    emit playlistsChanged();
    return true;
}

void LibraryModel::scan(const QStringList &directories)
{
    beginResetModel();
    m_tracks.clear();

    QStringList dirs = directories;
    if (dirs.isEmpty()) {
        dirs = defaultDirectories();
    }
    QStringList files;
    for (const QString &dirPath : dirs) {
        if (!QDir(dirPath).exists()) {
            continue;
        }
        QDirIterator it(dirPath,
                        {"*.mp3", "*.m4a", "*.aac", "*.flac", "*.ogg", "*.oga", "*.opus", "*.wav"},
                        QDir::Files | QDir::Readable | QDir::NoSymLinks,
                        QDirIterator::Subdirectories);
        while (it.hasNext()) {
            files.append(it.next());
        }
    }
    std::sort(files.begin(), files.end());

    for (const QString &path : files) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            continue;
        }
        QString title;
        QString artist;
        QString album;
        QString genre;
        qint64 duration = -1; // D-ADR008-DURATION-02: unknown until a parser below computes one
        qint64 tagBytes = 0;
        const QByteArray head = file.read(10);
        QByteArray embeddedArt;
        QString embeddedArtMime;
        const bool isMp3 = head.startsWith("ID3") || path.endsWith(QLatin1String(".mp3"), Qt::CaseInsensitive);
        if (isMp3 && head.startsWith("ID3") && head.size() == 10) {
            const Id3Result id3 = readId3v2(file, head);
            title = id3.title;
            artist = id3.artist;
            album = id3.album;
            genre = id3.genre;
            tagBytes = id3.tagBytes;
            embeddedArt = id3.embeddedArt;
            embeddedArtMime = id3.embeddedArtMime;
        }
        readId3v1(file, title, artist, album, genre);
        file.close();
        if (isMp3) {
            QFile again(path);
            if (again.open(QIODevice::ReadOnly)) {
                duration = estimateMp3Duration(again, tagBytes);
            }
        } else if (path.endsWith(QLatin1String(".wav"), Qt::CaseInsensitive)) {
            QFile again(path);
            if (again.open(QIODevice::ReadOnly)) duration = wavDuration(again);
        } else if (path.endsWith(QLatin1String(".flac"), Qt::CaseInsensitive)) {
            QFile again(path);
            if (again.open(QIODevice::ReadOnly)) duration = flacDuration(again);
        }
        if (duration <= 0) duration = -1; // parsers return 0 on failure -> unknown sentinel
        const QString base = QFileInfo(path).completeBaseName();
        const QString nativePath = QDir::toNativeSeparators(path);
        QString artPath = saveEmbeddedArt(nativePath, embeddedArt, embeddedArtMime);
        if (artPath.isEmpty()) artPath = resolveAlbumArt(nativePath);
        m_tracks.append({title.isEmpty() ? base : title,
                         artist.isEmpty() ? QStringLiteral("Unknown artist") : artist,
                         album.isEmpty() ? QStringLiteral("Unknown album") : album,
                         genre.trimmed(),
                         nativePath,
                         artPath,
                         duration});
    }
    endResetModel();
    // D-B09-NEW-08: track source reset; distinct from playlist-only mutations.
    emit tracksReset();
    if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
        qDebug().noquote() << QStringLiteral("SCAN_FINISHED=%1").arg(m_tracks.size());
    }
    emit scanFinished(m_tracks.size());
}

int LibraryModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_tracks.size();
}

QVariant LibraryModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_tracks.size()) {
        return {};
    }
    const Track &track = m_tracks.at(index.row());
    switch (role) {
    case TitleRole: return track.title;
    case ArtistRole: return track.artist;
    case AlbumRole: return track.album;
    case GenreRole: return track.genre;
    case PathRole: return track.path;
    case DurationRole: return track.durationMs;
    case ArtPathRole: return track.artPath;
    case Qt::DisplayRole:
        return track.artist.isEmpty() ? track.title
                                      : QStringLiteral("%1 — %2").arg(track.title, track.artist);
    case Qt::DecorationRole: {
        // APK: album art via AlbumArtUtils/MusicInfoStore; desktop: resolved file, fallback default.
        if (!track.artPath.isEmpty()) {
            const QPixmap px(track.artPath);
            if (!px.isNull()) return px;
        }
        return AssetManager::pixmap(QStringLiteral("music_list_default_album.png"));
    }
    default: return {};
    }
}

QHash<int, QByteArray> LibraryModel::roleNames() const
{
    return {
        {TitleRole, "title"},
        {ArtistRole, "artist"},
        {AlbumRole, "album"},
        {GenreRole, "genre"},
        {PathRole, "path"},
        {DurationRole, "duration"}
    };
}

QString LibraryModel::pathAt(int row) const
{
    return (row >= 0 && row < m_tracks.size()) ? m_tracks.at(row).path : QString();
}

qint64 LibraryModel::durationAt(int row) const
{
    return (row >= 0 && row < m_tracks.size()) ? m_tracks.at(row).durationMs : 0;
}
