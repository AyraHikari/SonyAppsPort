#pragma once
#include <QObject>
#include <QProcess>
#include <QTimer>

#include <functional>

#include "model/library/LibraryModel.h"

// BAG-9 (ADR-008) / ADR-007: Audacious-only penuh.
// GUI Sony tetap 100%; backend playback/control memakai Audacious/audtool.
// Tidak ada fallback Qt Multimedia. Jika audacious/audtool tidak tersedia,
// error/status dilaporkan secara eksplisit.

class PlaybackController : public QObject
{
    Q_OBJECT
public:
    // 0=repeat all, 1=repeat one, 2=repeat off — urutan sama dengan RepeatButton
    // pada full_player.xml / PlayerView. GUI contract tetap.
    enum RepeatMode { RepeatAll = 0, RepeatOne = 1, RepeatOff = 2 };
    Q_ENUM(RepeatMode)

    explicit PlaybackController(QObject *parent = nullptr);
    ~PlaybackController() override;

    void setModel(LibraryModel *model);
    int currentIndex() const { return m_currentIndex; }
    bool isPlaying() const;
    RepeatMode repeatMode() const { return m_repeatMode; }
    bool shuffle() const { return m_shuffle; }
    qreal volume() const { return m_volume; }
    bool isBuffering() const { return m_buffering; }
    int trackCount() const { return m_trackCount; }

public slots:
    void playIndex(int index);
    void play(); // D1 APK: IMediaPlaybackStub.play / MSG_PLAY
    void pause(); // D1 APK: IMediaPlaybackStub.pause / MSG_PAUSE
    void togglePlayback();
    void next();
    void previous();
    void seekTo(qint64 positionMs);
    void setQueuePosition(int index, bool startPlaying); // D1 APK: setQueuePosition(i,startPlaying)
    void setShuffle(bool enabled);
    void cycleRepeat();
    void setVolume(qreal volume);

signals:
    void trackChanged(int index, const QString &title, const QString &artist,
                      const QString &album, const QString &path);
    void playingChanged(bool playing);
    void positionChanged(qint64 positionMs);
    void durationChanged(qint64 durationMs);
    void shuffleChanged(bool enabled);
    void repeatChanged(int mode);
    void bufferingChanged(bool buffering);
    void errorOccurred(const QString &message);
    void volumeChanged(qreal volume);
    void trackCountChanged(int count);

private:
    void emitTrack();
    int nextIndex(bool forward) const;
    void resetPlaybackState(bool stopBackend);

    // Audacious/audtool backend (A2: async, non-blocking GUI path)
    bool backendReady() const;
    void startAudaciousHeadlessIfNeeded();
    void shutdownAudaciousIfOwned();
    void disableAudaciousMprisIfOwned();
    void runAudtoolAsync(const QStringList &args,
                         std::function<void(bool ok, const QString &out)> onFinished = {},
                         bool reportError = true);
    void runAudtoolFireAndForget(const QStringList &args);
    void pollAudtool();
    void syncAudtoolPlaylistAsync(std::function<void(bool ok)> onDone);
    void playIndexAudtool(int index);
    void requestAudtoolStatusSync();
    void applyAudtoolRepeatMode(RepeatMode mode);
    void applyAudtoolShuffle(bool enabled);
    void reportBackendError(const QString &message);

    LibraryModel *m_model = nullptr;
    int m_currentIndex = -1;
    RepeatMode m_repeatMode = RepeatAll;
    bool m_shuffle = false;

    // D-B09-NEW-08: for track-reset resume by path (model rows replaced on scan).
    QString m_currentPath;
    QString m_preResetPath;

    // True hanya bila app ini yang benar-benar memulai audacious --headless.
    // Jangan set true jika audacious sudah berjalan milik user/session lain.
    bool m_startedAudacious = false;
    // True bila takeover Audacious eksternal gagal; cegah retry takeover berulang (Step 1 1A-shutdown).
    bool m_audaciousExternalDetected = false;
    bool m_audtoolAvailable = false;
    // Guard sekali: matikan plugin MPRIS Audacious runtime-only saat kita own session,
    // agar tidak konflik identitas dengan MPRIS Sony Music kita.
    bool m_audaciousMprisDisabled = false;
    QTimer *m_pollTimer = nullptr;
    bool m_lastPlaying = false;
    qint64 m_lastPosition = -1;
    qint64 m_lastDuration = -1;
    int m_lastAudtoolIndex = -1;
    bool m_playlistSynced = false;
    bool m_pollInFlight = false;
    bool m_playlistSyncInFlight = false;
    int m_pendingAudtoolJump = -1;

    // Phase 4 UI wiring state (BAG-9 ADR-008, legacy BAG-09 backend): dedupe by state to avoid duplicate emits.
    bool m_buffering = false;
    qreal m_volume = 1.0;
    int m_trackCount = 0;
    QString m_lastError;
};
