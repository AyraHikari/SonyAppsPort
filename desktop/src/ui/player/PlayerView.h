#pragma once
#include <QWidget>
#include <QString>

class QLabel;
class QPushButton;
class QSlider;
class QProgressBar;
class QTimer;
class QGraphicsOpacityEffect;
class QPropertyAnimation;
class NextControl;
class PreviousControl;
class PlayPauseControl;
class LibraryModel;
class SwipeView;
class ArtPagerView;
class BackPlateView;

// T1-03 Source: PlayerActivity, full_player.xml, playindicator.xml,
//              smali/.../fullplayer
class PlayerView : public QWidget
{
    Q_OBJECT
public:
    explicit PlayerView(QWidget *parent = nullptr);

public slots:
    // ADR-004 Fase 4: state berasal dari PlaybackController.
    void setLibraryModel(LibraryModel *model);
    void setTrackInfo(int index, const QString &title, const QString &artist,
                      const QString &album, const QString &path,
                      const QString &artPath = QString());
    void setTrackCount(int count);
    void setPlaying(bool playing);
    void setPosition(qint64 positionMs);
    void setDuration(qint64 durationMs);
    void setShuffle(bool enabled);
    void setRepeat(int mode);
    void setLoading(bool loading); // APK PlayerFragment.updateLoadingProgress delay 750ms
    void setPlayIndicatorVisible(bool visible, bool showSpinner = false);

signals:
    void playPauseRequested();
    void nextRequested();
    void previousRequested();
    void shuffleToggled(bool enabled);
    void repeatCycled();
    void seekRequested(qint64 positionMs);
    // APK SwipeView: onScrolledToPosition -> setPlayQueuePosition, onSwipeDown -> back/minimize
    void playQueuePositionRequested(int index);
    void swipeDownRequested();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void refreshTransportIcons();
    void refreshRepeatIcon();
    void refreshShuffleIcon();
    void applyTrack(int index);
    void refreshElapsed();
    int  progressToPlaybackPosition(int progress) const;
    void updateTrackingText(int progress);
    void updateMetadataForUserPosition(qreal userPosition);
    void updateArtOverlaysGeometry();
    void updateMetadataPosition();

    QWidget *m_artContainer = nullptr;
    ArtPagerView *m_art = nullptr;
    QLabel *m_title;
    QLabel *m_artist;
    QLabel *m_album;
    QLabel *m_elapsed;
    QLabel *m_trackingText = nullptr;
    QGraphicsOpacityEffect *m_trackingTextOpacity = nullptr;
    QPropertyAnimation *m_trackingTextFade = nullptr;
    PreviousControl *m_previous = nullptr;
    PlayPauseControl *m_play = nullptr;
    NextControl *m_next = nullptr;
    QPushButton *m_shuffle;
    QPushButton *m_repeat;
    QPushButton *m_favoriteButton = nullptr;
    QPushButton *m_addToPlaylistButton = nullptr;
    QSlider *m_seek;
    SwipeView *m_swipe = nullptr;
    BackPlateView *m_backPlate = nullptr;
    QWidget *m_metadataContainer = nullptr; // 09a: wrapper for translationX
    QWidget *m_metadataWidget = nullptr;
    QGraphicsOpacityEffect *m_metadataOpacity = nullptr;
    LibraryModel *m_libraryModel = nullptr; // 09b: read-only neighbor lookup
    qreal m_metadataTranslateX = 0.0;
    QProgressBar *m_loading = nullptr;
    QWidget *m_playIndicator = nullptr;
    QProgressBar *m_playIndicatorSpinner = nullptr;
    QTimer *m_loadingDelayTimer = nullptr;
    QPropertyAnimation *m_loadingFade = nullptr;
    QGraphicsOpacityEffect *m_loadingOpacity = nullptr;
    bool m_loadingVisible = false;

    int m_trackIndex = 0;
    bool m_playing = false;
    bool m_shuffleOn = false;
    int m_repeatMode = 0; // controller: 0=All,1=One,2=Off
    qint64 m_durationMs = 0;
    qint64 m_playbackPositionMs = 0;
    bool m_tracking = false;
    QString m_artPath;
    QString m_titleText;
    QString m_artistText;
    QString m_albumText;
    QLabel *m_durationLabel = nullptr;
};
