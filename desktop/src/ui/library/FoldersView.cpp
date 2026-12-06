#include "FoldersView.h"
#include "assets/AssetManager.h"
#include "model/library/LibraryModel.h"
#include "ui/common/SonyTheme.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPixmap>
#include <QVBoxLayout>

namespace {
constexpr int kListItemHeight = 128; // listitem_height 64dp *2
constexpr int kIconSize = 128;
constexpr int kNarrowPadding = 16;  // 8dp
}

FoldersView::FoldersView(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("FoldersView"));
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_list = new QListWidget(this);
    m_list->setObjectName(QStringLiteral("list")); // frag_library_list.xml @id/list
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_list->setStyleSheet(QStringLiteral(
        "QListWidget { background: transparent; border: 0px; outline: 0; }"
        "QListWidget::item { background: transparent; }"
        "QListWidget::item:hover { background: %1; }"
        "QListWidget::item:selected { background: %1; }"
        "QListWidget::item:pressed { background: %1; }")
        .arg(sony::activeControlHighlight().name(QColor::HexArgb)));
    root->addWidget(m_list, 1);

    m_empty = new QLabel(QStringLiteral("No folders"), this);
    m_empty->setAlignment(Qt::AlignCenter);
    m_empty->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: 28px; }")
                               .arg(sony::activeSecondaryText().name(QColor::HexArgb)));
    m_empty->hide();
    root->addWidget(m_empty);

    connect(m_list, &QListWidget::itemActivated, this, [this](QListWidgetItem *item) {
        if (!item) return;
        if (m_inDetail) {
            const int sourceRow = item->data(Qt::UserRole + 1).toInt();
            if (sourceRow >= 0) emit trackActivated(sourceRow);
            return;
        }
        const QString folderPath = item->data(Qt::UserRole).toString();
        const QString folderName = item->data(Qt::UserRole + 2).toString();
        if (folderPath.isEmpty()) return;
        showFolderTracks(folderPath, folderName);
        emit folderActivated(folderPath);
    });
}

void FoldersView::setModel(LibraryModel *model)
{
    if (m_model == model) return;
    if (m_model) disconnect(m_model, nullptr, this, nullptr);
    m_model = model;
    if (m_model) {
        connect(m_model, &LibraryModel::scanFinished, this, &FoldersView::refreshFromModel);
        connect(m_model, &LibraryModel::modelReset, this, &FoldersView::refreshFromModel);
    }
    refreshFromModel();
}

void FoldersView::refreshFromModel() { rebuild(); }

bool FoldersView::handleBack()
{
    if (!m_inDetail) return false;
    m_inDetail = false;
    m_currentFolderPath.clear();
    m_currentFolderName.clear();
    rebuild();
    return true;
}

void FoldersView::showFolderTracks(const QString &folderPath, const QString &folderName)
{
    m_inDetail = true;
    m_currentFolderPath = folderPath;
    m_currentFolderName = folderName;
    rebuild();
}

QVector<FoldersView::FolderEntry> FoldersView::buildFolders() const
{
    QVector<FolderEntry> out;
    if (!m_model) return out;
    QHash<QString, int> seen; // path -> index
    const int rows = m_model->rowCount();
    for (int row = 0; row < rows; ++row) {
        const QModelIndex idx = m_model->index(row, 0);
        const QString filePath = m_model->data(idx, LibraryModel::PathRole).toString();
        if (filePath.isEmpty()) continue;
        const QFileInfo fi(filePath);
        const QString folderPath = fi.absolutePath();
        if (seen.contains(folderPath)) continue;
        seen.insert(folderPath, out.size());
        FolderEntry e;
        e.path = folderPath;
        e.name = QDir(folderPath).dirName();
        if (e.name.isEmpty()) e.name = folderPath;
        // APK Folder.getPathDisplayName() derives from storage root; desktop minimal: parent path.
        e.pathDisplayName = QFileInfo(folderPath).absolutePath();
        e.artPath = m_model->data(idx, LibraryModel::ArtPathRole).toString();
        out.append(e);
    }
    std::sort(out.begin(), out.end(), [](const FolderEntry &a, const FolderEntry &b) {
        return a.name.toLower() < b.name.toLower();
    });
    return out;
}

void FoldersView::rebuild()
{
    m_list->clear();

    if (m_inDetail && m_model) {
        // APK FolderFragment: track list inside selected folder.
        struct TrackRow { QString title; QString artist; QString artPath; int sourceRow = -1; };
        QVector<TrackRow> tracks;
        const int rows = m_model->rowCount();
        for (int row = 0; row < rows; ++row) {
            const QModelIndex idx = m_model->index(row, 0);
            const QString filePath = m_model->data(idx, LibraryModel::PathRole).toString();
            if (QFileInfo(filePath).absolutePath() != m_currentFolderPath) continue;
            TrackRow t;
            t.title = m_model->data(idx, LibraryModel::TitleRole).toString();
            t.artist = m_model->data(idx, LibraryModel::ArtistRole).toString();
            t.artPath = m_model->data(idx, LibraryModel::ArtPathRole).toString();
            t.sourceRow = row;
            tracks.append(t);
        }
        m_empty->setVisible(tracks.isEmpty());
        m_empty->setText(tracks.isEmpty() ? QStringLiteral("No songs") : QString());
        m_list->setVisible(!tracks.isEmpty());
        QPixmap defaultArt = AssetManager::pixmap(QStringLiteral("music_list_default_album.png"));
        for (const TrackRow &t : tracks) {
            auto *item = new QListWidgetItem(m_list);
            item->setData(Qt::UserRole, t.title);
            item->setData(Qt::UserRole + 1, t.sourceRow);
            item->setSizeHint(QSize(0, kListItemHeight));
            auto *row = new QWidget(m_list);
            auto *hl = new QHBoxLayout(row);
            hl->setContentsMargins(0, 0, 0, 0);
            hl->setSpacing(0);
            auto *icon = new QLabel(row);
            icon->setFixedSize(kIconSize, kIconSize);
            icon->setAlignment(Qt::AlignCenter);
            QPixmap art;
            if (!t.artPath.isEmpty()) art = QPixmap(t.artPath);
            if (art.isNull()) art = defaultArt;
            if (!art.isNull()) icon->setPixmap(art.scaled(kIconSize, kIconSize, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
            hl->addWidget(icon);
            auto *textWrap = new QWidget(row);
            auto *vl = new QVBoxLayout(textWrap);
            vl->setContentsMargins(kNarrowPadding, 18, kNarrowPadding, 18);
            vl->setSpacing(4);
            auto *t1 = new QLabel(t.title, textWrap);
            t1->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: 28px; }")
                                  .arg(sony::activePrimaryText().name(QColor::HexArgb)));
            auto *t2 = new QLabel(t.artist, textWrap);
            t2->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: 22px; }")
                                  .arg(sony::activeSecondaryText().name(QColor::HexArgb)));
            vl->addWidget(t1);
            vl->addWidget(t2);
            hl->addWidget(textWrap, 1);
            m_list->setItemWidget(item, row);
        }
        return;
    }

    const QVector<FolderEntry> folders = buildFolders();
    m_empty->setVisible(folders.isEmpty());
    m_empty->setText(QStringLiteral("No folders"));
    m_list->setVisible(!folders.isEmpty());

    QPixmap defaultFolder = AssetManager::pixmap(QStringLiteral("list_folder_icn.png"));
    for (const FolderEntry &f : folders) {
        auto *item = new QListWidgetItem(m_list);
        item->setData(Qt::UserRole, f.path);
        item->setData(Qt::UserRole + 2, f.name);
        item->setSizeHint(QSize(0, kListItemHeight));

        auto *row = new QWidget(m_list);
        auto *hl = new QHBoxLayout(row);
        hl->setContentsMargins(0, 0, 0, 0);
        hl->setSpacing(0);

        auto *icon = new QLabel(row);
        icon->setFixedSize(kIconSize, kIconSize);
        icon->setAlignment(Qt::AlignCenter);
        QPixmap art;
        if (!f.artPath.isEmpty()) art = QPixmap(f.artPath);
        if (art.isNull()) art = defaultFolder;
        if (!art.isNull()) icon->setPixmap(art.scaled(kIconSize, kIconSize, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
        hl->addWidget(icon);

        auto *textWrap = new QWidget(row);
        auto *vl = new QVBoxLayout(textWrap);
        vl->setContentsMargins(kNarrowPadding, 18, kNarrowPadding, 18);
        vl->setSpacing(4);
        auto *t1 = new QLabel(f.name, textWrap);
        t1->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: 28px; }")
                              .arg(sony::activePrimaryText().name(QColor::HexArgb)));
        auto *t2 = new QLabel(f.pathDisplayName, textWrap);
        t2->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: 22px; }")
                              .arg(sony::activeSecondaryText().name(QColor::HexArgb)));
        vl->addWidget(t1);
        vl->addWidget(t2);
        hl->addWidget(textWrap, 1);

        m_list->setItemWidget(item, row);
    }
}
