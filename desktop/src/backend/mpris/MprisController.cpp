#include "MprisController.h"

#include "assets/AssetManager.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QFileInfo>
#include <QHash>
#include <QUrl>

namespace {

const QString kObjectPath = QStringLiteral("/org/mpris/MediaPlayer2");
const QString kPlayerIface = QStringLiteral("org.mpris.MediaPlayer2.Player");
const QString kRootIface = QStringLiteral("org.mpris.MediaPlayer2");
const QString kNoTrack = QStringLiteral("/org/mpris/MediaPlayer2/TrackList/NoTrack");

QString sanitizeServicePart(const QString &in)
{
    QString out;
    out.reserve(in.size());
    for (const QChar c : in) {
        if (c.isLetterOrNumber() || c == QLatin1Char('_'))
            out.append(c);
        else
            out.append(QLatin1Char('_'));
    }
    if (out.isEmpty())
        out = QStringLiteral("sony_music");
    return out;
}

} // namespace

static QVariantMap buildMetadataMap(const QString &trackId, const QString &title,
                                    const QString &artist, const QString &album,
                                    const QString &path, qint64 durationUs,
                                    const QString &artUrl);

MprisController::MprisController(QObject *parent)
    : QObject(parent)
{
    const QString base = QStringLiteral("org.mpris.MediaPlayer2.sony_music");
    QString service = base;
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        m_connected = false;
        m_serviceName = service;
        emit connectionChanged(false);
        return;
    }

    if (!bus.registerService(service)) {
        service = base + QStringLiteral(".instance")
                  + sanitizeServicePart(QString::number(QCoreApplication::applicationPid()));
        if (!bus.registerService(service)) {
            m_connected = false;
            m_serviceName = service;
            emit connectionChanged(false);
            return;
        }
    }

    m_serviceName = service;
    m_rootAdaptor = new MprisRootAdaptor(this);
    m_playerAdaptor = new MprisPlayerAdaptor(this);

    const bool ok = bus.registerObject(kObjectPath, this,
                                       QDBusConnection::ExportAdaptors
                                           | QDBusConnection::ExportAllProperties
                                           | QDBusConnection::ExportAllSignals
                                           | QDBusConnection::ExportAllSlots);
    m_connected = ok;
    emit connectionChanged(m_connected);
    if (m_connected) {
        updateMetadata();
        emitPropertiesChanged(kPlayerIface, {
            {QStringLiteral("PlaybackStatus"), playbackStatus()},
            {QStringLiteral("Metadata"),
             QVariant::fromValue(buildMetadataMap(m_trackId, m_title, m_artist, m_album,
                                                  m_path, m_durationUs, m_artUrl))},
            {QStringLiteral("CanGoNext"), m_canGoNext},
            {QStringLiteral("CanGoPrevious"), m_canGoPrevious},
            {QStringLiteral("CanPlay"), m_canPlay},
            {QStringLiteral("CanPause"), m_canPause},
            {QStringLiteral("CanSeek"), m_canSeek},
            {QStringLiteral("CanControl"), m_canControl},
        });
    }
}

MprisController::~MprisController()
{
    if (m_connected) {
        QDBusConnection bus = QDBusConnection::sessionBus();
        bus.unregisterObject(kObjectPath);
        if (!m_serviceName.isEmpty())
            bus.unregisterService(m_serviceName);
    }
}

void MprisController::setIdentity(const QString &identity)
{
    if (identity.isEmpty() || m_identity == identity)
        return;
    m_identity = identity;
    emitPropertiesChanged(kRootIface, {{QStringLiteral("Identity"), m_identity}});
}

void MprisController::setDesktopEntry(const QString &desktopEntry)
{
    if (desktopEntry.isEmpty() || m_desktopEntry == desktopEntry)
        return;
    m_desktopEntry = desktopEntry;
    emitPropertiesChanged(kRootIface, {{QStringLiteral("DesktopEntry"), m_desktopEntry}});
}

QString MprisController::buildTrackId() const
{
    if (m_path.isEmpty() && m_title.isEmpty())
        return kNoTrack;
    const quint64 key = qHash(m_path.isEmpty() ? m_title + m_artist + m_album : m_path);
    return QStringLiteral("/org/mpris/MediaPlayer2/Track/%1").arg(key);
}

void MprisController::updateMetadata()
{
    m_trackId = buildTrackId();
}

static QString defaultAlbumArtUrl()
{
    static const QString resolved = []() {
        // APK evidence: res/drawable-nodpi/musicplayer_library_default_album.png
        // (ADR-008 Step 2A fallback, ADAPTED for KDE MPRIS mpris:artUrl).
        const AssetManager::ResolveResult r = AssetManager::resolve(
            QStringLiteral("musicplayer_library_default_album"), QStringLiteral("drawable"));
        if (!r.ok())
            return QString();
        const QFileInfo fi(r.resolvedPath);
        if (!fi.exists() || !fi.isFile())
            return QString();
        return QUrl::fromLocalFile(fi.absoluteFilePath()).toString();
    }();
    return resolved;
}

static QVariantMap buildMetadataMap(const QString &trackId, const QString &title,
                                    const QString &artist, const QString &album,
                                    const QString &path, qint64 durationUs,
                                    const QString &artUrl)
{
    QVariantMap md;
    md.insert(QStringLiteral("mpris:trackid"), QVariant::fromValue(QDBusObjectPath(trackId)));
    if (durationUs > 0)
        md.insert(QStringLiteral("mpris:length"), static_cast<qlonglong>(durationUs));
    if (!title.isEmpty())
        md.insert(QStringLiteral("xesam:title"), title);
    if (!artist.isEmpty())
        md.insert(QStringLiteral("xesam:artist"), QStringList{artist});
    if (!album.isEmpty())
        md.insert(QStringLiteral("xesam:album"), album);
    if (!path.isEmpty()) {
        const QUrl url = QUrl::fromLocalFile(path);
        md.insert(QStringLiteral("xesam:url"), url.toString());
    }
    const QString effectiveArtUrl = artUrl.isEmpty() ? defaultAlbumArtUrl() : artUrl;
    if (!effectiveArtUrl.isEmpty())
        md.insert(QStringLiteral("mpris:artUrl"), effectiveArtUrl);
    return md;
}

void MprisController::notifySeeked(qint64 positionUs)
{
    m_positionUs = qMax<qint64>(0, positionUs);
    if (m_playerAdaptor)
        emit m_playerAdaptor->Seeked(m_positionUs);
    emit positionChanged(m_positionUs);
}

void MprisController::updateTrack(const QString &title, const QString &artist,
                                  const QString &album, const QString &path,
                                  qint64 durationMs, const QString &artUrl)
{
    m_title = title;
    m_artist = artist;
    m_album = album;
    m_path = path;
    m_artUrl = artUrl;
    m_durationUs = qMax<qint64>(0, durationMs) * 1000;
    updateMetadata();
    emit metadataChanged();
    emitPropertiesChanged(kPlayerIface, QVariantMap{
        {QStringLiteral("Metadata"), QVariant::fromValue(buildMetadataMap(m_trackId, m_title, m_artist, m_album, m_path, m_durationUs, m_artUrl))},
    });
}

void MprisController::updatePlaybackStatus(bool playing)
{
    const QString next = playing ? QStringLiteral("Playing") : QStringLiteral("Paused");
    if (m_title.isEmpty() && m_path.isEmpty()) {
        if (m_playbackStatus == QStringLiteral("Stopped"))
            return;
        m_playbackStatus = QStringLiteral("Stopped");
    } else {
        if (m_playbackStatus == next)
            return;
        m_playbackStatus = next;
    }
    emit playbackStatusChanged(m_playbackStatus);
    emitPropertiesChanged(kPlayerIface, {
        {QStringLiteral("PlaybackStatus"), m_playbackStatus},
    });
}

void MprisController::setStopped()
{
    if (m_playbackStatus == QStringLiteral("Stopped"))
        return;
    m_playbackStatus = QStringLiteral("Stopped");
    emit playbackStatusChanged(m_playbackStatus);
    emitPropertiesChanged(kPlayerIface, {
        {QStringLiteral("PlaybackStatus"), m_playbackStatus},
    });
}

void MprisController::updatePosition(qint64 positionMs)
{
    m_positionUs = qMax<qint64>(0, positionMs) * 1000;
    emit positionChanged(m_positionUs);
}

void MprisController::updateDuration(qint64 durationMs)
{
    const qint64 next = qMax<qint64>(0, durationMs) * 1000;
    if (m_durationUs == next)
        return;
    m_durationUs = next;
    updateMetadata();
    emit metadataChanged();
    emitPropertiesChanged(kPlayerIface, QVariantMap{
        {QStringLiteral("Metadata"), QVariant::fromValue(buildMetadataMap(m_trackId, m_title, m_artist, m_album, m_path, m_durationUs, m_artUrl))},
    });
}

void MprisController::updateCanGoNext(bool canGo)
{
    if (m_canGoNext == canGo) return;
    m_canGoNext = canGo;
    emit capabilitiesChanged();
    emitPropertiesChanged(kPlayerIface, {{QStringLiteral("CanGoNext"), m_canGoNext}});
}

void MprisController::updateCanGoPrevious(bool canGo)
{
    if (m_canGoPrevious == canGo) return;
    m_canGoPrevious = canGo;
    emit capabilitiesChanged();
    emitPropertiesChanged(kPlayerIface, {{QStringLiteral("CanGoPrevious"), m_canGoPrevious}});
}

void MprisController::updateCanPlay(bool canPlay)
{
    if (m_canPlay == canPlay) return;
    m_canPlay = canPlay;
    emit capabilitiesChanged();
    emitPropertiesChanged(kPlayerIface, {{QStringLiteral("CanPlay"), m_canPlay}});
}

void MprisController::updateCanPause(bool canPause)
{
    if (m_canPause == canPause) return;
    m_canPause = canPause;
    emit capabilitiesChanged();
    emitPropertiesChanged(kPlayerIface, {{QStringLiteral("CanPause"), m_canPause}});
}

void MprisController::updateCanSeek(bool canSeek)
{
    if (m_canSeek == canSeek) return;
    m_canSeek = canSeek;
    emit capabilitiesChanged();
    emitPropertiesChanged(kPlayerIface, {{QStringLiteral("CanSeek"), m_canSeek}});
}

void MprisController::emitPropertiesChanged(const QString &iface, const QVariantMap &changed)
{
    if (!m_connected || changed.isEmpty())
        return;
    QDBusMessage msg = QDBusMessage::createSignal(kObjectPath,
                                                  QStringLiteral("org.freedesktop.DBus.Properties"),
                                                  QStringLiteral("PropertiesChanged"));
    msg << iface << changed << QStringList{};
    QDBusConnection::sessionBus().send(msg);
}

// ---- Root adaptor ----

MprisRootAdaptor::MprisRootAdaptor(MprisController *controller)
    : QDBusAbstractAdaptor(controller), m_controller(controller)
{
}

QString MprisRootAdaptor::identity() const { return m_controller->m_identity; }
QString MprisRootAdaptor::desktopEntry() const { return m_controller->m_desktopEntry; }

QStringList MprisRootAdaptor::supportedUriSchemes() const
{
    return {QStringLiteral("file")};
}

QStringList MprisRootAdaptor::supportedMimeTypes() const
{
    return {QStringLiteral("audio/mpeg"), QStringLiteral("audio/flac"),
            QStringLiteral("audio/ogg"), QStringLiteral("audio/wav"),
            QStringLiteral("audio/mp4"), QStringLiteral("audio/x-m4a")};
}

void MprisRootAdaptor::Raise() { emit m_controller->raiseRequested(); }
void MprisRootAdaptor::Quit() { emit m_controller->quitRequested(); }

// ---- Player adaptor ----

MprisPlayerAdaptor::MprisPlayerAdaptor(MprisController *controller)
    : QDBusAbstractAdaptor(controller), m_controller(controller)
{
}

QString MprisPlayerAdaptor::playbackStatus() const { return m_controller->m_playbackStatus; }

QVariantMap MprisPlayerAdaptor::metadata() const
{
    return buildMetadataMap(m_controller->m_trackId, m_controller->m_title,
                            m_controller->m_artist, m_controller->m_album,
                            m_controller->m_path, m_controller->m_durationUs,
                            m_controller->m_artUrl);
}

void MprisPlayerAdaptor::setRate(double rate)
{
    Q_UNUSED(rate); // Rate 1.0 only; MPRIS spec allows ignoring unsupported set.
}

double MprisPlayerAdaptor::volume() const { return m_controller->m_volume; }

void MprisPlayerAdaptor::setVolume(double volume)
{
    const double clamped = qBound(0.0, volume, 1.0);
    if (qFuzzyCompare(m_controller->m_volume, clamped))
        return;
    m_controller->m_volume = clamped;
    m_controller->emitPropertiesChanged(kPlayerIface, {{QStringLiteral("Volume"), m_controller->m_volume}});
}

qint64 MprisPlayerAdaptor::position() const { return m_controller->m_positionUs; }
bool MprisPlayerAdaptor::canGoNext() const { return m_controller->m_canGoNext && m_controller->m_canControl; }
bool MprisPlayerAdaptor::canGoPrevious() const { return m_controller->m_canGoPrevious && m_controller->m_canControl; }
bool MprisPlayerAdaptor::canPlay() const { return m_controller->m_canPlay && m_controller->m_canControl; }
bool MprisPlayerAdaptor::canPause() const { return m_controller->m_canPause && m_controller->m_canControl; }
bool MprisPlayerAdaptor::canSeek() const { return m_controller->m_canSeek && m_controller->m_canControl; }
bool MprisPlayerAdaptor::canControl() const { return m_controller->m_canControl; }

void MprisPlayerAdaptor::Play()
{
    if (!canControl()) return;
    emit m_controller->playRequested();
}

void MprisPlayerAdaptor::Pause()
{
    if (!canControl()) return;
    emit m_controller->pauseRequested();
}

void MprisPlayerAdaptor::PlayPause()
{
    if (!canControl()) return;
    emit m_controller->playPauseRequested();
}

void MprisPlayerAdaptor::Stop()
{
    if (!canControl()) return;
    emit m_controller->stopRequested();
}

void MprisPlayerAdaptor::Next()
{
    if (!canControl()) return;
    emit m_controller->nextRequested();
}

void MprisPlayerAdaptor::Previous()
{
    if (!canControl()) return;
    emit m_controller->previousRequested();
}

void MprisPlayerAdaptor::Seek(qint64 offsetUs)
{
    if (!canSeek()) return;
    emit m_controller->seekRequested(offsetUs);
}

void MprisPlayerAdaptor::SetPosition(const QDBusObjectPath &trackId, qint64 positionUs)
{
    if (!canSeek()) return;
    if (trackId.path() != m_controller->m_trackId)
        return;
    if (positionUs < 0 || (m_controller->m_durationUs > 0 && positionUs > m_controller->m_durationUs))
        return;
    emit m_controller->setPositionRequested(trackId.path(), positionUs);
}

void MprisPlayerAdaptor::OpenUri(const QString &uri)
{
    if (!canControl()) return;
    emit m_controller->openUriRequested(uri);
}
