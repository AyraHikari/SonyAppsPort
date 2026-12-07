#include "SearchView.h"
#include "assets/AssetManager.h"
#include "model/library/LibraryModel.h"
#include "ui/common/GeneratedArtwork.h"
#include "ui/common/SonyTheme.h"

#include <QAbstractItemModel>
#include <QAction>
#include <QApplication>
#include <QColor>
#include <QDateTime>
#include <algorithm>
#include <QFont>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QModelIndex>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QProgressBar>
#include <QResizeEvent>
#include <QCursor>
#include <QSettings>
#include <QSet>
#include <QSize>
#include <QStackedWidget>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariant>

namespace {

// ADR-003: 360x640 dp @2x → 1dp/1sp = 2px.
constexpr int kDp = 2;

// res/values/styles.xml:690 ?actionBarSize → @dimen/abc_action_bar_default_height_material
//   (res/values/dimens.xml:5) = 56.0dip. frag_search.xml @id/search_list paddingTop=?actionBarSize.
constexpr int kActionBarHeight = 56 * kDp;
// res/values/styles.xml:759 ?listPreferredItemHeightSmall = 48.0dip
//   (listitem_search.xml @id/image / @id/context_menu_touch_area).
constexpr int kSmallItemHeight = 48 * kDp;
// res/values/styles.xml:757 ?listPreferredItemHeight = 64.0dip
//   (frag_search.xml @id/empty_search_state minHeight).
constexpr int kItemHeight = 64 * kDp;
// res/values/dimens.xml:225 @dimen/listitem_narrow_padding = 8.0dip
//   (listitem_search.xml @id/image marginStart/marginEnd).
constexpr int kNarrowPadding = 8 * kDp;
// res/values/dimens.xml:228 @dimen/medium_padding = 16.0dip
//   (frag_search.xml @id/empty_search_state padding=16.0dip).
constexpr int kMediumPadding = 16 * kDp;
// res/values/dimens.xml:95 @dimen/default_icon_size_small = 24.0dip
//   (listitem_search.xml @id/context_menu_icon).
constexpr int kIconSmall = 24 * kDp;
// listitem_search.xml @id/text2 textSize=13.0sp (ADR-006: tema pusat).
constexpr int kSecondaryFontSize = sony::kTextNotificationSp * sony::kPxPerSp;
// res/values/dimens.xml:324 @dimen/search_margin_top = 0.0dip,
// res/values/dimens.xml:325 @dimen/search_margin_left_right = 0.0dip.
constexpr int kSearchMargin = 0;
// frag_search.xml @id/search_list paddingBottom=8.0dip.
constexpr int kListBottomPadding = 8 * kDp;
// listitem_search.xml layout_marginBottom=2.0dip.
constexpr int kItemBottomMargin = 2 * kDp;

// UIUtils.java:241 -> pref_theme_value_light adalah default;
// styles.xml:76-78 -> textColorPrimary/Secondary = black_87_pct / black_54_pct.
inline QColor kTextPrimary() { return sony::activePrimaryText(); }   // colors.xml:18/105,:53
inline QColor kTextSecondary() { return sony::activeSecondaryText(); } // colors.xml:17/109,:57
// styles.xml:1254 (Base.Widget.AppCompat.SearchView.ActionBar):
// queryBackground=@null -> tidak ada kotak abu-abu.
const QColor kInputBackground(0x00, 0x00, 0x00, 0x00);

// res/values/strings.xml:853 @string/search_field_hint = "Search music".
const QString kSearchHint = QStringLiteral("Search music");
// res/values/strings.xml:859 @string/search_no_results_match = "No results found".
const QString kNoResults = QStringLiteral("No results found");

// Peran lokal untuk dua baris teks listitem_search.xml (@id/text1, @id/text2).
enum SearchRole {
    SearchTitleRole = Qt::UserRole + 1,
    SearchSubtitleRole
};

void drawCover(QPainter *painter, const QRect &rect, const QPixmap &art)
{
    // B07-N09: listitem_search.xml @id/image scaleType="centerCrop"
    if (rect.isEmpty() || art.isNull()) {
        return;
    }
    const QPixmap scaled = art.scaled(rect.size(), Qt::KeepAspectRatioByExpanding,
                                      Qt::SmoothTransformation);
    const int sx = (scaled.width() - rect.width()) / 2;
    const int sy = (scaled.height() - rect.height()) / 2;
    painter->drawPixmap(rect, scaled, QRect(sx, sy, rect.width(), rect.height()));
}

// listitem_search.xml: @id/text1 (?android:textColorPrimary) + @id/text2
// (13.0sp, ?android:textColorSecondary).
class SearchItemDelegate : public QStyledItemDelegate
{
public:
    explicit SearchItemDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent)
    {
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const int kind = index.data(Qt::UserRole + 10).toInt();
        if (kind == 3) return QSize(option.rect.width(), kSmallItemHeight);
        return QSize(option.rect.width(), kSmallItemHeight + kItemBottomMargin);
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        if (!index.isValid()) {
            return;
        }
        const int kind = index.data(Qt::UserRole + 10).toInt();
        QStyleOptionViewItem styleOption(option);
        initStyleOption(&styleOption, index);
        styleOption.text.clear();
        styleOption.icon = QIcon();
        styleOption.features &= ~(QStyleOptionViewItem::HasDisplay |
                                  QStyleOptionViewItem::HasDecoration);
        if (kind != 3) {
            QApplication::style()->drawControl(QStyle::CE_ItemViewItem, &styleOption,
                                               painter, styleOption.widget);
        }

        const QRect row = (kind == 3) ? option.rect
                                      : option.rect.adjusted(0, 0, 0, -kItemBottomMargin);
        if (row.isEmpty()) return;

        if (kind == 3) {
            painter->save();
            QFont f = option.font;
            f.setBold(true);
            painter->setFont(f);
            painter->setPen(kTextSecondary());
            const QRect text(row.left() + kNarrowPadding, row.top(),
                             row.width() - 2 * kNarrowPadding, row.height());
            painter->drawText(text, Qt::AlignLeft | Qt::AlignVCenter,
                              index.data(SearchTitleRole).toString());
            painter->restore();
            return;
        }

        const QRect image(row.left() + kNarrowPadding,
                          row.top() + (row.height() - kSmallItemHeight) / 2,
                          kSmallItemHeight, kSmallItemHeight);
        const QIcon icon = qvariant_cast<QIcon>(index.data(Qt::DecorationRole));
        drawCover(painter, image, icon.pixmap(image.size()));

        const int textLeft = image.right() + kNarrowPadding;
        const int reservedRight = kNarrowPadding + kIconSmall + kNarrowPadding;
        const QRect text(textLeft, row.top(),
                         qMax(0, row.right() - reservedRight - textLeft), row.height());
        QRect first = text; first.setHeight(text.height() / 2);
        QRect second = text; second.setTop(first.bottom());

        painter->save();
        painter->setFont(option.font);
        painter->setPen(kTextPrimary());
        painter->drawText(first, Qt::AlignLeft | Qt::AlignVCenter,
                          QFontMetrics(option.font).elidedText(
                              index.data(SearchTitleRole).toString(), Qt::ElideRight, first.width()));
        QFont secondaryFont = option.font;
        secondaryFont.setPixelSize(kSecondaryFontSize);
        painter->setFont(secondaryFont);
        painter->setPen(kTextSecondary());
        painter->drawText(second, Qt::AlignLeft | Qt::AlignVCenter,
                          QFontMetrics(secondaryFont).elidedText(
                              index.data(SearchSubtitleRole).toString(), Qt::ElideRight, second.width()));
        const bool isHistory = index.data(Qt::UserRole + 14).toBool();
        const int touchW = kSmallItemHeight; // 48dp, listitem_search.xml context_menu_touch_area
        const QRect touchArea(row.right() - touchW, row.top(), touchW, row.height());
        const bool hoverCtx = index.data(Qt::UserRole + 16).toBool();
        const bool pressCtx = index.data(Qt::UserRole + 17).toBool();
        if (hoverCtx || pressCtx) {
            // APK: context_menu_touch_area_selector.xml (pre-v21) pressed/focused light 9patch assets.
            // v21 uses selectableItemBackgroundBorderless (ripple) — ADAPTED to 9patch/fallback.
            const QString asset = pressCtx
                ? QStringLiteral("list_selector_background_pressed_light.9.png")
                : QStringLiteral("list_selector_background_focused_light.9.png");
            const QPixmap pm = AssetManager::pixmap(asset);
            painter->save();
            if (!pm.isNull() && pm.width() > 2 && pm.height() > 2) {
                // Crop 9-patch marker border (1px) before drawing.
                painter->drawPixmap(touchArea, pm.copy(1, 1, pm.width() - 2, pm.height() - 2));
            } else {
                painter->setPen(Qt::NoPen);
                painter->setBrush(sony::activeControlHighlight());
                painter->drawRect(touchArea);
            }
            painter->restore();
        }
        const QPixmap rightIcon = isHistory
            ? AssetManager::pixmap(QStringLiteral("ic_close.png"))
            : AssetManager::pixmap(QStringLiteral("ic_more_vertical.png"));
        if (!rightIcon.isNull()) {
            const QRect mic(row.right() - kNarrowPadding - kIconSmall,
                            row.center().y() - kIconSmall / 2, kIconSmall, kIconSmall);
            const QPixmap scaled = rightIcon.scaled(mic.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            QPixmap tinted = scaled;
            QPainter tp(&tinted);
            tp.setCompositionMode(QPainter::CompositionMode_SourceIn);
            tp.fillRect(tinted.rect(), sony::activeIconColor()); // ThemedImageView/ContextMenuIconView: black54 light / white70 dark
            tp.end();
            painter->drawPixmap(mic, tinted.isNull() ? scaled : tinted);
        }
        painter->restore();
    }
};

} // namespace

SearchView::SearchView(QWidget *parent)
    : QWidget(parent),
      m_input(nullptr),
      m_results(nullptr),
      m_emptyState(nullptr),
      m_pages(nullptr),
      m_model(nullptr)
{
    setObjectName(QStringLiteral("SearchView"));

    // UIUtils.java:241 -> default tema light; styles.xml:100/ThemeColor.window()
    // -> light_theme_default_window_background_color (colors.xml:94).
    QPalette lightPalette = palette();
    lightPalette.setColor(QPalette::Window, sony::activeWindowBackground());
    lightPalette.setColor(QPalette::WindowText, kTextPrimary());
    lightPalette.setColor(QPalette::Base, sony::activeWindowBackground());
    lightPalette.setColor(QPalette::AlternateBase, sony::activeWindowBackground());
    lightPalette.setColor(QPalette::Text, kTextPrimary());
    lightPalette.setColor(QPalette::Button, sony::activeWindowBackground());
    lightPalette.setColor(QPalette::ButtonText, kTextPrimary());
    setPalette(lightPalette);
    setAutoFillBackground(true);
    setStyleSheet(QStringLiteral("QWidget#SearchView { background: %1; }")
                      .arg(sony::activeWindowBackground().name(QColor::HexArgb)));

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0); // FrameLayout sumber memenuhi viewport.
    outer->setSpacing(0);

    // APK abc_search_view.xml: search_edit_frame margin L/R 8dp, search_src_text 36dp, padding L/R 8dp.
    m_inputContainer = new QWidget(this);
    m_inputContainer->setObjectName(QStringLiteral("search_edit_frame"));
    m_inputContainer->setFixedHeight(kActionBarHeight); // action bar container 56dp
    auto *inputRow = new QHBoxLayout(m_inputContainer);
    inputRow->setContentsMargins(8 * kDp, 0, 8 * kDp, 0);
    inputRow->setSpacing(0);

    m_input = new QLineEdit(m_inputContainer);
    m_input->setObjectName(QStringLiteral("searchInput"));  // @id/search_src_text
    m_input->setAccessibleName(QStringLiteral("Search query")); // abc_searchview_description_query
    m_input->setPlaceholderText(kSearchHint);
    m_input->setFixedHeight(36 * kDp); // abc_search_view.xml:9 search_src_text height 36dp
    QPalette inputPalette = m_input->palette();
    inputPalette.setColor(QPalette::Base, kInputBackground);
    inputPalette.setColor(QPalette::Text, kTextPrimary());
    inputPalette.setColor(QPalette::PlaceholderText, kTextSecondary());
    m_input->setPalette(inputPalette);
    // styles.xml:1254 queryBackground=@null; text padding 8dp (abc_dropdownitem_text_padding).
    m_input->setStyleSheet(QStringLiteral(
        "QLineEdit#searchInput { background: transparent; border: 0; padding-left: 16px; padding-right: 16px; }"));
    // abc_search_view.xml:5 @id/search_button (strings.xml:36 = "Search").
    const QPixmap searchIcon = AssetManager::pixmap(QStringLiteral("ic_search.png"));
    if (!searchIcon.isNull()) {
        m_searchAction = m_input->addAction(QIcon(searchIcon),
                                            QLineEdit::LeadingPosition);
        m_searchAction->setObjectName(QStringLiteral("search_button"));
        m_searchAction->setToolTip(QStringLiteral("Search"));
    }
    // abc_search_view.xml:10 @id/search_close_btn (strings.xml:34 = "Clear query").
    const QPixmap clearIcon = AssetManager::pixmap(QStringLiteral("ic_close.png"));
    if (!clearIcon.isNull()) {
        m_clearAction = m_input->addAction(QIcon(clearIcon),
                                           QLineEdit::TrailingPosition);
        m_clearAction->setObjectName(QStringLiteral("search_close_btn"));
        m_clearAction->setToolTip(QStringLiteral("Clear query"));
        connect(m_clearAction, &QAction::triggered, this, [this]() {
            m_input->clear();
            m_input->setFocus();
        });
    }
    inputRow->addWidget(m_input, 1);
    outer->addWidget(m_inputContainer);

    m_pages = new QStackedWidget(this);

    // ---- frag_search.xml @id/search_list ----
    auto *resultsPage = new QWidget(m_pages);
    auto *resultsLayout = new QVBoxLayout(resultsPage);
    resultsLayout->setContentsMargins(kSearchMargin, kSearchMargin, kSearchMargin,
                                      kListBottomPadding); // paddingBottom=8.0dip.
    resultsLayout->setSpacing(0);
    m_results = new QListWidget(resultsPage);
    m_results->setObjectName(QStringLiteral("search_list"));
    m_results->setFrameShape(QFrame::NoFrame);
    m_results->setMouseTracking(true);
    // B07-N02: listitem_search.xml background="?selectableItemBackground", clickable.
    m_results->setStyleSheet(QStringLiteral(
        "QListWidget#search_list { background: transparent; outline: 0; }"
        "QListWidget#search_list::item { background: transparent; }"
        "QListWidget#search_list::item:hover { background: %1; }"
        "QListWidget#search_list::item:selected { background: %1; }")
                                  .arg(sony::activeControlHighlight().name(QColor::HexArgb))); // APK ?selectableItemBackground/control_highlight light+dark

    // listitem_search.xml — baris digambar delegate; placeholder menjaga traceability @id.
    auto *traceRow = new QWidget(resultsPage);
    traceRow->setFixedSize(0, 0);
    traceRow->hide();
    auto *traceImage = new QLabel(traceRow);
    traceImage->setObjectName(QStringLiteral("image")); // listitem_search.xml @id/image
    auto *traceTitle = new QLabel(traceRow);
    traceTitle->setObjectName(QStringLiteral("text1"));
    auto *traceSubtitle = new QLabel(traceRow);
    traceSubtitle->setObjectName(QStringLiteral("text2"));
    auto *traceMenuIcon = new QLabel(traceRow);
    traceMenuIcon->setObjectName(QStringLiteral("context_menu_icon"));
    auto *traceMenuTouch = new QLabel(traceRow);
    traceMenuTouch->setObjectName(QStringLiteral("context_menu_touch_area")); // B07-N02 traceability
    m_results->setItemDelegate(new SearchItemDelegate(m_results));
    m_results->setSpacing(0);
    m_results->viewport()->installEventFilter(this);
    resultsLayout->addWidget(m_results);
    m_pages->addWidget(resultsPage); // index 0.

    // ---- frag_search.xml @id/empty_search_state ----
    auto *emptyPage = new QWidget(m_pages);
    auto *emptyLayout = new QVBoxLayout(emptyPage);
    emptyLayout->setContentsMargins(0, kActionBarHeight, 0, 0); // layout_marginTop=?actionBarSize.
    emptyLayout->setSpacing(0);
    m_emptyState = new QLabel(emptyPage);
    m_emptyState->setObjectName(QStringLiteral("empty_search_state"));
    m_emptyState->setText(kNoResults); // @string/search_no_results_match.
    m_emptyState->setAlignment(Qt::AlignCenter); // gravity=center.
    m_emptyState->setMinimumHeight(kItemHeight); // minHeight=?listPreferredItemHeight.
    m_emptyState->setStyleSheet(QStringLiteral("QLabel { padding: %1px; }")
                                    .arg(kMediumPadding)); // padding=16.0dip.
    QPalette emptyPalette = m_emptyState->palette();
    emptyPalette.setColor(QPalette::WindowText, kTextPrimary()); // TextAppearance.AppCompat.Subhead default primary
    m_emptyState->setPalette(emptyPalette);
    emptyLayout->addWidget(m_emptyState, 0, Qt::AlignHCenter);
    emptyLayout->addStretch(1);
    m_pages->addWidget(emptyPage); // index 1.

    outer->addWidget(m_pages, 1);

    // B07-N01/N07: frag_search.xml @id/progress_bar marginTop=100.0dip, center|top, visibility=gone.
    // SearchFragment.java:597-614: show progress after 1s delay, hide on complete.
    m_progress = new QProgressBar(this);
    m_progress->setObjectName(QStringLiteral("progress_bar"));
    m_progress->setRange(0, 0); // indeterminate (SearchProgressSpinner style equivalent)
    m_progress->setFixedSize(48 * kDp, 48 * kDp);
    m_progress->hide();
    m_showProgressTimer = new QTimer(this);
    m_showProgressTimer->setSingleShot(true);
    m_showProgressTimer->setInterval(1000);
    connect(m_showProgressTimer, &QTimer::timeout, this, [this]() {
        if (m_progress) { m_progress->show(); m_progress->raise(); }
    });

    // B07-N07: SearchFragment.java:597-614 - show progress after 1s delay, hide on complete.
    connect(m_input, &QLineEdit::textChanged, this, [this](const QString &text) {
        if (m_clearAction) {
            m_clearAction->setVisible(!text.isEmpty());
        }
        if (m_showProgressTimer) {
            m_showProgressTimer->stop();
            if (m_progress) m_progress->hide();
            if (!text.trimmed().isEmpty()) m_showProgressTimer->start();
        }
        applyFilter(text);
        if (m_showProgressTimer) {
            m_showProgressTimer->stop();
            if (m_progress) m_progress->hide();
        }
    });
    if (m_clearAction) {
        m_clearAction->setVisible(!m_input->text().isEmpty());
    }
    loadHistory();
    // D-ADR008-BAG3-06: APK SearchFragment.java:480-499 activates on single tap
    // (onSearchItemClicked). QListWidget::itemActivated fires only on
    // double-click/Enter, so mouse single clicks use itemClicked with the same
    // handler. Clicks in the right-edge context touch area are excluded here:
    // their release is consumed by eventFilter (history delete / context menu).
    connect(m_results, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        if (!item) return;
        const QRect rowRect = m_results->visualItemRect(item);
        const QRect touchArea(rowRect.right() - kSmallItemHeight, rowRect.top(),
                              kSmallItemHeight, rowRect.height());
        const QPoint vpPos = m_results->viewport()->mapFromGlobal(QCursor::pos());
        if (touchArea.contains(vpPos)) return;
        activateItem(item);
    });
    connect(m_results, &QListWidget::itemActivated, this, [this](QListWidgetItem *item) {
        activateItem(item);
    });
    // B07-N08: SearchFragment.java:511-538 context menu per type.
    connect(this, &SearchView::contextMenuRequested, this, [this](int kind, int sourceRow, const QString &title) {
        QMenu menu(m_results);
        const bool isTrack = kind == TrackKind;
        const bool isAlbum = kind == AlbumKind;
        const bool isArtist = kind == ArtistKind;
        if (!title.isEmpty()) menu.addSection(title); // ContextMenuBuilder.setTitle

        if (isTrack || isAlbum) {
            QAction *addTo = menu.addAction(QStringLiteral("Add to..."));
            addTo->setEnabled(false); // BLOCKED BAG-9 (ADR-008, legacy BAG-09 backend)
        }
        // APK: setEnqueue(z) only when in play queue mode. Desktop has no play queue mode -> hide (ADAPTED).
        const bool inPlayQueueMode = false; // TODO BAG-4 (ADR-008, legacy BAG-05 playqueue): wire PlaybackController.isInPlayQueueMode
        if (inPlayQueueMode && (isTrack || isAlbum || isArtist)) {
            QAction *enqueue = menu.addAction(QStringLiteral("Add to play queue"));
            enqueue->setEnabled(false); // BLOCKED BAG-4/BAG-9 (ADR-008, legacy BAG-05 playqueue/BAG-09 backend)
        }
        if (isTrack || isAlbum) {
            QAction *goArtist = menu.addAction(QStringLiteral("Go to artist"));
            connect(goArtist, &QAction::triggered, this, [this, sourceRow]() {
                if (m_model && sourceRow >= 0) {
                    const QModelIndex idx = m_model->index(sourceRow, 0);
                    emit artistActivated(m_model->data(idx, LibraryModel::ArtistRole).toString());
                }
            });
        }
        if (isTrack) {
            QAction *goAlbum = menu.addAction(QStringLiteral("Go to album"));
            connect(goAlbum, &QAction::triggered, this, [this, sourceRow]() {
                if (m_model && sourceRow >= 0) {
                    const QModelIndex idx = m_model->index(sourceRow, 0);
                    emit albumActivated(m_model->data(idx, LibraryModel::AlbumRole).toString());
                }
            });
        }
        if (isTrack || isAlbum || isArtist) {
            QAction *del = menu.addAction(QStringLiteral("Delete from storage"));
            del->setEnabled(false); // safety: not implemented
        }
        if (isTrack) {
            QAction *fav = menu.addAction(QStringLiteral("Add to favourites"));
            fav->setEnabled(false); // BLOCKED BAG-9 (ADR-008, legacy BAG-09 backend)
        }
        {
            QAction *send = menu.addAction(QStringLiteral("Send"));
            send->setEnabled(false); // BLOCKED/ADAPTED desktop share
        }
        menu.exec(QCursor::pos());
    });
    applyFilter(QString());
}

void SearchView::activateItem(QListWidgetItem *item)
{
    if (!item) return;
    const int kind = item->data(Qt::UserRole + 10).toInt();
    if (kind == LabelKind) return;
    const bool isHistory = item->data(Qt::UserRole + 14).toBool();
    const QString title = item->data(SearchTitleRole).toString();
    const QString subtitle = item->data(SearchSubtitleRole).toString();
    const QString path = item->data(Qt::UserRole + 13).toString();
    const int sourceRow = item->data(Qt::UserRole + 11).toInt();
    // A double-click emits itemClicked (twice) followed by itemActivated; the
    // handler must run once for that gesture (single-click semantics above).
    const QString activateKey = QStringLiteral("%1|%2|%3|%4")
                                    .arg(kind).arg(sourceRow).arg(title, path);
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (activateKey == m_lastActivateKey && nowMs - m_lastActivateMs < 700) return;
    m_lastActivateKey = activateKey;
    m_lastActivateMs = nowMs;
    if (kind == TrackKind) {
        int row = sourceRow;
        if (isHistory && !path.isEmpty()) {
            const int found = findTrackRowByPath(path);
            if (found >= 0) row = found;
        }
        addHistoryEntry(kind, title, subtitle, QString(), path);
        emit trackActivated(row);
    } else if (kind == ArtistKind) {
        addHistoryEntry(kind, title, subtitle, QString(), QString());
        emit artistActivated(title);
    } else if (kind == AlbumKind) {
        addHistoryEntry(kind, title, subtitle, QString(), QString());
        emit albumActivated(title);
    }
    if (m_input->text().trimmed().isEmpty()) showHistory();
}

void SearchView::setModel(LibraryModel *model)
{
    if (m_model && m_model != model) {
        disconnect(m_model, nullptr, this, nullptr);
    }
    m_model = model;
    if (m_model) {
        connect(m_model, &QAbstractItemModel::modelReset, this, [this]() {
            applyFilter(m_input->text());
        });
    }
    applyFilter(m_input->text());
}

void SearchView::addLabelItem(const QString &text)
{
    auto *item = new QListWidgetItem(m_results);
    item->setSizeHint(QSize(0, kSmallItemHeight));
    item->setData(Qt::UserRole + 10, LabelKind);
    item->setData(SearchTitleRole, text);
    item->setData(Qt::DisplayRole, text);
    item->setFlags(Qt::NoItemFlags); // label non-selectable
}

void SearchView::addResultItem(ResultKind kind, int sourceRow, const QString &title,
                               const QString &subtitle, const QPixmap &icon, bool isHistory)
{
    auto *item = new QListWidgetItem(m_results);
    item->setSizeHint(QSize(0, kSmallItemHeight + kItemBottomMargin));
    item->setData(Qt::UserRole + 10, static_cast<int>(kind));
    item->setData(Qt::UserRole + 11, sourceRow);
    item->setData(Qt::UserRole + 12, title);
    item->setData(Qt::UserRole + 14, isHistory);
    item->setData(Qt::DecorationRole, QVariant::fromValue(QIcon(icon)));
    item->setData(SearchTitleRole, title);
    item->setData(SearchSubtitleRole, subtitle);
    item->setData(Qt::DisplayRole, title);
}

QPixmap SearchView::resolveResultArt(ResultKind kind, int sourceRow,
                                     const QString &titleText, const QString &path) const
{
    // D-ADR008-BAG3-04: APK search art chain (ArtDecoder.java:249-255 +
    // SearchAdapter.java:200-232) is real art -> generated artwork seeded by the
    // displayed title text -> default icon. Artist rows have no real-art source
    // on desktop, so they go straight to generated -> default artist icon.
    int row = sourceRow;
    if (row < 0 && m_model) {
        if (kind == TrackKind && !path.isEmpty()) {
            row = findTrackRowByPath(path);
        } else if (kind == AlbumKind) {
            for (int i = 0; i < m_model->rowCount(); ++i) {
                if (m_model->data(m_model->index(i, 0), LibraryModel::AlbumRole).toString() == titleText) {
                    row = i;
                    break;
                }
            }
        }
    }
    QPixmap art;
    if (kind != ArtistKind && row >= 0 && m_model) {
        const QString artPath = m_model->data(m_model->index(row, 0), LibraryModel::ArtPathRole).toString();
        if (!artPath.isEmpty()) art = QPixmap(artPath);
    }
    if (art.isNull()) art = GeneratedArtwork::generate(titleText, 256);
    if (art.isNull()) {
        art = AssetManager::pixmap(kind == ArtistKind
                                       ? QStringLiteral("music_list_default_artist.png")
                                       : QStringLiteral("music_list_default_album.png"));
    }
    return art;
}

void SearchView::applyFilter(const QString &query)
{
    m_results->clear();
    if (!m_model) {
        m_pages->setCurrentIndex(1);
        return;
    }

    const QString needle = query.trimmed();
    // B07-N03: APK SearchLoader.java:40-41 - query kosong mengembalikan SearchHistory.
    // ADAPTED desktop: history lokal QSettings; jika kosong -> empty state.
    if (needle.isEmpty()) {
        showHistory();
        return;
    }
    // D-ADR008-BAG3-03: APK Search.java:64-107 (per-type gating + match
    // priority), SearchQueryResult.java:84-103 (sort by priority then name,
    // crop 10 per type, toList order Tracks->Artists->Albums). Priority values
    // from SearchConstants.java:17-23 (VERY_HIGH=4 .. NO_MATCH=-1); delimiters
    // from Search.java:12 ("[-\\., ]+").
    const auto isDelimiter = [](QChar c) {
        return c == QLatin1Char('-') || c == QLatin1Char('.')
            || c == QLatin1Char(',') || c == QLatin1Char(' ');
    };
    const auto matchAfterDelimiter = [&isDelimiter](const QString &field, const QString &q) {
        for (int pos = field.indexOf(q, 0, Qt::CaseInsensitive); pos >= 0;
             pos = field.indexOf(q, pos + 1, Qt::CaseInsensitive)) {
            if (pos > 0 && isDelimiter(field.at(pos - 1))) return true;
        }
        return false;
    };
    const auto allTokensAnywhere = [&isDelimiter](const QString &concat, const QString &q) {
        QStringList tokens;
        QString cur;
        for (const QChar c : q) {
            if (isDelimiter(c)) {
                if (!cur.isEmpty()) { tokens.append(cur); cur.clear(); }
            } else {
                cur += c;
            }
        }
        if (!cur.isEmpty()) tokens.append(cur);
        if (tokens.isEmpty()) return false;
        for (const QString &tok : tokens) {
            if (!concat.contains(tok, Qt::CaseInsensitive)) return false;
        }
        return true;
    };
    const auto computePriority = [&](const QString &primary, const QString &secondary,
                                     const QString &concat) -> int {
        if (primary.startsWith(needle, Qt::CaseInsensitive)) return 4;      // VERY_HIGH
        if (matchAfterDelimiter(primary, needle)) return 3;                 // HIGH
        if (primary.contains(needle, Qt::CaseInsensitive)) return 1;        // LOW
        if (secondary.startsWith(needle, Qt::CaseInsensitive)) return 2;    // MEDIUM
        if (allTokensAnywhere(concat, needle)) return 2;                    // MEDIUM
        if (matchAfterDelimiter(secondary, needle)) return 1;               // LOW
        if (secondary.contains(needle, Qt::CaseInsensitive)) return 0;      // VERY_LOW
        return -1;                                                          // NO_MATCH
    };
    struct Hit { int row; QString title; QString artist; QString album; int priority; };
    QVector<Hit> tracks;
    QSet<QString> seenArtists;
    QSet<QString> seenAlbums;
    QVector<Hit> artists;
    QVector<Hit> albums;

    for (int row = 0; row < m_model->rowCount(); ++row) {
        const QModelIndex index = m_model->index(row, 0);
        const QString title = m_model->data(index, LibraryModel::TitleRole).toString();
        const QString artist = m_model->data(index, LibraryModel::ArtistRole).toString();
        const QString album = m_model->data(index, LibraryModel::AlbumRole).toString();
        const bool artistMatch = artist.contains(needle, Qt::CaseInsensitive);
        const bool albumMatch = album.contains(needle, Qt::CaseInsensitive);
        const bool titleMatch = title.contains(needle, Qt::CaseInsensitive);
        // Search.java:74-82 gating; addSearchResult drops NO_MATCH (:104-106).
        if (artistMatch && !artist.isEmpty() && !seenArtists.contains(artist.toLower())) {
            const int p = computePriority(artist, QString(), artist);
            if (p >= 0) {
                seenArtists.insert(artist.toLower());
                artists.append({row, artist, QString(), QString(), p});
            }
        }
        if ((albumMatch || artistMatch) && !album.isEmpty() && !seenAlbums.contains(album.toLower())) {
            const int p = computePriority(album, artist, album + artist);
            if (p >= 0) {
                seenAlbums.insert(album.toLower());
                albums.append({row, album, artist, QString(), p});
            }
        }
        if (titleMatch || albumMatch || artistMatch) {
            const int p = computePriority(title, artist, album + artist + title);
            if (p >= 0) tracks.append({row, title, artist, album, p});
        }
    }

    const auto byPriorityThenName = [](const Hit &a, const Hit &b) {
        if (a.priority != b.priority) return a.priority > b.priority;
        return a.title.compare(b.title, Qt::CaseInsensitive) < 0;
    };
    std::stable_sort(tracks.begin(), tracks.end(), byPriorityThenName);
    std::stable_sort(artists.begin(), artists.end(), byPriorityThenName);
    std::stable_sort(albums.begin(), albums.end(), byPriorityThenName);
    if (tracks.size() > 10) tracks.resize(10);
    if (artists.size() > 10) artists.resize(10);
    if (albums.size() > 10) albums.resize(10);

    // SearchQueryResult.toList() order: Tracks -> Artists -> Albums.
    // SearchAdapter.java: label ARTIST/ALBUM/TRACK pakai strings.xml:904,903,912.
    if (!tracks.isEmpty()) {
        addLabelItem(QStringLiteral("Songs")); // tile_tracks
        for (const Hit &h : tracks) {
            addResultItem(TrackKind, h.row, h.title, h.artist, resolveResultArt(TrackKind, h.row, h.title, QString()));
            if (auto *li = m_results->item(m_results->count()-1)) {
                const QModelIndex mi = m_model->index(h.row, 0);
                li->setData(Qt::UserRole + 13, m_model->data(mi, LibraryModel::PathRole).toString());
            }
        }
    }
    if (!artists.isEmpty()) {
        addLabelItem(QStringLiteral("Artists")); // tile_artists
        for (const Hit &h : artists) addResultItem(ArtistKind, h.row, h.title, QStringLiteral("Artist"), resolveResultArt(ArtistKind, h.row, h.title, QString()));
    }
    if (!albums.isEmpty()) {
        addLabelItem(QStringLiteral("Albums")); // tile_albums
        for (const Hit &h : albums) addResultItem(AlbumKind, h.row, h.title, h.artist, resolveResultArt(AlbumKind, h.row, h.title, QString()));
    }

    m_pages->setCurrentIndex(m_results->count() > 0 ? 0 : 1);
}


void SearchView::loadHistory()
{
    m_history.clear();
    QSettings st;
    const int n = st.beginReadArray(QStringLiteral("search/history"));
    for (int i = 0; i < n && i < 10; ++i) {
        st.setArrayIndex(i);
        HistoryEntry e;
        e.kind = st.value(QStringLiteral("kind"), TrackKind).toInt();
        e.title = st.value(QStringLiteral("title")).toString();
        e.subtitle = st.value(QStringLiteral("subtitle")).toString();
        e.album = st.value(QStringLiteral("album")).toString();
        e.path = st.value(QStringLiteral("path")).toString();
        e.ts = st.value(QStringLiteral("ts"), 0).toLongLong();
        if (!e.title.isEmpty()) m_history.append(e);
    }
    st.endArray();
}

void SearchView::saveHistory() const
{
    QSettings st;
    st.beginWriteArray(QStringLiteral("search/history"));
    const int n = qMin(m_history.size(), 10);
    for (int i = 0; i < n; ++i) {
        st.setArrayIndex(i);
        const HistoryEntry &e = m_history.at(i);
        st.setValue(QStringLiteral("kind"), e.kind);
        st.setValue(QStringLiteral("title"), e.title);
        st.setValue(QStringLiteral("subtitle"), e.subtitle);
        st.setValue(QStringLiteral("album"), e.album);
        st.setValue(QStringLiteral("path"), e.path);
        st.setValue(QStringLiteral("ts"), e.ts);
    }
    st.endArray();
}

void SearchView::addHistoryEntry(int kind, const QString &title, const QString &subtitle,
                                 const QString &album, const QString &path)
{
    HistoryEntry e;
    e.kind = kind;
    e.title = title;
    e.subtitle = subtitle;
    e.album = album;
    e.path = path;
    e.ts = QDateTime::currentMSecsSinceEpoch();
    for (int i = m_history.size() - 1; i >= 0; --i) {
        const HistoryEntry &x = m_history.at(i);
        if (x.kind == kind && x.title == title && x.path == path) m_history.removeAt(i);
    }
    m_history.prepend(e);
    while (m_history.size() > 10) m_history.removeLast();
    saveHistory();
}

void SearchView::removeHistoryEntry(int index)
{
    // index in list widget; find corresponding history item by scanning visible history rows
    if (!m_results) return;
    QListWidgetItem *it = m_results->item(index);
    if (!it || !it->data(Qt::UserRole + 14).toBool()) return;
    const QString title = it->data(SearchTitleRole).toString();
    const QString path = it->data(Qt::UserRole + 13).toString();
    const int kind = it->data(Qt::UserRole + 10).toInt();
    for (int i = 0; i < m_history.size(); ++i) {
        if (m_history.at(i).kind == kind && m_history.at(i).title == title && m_history.at(i).path == path) {
            m_history.removeAt(i);
            break;
        }
    }
    saveHistory();
}

int SearchView::findTrackRowByPath(const QString &path) const
{
    if (!m_model || path.isEmpty()) return -1;
    for (int row = 0; row < m_model->rowCount(); ++row) {
        const QModelIndex idx = m_model->index(row, 0);
        if (m_model->data(idx, LibraryModel::PathRole).toString() == path) return row;
    }
    return -1;
}

void SearchView::showHistory()
{
    m_hoverContextRow = -1;
    m_results->clear();
    // B07-N03: APK shows Recent searches label + history items; empty/no history -> empty state.
    if (m_history.isEmpty()) {
        m_pages->setCurrentIndex(1);
        return;
    }
    addLabelItem(QStringLiteral("Recent searches")); // strings.xml:860 search_recent_divider
    for (const HistoryEntry &e : m_history) {
        QString sub = e.subtitle;
        if (e.kind == ArtistKind) sub = QStringLiteral("Artist");
        else if (e.kind == AlbumKind && sub.isEmpty()) sub = QStringLiteral("Album");
        const QPixmap icon = resolveResultArt(static_cast<ResultKind>(e.kind), -1, e.title, e.path);
        addResultItem(static_cast<ResultKind>(e.kind), -1, e.title, sub, icon, true);
        if (auto *li = m_results->item(m_results->count()-1)) li->setData(Qt::UserRole + 13, e.path);
    }
    m_pages->setCurrentIndex(0);
}
void SearchView::setInputHostedInToolbar(bool hosted)
{
    // Saat query di-host di toolbar (samping garis tiga), ikon magnifier kecil
    // di dalam input disembunyikan agar tidak duplikat (permintaan pengguna,
    // APK collapseActionView: satu action view di toolbar).
    if (m_searchAction) {
        m_searchAction->setVisible(!hosted);
    }
}

void SearchView::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // B07-N01: frag_search.xml progress_bar layout_gravity=center|top, marginTop=100.0dip
    if (m_progress) {
        m_progress->move((width() - m_progress->width()) / 2, 100 * kDp);
        m_progress->raise();
    }
}

bool SearchView::eventFilter(QObject *watched, QEvent *event)
{
    // B07-N02/B07-N03: context menu touch area 48dp right; history items use close to clear.
    if (m_results && watched == m_results->viewport()) {
        auto clearHover = [this]() {
            if (m_hoverContextRow >= 0) {
                if (auto *old = m_results->item(m_hoverContextRow)) {
                    old->setData(Qt::UserRole + 16, false);
                    old->setData(Qt::UserRole + 17, false);
                }
                m_hoverContextRow = -1;
            }
        };
        if (event->type() == QEvent::Leave) {
            clearHover();
        } else if (event->type() == QEvent::MouseMove || event->type() == QEvent::MouseButtonPress
                   || event->type() == QEvent::MouseButtonRelease) {
            auto *me = static_cast<QMouseEvent *>(event);
            const QModelIndex idx = m_results->indexAt(me->pos());
            int hitRow = -1;
            bool inCtx = false;
            if (idx.isValid()) {
                const int kind = idx.data(Qt::UserRole + 10).toInt();
                if (kind != LabelKind) {
                    const QRect rowRect = m_results->visualItemRect(m_results->item(idx.row()));
                    const int touchW = kSmallItemHeight; // 48dp
                    const QRect touchArea(rowRect.right() - touchW, rowRect.top(), touchW, rowRect.height());
                    inCtx = touchArea.contains(me->pos());
                    if (inCtx) hitRow = idx.row();
                }
            }
            if (event->type() == QEvent::MouseMove) {
                if (hitRow != m_hoverContextRow) clearHover();
                if (hitRow >= 0) {
                    if (auto *it = m_results->item(hitRow)) {
                        it->setData(Qt::UserRole + 16, true);
                        m_hoverContextRow = hitRow;
                    }
                }
            } else if (event->type() == QEvent::MouseButtonPress) {
                if (hitRow != m_hoverContextRow) clearHover();
                if (hitRow >= 0) {
                    if (auto *it = m_results->item(hitRow)) {
                        it->setData(Qt::UserRole + 16, true);
                        it->setData(Qt::UserRole + 17, true);
                        m_hoverContextRow = hitRow;
                    }
                }
            } else if (event->type() == QEvent::MouseButtonRelease) {
                if (auto *old = m_results->item(m_hoverContextRow)) old->setData(Qt::UserRole + 17, false);
                if (inCtx && idx.isValid()) {
                    const bool isHistory = idx.data(Qt::UserRole + 14).toBool();
                    if (isHistory) {
                        removeHistoryEntry(idx.row());
                        m_hoverContextRow = -1;
                        showHistory();
                        return true;
                    }
                    emit contextMenuRequested(idx.data(Qt::UserRole + 10).toInt(),
                                              idx.data(Qt::UserRole + 11).toInt(),
                                              idx.data(SearchTitleRole).toString());
                    return true;
                }
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void SearchView::savePreCollapseQuery()
{
    // MusicSearchView.java:28-31 onActionViewCollapsed saves query before super.
    if (m_input) m_savedPreCollapseQuery = m_input->text();
}

void SearchView::restorePreCollapseQueryIfEmpty()
{
    // SearchFragment.java:359-369 restores savedPreCollapseQuery via post if query empty.
    if (m_input && m_input->text().isEmpty() && !m_savedPreCollapseQuery.isEmpty()) {
        m_input->setText(m_savedPreCollapseQuery);
    }
}
