#include "PlaybackUiCoordinator.h"

#include "backend/playback/PlaybackController.h"
#include "ui/landing/LandingPageView.h"
#include "ui/library/LibraryPager.h"
#include "ui/miniplayer/MiniPlayer.h"
#include "ui/player/PlayerView.h"
#include "ui/queue/QueueView.h"
#include "model/library/LibraryModel.h"

#include <QListWidget>
#include <QListWidgetItem>
#include <QStackedWidget>
#include <memory>

PlaybackUiCoordinator::PlaybackUiCoordinator(QObject *parent)
    : QObject(parent)
{
}

void PlaybackUiCoordinator::setup(const Widgets &w)
{
    auto *controller = w.controller;
    auto *miniPlayer = w.miniPlayer;
    auto *playerView = w.playerView;
    auto *homeView = w.homeView;
    auto *queueView = w.queueView;
    auto *libraryModel = w.libraryModel;
    auto *libraryPager = w.libraryPager;
    auto *stack = w.stack;

    if (!controller) return;
    if (playerView) playerView->setLibraryModel(libraryModel); // D-B03-09b read-only

    // ---- ADR-004 Fase 4: sambungan PlaybackController ↔ GUI ----
    QObject::connect(controller, &PlaybackController::trackChanged, this,
                     [miniPlayer, playerView, homeView, queueView, libraryModel](int index, const QString &title,
                                                                   const QString &artist,
                                                                   const QString &album,
                                                                   const QString &path) {
        QString artPath;
        if (libraryModel && index >= 0)
            artPath = libraryModel->data(libraryModel->index(index, 0), LibraryModel::ArtPathRole).toString();
        if (miniPlayer) miniPlayer->setTrackInfo(title, artist, artPath);
        if (playerView) playerView->setTrackInfo(index, title, artist, album, path, artPath);
        // B04-G06: APK setControlsEnabled(true) saat track valid.
        if (miniPlayer) miniPlayer->setControlsEnabled(index >= 0 && !title.isEmpty());
        // BAG-1 (ADR-008, legacy BAG-06 landing): riwayat "Baru diputar" (D-B06-05, BAG-9 ADR-008 legacy BAG-09 dibaca saja).
        if (homeView) homeView->setCurrentTrack(index);
        if (queueView) queueView->setPlayingRow(index); // B05-N04/N14
    });
    QObject::connect(controller, &PlaybackController::playingChanged,
                     this, [miniPlayer, playerView, queueView](bool playing) {
        if (miniPlayer) miniPlayer->setPlaying(playing);
        if (playerView) playerView->setPlaying(playing);
        if (queueView) queueView->setPlaying(playing); // B05-N05/N06
    });
    // BAG-1 (ADR-008, legacy BAG-06 landing): indikator putar di daftar Home mengikuti engine yang sama.
    QObject::connect(controller, &PlaybackController::playingChanged, this,
                     [homeView](bool playing) { if (homeView) homeView->setNowPlaying(playing); });
    // BAG-1 (ADR-008, legacy BAG-06 landing) FAB acak: default APK = ALL_TRACKS (ActivityProcessPreferenceUtils.smali:697).
    QObject::connect(homeView, &LandingPageView::quickPlayRequested, this, [controller]() {
        controller->setShuffle(true);
        controller->playIndex(0);
    });
    // BAG-1 -> BAG-6 (izin tumpang tindih 2026-12-06, dicatat di DISCREPANCY_REGISTER):
    // tap item Home -> putar. APK LandingPageCategoryAdapter.java:521-528 ->
    // PlayQueue :175-183 (playPQTrack -> setPlayQueuePosition(pos,true), MusicActivity.java:1354-1364),
    // Recently :95-107 / NewlyAdded :94-108 (openAndPlayContent(uri,0)).
    // Trek yang sama -> toggle putar/jeda (PlayqueueFragment.java:292-330).
    // Tidak membuka full player: APK playPQTrack/openAndPlayContent tidak membuka player UI.
    QObject::connect(homeView, &LandingPageView::itemActivated, this,
                     [controller](int sourceRow) {
        if (!controller || sourceRow < 0) return;
        if (controller->currentIndex() == sourceRow)
            controller->togglePlayback();
        else
            controller->playIndex(sourceRow);
    });
    // B04-G01 (izin eksplisit, tumpang tindih legacy BAG-01 pra-ADR-008; ADR-008 BAG-7 MiniPlayer): APK MiniPlayerFragment.java:100-104,306-314
    // setMax(duration)+setProgress(position). Qt sebelumnya setProgress(position,0) stub.
    auto sharedDuration = std::make_shared<qint64>(0);
    auto sharedPosition = std::make_shared<qint64>(0);
    QObject::connect(controller, &PlaybackController::positionChanged,
                     this, [miniPlayer, playerView, sharedDuration, sharedPosition](qint64 position) {
        *sharedPosition = position;
        if (miniPlayer) miniPlayer->setProgress(position, *sharedDuration);
        if (playerView) playerView->setPosition(position);
    });
    QObject::connect(controller, &PlaybackController::durationChanged,
                     this, [miniPlayer, playerView, sharedDuration, sharedPosition](qint64 duration) {
        *sharedDuration = duration;
        if (miniPlayer) miniPlayer->setProgress(*sharedPosition, duration);
        if (playerView) playerView->setDuration(duration);
    });
    if (playerView) {
        QObject::connect(controller, &PlaybackController::shuffleChanged,
                         playerView, &PlayerView::setShuffle);
        QObject::connect(controller, &PlaybackController::repeatChanged,
                         playerView, &PlayerView::setRepeat);
    }

    if (miniPlayer) {
        QObject::connect(miniPlayer, &MiniPlayer::playPauseRequested,
                         controller, &PlaybackController::togglePlayback);
        QObject::connect(miniPlayer, &MiniPlayer::nextRequested,
                         controller, &PlaybackController::next);
        QObject::connect(miniPlayer, &MiniPlayer::previousRequested,
                         controller, &PlaybackController::previous);
    }
    if (playerView) {
        QObject::connect(playerView, &PlayerView::playPauseRequested,
                         controller, &PlaybackController::togglePlayback);
        QObject::connect(playerView, &PlayerView::nextRequested,
                         controller, &PlaybackController::next);
        QObject::connect(playerView, &PlayerView::previousRequested,
                         controller, &PlaybackController::previous);
        QObject::connect(playerView, &PlayerView::shuffleToggled,
                         controller, &PlaybackController::setShuffle);
        QObject::connect(playerView, &PlayerView::repeatCycled,
                         controller, &PlaybackController::cycleRepeat);
        QObject::connect(playerView, &PlayerView::seekRequested,
                         controller, &PlaybackController::seekTo);
        // APK SwipeView: onScrolledToPosition -> setPlayQueuePosition(i,false)
        QObject::connect(playerView, &PlayerView::playQueuePositionRequested,
                         controller, &PlaybackController::playIndex);
        // APK SwipeView: onSwipeDown -> MusicActivity.onBackPressed(SWIPE) (minimize)
        QObject::connect(playerView, &PlayerView::swipeDownRequested, this, [stack]() {
            if (stack) stack->setCurrentIndex(1); // MainWindow::PageLibrary - kembali ke LibraryView (minimize)
        });
    }
    // MyLibraryFragment.java:204-205 — baris page diterjemahkan ke baris
    // LibraryModel milik BAG-9 (ADR-008, legacy BAG-09 backend) sebelum diputar (sourceRow).
    if (libraryPager) {
        QObject::connect(libraryPager, &LibraryPager::trackActivated, this,
                         [controller, libraryPager](int pageIndex, int row) {
            const int sourceRow = libraryPager->sourceRow(pageIndex, row);
            if (sourceRow >= 0) {
                controller->playIndex(sourceRow);
            }
        });
        // TracksFragment.java:144-159 click shuffle header -> handlePlayAllTracks(3,0,true).
        QObject::connect(libraryPager, &LibraryPager::shuffleAllRequested, this,
                         [controller]() {
            controller->setShuffle(true);
            controller->playIndex(0);
        });
    }
    // A07/B05-N04: double-click dihapus (non-APK). Aktivasi baris lewat
    // QueueView::trackActivated -> MainWindow wiring (single-click path).
}
