#pragma once
#include <QElapsedTimer>
#include <QPoint>
#include <QVector>
#include <QWidget>

#include "model/library/LibraryModel.h"

class QLabel;
class QPushButton;
class QScrollArea;
class QScrollBar;
class QTimer;
class QVariantAnimation;
class QVBoxLayout;

// T1-06 / Source: res/layout/frag_landing_page.xml (header_img,
// landing_page_parent_list, quick_play_fab), landing_page_top_padding.xml,
// landing_page_playqueue_category.xml, landing_page_grid_category.xml,
// landing_category_title.xml, landing_page_list_item.xml,
// landing_page_play_indicator.xml, landing_page_card.xml.
// Warna/dimensi/string: res/values/{colors,dimens,strings,styles}.xml.
// dibaca lewat LibraryModel API yang sudah ada; tidak ada edit backend.
class LandingPageView : public QWidget
{
    Q_OBJECT
public:
    explicit LandingPageView(QWidget *parent = nullptr);

    // ↔: model hanya dibaca; pemindaian tetap di MainWindow.
    void setModel(LibraryModel *model);

public slots:
    void setNowPlaying(bool playing);
    // riwayat "Baru diputar" dari PlaybackController::trackChanged.
    void setCurrentTrack(int index);

public:
    // geser Play Queue horizontal. delta -1 = kanan→kiri.
    // Mengembalikan true bila posisi berada di dalam strip pq_items.
    bool handlePlayQueueSwipe(const QPoint &homeLocalPos, int delta);

signals:
    void quickPlayRequested();
    void openPlayQueueRequested();
    // tap item Play queue / Recently played / Newly added -> putar konten.
    // APK: LandingPageCategoryAdapter.java:521-528 -> onCategoryItemClick;
    // PlayQueue:175-183 (playPQTrack, pos = posisi trek);
    // Recently:95-107 / NewlyAdded:94-108 (openAndPlayContent, pos = 0).
    // sourceRow = baris LibraryModel yang diputar (Qt adaptation dari Uri APK).
    void itemActivated(int sourceRow);
    // scroll landing_page_parent_list -> toolbar app shell.
    void landingPageScrolled(int dy, int scrollY);
    void landingScrollIdle(int scrollY);
    // slice 1: klik hero -> artist detail. Wiring cross-BAG BLOCKED.
    void artistHeaderClicked(const QString &artistName);

private slots:
    void refreshFromModel();
    void handleLandingScroll(int value);
    void updateAlpha(); // Mirror APK's LandingPageArtistView.updateAlpha
    void stepHeroZoom(); // Mirror APK's LandingPageArtistView.setZoomedMatrix (F-02)

private:
    void rebuildCategories();
    void positionQuickPlayFab();
    void updateQuickPlayFab();
    void handleQuickPlayScroll(int scrollY);
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void applyOverscrollDelta(float delta, int listHeight);
    void startOverscrollRecovery();
    void updateHeroLayout(int scrollY);
    void setHeroArtistInfo(const QString &artistName, const QString &artistArt);
    // kartu landing page — satu aktif, sisanya antre (APK addCard).
    void handleCardAction(int kind, bool positive);
    void saveRecentlyPlayed() const;
    void restoreRecentlyPlayed();

    LibraryModel *m_model = nullptr;
    QWidget *m_noContent = nullptr;
    QLabel *m_noContentTitle = nullptr;
    QLabel *m_noContentText = nullptr;
    QPushButton *m_quickPlayFab = nullptr;
    QString m_quickPlayType = QStringLiteral("all_tracks"); // pref_key_quick_play_type
    bool m_quickPlayScrollHidden = false; // ScrollAwareFABBehavior
    int m_lastFabScrollY = 0;
    QLabel *m_headerImage = nullptr;          // @id/header_img —, paralaks
    QWidget *m_heroFrame = nullptr;            // landing_page_top_padding frame
    QString m_heroArtistName;
    QString m_heroArtistArt;
    QVBoxLayout *m_contentLayout = nullptr;    // scroll content layout (paddingTop overscroll)
    QPixmap m_heroBasePixmap;                 // original untuk scale/zoom bersih
    QWidget *m_filter = nullptr;              // filter gelap #20000000 di atas hero image (tetap)
    float m_viewAlpha = 1.0f;                 // APK LandingPageArtistView.mViewAlpha
    float m_fadeAlpha = 1.0f;                 // APK LandingPageArtistView.mFadeAlpha
    float m_heroTranslationY = 0.0f;          // APK ArtistImageBehavior: translationY hero, PARALLAX_FACTOR 0.4
    QScrollArea *m_landingScroll = nullptr;   // landing_page_parent_list
    QScrollBar *m_landingScrollBar = nullptr; // landing_page_parent_list vertical
    QTimer *m_scrollIdleTimer = nullptr;      // ambang idle -> snap toolbar
    QTimer *m_heroZoomTimer = nullptr;       // APK ZOOM_DURATION_MS=3000 -> setZoomedMatrix
    QElapsedTimer m_heroZoomClock;           // penanda elapsed untuk zoom (Decelerate)
    qreal m_heroZoomScale = 1.0;             // 1.0..1.1 (F-02)
    int m_lastLandingScrollY = 0;
    // ArtistImageBehavior overscroll
    float m_overscrollIncreasingSize = 0.0f;  // <= 0
    int m_overscrollPaddingTop = 0;           // px, simulasi RecyclerView paddingTop
    int m_overscrollRemoveDiff = 0;
    bool m_overscrollDragging = false;
    bool m_overscrollMouseDown = false;
    QPoint m_overscrollMouseLast;
    QVariantAnimation *m_overscrollAnimator = nullptr;
    QTimer *m_overscrollRecoverTimer = nullptr;
    QWidget *m_categoriesHost = nullptr;
    QVBoxLayout *m_categoryLayout = nullptr;
    QVector<QLabel *> m_nowPlayingIndicators;
    QScrollArea *m_playQueueStrip = nullptr;
    QVector<int> m_recentIndices;   // proksi sisi-UI, maks 6
    int m_currentTrackIndex = -1;
    int m_activeCardKind = -1;      // index kartu aktif (0..3)
    int m_interactionCount = 0;     // proksi pref_key_interaction_count
    bool m_personalCardShown = false;
    bool m_playing = false;
    int m_localTracksCount = 0;
    bool m_categoriesAvailable = false;
};
