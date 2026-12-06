#pragma once

#include <QWidget>

class QLabel;
class QPushButton;
class MprisController;

// Desktop adaptation (MPRIS) — bukan parity APK Sony.
// In-app MPRIS widget visual follows APK home widget (res/layout/musicwidget.xml):
// album art left, title/artist right, prev/play-pause/next buttons. ADAPTED (no
// Android RemoteViews/AppWidget, no 1:1 layout metrics). Wiring to
// MainWindow/PlaybackController is outside this step.
class MprisWidget : public QWidget
{
    Q_OBJECT
public:
    explicit MprisWidget(QWidget *parent = nullptr);

    void setController(MprisController *controller);
    MprisController *controller() const { return m_controller; }

signals:
    // Control requests dari GUI; wire ke PlaybackController/MprisController nanti.
    void playRequested();
    void pauseRequested();
    void playPauseRequested();
    void stopRequested();
    void nextRequested();
    void previousRequested();

private slots:
    void refreshConnection();
    void refreshPlayback();
    void refreshMetadata();
    void refreshCapabilities();

private:
    void buildUi();
    void updateControlButtons();
    QString statusText() const;

    MprisController *m_controller = nullptr;

    QLabel *m_artLabel = nullptr;
    QLabel *m_trackLabel = nullptr;   // APK musicwidget: widget_song_title_*
    QLabel *m_artistLabel = nullptr;   // APK musicwidget: widget_artist_*
    QLabel *m_statusLabel = nullptr;   // desktop adaptation: connection/playback status
    QLabel *m_connectionLabel = nullptr; // desktop adaptation: MPRIS service/connection

    QPushButton *m_prevBtn = nullptr;      // APK widget_previous_button
    QPushButton *m_playPauseBtn = nullptr; // APK widget_start_button (play/pause toggle)
    QPushButton *m_nextBtn = nullptr;      // APK widget_next_button
};
