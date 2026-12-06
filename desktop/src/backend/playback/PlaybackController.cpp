#include "PlaybackController.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QThread>
#include <QTimer>
#include <QUrl>

#include <memory>
#include <utility>

namespace {
bool audtoolAvailable()
{
    static const bool ok = !QStandardPaths::findExecutable(QStringLiteral("audtool")).isEmpty();
    return ok;
}

bool audaciousAvailable()
{
    return !QStandardPaths::findExecutable(QStringLiteral("audacious")).isEmpty();
}

bool audaciousRespondsQuickly()
{
    // Probe ringan: audtool merespons hanya jika audacious sedang berjalan.
    // Timeout pendek untuk menghindari blocking GUI lama; ini dipakai saat init/retry start.
    QProcess probe;
    probe.start(QStringLiteral("audtool"), {QStringLiteral("playback-status")});
    if (!probe.waitForFinished(250)) {
        probe.kill();
        probe.waitForFinished(100);
        return false;
    }
    return probe.exitStatus() == QProcess::NormalExit && probe.exitCode() == 0;
}

QString repeatModeName(PlaybackController::RepeatMode mode)
{
    switch (mode) {
    case PlaybackController::RepeatAll:
        return QStringLiteral("ALL");
    case PlaybackController::RepeatOne:
        return QStringLiteral("ONE");
    case PlaybackController::RepeatOff:
        return QStringLiteral("OFF");
    }
    return QStringLiteral("UNKNOWN");
}
}

PlaybackController::PlaybackController(QObject *parent)
    : QObject(parent)
{
    // ADR-007 (2026-12-04): Audacious-only penuh. Tidak ada fallback Qt Multimedia.
    m_audtoolAvailable = audtoolAvailable();
    if (!m_audtoolAvailable) {
        reportBackendError(QStringLiteral("Audacious backend required: audtool not found in PATH."));
    } else {
        qInfo() << "[PlaybackController] Audacious-only backend (audtool available)";
    }

    // App exit: jika kita yang men-start audacious --headless, shutdown saat quit.
    // Idempotent; jangan matikan Audacious milik user (guard m_startedAudacious).
    if (auto *app = QCoreApplication::instance()) {
        connect(app, &QCoreApplication::aboutToQuit, this, [this]() {
            shutdownAudaciousIfOwned();
        });
    }

    startAudaciousHeadlessIfNeeded();
    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(500);
    connect(m_pollTimer, &QTimer::timeout, this, &PlaybackController::pollAudtool);
    m_pollTimer->start();
}

PlaybackController::~PlaybackController()
{
    // Idempotent; aman bila aboutToQuit sudah memanggilnya.
    shutdownAudaciousIfOwned();
}

bool PlaybackController::backendReady() const
{
    return m_audtoolAvailable;
}

void PlaybackController::reportBackendError(const QString &message)
{
    if (message.isEmpty()) return;
    if (message != m_lastError) {
        m_lastError = message;
        qWarning() << "[PlaybackController]" << message;
        emit errorOccurred(message);
    }
}

static bool disableMpris2InAudaciousPluginRegistry()
{
    // Patch 1b (user-confirmed, permanent): cegah Audacious memuat MPRIS2 plugin
    // saat startup owned headless, karena Audacious 4.4.2 dapat tetap mengekspor
    // org.mpris.MediaPlayer2.audacious di D-Bus meski plugin-disable runtime sukses.
    const QString regPath = QDir::homePath() + QStringLiteral("/.config/audacious/plugin-registry");
    QFile f(regPath);
    if (!f.exists()) {
        qInfo() << "[PlaybackController] Audacious plugin-registry not found, skip mpris2 pre-disable:" << regPath;
        return false;
    }
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;
    QString content = QString::fromUtf8(f.readAll());
    f.close();

    const QString needle = QStringLiteral("general /usr/lib/x86_64-linux-gnu/audacious/General/mpris2.so");
    const int pos = content.indexOf(needle);
    if (pos < 0) {
        // Fallback: locate any mpris2.so general entry
        const int alt = content.indexOf(QStringLiteral("mpris2.so"));
        if (alt < 0) return false;
    }
    int blockStart = content.indexOf(needle);
    if (blockStart < 0) blockStart = content.indexOf(QStringLiteral("mpris2.so"));
    if (blockStart < 0) return false;
    int blockEnd = content.indexOf(QStringLiteral("\ngeneral "), blockStart + 1);
    if (blockEnd < 0) blockEnd = content.size();
    QString block = content.mid(blockStart, blockEnd - blockStart);
    if (!block.contains(QStringLiteral("enabled 1")))
        return block.contains(QStringLiteral("enabled 0")); // already disabled
    block.replace(QStringLiteral("enabled 1"), QStringLiteral("enabled 0"));
    content.replace(blockStart, blockEnd - blockStart, block);

    if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return false;
    f.write(content.toUtf8());
    f.close();
    qInfo() << "[PlaybackController] Disabled mpris2 in Audacious plugin-registry (permanent):" << regPath;
    return true;
}

void PlaybackController::startAudaciousHeadlessIfNeeded()
{
    if (!m_audtoolAvailable || !audaciousAvailable()) {
        reportBackendError(QStringLiteral("Audacious backend required: audacious/audtool not available."));
        return;
    }
    if (m_startedAudacious)
        return;

    // 1A-shutdown (user-confirmed, Step 1): jika Audacious eksternal terdeteksi,
    // lakukan shutdown best-effort lalu ambil alih sebagai owned headless backend,
    // agar hanya Sony Music MPRIS yang muncul di KDE.
    const auto externalAudaciousRunning = []() -> bool {
        if (audaciousRespondsQuickly())
            return true;
        QProcess pgrep;
        pgrep.start(QStringLiteral("pgrep"), {QStringLiteral("-x"), QStringLiteral("audacious")});
        return pgrep.waitForFinished(250) && pgrep.exitStatus() == QProcess::NormalExit
            && pgrep.exitCode() == 0;
    };

    if (m_audaciousExternalDetected || externalAudaciousRunning()) {
        m_audaciousExternalDetected = false;
        qInfo() << "[PlaybackController] External Audacious detected; attempting best-effort audtool shutdown to claim owned headless backend";
        const bool shutdownSent = QProcess::startDetached(QStringLiteral("audtool"), {QStringLiteral("shutdown")});
        if (!shutdownSent) {
            qWarning() << "[PlaybackController] Failed to send audtool shutdown for external Audacious; will still wait briefly for exit";
        } else {
            qInfo() << "[PlaybackController] audtool shutdown sent for external Audacious";
        }

        // Bounded wait for exit (init infrequent; small blocking waits acceptable).
        bool exited = false;
        for (int i = 0; i < 12; ++i) {
            QThread::msleep(250);
            QProcess pgrep;
            pgrep.start(QStringLiteral("pgrep"), {QStringLiteral("-x"), QStringLiteral("audacious")});
            const bool running = pgrep.waitForFinished(250)
                && pgrep.exitStatus() == QProcess::NormalExit
                && pgrep.exitCode() == 0;
            if (!running) {
                exited = true;
                break;
            }
        }

        if (!exited) {
            m_audaciousExternalDetected = true;
            reportBackendError(QStringLiteral(
                "Audacious backend takeover failed: external Audacious did not exit after audtool shutdown. "
                "Audacious-only backend; not falling back to another backend."));
            return;
        }
        qInfo() << "[PlaybackController] External Audacious exited; starting owned audacious --headless";
    }

    // Patch 1b (user-confirmed, permanent off): disable MPRIS2 before launch so
    // Audacious does not register org.mpris.MediaPlayer2.audacious on D-Bus.
    disableMpris2InAudaciousPluginRegistry();

    // Start detached; hanya claim ownership jika kita yang memulai.
    const bool started = QProcess::startDetached(QStringLiteral("audacious"), {QStringLiteral("--headless")});
    if (started) {
        m_startedAudacious = true;
        m_audaciousExternalDetected = false;
        qInfo() << "[PlaybackController] audacious --headless started by Sony Music app; ownership claimed for managed shutdown";
        // Runtime-only: kurangi konflik identitas MPRIS ganda.
        disableAudaciousMprisIfOwned();
    } else {
        reportBackendError(QStringLiteral("Failed to start audacious --headless (Audacious-only backend)."));
    }
}

void PlaybackController::disableAudaciousMprisIfOwned()
{
    // Hanya saat backend audtool aktif dan session kita yang kelola.
    // Patch 1: audacious --headless bisa belum siap menerima audtool tepat setelah start;
    // retry bounded agar MPRIS Audacious benar-benar off (1 MPRIS Sony saja).
    if (!m_audtoolAvailable || !m_startedAudacious || m_audaciousMprisDisabled)
        return;

    for (int attempt = 0; attempt < 10; ++attempt) {
        QProcess probe;
        probe.start(QStringLiteral("audtool"), {QStringLiteral("playback-status")});
        const bool ready = probe.waitForFinished(300)
            && probe.exitStatus() == QProcess::NormalExit
            && probe.exitCode() == 0;
        if (ready) {
            QProcess disable;
            disable.start(QStringLiteral("audtool"), {QStringLiteral("plugin-enable"),
                                                      QStringLiteral("mpris2"), QStringLiteral("off")});
            const bool finished = disable.waitForFinished(500);
            const bool ok = finished
                && disable.exitStatus() == QProcess::NormalExit
                && disable.exitCode() == 0;
            if (ok) {
                m_audaciousMprisDisabled = true;
                qInfo() << "[PlaybackController] Disabled Audacious MPRIS (plugin-enable mpris2 off), attempt"
                        << (attempt + 1);
                return;
            }
            qWarning() << "[PlaybackController] audtool plugin-enable mpris2 off failed, attempt"
                       << (attempt + 1)
                       << "finished=" << finished;
        }
        QThread::msleep(250);
    }

    qWarning() << "[PlaybackController] Failed to disable Audacious MPRIS after bounded retries; "
                  "Sony Music MPRIS may coexist with Audacious MPRIS";
}

void PlaybackController::shutdownAudaciousIfOwned()
{
    // Idempotent. Jangan block. Jangan matikan Audacious user: hanya jika kita yang start.
    if (!m_startedAudacious)
        return;
    m_startedAudacious = false;
    m_audaciousMprisDisabled = false;
    const bool sent = QProcess::startDetached(QStringLiteral("audtool"), {QStringLiteral("shutdown")});
    qInfo() << "[PlaybackController] audtool shutdown (owned session, fire-and-forget):" << (sent ? "sent" : "failed-to-start");
}

// ADR-007 (Audacious-only): Qt Multimedia fallback removed.
void PlaybackController::setModel(LibraryModel *model)
{
    if (m_model == model)
        return;
    if (m_model)
        disconnect(m_model, nullptr, this, nullptr);
    m_model = model;
    m_playlistSynced = false;
    m_playlistSyncInFlight = false;
    m_pendingAudtoolJump = -1;
    m_preResetPath.clear();
    if (m_model) {
        // D-B09-NEW-08: capture current path before track reset (scan clears rows).
        connect(m_model, &QAbstractItemModel::modelAboutToBeReset, this, [this]() {
            m_preResetPath = m_currentPath;
        });
        // D-B09-NEW-08: playlist-only mutations emit playlistsChanged(), not
        // tracksReset(). Only reset/stop playback when the active track is gone.
        connect(m_model, &LibraryModel::tracksReset, this, [this]() {
            m_playlistSynced = false;
            m_playlistSyncInFlight = false;
            m_pendingAudtoolJump = -1;

            const int newCount = m_model ? m_model->rowCount() : 0;
            if (newCount != m_trackCount) {
                m_trackCount = newCount;
                emit trackCountChanged(m_trackCount);
            }

            const QString previousPath = m_preResetPath;
            m_preResetPath.clear();
            if (!previousPath.isEmpty() && m_model) {
                for (int i = 0; i < m_model->rowCount(); ++i) {
                    if (m_model->pathAt(i) == previousPath) {
                        // Track still exists: keep playback, update index.
                        m_currentIndex = i;
                        m_lastAudtoolIndex = i;
                        emitTrack();
                        // Playlist stale setelah scan; jangan resync paksa saat playback aktif
                        // karena --playlist-clear bisa menghentikan audio. Resync akan
                        // terjadi saat playIndexAudtool berikutnya.
                        m_playlistSynced = false;
                        return;
                    }
                }
            }

            // No valid active track remains; stop/reset consistently (A5).
            resetPlaybackState(true);
        }, Qt::QueuedConnection);
    }

    const int newCount = m_model ? m_model->rowCount() : 0;
    if (newCount != m_trackCount) {
        m_trackCount = newCount;
        emit trackCountChanged(m_trackCount);
    }
}

void PlaybackController::resetPlaybackState(bool stopBackend)
{
    // A5: saat stop/reset emit playing=false, position 0, duration 0, track -1.
    if (stopBackend) {
        runAudtoolFireAndForget({QStringLiteral("--playback-stop")});
    }

    m_currentIndex = -1;
    m_lastAudtoolIndex = -1;
    m_lastPosition = 0;
    m_lastDuration = 0;
    const bool wasPlaying = m_lastPlaying;
    m_lastPlaying = false;
    m_currentPath.clear();
    const bool wasBuffering = m_buffering;
    m_buffering = false;

    emitTrack(); // trackChanged(-1, "", "", "", "")
    if (wasPlaying)
        emit playingChanged(false);
    if (wasBuffering)
        emit bufferingChanged(false);
    emit positionChanged(0);
    emit durationChanged(0);
}

bool PlaybackController::isPlaying() const
{
    return m_lastPlaying;
}

void PlaybackController::emitTrack()
{
    QString title;
    QString artist;
    QString album;
    QString path;
    if (m_model && m_currentIndex >= 0 && m_currentIndex < m_model->rowCount()) {
        const QModelIndex index = m_model->index(m_currentIndex, 0);
        title = m_model->data(index, LibraryModel::TitleRole).toString();
        artist = m_model->data(index, LibraryModel::ArtistRole).toString();
        album = m_model->data(index, LibraryModel::AlbumRole).toString();
        path = m_model->data(index, LibraryModel::PathRole).toString();
    }
    m_currentPath = path;
    emit trackChanged(m_currentIndex, title, artist, album, path);
}

int PlaybackController::nextIndex(bool forward) const
{
    const int count = m_model ? m_model->rowCount() : 0;
    if (count <= 0)
        return -1;
    if (m_shuffle && count > 1) {
        int candidate = m_currentIndex;
        int guard = 0;
        while (candidate == m_currentIndex && guard++ < 8) {
            candidate = QRandomGenerator::global()->bounded(count);
        }
        if (candidate == m_currentIndex)
            candidate = (m_currentIndex + 1) % count;
        return candidate;
    }
    if (forward) {
        const int next = m_currentIndex + 1;
        if (next >= count)
            return m_repeatMode == RepeatOff ? m_currentIndex : 0;
        return next;
    }
    const int previous = m_currentIndex - 1;
    if (previous < 0)
        return m_repeatMode == RepeatOff ? 0 : count - 1;
    return previous;
}

void PlaybackController::runAudtoolAsync(const QStringList &args,
                                         std::function<void(bool ok, const QString &out)> onFinished,
                                         bool reportError)
{
    // A2: async, no waitForFinished in GUI path.
    auto *p = new QProcess(this);
    auto cb = std::make_shared<std::function<void(bool, const QString &)>>(std::move(onFinished));
    connect(p, &QProcess::finished, this,
            [this, p, cb, args, reportError](int exitCode, QProcess::ExitStatus status) {
                const bool ok = (status == QProcess::NormalExit && exitCode == 0);
                const QString out = QString::fromLocal8Bit(p->readAllStandardOutput()).trimmed();
                const QString err = QString::fromLocal8Bit(p->readAllStandardError()).trimmed();
                if (!ok) {
                    qWarning() << "[PlaybackController] audtool failed" << args << "exit" << exitCode << "status" << status << err;
                    if (reportError) {
                        const QString msg = QStringLiteral("audtool %1 failed").arg(args.value(0));
                        if (msg != m_lastError) {
                            m_lastError = msg;
                            emit errorOccurred(msg);
                        }
                    }
                }
                if (cb && *cb) {
                    auto fn = std::move(*cb);
                    *cb = nullptr;
                    fn(ok, out);
                }
                p->deleteLater();
            });
    connect(p, &QProcess::errorOccurred, this, [this, p, cb, args, reportError](QProcess::ProcessError e) {
        qWarning() << "[PlaybackController] audtool error" << args << e;
        if (reportError) {
            const QString msg = QStringLiteral("audtool %1 error").arg(args.value(0));
            if (msg != m_lastError) {
                m_lastError = msg;
                emit errorOccurred(msg);
            }
        }
        // errorOccurred may be followed by finished in some Qt cases; guard double callback.
        if (e == QProcess::FailedToStart) {
            if (cb && *cb) {
                auto fn = std::move(*cb);
                *cb = nullptr;
                fn(false, {});
            }
            p->deleteLater();
        }
    });
    p->start(QStringLiteral("audtool"), args);
}

void PlaybackController::runAudtoolFireAndForget(const QStringList &args)
{
    // A2: fire-and-forget async; no wait.
    runAudtoolAsync(args, {});
}

void PlaybackController::syncAudtoolPlaylistAsync(std::function<void(bool ok)> onDone)
{
    if (!m_model) {
        if (onDone)
            onDone(false);
        return;
    }
    if (m_playlistSynced) {
        if (onDone)
            onDone(true);
        return;
    }
    if (m_playlistSyncInFlight) {
        // Satu sync in-flight; panggil onDone setelah sync selesai lewat pending jump path.
        // Simpan callback sederhana: chain via pending jump sudah ada; untuk kasus lain, jalankan nanti.
        // Untuk determinisme, kita tetap antre onDone dengan QTimer singleShot check.
        auto *retry = new QTimer(this);
        retry->setSingleShot(true);
        connect(retry, &QTimer::timeout, this, [this, onDone = std::move(onDone), retry]() {
            retry->deleteLater();
            syncAudtoolPlaylistAsync(onDone);
        });
        retry->start(100);
        return;
    }

    m_playlistSyncInFlight = true;
    m_playlistSynced = false;
    runAudtoolAsync({QStringLiteral("--playlist-clear")}, [this, onDone = std::move(onDone)](bool okClear, const QString &) mutable {
        if (!okClear || !m_model) {
            m_playlistSyncInFlight = false;
            if (onDone)
                onDone(false);
            return;
        }

        struct State {
            int i = 0;
            int count = 0;
        };
        auto st = std::make_shared<State>();
        st->count = m_model->rowCount();

        auto step = std::make_shared<std::function<void()>>();
        *step = [this, st, step, onDone = std::move(onDone)]() mutable {
            if (!m_model) {
                m_playlistSyncInFlight = false;
                if (onDone)
                    onDone(false);
                return;
            }
            while (st->i < st->count) {
                const QString path = m_model->pathAt(st->i);
                ++st->i;
                if (path.isEmpty())
                    continue;
                const QUrl url = QUrl::fromLocalFile(path);
                runAudtoolAsync({QStringLiteral("--playlist-addurl"), url.toString()},
                                [this, step](bool, const QString &) {
                                    (*step)();
                                });
                return; // tunggu callback
            }
            m_playlistSyncInFlight = false;
            m_playlistSynced = true;
            if (onDone)
                onDone(true);
        };
        (*step)();
    });
}

void PlaybackController::playIndexAudtool(int index)
{
    if (!m_model || index < 0 || index >= m_model->rowCount())
        return;

    if (!m_audtoolAvailable) {
        reportBackendError(QStringLiteral("Audacious backend required: audtool not found."));
        return;
    }
    startAudaciousHeadlessIfNeeded();
    m_currentIndex = index;
    emitTrack();

    const int target = index;
    m_pendingAudtoolJump = target;
    syncAudtoolPlaylistAsync([this, target](bool ok) {
        if (!ok) {
            reportBackendError(QStringLiteral("Audacious playlist sync failed."));
            return;
        }
        if (m_pendingAudtoolJump != target)
            return; // request lebih baru menggantikan.
        // audtool playlist-jump expects 1-based position.
        runAudtoolAsync({QStringLiteral("--playlist-jump"), QString::number(target + 1)},
                        [this, target](bool okJump, const QString &) {
                            if (!okJump) {
                                reportBackendError(QStringLiteral("Audacious jump failed for index %1.").arg(target));
                                return;
                            }
                            runAudtoolFireAndForget({QStringLiteral("--playback-play")});
                            // Audtool has no buffering signal; best-effort clear on known play.
                            if (m_buffering) {
                                m_buffering = false;
                                emit bufferingChanged(false);
                            }
                            if (m_lastPlaying != true) {
                                m_lastPlaying = true;
                                emit playingChanged(true);
                            }
                        });
    });
}

void PlaybackController::pollAudtool()
{
    // A2: polling non-blocking, tidak waitForFinished.
    if (!m_audtoolAvailable || m_pollInFlight)
        return;
    m_pollInFlight = true;

    struct PollState {
        int pending = 4;
    };
    auto st = std::make_shared<PollState>();
    auto done = [this, st]() {
        st->pending--;
        if (st->pending <= 0)
            m_pollInFlight = false;
    };

    runAudtoolAsync({QStringLiteral("--playback-status")}, [this, done](bool ok, const QString &out) {
        if (m_audtoolAvailable && ok) {
            const bool playing = (out.trimmed() == QStringLiteral("playing"));
            // Audtool has no buffering signal; best-effort clear when status is known.
            if (m_buffering) {
                m_buffering = false;
                emit bufferingChanged(false);
            }
            if (playing != m_lastPlaying) {
                m_lastPlaying = playing;
                emit playingChanged(playing);
            }
        }
        done();
    }, false);

    runAudtoolAsync({QStringLiteral("--current-song-output-length-seconds")}, [this, done](bool ok, const QString &out) {
        if (m_audtoolAvailable && ok) {
            bool okPos = false;
            const qint64 pos = qint64(out.toDouble(&okPos) * 1000.0);
            if (okPos && pos != m_lastPosition) {
                m_lastPosition = pos;
                emit positionChanged(pos);
            }
        }
        done();
    }, false);

    runAudtoolAsync({QStringLiteral("--current-song-length-seconds")}, [this, done](bool ok, const QString &out) {
        if (m_audtoolAvailable && ok) {
            bool okLen = false;
            const qint64 len = qint64(out.toDouble(&okLen) * 1000.0);
            if (okLen && len != m_lastDuration) {
                m_lastDuration = len;
                emit durationChanged(len);
            }
        }
        done();
    }, false);

    runAudtoolAsync({QStringLiteral("--playlist-position")}, [this, done](bool ok, const QString &out) {
        if (m_audtoolAvailable && ok) {
            bool okIdx = false;
            const int idx = out.toInt(&okIdx) - 1; // audtool 1-based
            if (okIdx && idx >= 0 && idx != m_lastAudtoolIndex) {
                m_lastAudtoolIndex = idx;
                if (idx != m_currentIndex) {
                    m_currentIndex = idx;
                    emitTrack();
                }
            }
        }
        done();
    }, false);
}

void PlaybackController::requestAudtoolStatusSync()
{
    // Best-effort readback untuk A3; non-blocking.
    if (!m_audtoolAvailable)
        return;
    runAudtoolAsync({QStringLiteral("--playlist-shuffle-status")}, [this](bool ok, const QString &out) {
        if (!m_audtoolAvailable || !ok)
            return;
        const QString v = out.trimmed().toLower();
        bool known = false;
        bool enabled = m_shuffle;
        if (v == QStringLiteral("on") || v == QStringLiteral("true") || v == QStringLiteral("1")) {
            enabled = true;
            known = true;
        } else if (v == QStringLiteral("off") || v == QStringLiteral("false") || v == QStringLiteral("0")) {
            enabled = false;
            known = true;
        }
        if (known && enabled != m_shuffle) {
            m_shuffle = enabled;
            emit shuffleChanged(m_shuffle);
        }
    }, false);

    // Repeat: audtool biasanya expose repeat dan repeat-song. Mapping deterministik best-effort.
    runAudtoolAsync({QStringLiteral("--playlist-repeat-status")}, [this](bool okRep, const QString &repOut) {
        if (!m_audtoolAvailable || !okRep)
            return;
        const QString rep = repOut.trimmed().toLower();
        const bool repeatOn = (rep == QStringLiteral("on") || rep == QStringLiteral("true") || rep == QStringLiteral("1"));
        runAudtoolAsync({QStringLiteral("--playlist-repeat-song-status")}, [this, repeatOn](bool okSong, const QString &songOut) {
            if (!m_audtoolAvailable)
                return;
            RepeatMode target = m_repeatMode;
            if (okSong) {
                const QString song = songOut.trimmed().toLower();
                const bool songOn = (song == QStringLiteral("on") || song == QStringLiteral("true") || song == QStringLiteral("1"));
                if (songOn)
                    target = RepeatOne;
                else if (repeatOn)
                    target = RepeatAll;
                else
                    target = RepeatOff;
            } else {
                // Batasan audtool: jika repeat-song status tidak ada, hanya bedakan ALL/OFF.
                target = repeatOn ? RepeatAll : RepeatOff;
                if (m_repeatMode == RepeatOne) {
                    qWarning() << "[PlaybackController] audtool repeat-song status unavailable; RepeatOne cannot be verified";
                }
            }
            if (target != m_repeatMode) {
                m_repeatMode = target;
                emit repeatChanged(static_cast<int>(m_repeatMode));
            }
        }, false);
    }, false);
}

void PlaybackController::applyAudtoolShuffle(bool enabled)
{
    // A3: jangan toggle buta; query status lalu toggle hanya bila perlu.
    runAudtoolAsync({QStringLiteral("--playlist-shuffle-status")}, [this, enabled](bool ok, const QString &out) {
        if (!m_audtoolAvailable) return;
        if (!ok) {
            qWarning() << "[PlaybackController] cannot read audtool shuffle status; leaving GUI state, audtool may be desynced";
            return;
        }
        const QString v = out.trimmed().toLower();
        const bool current = (v == QStringLiteral("on") || v == QStringLiteral("true") || v == QStringLiteral("1"));
        if (current != enabled)
            runAudtoolFireAndForget({QStringLiteral("--playlist-shuffle-toggle")});
    });
}

void PlaybackController::applyAudtoolRepeatMode(RepeatMode mode)
{
    // A3: mapping 3-state deterministik best-effort.
    // APK Repeat 0=OFF,1=ALL,2=ONE default ALL. GUI enum kami: RepeatAll=0,RepeatOne=1,RepeatOff=2.
    // Kami menjaga GUI contract; ke audtool kami kirim state absolut berbasis status readback.
    runAudtoolAsync({QStringLiteral("--playlist-repeat-status")}, [this, mode](bool okRep, const QString &repOut) {
        if (!m_audtoolAvailable) return;
        if (!okRep) {
            qWarning() << "[PlaybackController] cannot read audtool repeat status; repeat may be desynced";
            return;
        }
        const bool repeatOn = (repOut.trimmed().toLower() == QStringLiteral("on") || repOut.trimmed().toLower() == QStringLiteral("true") || repOut.trimmed().toLower() == QStringLiteral("1"));
        const bool wantRepeatOn = (mode == RepeatAll || mode == RepeatOne);
        if (repeatOn != wantRepeatOn)
            runAudtoolFireAndForget({QStringLiteral("--playlist-repeat-toggle")});

        runAudtoolAsync({QStringLiteral("--playlist-repeat-song-status")}, [this, mode](bool okSong, const QString &songOut) {
            if (!m_audtoolAvailable) return;
            if (!okSong) {
                if (mode == RepeatOne)
                    qWarning() << "[PlaybackController] audtool repeat-song status unavailable; RepeatOne cannot be guaranteed";
                return;
            }
            const bool songOn = (songOut.trimmed().toLower() == QStringLiteral("on") || songOut.trimmed().toLower() == QStringLiteral("true") || songOut.trimmed().toLower() == QStringLiteral("1"));
            const bool wantSongOn = (mode == RepeatOne);
            if (songOn != wantSongOn)
                runAudtoolFireAndForget({QStringLiteral("--playlist-repeat-song-toggle")});
        });
    });
}

void PlaybackController::playIndex(int index)
{
    // BAG-9 / ADR-007 Audacious-only
    if (!m_audtoolAvailable) {
        reportBackendError(QStringLiteral("Audacious backend required: audtool not found."));
        return;
    }
    playIndexAudtool(index);
}

void PlaybackController::play()
{
    // D1 APK: IMediaPlaybackStub.play / ServiceStubHandler MSG_PLAY
    if (!m_audtoolAvailable) {
        reportBackendError(QStringLiteral("Audacious backend required: audtool not found."));
        return;
    }
    if (m_currentIndex < 0) {
        playIndex(0);
        return;
    }
    if (!isPlaying())
        runAudtoolFireAndForget({QStringLiteral("--playback-play")});
}

void PlaybackController::pause()
{
    // D1 APK: IMediaPlaybackStub.pause / ServiceStubHandler MSG_PAUSE
    if (!m_audtoolAvailable) {
        reportBackendError(QStringLiteral("Audacious backend required: audtool not found."));
        return;
    }
    if (isPlaying())
        runAudtoolFireAndForget({QStringLiteral("--playback-pause")});
}

void PlaybackController::setQueuePosition(int index, bool startPlaying)
{
    // D1 APK: IMediaPlaybackStub.setQueuePosition(int, boolean startPlaying)
    if (!m_audtoolAvailable) {
        reportBackendError(QStringLiteral("Audacious backend required: audtool not found."));
        return;
    }
    if (!m_model || index < 0 || index >= m_model->rowCount())
        return;
    if (startPlaying) {
        playIndex(index);
        return;
    }
    // Select without starting: update current index/track metadata; do not force play.
    m_currentIndex = index;
    emitTrack();
}

void PlaybackController::togglePlayback()
{
    if (!m_audtoolAvailable) {
        reportBackendError(QStringLiteral("Audacious backend required: audtool not found."));
        return;
    }
    if (m_currentIndex < 0) {
        playIndex(0);
        return;
    }
    runAudtoolFireAndForget({QStringLiteral("--playback-playpause")});
}

void PlaybackController::next()
{
    if (!m_audtoolAvailable) {
        reportBackendError(QStringLiteral("Audacious backend required: audtool not found."));
        return;
    }
    const int idx = nextIndex(true);
    if (idx >= 0 && idx != m_currentIndex)
        playIndexAudtool(idx);
}

void PlaybackController::previous()
{
    // A4: APK prev >5000ms restart (MediaPlaybackImpl.java:615-633). Deterministik, satu aksi.
    static constexpr qint64 kRestartThresholdMs = 5000;
    if (!m_audtoolAvailable) {
        reportBackendError(QStringLiteral("Audacious backend required: audtool not found."));
        return;
    }
    if (m_currentIndex < 0 || !m_model)
        return;
    if (m_lastPosition > kRestartThresholdMs) {
        seekTo(0);
        return;
    }
    const int idx = nextIndex(false);
    if (idx >= 0)
        playIndexAudtool(idx);
}

void PlaybackController::seekTo(qint64 positionMs)
{
    // A4: seek satu command jelas; ms->detik aman.
    const qint64 clampedMs = qMax<qint64>(0, positionMs);
    if (!m_audtoolAvailable) {
        reportBackendError(QStringLiteral("Audacious backend required: audtool not found."));
        return;
    }
    const qint64 seconds = clampedMs / 1000;
    runAudtoolFireAndForget({QStringLiteral("--playback-seek"), QString::number(seconds)});
    m_lastPosition = clampedMs;
    emit positionChanged(clampedMs);
}

void PlaybackController::setShuffle(bool enabled)
{
    // A3: set state absolut, jangan toggle buta.
    if (m_shuffle == enabled)
        return;
    m_shuffle = enabled;
    if (m_audtoolAvailable)
        applyAudtoolShuffle(m_shuffle);
    emit shuffleChanged(m_shuffle);
}

void PlaybackController::cycleRepeat()
{
    // A3: cycle tetap untuk GUI contract, tapi audtool disinkronkan ke target absolut.
    m_repeatMode = static_cast<RepeatMode>((static_cast<int>(m_repeatMode) + 1) % 3);
    if (m_audtoolAvailable)
        applyAudtoolRepeatMode(m_repeatMode);
    qInfo() << "[PlaybackController] repeat mode" << repeatModeName(m_repeatMode)
            << "(GUI enum" << static_cast<int>(m_repeatMode) << ", APK Repeat 0=OFF,1=ALL,2=ONE default ALL)";
    emit repeatChanged(static_cast<int>(m_repeatMode));
}

void PlaybackController::setVolume(qreal volume)
{
    const qreal clamped = qMax<qreal>(0.0, qMin<qreal>(1.0, volume));
    if (qFuzzyCompare(1.0 + m_volume, 1.0 + clamped))
        return;
    m_volume = clamped;
    const int vol = int(clamped * 100.0 + 0.5);
    if (m_audtoolAvailable) {
        runAudtoolFireAndForget({QStringLiteral("--set-volume"), QString::number(vol)});
    }
    emit volumeChanged(m_volume);
}
