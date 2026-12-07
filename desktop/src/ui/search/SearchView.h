#pragma once
#include <QPixmap>
#include <QWidget>

class LibraryModel;
class QAction;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QProgressBar;
class QTimer;
class QStackedWidget;

// T1-07 — struktur sumber (res/ hasil dekompilasi):
//   res/layout/frag_search.xml -> @id/search_list (RecyclerView), @id/empty_search_state
//                                  (TextView visibility=gone), @id/progress_bar (visibility=gone)
//   res/layout/listitem_search.xml -> @id/image, @id/text1, @id/text2 (13.0sp),
//                                       @id/context_menu_icon, @id/context_menu_touch_area
//
// ADR-003: 360x640 dp @2x (1dp/1sp = 2px). ADR-004 Fase 4: filter dari data backend
// LibraryModel; tidak ada backend/filesystem/ID3/audio.
class SearchView : public QWidget
{
    Q_OBJECT
public:
    explicit SearchView(QWidget *parent = nullptr);
    void setModel(LibraryModel *model);
    QLineEdit *input() const { return m_input; }
    QWidget *inputContainer() const { return m_inputContainer; }
    void setInputHostedInToolbar(bool hosted);
    void savePreCollapseQuery();            // MusicSearchView.java:24-34 ADAPTED
    void restorePreCollapseQueryIfEmpty();  // SearchFragment.java restore path ADAPTED

signals:
    void trackActivated(int sourceRow);
    void artistActivated(const QString &artist);
    void albumActivated(const QString &album);
    void contextMenuRequested(int kind, int sourceRow, const QString &title);

protected:
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void applyFilter(const QString &query);

private:
    enum ResultKind { TrackKind = 0, ArtistKind = 1, AlbumKind = 2, LabelKind = 3 };
    struct HistoryEntry {
        int kind = TrackKind;
        QString title;
        QString subtitle;
        QString album;
        QString path;
        qint64 ts = 0;
    };
    void addLabelItem(const QString &text);
    void addResultItem(ResultKind kind, int sourceRow, const QString &title,
                       const QString &subtitle, const QPixmap &icon, bool isHistory = false);
    void loadHistory();
    void saveHistory() const;
    void addHistoryEntry(int kind, const QString &title, const QString &subtitle,
                         const QString &album, const QString &path);
    void removeHistoryEntry(int index);
    void showHistory();
    void activateItem(QListWidgetItem *item);
    QPixmap resolveResultArt(ResultKind kind, int sourceRow,
                             const QString &titleText, const QString &path) const;
    int  findTrackRowByPath(const QString &path) const;

    QLineEdit *m_input;
    QWidget *m_inputContainer = nullptr;
    QAction *m_searchAction = nullptr;  // @id/search_button (leading)
    QAction *m_clearAction = nullptr;   // @id/search_close_btn
    QListWidget *m_results;
    QLabel *m_emptyState;
    QProgressBar *m_progress = nullptr;
    QTimer *m_showProgressTimer = nullptr; // B07-N07
    QStackedWidget *m_pages;
    LibraryModel *m_model;
    QList<HistoryEntry> m_history; // B07-N03 ADAPTED desktop
    QString m_savedPreCollapseQuery; // MusicSearchView.java:24-34 ADAPTED (widget persists in Qt)
    int m_hoverContextRow = -1;     // B07-N02
    qint64 m_lastActivateMs = 0;    // D-ADR008-BAG3-06: dedupe klik ganda itemClicked+itemActivated
    QString m_lastActivateKey;
};
