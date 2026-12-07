#include "QueueView.h"
#include "model/library/LibraryModel.h"
#include "assets/AssetManager.h"
#include "ui/common/SonyTheme.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QColor>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPalette>
#include <QProgressBar>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPixmap>
#include <QPushButton>
#include <QSize>
#include <QSizePolicy>
#include <QVBoxLayout>
#include <QWidget>


namespace {
// D-ADR008-DURATION-03: duration formatting delegates to
// sony::formatDuration (SonyTheme, canonical StringUtils port).
} // namespace

namespace {

// 720x1280 px = 360x640 dp @2x (ADR-003). Angka berasal dari dimens.xml /
// styles.xml / listitem_playqueue.xml / listitem_expandable_frame.xml Sony.
constexpr int kPxPerDp = 2;
constexpr int kRowHeightPx = 64 * kPxPerDp;            // listitem_height
constexpr int kImageSizePx = 64 * kPxPerDp;            // listitem_image_size
constexpr int kIndicatorPx = 16 * kPxPerDp;            // playqueue_indicator_icon_size
constexpr int kNarrowPaddingPx = 8 * kPxPerDp;         // listitem_narrow_padding
constexpr int kStandardPaddingPx = 16 * kPxPerDp;      // listitem_standard_padding
constexpr int kContextIconPaddingPx = 24 * kPxPerDp;   // context_menu_icon_padding
constexpr int kHandleWidthPx = 56 * kPxPerDp;          // playqueue_handle_width
constexpr int kHighResPaddingPx = 15 * kPxPerDp;       // high_res_indicator paddingStart
constexpr int kRowTitleSizePx = 16 * kPxPerDp;         // full_player_text_size_2 / MusicAppTextAppearanceMedium
constexpr int kRowSecondarySizePx = 14 * kPxPerDp;     // MusicAppTextAppearanceSmallSecondary
constexpr int kHeaderSizePx = 20 * kPxPerDp;           // full_player_text_size_1
constexpr int kContextIconPx = 48;                     // ukuran asli ic_more_vertical.png (xhdpi)
constexpr int kDragIconPx = 48;                        // ukuran asli drag_handle.png (xhdpi)
constexpr int kHighResWidthPx = 39;                    // ukuran asli hr_indicator_list_normal.png
constexpr int kHighResHeightPx = 24;

static bool isDarkTheme()
{
    return sony::isDarkTheme();
}

static QColor apkPrimaryTextColor()
{
    // APK: ThemeColor.themeSwitch(primary light/dark)
    return sony::activePrimaryText();
}

static QColor apkSecondaryTextColor()
{
    return sony::activeSecondaryText();
}

static QColor apkControlNormalColor()
{
    // APK: ?colorControlNormal -> light black_87_pct, dark white_100_pct
    return sony::activePrimaryText();
}

static QColor apkListDividerColor()
{
    // APK: ?android:listDivider -> light #ffd1d1d1, dark #ff494949 (colors.xml:96/44)
    return sony::activeListDivider();
}


QPixmap sonyPixmap(const QString &name, const QSize &size)
{
    const QPixmap pixmap = AssetManager::pixmap(name);
    if (pixmap.isNull() || size.isEmpty()) {
        return pixmap;
    }
    return pixmap.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

QPixmap tintedSonyPixmap(const QString &name, const QSize &size, const QColor &tint)
{
    // B05-A03 APK: PlayIndicatorView.java:31-34
    //   setPlayIndicator -> UIUtils.getTintedDrawable(getContext(), i)
    // Qt: tint mask pixmap dengan warna tema kontrol (control normal).
    QPixmap src = sonyPixmap(name, size);
    if (src.isNull()) return src;
    QPixmap tinted(src.size());
    tinted.fill(Qt::transparent);
    QPainter p(&tinted);
    p.drawPixmap(0, 0, src);
    p.setCompositionMode(QPainter::CompositionMode_SourceIn);
    p.fillRect(tinted.rect(), tint);
    p.end();
    return tinted;
}

void retainSpaceWhenHidden(QWidget *w)
{
    if (!w) return;
    QSizePolicy sp = w->sizePolicy();
    sp.setRetainSizeWhenHidden(true);
    w->setSizePolicy(sp);
}

QLabel *textLabel(const QString &objectName, const QString &color,
                  int pixelSize, QWidget *parent)
{
    auto *label = new QLabel(parent);
    label->setObjectName(objectName);
    label->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: %2px; }")
                             .arg(color).arg(pixelSize));
    return label;
}

} // namespace

QueueView::QueueView(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("QueueView"));

    auto *layout = new QVBoxLayout(this);
    // Outer container: frag_library_rearrangeable_list.xml root RelativeLayout fill_parent.
    // Horizontal margins dipertahankan dari implementasi Qt sebelumnya (bukan APK eksplisit di frag ini).
    layout->setContentsMargins(kStandardPaddingPx, 0, kStandardPaddingPx, 0);
    layout->setSpacing(0);

    // B05-N09: APK fragment header via toolbar title (PlayqueueFragment.setTitle),
    // bukan in-view label. Label in-view dihapus untuk parity layout.
    // Q-1: Save (play_queue.xml menu_play_queue_save) sebagai aksi level halaman (bukan per-row).
    auto *pageActions = new QHBoxLayout();
    pageActions->setContentsMargins(0, 0, 0, 0);
    pageActions->setSpacing(0);
    pageActions->addStretch(1);
    auto *saveBtn = new QPushButton(QStringLiteral("Save"), this);
    saveBtn->setObjectName(QStringLiteral("menu_play_queue_save"));
    saveBtn->setFlat(true);
    saveBtn->setFocusPolicy(Qt::NoFocus);
    saveBtn->setStyleSheet(QStringLiteral(
        "QPushButton { color: %1; background: transparent; border: 0px; padding: 8px 4px; font-size: %2px; }"
        "QPushButton:pressed { background: rgba(0,0,0,0.08); }")
        .arg(apkPrimaryTextColor().name(QColor::HexArgb)).arg(kRowSecondarySizePx));
    connect(saveBtn, &QPushButton::clicked, this, &QueueView::saveQueueRequested);
    pageActions->addWidget(saveBtn);
    layout->addLayout(pageActions);

    m_queue = new QListWidget(this);
    m_queue->setObjectName(QStringLiteral("play_queue_list"));
    // B05-A01 APK: frag_library_rearrangeable_list.xml
    //   paddingTop/Bottom="@dimen/default_list_vertical_padding" (8dp)
    //   clipToPadding="false"  divider="@null"  dividerHeight="@dimen/default_list_item_spacing" (2dp)
    // Qt: padding via stylesheet (best effort); clipToPadding false tidak punya
    // padanan langsung QListWidget — batasan framework, dicatat faktual.
    // Divider list null+2dp: row sudah punya divider internal (listitem_expandable_frame.xml#divider);
    // spacing list tetap 0 untuk menghindari double gap.
    m_queue->setStyleSheet(QStringLiteral(
        "QListWidget { background: transparent; border: 0px; color: %1; padding-top: %2px; padding-bottom: %2px; outline: 0; }"
        "QListWidget::item { background: transparent; }"
        "QListWidget::item:hover { background: %3; }"
        "QListWidget::item:selected { background: %3; }"
        "QListWidget::item:pressed { background: %3; }")
        .arg(apkPrimaryTextColor().name(QColor::HexArgb))
        .arg(kNarrowPaddingPx)
        .arg(sony::activeControlHighlight().name(QColor::HexArgb))); // ADAPTED: row state feedback (controlHighlight)
    m_queue->setSpacing(0);
    m_queue->setFrameShape(QFrame::NoFrame);
    m_queue->setSelectionMode(QAbstractItemView::SingleSelection);
    // Q-4: reorder nyata butuh sinkronisasi model/BAG-9; jangan aktifkan reorder UI palsu.
    m_queue->setDragDropMode(QAbstractItemView::NoDragDrop);
    m_queue->setDefaultDropAction(Qt::IgnoreAction);

    // B05-A01: ProgressBar id/progress_bar visibility=gone centerInParent style ProgressSpinner.
    // Placeholder hidden; binding loading state BLOCKED (BAG-9 ADR-008, legacy BAG-09/provider).
    auto *listContainer = new QWidget(this);
    auto *grid = new QGridLayout(listContainer);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(0);
    grid->addWidget(m_queue, 0, 0);
    m_progress = new QProgressBar(listContainer);
    m_progress->setObjectName(QStringLiteral("progress_bar"));
    m_progress->setRange(0, 0); // indeterminate ~ ProgressSpinner
    m_progress->setTextVisible(false);
    m_progress->setFixedSize(48, 48);
    m_progress->setVisible(false); // APK default gone
    grid->addWidget(m_progress, 0, 0, Qt::AlignCenter);

    // B05-A08: strings.xml:615 music_nocontent_category_play_queue
    // "There are no songs in the play queue"
    // Ditampilkan saat queue kosong; kondisi APK penuh (provider/loading) BLOCKED.
    m_emptyLabel = new QLabel(QStringLiteral("There are no songs in the play queue"), listContainer);
    m_emptyLabel->setObjectName(QStringLiteral("play_queue_empty"));
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setWordWrap(true);
    m_emptyLabel->setStyleSheet(QStringLiteral(
        "QLabel { color: %1; font-size: %2px; background: transparent; padding: 24px; }")
        .arg(apkSecondaryTextColor().name(QColor::HexArgb)).arg(kRowSecondarySizePx));
    m_emptyLabel->setVisible(false);
    grid->addWidget(m_emptyLabel, 0, 0, Qt::AlignCenter);

    layout->addWidget(listContainer, 1);

    m_playingRow = -1;
    refreshPlayIndicators();
    updateEmptyState();

    connect(m_queue, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        const int row = m_queue->row(item);
        // B05-A07/N04: QueueView tidak boleh jadi sumber kebenaran playback lokal.
        // trackActivated diteruskan; controller/wiring eksternal (BLOCKED/overlap)
        // yang harus memutuskan playingRow. Jangan tambah side effect lokal menyesatkan.
        emit trackActivated(row); // B05-N04: wiring controller di MainWindow (overlap izin)
    });

    // TODO(T1-05): drag reorder baru mengubah urutan visual, belum model (ADR-004).
}

void QueueView::refreshPlayIndicators()
{
    // B05-N05/N06: APK PlayqueueAdapter.java:47-83, PlayIndicatorView.java:31-40
    // NONE=hidden; BUFFERING=spinner; PLAYING=ic_queue_play; PAUSED=ic_queue_pause.
    // Playing states get bold text appearance.
    for (int i = 0; i < m_queue->count(); ++i) {
        QListWidgetItem *item = m_queue->item(i);
        QWidget *row = item ? m_queue->itemWidget(item) : nullptr;
        if (!row) continue;
        auto *indicatorWrap = row->findChild<QWidget *>(QStringLiteral("play_indicator"));
        auto *indicatorIcon = row ? row->findChild<QLabel *>(QStringLiteral("play_indicator_icon")) : nullptr;
        auto *indicatorSpinner = row ? row->findChild<QProgressBar *>(QStringLiteral("play_indicator_spinner")) : nullptr;
        auto *t1 = row->findChild<QLabel *>(QStringLiteral("text1"));
        auto *t2 = row->findChild<QLabel *>(QStringLiteral("text2"));
        auto *t3 = row->findChild<QLabel *>(QStringLiteral("text3"));
        const bool isCurrent = (i == m_playingRow);
        enum { NONE, BUFFERING, PLAYING, PAUSED } state = NONE;
        if (isCurrent) {
            if (m_buffering) state = BUFFERING;
            else if (m_isPlaying) state = PLAYING;
            else state = PAUSED;
        }
        // B05-A02 APK: PlayqueueAdapter.java:65-84
        //   NONE -> playIndicator.setVisibility(4) (INVISIBLE, space kept)
        //   BUFFERING/PLAYING/PAUSED -> VISIBLE(0)
        // Qt: wrap selalu visible dengan ukuran tetap; children disembunyikan saat NONE.
        if (indicatorWrap) indicatorWrap->setVisible(true);
        if (indicatorSpinner) indicatorSpinner->setVisible(state == BUFFERING);
        if (indicatorIcon) {
            indicatorIcon->setVisible(state == PLAYING || state == PAUSED);
            // B05-A03 APK: PlayIndicatorView.java:31-34 + UIUtils.getTintedDrawable()
            // Dark theme => tint WHITE; non-dark => drawable asli tanpa tint.
            const bool dark = sony::isDarkTheme();
            const QColor tint = sony::white100();
            if (state == PLAYING) {
                if (dark)
                    indicatorIcon->setPixmap(tintedSonyPixmap(QStringLiteral("ic_queue_play.png"), QSize(kIndicatorPx, kIndicatorPx), tint));
                else
                    indicatorIcon->setPixmap(sonyPixmap(QStringLiteral("ic_queue_play.png"), QSize(kIndicatorPx, kIndicatorPx)));
            } else if (state == PAUSED) {
                if (dark)
                    indicatorIcon->setPixmap(tintedSonyPixmap(QStringLiteral("ic_queue_pause.png"), QSize(kIndicatorPx, kIndicatorPx), tint));
                else
                    indicatorIcon->setPixmap(sonyPixmap(QStringLiteral("ic_queue_pause.png"), QSize(kIndicatorPx, kIndicatorPx)));
            } else {
                indicatorIcon->setPixmap(QPixmap());
            }
        }
        const bool bold = (state != NONE);
        const auto w = bold ? QFont::Bold : QFont::Normal;
        if (t1) { QFont f = t1->font(); f.setWeight(w); t1->setFont(f); }
        if (t2) { QFont f = t2->font(); f.setWeight(w); t2->setFont(f); }
        if (t3) { QFont f = t3->font(); f.setWeight(w); t3->setFont(f); }
    }
}

void QueueView::setPlayingRow(int row)
{
    m_playingRow = row;
    refreshPlayIndicators();
    if (m_playingRow >= 0 && m_playingRow < m_queue->count()) {
        if (auto *it = m_queue->item(m_playingRow))
            m_queue->scrollToItem(it); // B05-N14
    }
}

void QueueView::setPlaying(bool playing)
{
    m_isPlaying = playing;
    refreshPlayIndicators();
}

void QueueView::setBuffering(bool buffering)
{
    m_buffering = buffering;
    refreshPlayIndicators();
}

void QueueView::setDividerExpandedHookEnabled(bool enabled)
{
    // B05-N13: hook inert. Default no-op; tidak mengubah perilaku terlihat.
    // Wiring expand/collapse/divider state BLOCKED (butuh data/behavior APK lebih lengkap).
    m_dividerExpandHook = enabled;
}

void QueueView::setRowHighRes(int row, bool highRes, bool enabled)
{
    // B05-A05: struktur state-aware; tidak ada binding data saat ini.
    if (row < 0 || row >= m_queue->count()) return;
    QListWidgetItem *item = m_queue->item(row);
    QWidget *rw = item ? m_queue->itemWidget(item) : nullptr;
    if (!rw) return;
    auto *icon = rw->findChild<QLabel *>(QStringLiteral("high_res_indicator"));
    if (!icon) return;
    icon->setProperty("apkHighRes", highRes);
    icon->setProperty("apkHighResEnabled", enabled);
    const QString name = enabled ? QStringLiteral("hr_indicator_list_normal.png")
                                 : QStringLiteral("hr_indicator_list_disabled.png");
    icon->setPixmap(sonyPixmap(name, QSize(kHighResWidthPx, kHighResHeightPx)));
    icon->setVisible(highRes);
}

void QueueView::updateEmptyState()
{
    // B05-A08 APK: strings.xml:615
    //   music_nocontent_category_play_queue="There are no songs in the play queue"
    // Tampilkan saat queue kosong. Kondisi penuh APK (loading/provider/error)
    // tidak bisa dibuktikan di Qt saat ini -> jangan klaim penuh parity.
    const bool empty = (m_queue->count() == 0);
    if (m_emptyLabel) m_emptyLabel->setVisible(empty);
    if (m_queue) m_queue->setVisible(!empty); // hide list chrome when empty
}

void QueueView::addRow(int index, const QString &rowTitle, const QString &rowArtist,
                       const QString &rowAlbum, qint64 durationMs)
{
        auto *item = new QListWidgetItem(m_queue);
        item->setSizeHint(QSize(0, kRowHeightPx));
        (void)index;

        auto *row = new QWidget(m_queue);
        row->setObjectName(QStringLiteral("listitem_playqueue"));
        row->setFixedHeight(kRowHeightPx);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(0);

        // listitem_expandable_frame.xml → drag_handle_wrap / drag_handle.
        // B05-N11: tint="?colorControlNormal" (APK light: colors.xml:101 black_87_pct=#de000000).
        auto *handle = new QLabel(row);
        handle->setObjectName(QStringLiteral("drag_handle_wrap"));
        handle->setFixedSize(kHandleWidthPx, kRowHeightPx);
        handle->setAlignment(Qt::AlignCenter);
        {
            QPixmap dh = sonyPixmap(QStringLiteral("drag_handle.png"), QSize(kDragIconPx, kDragIconPx));
            if (!dh.isNull()) {
                QPixmap tinted(dh.size());
                tinted.fill(Qt::transparent);
                QPainter p(&tinted);
                p.drawPixmap(0, 0, dh);
                p.setCompositionMode(QPainter::CompositionMode_SourceIn);
                p.fillRect(tinted.rect(), apkControlNormalColor());
                p.end();
                handle->setPixmap(tinted);
            }
        }
        auto *dragHandle = new QLabel(handle);
        dragHandle->setObjectName(QStringLiteral("drag_handle"));
        dragHandle->setFixedSize(kDragIconPx, kDragIconPx);
        dragHandle->hide();
        rowLayout->addWidget(handle);

        // @id/play_indicator (PlayIndicatorView, ic_queue_play / ic_queue_pause).
        // B05-N05: lokal container icon+spinner, tidak ubah playindicator.xml (legacy BAG-03 shared; ADR-008 BAG-5 Player full screen).
        auto *indicator = new QWidget(row);
        indicator->setObjectName(QStringLiteral("play_indicator"));
        indicator->setFixedSize(kIndicatorPx, kIndicatorPx);
        auto *indLayout = new QHBoxLayout(indicator);
        indLayout->setContentsMargins(0,0,0,0);
        indLayout->setSpacing(0);
        auto *indIcon = new QLabel(indicator);
        indIcon->setObjectName(QStringLiteral("play_indicator_icon"));
        indIcon->setFixedSize(kIndicatorPx, kIndicatorPx);
        indIcon->setAlignment(Qt::AlignCenter);
        auto *indSpin = new QProgressBar(indicator);
        indSpin->setObjectName(QStringLiteral("play_indicator_spinner"));
        indSpin->setRange(0,0);
        indSpin->setTextVisible(false);
        indSpin->setFixedSize(kIndicatorPx, kIndicatorPx);
        indSpin->hide();
        indLayout->addWidget(indIcon);
        indLayout->addWidget(indSpin);
        indicator->setVisible(false);
        rowLayout->addWidget(indicator);
        rowLayout->addSpacing(4 * kPxPerDp); // B05-C01: layout_marginEnd="4dip" pada play_indicator (APK)
        // B05-N10: cover non-APK dihapus. listitem_playqueue.xml tidak punya cover.

        // @id/text1 / @id/text2 / @id/text3.
        auto *textColumn = new QVBoxLayout();
        textColumn->setContentsMargins(0, 0, 0, 0);
        textColumn->setSpacing(0);

        auto *title = textLabel(QStringLiteral("text1"), apkPrimaryTextColor().name(QColor::HexArgb),
                                kRowTitleSizePx, row);
        title->setObjectName(QStringLiteral("text1"));
        title->setText(rowTitle);
        textColumn->addWidget(title);

        auto *secondRow = new QHBoxLayout();
        secondRow->setContentsMargins(0, 0, 0, 0);
        secondRow->setSpacing(kNarrowPaddingPx);
        auto *subtitle = textLabel(QStringLiteral("text2"), apkSecondaryTextColor().name(QColor::HexArgb),
                                   kRowSecondarySizePx, row);
        subtitle->setObjectName(QStringLiteral("text2"));
        subtitle->setText(rowArtist);
        auto *duration = textLabel(QStringLiteral("text3"), apkSecondaryTextColor().name(QColor::HexArgb),
                                   kRowSecondarySizePx, row);
        duration->setObjectName(QStringLiteral("text3"));
        duration->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        // B05-A04 APK: PlayqueueAdapter.java:127-133
        //   if (i >= 0) { text3 VISIBLE, formatDuration(i/1000) } else { text3 INVISIBLE(4) }
        // Qt: INVISIBLE = space kept (retainSizeWhenHidden) + hidden.
        retainSpaceWhenHidden(duration);
        if (durationMs < 0) {
            duration->setText(QString());
            duration->setVisible(false); // INVISIBLE space kept via retainSizeWhenHidden
        } else {
            duration->setText(sony::formatDuration(static_cast<int>(durationMs / 1000)));
            duration->setVisible(true);
        }
        secondRow->addWidget(subtitle, 1);
        secondRow->addWidget(duration);
        textColumn->addLayout(secondRow);
        rowLayout->addLayout(textColumn, 1);
        rowLayout->addSpacing(kNarrowPaddingPx);

        // @id/high_res_indicator (visibility=gone di resource).
        // B05-A05 APK: highres_icon_selector.xml
        //   enabled=true  -> @drawable/hr_indicator_list_normal
        //   enabled=false -> @drawable/hr_indicator_list_disabled
        // Binding HD audio belum ada (BLOCKED data) -> default hidden, jangan hardcode true.
        auto *highRes = new QLabel(row);
        highRes->setObjectName(QStringLiteral("high_res_indicator"));
        highRes->setFixedSize(kHighResPaddingPx + kHighResWidthPx, kHighResHeightPx);
        highRes->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        highRes->setProperty("apkHighRes", false);
        highRes->setProperty("apkHighResEnabled", true);
        highRes->setPixmap(sonyPixmap(QStringLiteral("hr_indicator_list_normal.png"),
                                      QSize(kHighResWidthPx, kHighResHeightPx)));
        highRes->setVisible(false);
        rowLayout->addWidget(highRes);

        // @id/context_menu_container / context_menu_icon / context_menu_touch_area.
        auto *menuContainer = new QWidget(row);
        menuContainer->setObjectName(QStringLiteral("context_menu_container"));
        auto *menuContainerLayout = new QHBoxLayout(menuContainer);
        menuContainerLayout->setContentsMargins(0, 0, 0, 0);
        menuContainerLayout->setSpacing(0);

        auto *menuIcon = new QLabel(menuContainer);
        menuIcon->setObjectName(QStringLiteral("context_menu_icon"));
        menuIcon->hide();
        menuContainerLayout->addWidget(menuIcon);

        auto *menu = new QPushButton(menuContainer);
        menu->setObjectName(QStringLiteral("context_menu_touch_area"));
        menu->setFlat(true);
        menu->setFocusPolicy(Qt::NoFocus);
        menu->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        menu->setFixedSize(kRowHeightPx, kRowHeightPx);
        menu->setToolTip(QStringLiteral("Options button"));
        menu->setIcon(QIcon(AssetManager::pixmap(QStringLiteral("ic_more_vertical.png"))));
        menu->setIconSize(QSize(kContextIconPx, kContextIconPx));
        // B05-N12 APK: res/drawable/context_menu_touch_area_selector.xml
        //   default=transparent
        //   pressed (focused/unfocused)=@drawable/list_selector_background_pressed_light
        //   focused=@drawable/list_selector_background_focused_light
        // v21: res/drawable-v21/context_menu_touch_area_selector.xml uses
        //   ?android:selectableItemBackgroundBorderless (ripple) - batasan Qt, didokumentasikan faktual.
        // Disabled: selector tidak punya item disabled; Qt tetap menjaga transparent.
        const QString pressedBg = AssetManager::findDrawable(QStringLiteral("list_selector_background_pressed_light.9.png"));
        const QString focusedBg = AssetManager::findDrawable(QStringLiteral("list_selector_background_focused_light.9.png"));
        const QString pressedRule = pressedBg.isEmpty()
            ? QStringLiteral("QPushButton:pressed { background: rgba(0,0,0,0.10); }")
            : QStringLiteral("QPushButton:pressed { border-image: url(%1) 0 0 0 0 stretch stretch; }").arg(pressedBg);
        const QString focusedRule = focusedBg.isEmpty()
            ? QStringLiteral("QPushButton:focus { background: rgba(0,0,0,0.08); }")
            : QStringLiteral("QPushButton:focus { border-image: url(%1) 0 0 0 0 stretch stretch; }").arg(focusedBg);
        menu->setStyleSheet(QStringLiteral(
            "QPushButton { background: transparent; border: 0px; padding-left: %1px; padding-right: %2px; }"
            "%3 %4"
            "QPushButton:disabled { background: transparent; }")
            .arg(kStandardPaddingPx).arg(kContextIconPaddingPx)
            .arg(pressedRule, focusedRule));
        menuContainerLayout->addWidget(menu);
        rowLayout->addWidget(menuContainer);

        // APK: PlayqueueFragment options menu (play_queue.xml) punya Save (level halaman).
        // Per-row context menu APK lewat registerForContextMenu(MedialibContextMenu) — isi belum diaudit penuh.
        // Q-1/Q-2: jangan taruh Save di menu per-row; jangan hardcode item row yang belum terbukti.
        // D-ADR008-BAG4-02 (partial): APK PlayqueueFragment.java:213-243 builds
        // the row context menu (title section + conditional actions). Go to
        // artist/album are wired now via openCategoryDetail (same signals as
        // Search); Dequeue/AddTo/Send/Edit/Favourites remain BAG-9 backend.
        connect(menu, &QPushButton::clicked, this, [this, menu, rowTitle, rowArtist, rowAlbum]() {
            QMenu m(menu);
            if (!rowTitle.isEmpty()) m.addSection(rowTitle);
            bool anyAction = false;
            if (!rowArtist.isEmpty()) {
                QAction *goArtist = m.addAction(QStringLiteral("Artist"));
                connect(goArtist, &QAction::triggered, this, [this, rowArtist]() {
                    emit artistActivated(rowArtist);
                });
                anyAction = true;
            }
            if (!rowAlbum.isEmpty()) {
                QAction *goAlbum = m.addAction(QStringLiteral("Album"));
                connect(goAlbum, &QAction::triggered, this, [this, rowAlbum]() {
                    emit albumActivated(rowAlbum);
                });
                anyAction = true;
            }
            if (anyAction) m.exec(menu->mapToGlobal(QPoint(0, menu->height())));
        });

        // @id/divider (1.0dip) dan @id/content_stub (ViewStub, di-inflate programmatic).
        // B05-C02: bg ?android:listDivider; light resolved colors.xml light_theme_list_divider_color=#ffd1d1d1
        auto *divider = new QWidget(row);
        divider->setObjectName(QStringLiteral("divider"));
        divider->setFixedHeight(2); // 1.0dip @2x
        divider->setStyleSheet(QStringLiteral("QWidget#divider { background: %1; }").arg(apkListDividerColor().name(QColor::HexArgb)));
        auto *contentStub = new QWidget(row);
        contentStub->setObjectName(QStringLiteral("content_stub"));
        contentStub->hide();

        m_queue->setItemWidget(item, row);
}

void QueueView::setModel(LibraryModel *model)
{
    // D-B05-NEW-01: lepas semua koneksi QueueView<-model sebelum bind/rebuild
    // (termasuk kasus model sama / modelReset) untuk mencegah koneksi duplikat.
    if (m_model) {
        disconnect(m_model, nullptr, this, nullptr);
    }
    m_model = model;
    m_queue->clear();
    const int count = m_model ? m_model->rowCount() : 0;
    for (int row = 0; row < count; ++row) {
        const QModelIndex index = m_model->index(row, 0);
        const QVariant durVar = m_model->data(index, LibraryModel::DurationRole);
        // B05-A04: sentinel -1 jika durasi unknown/tidak ada. Jangan mengarang data.
        const qint64 durationMs = durVar.isValid() ? durVar.toLongLong() : -1;
        addRow(row,
               m_model->data(index, LibraryModel::TitleRole).toString(),
               m_model->data(index, LibraryModel::ArtistRole).toString(),
               m_model->data(index, LibraryModel::AlbumRole).toString(),
               durationMs);
    }
    // D-B05-NEW-01 / D-B09-NEW-08: rebuild rows; jangan mengarang state playback.
    // Clamp index lama; sync nyata tetap datang dari PlaybackUiCoordinator/PlaybackController.
    if (m_playingRow >= count) m_playingRow = -1;
    refreshPlayIndicators();
    updateEmptyState();
    if (m_model) {
        connect(m_model, &LibraryModel::tracksReset, this, [this]() { setModel(m_model); });
    }
}
