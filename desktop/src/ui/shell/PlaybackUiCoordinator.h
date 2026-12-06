#pragma once

#include <QObject>

class LandingPageView;
class LibraryModel;
class LibraryPager;
class MiniPlayer;
class PlaybackController;
class PlayerView;
class QStackedWidget;
class QueueView;

// Qt adaptation (MW-D4): memusatkan wiring PlaybackController <-> UI.
// Wiring-only; tidak mengubah perilaku/backend/view.
class PlaybackUiCoordinator : public QObject
{
    Q_OBJECT
public:
    struct Widgets {
        PlaybackController *controller = nullptr;
        MiniPlayer *miniPlayer = nullptr;
        PlayerView *playerView = nullptr;
        LandingPageView *homeView = nullptr;
        QueueView *queueView = nullptr;
        LibraryModel *libraryModel = nullptr;
        LibraryPager *libraryPager = nullptr;
        QStackedWidget *stack = nullptr;
    };

    explicit PlaybackUiCoordinator(QObject *parent = nullptr);
    void setup(const Widgets &w);
};
