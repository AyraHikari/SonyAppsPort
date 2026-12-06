#pragma once
#include <QWidget>
#include <QString>
#include <QTimer>

class QLabel;
class QPushButton;
class QProgressBar;
class QGraphicsOpacityEffect;
class QPropertyAnimation;
class QVariantAnimation;
class QWidget;
class NextControl;
class PreviousControl;
class PlayPauseControl;

// T1-04 Source: MiniPlayerFragment, res/layout/mini_player.xml
// Referensi terpakai: dimensi miniplayer (art 64dip, kontrol 52/58dip, progress 3dip),
// warna light_theme_mini_player_bg + light_theme_*_text_color dari colors.xml
// (default APK; pasangan Dark di GATE_BAG04_LIGHT_THEME_COLORS_2026_11_30.md, legacy pra-ADR-008; ADR-008 BAG-7 MiniPlayer),
// string description_* dari strings.xml, serta drawable:
// miniplayer_default_album_art.png, ic_media_play_light.png, ic_media_pause_light.png,
// ic_arrow_back.png (prev + next mirror; PlayControlDrawable tidak punya PNG prev/next di res/).
class MiniPlayer : public QWidget
{
    Q_OBJECT
public:
    explicit MiniPlayer(QWidget *parent = nullptr);

public:
    // APK PlayerState.SkipDirection: 0=None, 1=Forward, 2=Backward.
    enum SkipDirection { SkipNone = 0, SkipForward = 1, SkipBackward = 2 };

public slots:
    // ADR-004 Fase 4: state dipasok PlaybackController, bukan state mock lokal.
    void setTrackInfo(const QString &title, const QString &artist, const QString &artPath = QString(),
                      int skipDirection = SkipNone);
    void setPlaying(bool playing);
    void setProgress(qint64 positionMs, qint64 durationMs);
    void setControlsEnabled(bool enabled); // B04-G06 APK MiniPlayerFragment.java:318-331
    void setBuffering(bool buffering);    // B04-G04 APK MiniPlayerFragment.java:333-350
    void showTimerBanner(bool show);      // B04-G08 APK MiniPlayerFragment.java:468-503
    void setTimerCountdown(const QString &text); // B04-G08 timer_countdown

signals:
    void openPlayerRequested();
    void playPauseRequested();
    void nextRequested();
    void previousRequested();
    void timerCancelRequested();   // B04-G08 APK MiniPlayerFragment.java:214-224
    void timerSettingRequested();  // B04-G08 APK MiniPlayerFragment.java:195-212

private:
    void applyControlsEnabled(bool enabled);
    bool eventFilter(QObject *watched, QEvent *event) override;
    void setArtTransitionPosition(float pos);
    float artTranslationLength() const;

    QPushButton *m_art = nullptr;          // @id/image
    QLabel *m_title = nullptr;              // @id/title
    QLabel *m_artist = nullptr;             // @id/artist
    PreviousControl *m_prev = nullptr;      // @id/prev (APK PreviousDrawable)
    PlayPauseControl *m_play = nullptr;     // @id/pause (APK PlayPauseButton)
    NextControl *m_next = nullptr;          // @id/next (APK NextDrawable)
    QLabel *m_imageHighlight = nullptr;     // @id/image_highlight
    QLabel *m_artSnapshot = nullptr;        // APK MiniPlayerImageView.mSnapshot
    QVariantAnimation *m_artAnim = nullptr; // APK MiniPlayerImageView animator
    int m_artDirection = 0;                 // APK SkipDirection
    float m_artPosition = 1.0f;             // APK mPosition
    QWidget *m_timerBanner = nullptr;       // @id/timer_banner
    QLabel *m_timerCountdown = nullptr;     // @id/timer_countdown
    QWidget *m_timerCancelButton = nullptr; // @id/timer_cancel_button
    QWidget *m_timerSettingButton = nullptr; // @id/timer_setting
    QPropertyAnimation *m_timerBannerAnim = nullptr;
    QWidget *m_progressFill = nullptr;      // @id/playback_progress fill
    QProgressBar *m_loadingSpinner = nullptr; // @id/loading_spinner
    QGraphicsOpacityEffect *m_artOpacity = nullptr;
    QPropertyAnimation *m_artFade = nullptr;
    QGraphicsOpacityEffect *m_spinnerOpacity = nullptr;
    QPropertyAnimation *m_spinnerFade = nullptr;
    QTimer m_bufferingShowTimer;
    QTimer m_disableControlsTimer; // B04-G06: no-content delay 500ms (APK mShowNoContent)
    QWidget *m_miniplayer = nullptr; // @id/miniplayer
    QWidget *m_infoWidget = nullptr;  // @id/info (MiniPlayerInfoLayout)
    bool m_buffering = false;
    qint64 m_durationMs = 0;
};
