#pragma once

#include <QDBusAbstractAdaptor>
#include <QDBusObjectPath>
#include <QObject>
#include <QString>
#include <QVariantMap>

class QDBusConnection;
class MprisRootAdaptor;
class MprisPlayerAdaptor;

// Desktop adaptation (MPRIS) — bukan parity APK Sony.
// Fondasi org.mpris.MediaPlayer2 + org.mpris.MediaPlayer2.Player untuk Linux.
// Wiring ke PlaybackController dilakukan nanti di shared files (Phase 3 selesai);
// modul ini sengaja tidak bergantung pada PlaybackController/MainWindow.
class MprisController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString playbackStatus READ playbackStatus NOTIFY playbackStatusChanged)
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)
public:
    explicit MprisController(QObject *parent = nullptr);
    ~MprisController() override;

    bool isConnected() const { return m_connected; }
    QString serviceName() const { return m_serviceName; }
    QString playbackStatus() const { return m_playbackStatus; }
    QString currentTitle() const { return m_title; }
    QString currentArtist() const { return m_artist; }
    QString currentAlbum() const { return m_album; }
    qint64 positionUs() const { return m_positionUs; }
    qint64 durationUs() const { return m_durationUs; }
    bool canControl() const { return m_canControl; }

    // Dipanggil oleh integrasi nanti (PlaybackController/koordinator).
    void updatePlaybackStatus(bool playing);
    void setStopped();
    void updateTrack(const QString &title, const QString &artist,
                     const QString &album, const QString &path,
                     qint64 durationMs, const QString &artUrl = QString());
    void updatePosition(qint64 positionMs);
    void updateDuration(qint64 durationMs);
    void updateCanGoNext(bool canGo);
    void updateCanGoPrevious(bool canGo);
    void updateCanPlay(bool canPlay);
    void updateCanPause(bool canPause);
    void updateCanSeek(bool canSeek);
    void setIdentity(const QString &identity);
    void setDesktopEntry(const QString &desktopEntry);
    void notifySeeked(qint64 positionUs);

signals:
    // Sinyal untuk di-wire ke PlaybackController/UI nanti.
    void raiseRequested();
    void quitRequested();
    void playRequested();
    void pauseRequested();
    void playPauseRequested();
    void stopRequested();
    void nextRequested();
    void previousRequested();
    void seekRequested(qint64 offsetUs);
    void setPositionRequested(const QString &trackId, qint64 positionUs);
    void openUriRequested(const QString &uri);

    // Sinyal status untuk GUI widget MPRIS.
    void connectionChanged(bool connected);
    void playbackStatusChanged(const QString &status);
    void metadataChanged();
    void positionChanged(qint64 positionUs);
    void capabilitiesChanged();

private:
    friend class MprisRootAdaptor;
    friend class MprisPlayerAdaptor;

    void emitPropertiesChanged(const QString &iface, const QVariantMap &changed);
    void updateMetadata();
    QString buildTrackId() const;

    bool m_connected = false;
    QString m_serviceName;
    QString m_identity = QStringLiteral("Sony Music");
    QString m_desktopEntry = QStringLiteral("com.sonyericsson.music");

    QString m_playbackStatus = QStringLiteral("Stopped");
    QString m_title;
    QString m_artist;
    QString m_album;
    QString m_path;
    QString m_artUrl;
    QString m_trackId = QStringLiteral("/org/mpris/MediaPlayer2/TrackList/NoTrack");
    qint64 m_durationUs = 0;
    qint64 m_positionUs = 0;
    double m_volume = 1.0;

    bool m_canGoNext = true;
    bool m_canGoPrevious = true;
    bool m_canPlay = true;
    bool m_canPause = true;
    bool m_canSeek = true;
    bool m_canControl = true;

    MprisRootAdaptor *m_rootAdaptor = nullptr;
    MprisPlayerAdaptor *m_playerAdaptor = nullptr;
};

class MprisRootAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2")
    Q_PROPERTY(bool CanQuit READ canQuit)
    Q_PROPERTY(bool CanRaise READ canRaise)
    Q_PROPERTY(bool HasTrackList READ hasTrackList)
    Q_PROPERTY(QString Identity READ identity)
    Q_PROPERTY(QString DesktopEntry READ desktopEntry)
    Q_PROPERTY(QStringList SupportedUriSchemes READ supportedUriSchemes)
    Q_PROPERTY(QStringList SupportedMimeTypes READ supportedMimeTypes)
public:
    explicit MprisRootAdaptor(MprisController *controller);

    bool canQuit() const { return true; }
    bool canRaise() const { return true; }
    bool hasTrackList() const { return false; }
    QString identity() const;
    QString desktopEntry() const;
    QStringList supportedUriSchemes() const;
    QStringList supportedMimeTypes() const;

public slots:
    void Raise();
    void Quit();

private:
    MprisController *m_controller = nullptr;
};

class MprisPlayerAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ playbackStatus)
    Q_PROPERTY(QVariantMap Metadata READ metadata)
    Q_PROPERTY(double Rate READ rate WRITE setRate)
    Q_PROPERTY(double MinimumRate READ minimumRate)
    Q_PROPERTY(double MaximumRate READ maximumRate)
    Q_PROPERTY(double Volume READ volume WRITE setVolume)
    Q_PROPERTY(qint64 Position READ position)
    Q_PROPERTY(bool CanGoNext READ canGoNext)
    Q_PROPERTY(bool CanGoPrevious READ canGoPrevious)
    Q_PROPERTY(bool CanPlay READ canPlay)
    Q_PROPERTY(bool CanPause READ canPause)
    Q_PROPERTY(bool CanSeek READ canSeek)
    Q_PROPERTY(bool CanControl READ canControl)
public:
    explicit MprisPlayerAdaptor(MprisController *controller);

    QString playbackStatus() const;
    QVariantMap metadata() const;
    double rate() const { return 1.0; }
    void setRate(double rate);
    double minimumRate() const { return 1.0; }
    double maximumRate() const { return 1.0; }
    double volume() const;
    void setVolume(double volume);
    qint64 position() const;
    bool canGoNext() const;
    bool canGoPrevious() const;
    bool canPlay() const;
    bool canPause() const;
    bool canSeek() const;
    bool canControl() const;

public slots:
    void Play();
    void Pause();
    void PlayPause();
    void Stop();
    void Next();
    void Previous();
    void Seek(qint64 offsetUs);
    void SetPosition(const QDBusObjectPath &trackId, qint64 positionUs);
    void OpenUri(const QString &uri);

signals:
    void Seeked(qint64 positionUs);

private:
    MprisController *m_controller = nullptr;
};
