#pragma once
#include <QWidget>
#include <QString>

class LibraryModel;
class QListWidget;
class QLabel;
class QProgressBar;

// T1-05 Source: listitem_playqueue.xml, listitem_expandable_frame.xml,
//              PlayqueueProvider, smali/.../playqueue
class QueueView : public QWidget
{
    Q_OBJECT
public:
    explicit QueueView(QWidget *parent = nullptr);
    void setModel(LibraryModel *model);
    QListWidget *listWidget() const { return m_queue; }

    // B05-N05/N06: state lokal; wiring PlayerState BLOCKED (BAG-9 ADR-008, legacy BAG-09 backend).
    void setPlayingRow(int row);
    void setPlaying(bool playing);
    void setBuffering(bool buffering);

    // B05-N13/A13 (gate): hook inert divider expand/collapse.
    // Default no-op; tidak mengubah perilaku terlihat. Wiring data BLOCKED.
    void setDividerExpandedHookEnabled(bool enabled);

    // B05-A05: high_res_indicator selector enabled/disabled ada di APK.
    // Data binding HD audio belum ada -> default hidden, jangan hardcode true.
    void setRowHighRes(int row, bool highRes, bool enabled = true);

signals:
    void trackActivated(int row);       // B05-N04
    void artistActivated(const QString &artist); // D-ADR008-BAG4-02 (Go to artist)
    void albumActivated(const QString &album);   // D-ADR008-BAG4-02 (Go to album)
    void saveQueueRequested();          // B05-N02 (aksi backend BLOCKED)

private:
    void addRow(int index, const QString &title, const QString &artist,
                const QString &album, qint64 durationMs);
    void refreshPlayIndicators();
    void updateEmptyState();

    QListWidget *m_queue;
    QLabel *m_emptyLabel = nullptr;     // A08: music_nocontent_category_play_queue
    QProgressBar *m_progress = nullptr; // A01: frag_library_rearrangeable_list.xml progress_bar gone center
    int m_playingRow = 0;
    bool m_isPlaying = false;   // B05-N05/N06
    bool m_buffering = false;   // B05-N05
    bool m_dividerExpandHook = false; // N13 inert
    LibraryModel *m_model = nullptr;
};
