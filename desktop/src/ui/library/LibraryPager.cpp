#include "LibraryPager.h"

#include "model/library/LibraryCategoryModel.h"
#include "model/library/LibraryModel.h"
#include "ui/library/LibraryView.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QInputDialog>
#include <QMessageBox>
#include <QLineEdit>
#include <QRadioButton>
#include <QSet>
#include <QSettings>
#include <QVBoxLayout>

namespace {

// res/values/strings.xml: tab_header_playlists/artists/albums/tracks/genres.
const char *const kPageNames[] = {
    "Playlists", "Artists", "Albums", "Songs", "Genres"
};

} // namespace

LibraryPager::LibraryPager(QWidget *parent)
    : QStackedWidget(parent)
{
    setObjectName(QStringLiteral("pager")); // res/layout/frag_viewpager.xml:2 @id/pager.

    const QStringList titles = pageTitles();
    for (const QString &title : titles) {
        const int page = pageFromTitle(title);
        if (page < 0) {
            continue;
        }
        auto *model = new LibraryCategoryModel(this);
        model->setPage(page);
        auto *view = new LibraryView(this);
        view->setPageTitle(title);
        // MyLibraryFragment tab pages memakai frag_library_list.xml, bukan
        // frag_library_image_header.xml. Judul "My Library" ada di toolbar (A-01).
        view->setHeaderVisible(false);
        // Page.java:32 → AlbumsFragment.newInstance(i, true); src :80-90.
        view->setSupportsGrid(page == LibraryCategoryModel::Albums);
        // TracksFragment.java:114-118 + listitem_shuffle.xml.
        view->setShuffleHeader(page == LibraryCategoryModel::Songs);
        // res/menu/mymusic.xml:5-6 — Manage playlists hanya pada tab Playlists.
        view->setPlaylistManagePage(page == LibraryCategoryModel::Playlists);
        view->setPageKind(page);
        view->setModel(model);
        if (page == LibraryCategoryModel::Playlists) {
            // PlaylistsFragment.java:483-486 → PlaylistNameDialog → create.
            connect(view, &LibraryView::createPlaylistRequested, this, [this]() {
                if (!m_source) {
                    return;
                }
                bool accepted = false;
                const QString name = QInputDialog::getText(
                    this, QStringLiteral("Create new playlist"),
                    QStringLiteral("Playlist name"), QLineEdit::Normal,
                    QString(), &accepted);
                if (accepted && !name.trimmed().isEmpty()) {
                    m_source->createPlaylist(name.trimmed());
                }
            });
            // 02f-slice A2: options_playlist_menu.xml Rename/Delete (user playlist only).
            connect(view, &LibraryView::playlistRenameRequested, this,
                    [this](const QString &path, const QString &currentName) {
                if (!m_source) return;
                bool accepted = false;
                const QString name = QInputDialog::getText(
                    this, QStringLiteral("Rename"),
                    QStringLiteral("Playlist name"), QLineEdit::Normal,
                    currentName, &accepted);
                if (accepted && !name.trimmed().isEmpty()) {
                    m_source->renamePlaylist(path, name.trimmed());
                }
            });
            connect(view, &LibraryView::playlistDeleteRequested, this,
                    [this](const QString &path, const QString &name) {
                if (!m_source) return;
                const auto btn = QMessageBox::question(
                    this, QStringLiteral("Delete"),
                    QStringLiteral("Delete playlist \"%1\"?").arg(name),
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
                if (btn == QMessageBox::Yes) m_source->deletePlaylist(path);
            });
            // PlaylistsLoader.java:40-44 — mode kelola memuat juga yang hidden.
            connect(view, &LibraryView::playlistManageEntered, this, [this, view, model]() {
                model->setIncludeHiddenPlaylists(true);
                QSet<QString> visible;
                if (m_source) {
                    for (int i = 0; i < m_source->playlistCount(); ++i) {
                        if (!m_source->playlistHiddenAt(i)) {
                            visible.insert(m_source->playlistPathAt(i));
                        }
                    }
                }
                view->setPlaylistCheckedPaths(visible); // is_hidden == 0 (:546-556).
                emit manageModeChanged(true);
            });
            connect(view, &LibraryView::playlistManageSaved, this, [this, view, model]() {
                // PlaylistsAdapter.java:473-477 — IS_HIDDEN = !checked.
                if (m_source) {
                    const QSet<QString> checked = view->playlistCheckedPaths();
                    for (int i = 0; i < m_source->playlistCount(); ++i) {
                        const QString path = m_source->playlistPathAt(i);
                        m_source->setPlaylistHidden(path, !checked.contains(path));
                    }
                }
                model->setIncludeHiddenPlaylists(false);
                emit manageModeChanged(false);
            });
        }
        m_models.append(model);
        m_views.append(view);
        m_pageOfIndex.append(page);
        m_titles.append(title);
        addWidget(view);

        connect(view, &LibraryView::trackActivated, this, [this, view](int row) {
            emit trackActivated(indexOf(view), row);
        });
        connect(view, &LibraryView::addTrackToPlaylistRequested, this,
                [this](const QString &playlistPath, const QString &trackPath) {
            if (!m_source) return;
            m_source->addToPlaylist(playlistPath, trackPath);
        });
        connect(view, &LibraryView::shuffleAllRequested, this, &LibraryPager::shuffleAllRequested);
        // 02f-slice A1: Go to artist/album dari context menu.
        connect(view, &LibraryView::navigateToCategoryDetail, this,
                [this](int pageKind, const QString &key) {
            if (key.isEmpty()) return;
            const int idx = m_pageOfIndex.indexOf(pageKind);
            if (idx < 0 || idx >= m_views.size()) return;
            setPage(idx);
            auto *v = m_views.at(idx);
            if (!v) return;
            v->setPageKind(pageKind);
            v->enterDetail(key);
        });
        if (page == LibraryCategoryModel::Albums) {
            connect(view, &LibraryView::gridModeChanged, this, [this](bool grid) {
                QSettings(QStringLiteral("SonyMusic"), QStringLiteral("Desktop"))
                    // APK AlbumsFragment.java: GRID=1, LIST=2, default 0 treated as grid.
                    .setValue(QStringLiteral("pref_key_albums_layout"), grid ? 1 : 2);
                emit gridModeChanged(grid);
            });
        }
    }

    // ActivityProcessPreferenceUtils.java:26,472-485 — pref_key_albums_layout.
    // APK AlbumsFragment.isAlbumsShownAsGrid(): pref 0 or 1 => grid (default), 2 => list.
    const int albumsLayout = QSettings(QStringLiteral("SonyMusic"),
                                       QStringLiteral("Desktop"))
                                 .value(QStringLiteral("pref_key_albums_layout"), 0).toInt();
    const int albumsIndex = indexOfTitle(QStringLiteral("Albums"));
    if (albumsLayout != 2 && albumsIndex >= 0 && albumsIndex < m_views.size()) {
        m_views.at(albumsIndex)->setGridMode(true);
    }

    connect(this, &QStackedWidget::currentChanged, this, &LibraryPager::pageChanged);
}

QStringList LibraryPager::pageTitles()
{
    QStringList titles;
    for (const char *name : kPageNames) {
        titles.append(QString::fromLatin1(name));
    }

    // Page.java:89-104 getEnabledPages(): daftar kustom bila tersedia.
    const QString custom = QSettings(QStringLiteral("SonyMusic"), QStringLiteral("Desktop"))
                               .value(QStringLiteral("pref_key_customize_my_library_value"))
                               .toString();
    if (custom.isEmpty()) {
        return titles;
    }
    QStringList enabled;
    const QStringList requested = custom.split(QLatin1Char(','), Qt::SkipEmptyParts);
    for (const QString &entry : requested) {
        const QString trimmed = entry.trimmed();
        if (pageFromTitle(trimmed) >= 0 && !enabled.contains(trimmed)) {
            enabled.append(trimmed);
        }
    }
    return enabled.isEmpty() ? titles : enabled; // Page.java:98-101.
}

int LibraryPager::pageFromTitle(const QString &title)
{
    for (int i = 0; i < 5; ++i) {
        if (title == QLatin1String(kPageNames[i])) {
            return i;
        }
    }
    return -1;
}

void LibraryPager::setModel(LibraryModel *model)
{
    m_source = model;
    for (LibraryCategoryModel *category : m_models) {
        category->setSource(model);
    }
}

int LibraryPager::count() const
{
    return m_views.size();
}

int LibraryPager::currentPage() const
{
    return currentIndex();
}

void LibraryPager::setPage(int index)
{
    if (index < 0 || index >= m_views.size() || index == currentIndex()) {
        return;
    }
    const int playlistsIndex = indexOfTitle(QStringLiteral("Playlists"));
    if (playlistsIndex >= 0 && playlistsIndex < m_views.size()
        && playlistsIndex != index) {
        LibraryView *playlistsView = m_views.at(playlistsIndex);
        if (playlistsView->playlistManageMode()) {
            playlistsView->resetPlaylistManageChanges();
            playlistsView->setPlaylistManageMode(false);
            m_models.at(playlistsIndex)->setIncludeHiddenPlaylists(false);
            emit manageModeChanged(false);
        }
    }
    // 02f: keluar detail saat pindah tab.
    if (currentIndex() >= 0 && currentIndex() < m_views.size()) {
        m_views.at(currentIndex())->backFromDetail();
    }
    setCurrentIndex(index);
}

int LibraryPager::indexOfTitle(const QString &title) const
{
    for (int i = 0; i < m_titles.size(); ++i) {
        if (m_titles.at(i) == title) {
            return i;
        }
    }
    return -1;
}

int LibraryPager::sourceRow(int pageIndex, int row) const
{
    if (pageIndex < 0 || pageIndex >= m_models.size()) {
        return -1;
    }
    return m_models.at(pageIndex)->sourceRow(row);
}

int LibraryPager::currentSourcePage() const
{
    const int i = currentIndex();
    return (i >= 0 && i < m_pageOfIndex.size()) ? m_pageOfIndex.at(i) : -1;
}

LibraryView *LibraryPager::playlistsView() const
{
    const int i = indexOfTitle(QStringLiteral("Playlists"));
    return (i >= 0 && i < m_views.size()) ? m_views.at(i) : nullptr;
}

LibraryView *LibraryPager::albumsView() const
{
    const int i = indexOfTitle(QStringLiteral("Albums"));
    return (i >= 0 && i < m_views.size()) ? m_views.at(i) : nullptr;
}

bool LibraryPager::playlistManageMode() const
{
    LibraryView *v = playlistsView();
    return v && v->playlistManageMode();
}

bool LibraryPager::albumsGridMode() const
{
    LibraryView *v = albumsView();
    return v && v->gridMode();
}

void LibraryPager::enterPlaylistManageMode()
{
    if (LibraryView *v = playlistsView()) {
        v->triggerEnterPlaylistManage(); // emits playlistManageEntered -> wired above
    }
}

void LibraryPager::savePlaylistManageMode()
{
    if (LibraryView *v = playlistsView()) {
        v->triggerSavePlaylistManage(); // emits playlistManageSaved -> wired above
    }
}

void LibraryPager::cancelPlaylistManageMode()
{
    // 02m: PlaylistsFragment$2.onClick -> reloadPlaylistsFragment(false, true)
    // Clear changes, exit manage mode, keep hidden filter off.
    const int playlistsIndex = indexOfTitle(QStringLiteral("Playlists"));
    if (playlistsIndex < 0 || playlistsIndex >= m_views.size()) return;
    LibraryView *v = m_views.at(playlistsIndex);
    if (!v || !v->playlistManageMode()) return;
    v->resetPlaylistManageChanges();
    v->setPlaylistManageMode(false);
    if (playlistsIndex < m_models.size() && m_models.at(playlistsIndex))
        m_models.at(playlistsIndex)->setIncludeHiddenPlaylists(false);
    emit manageModeChanged(false);
}

void LibraryPager::toggleAlbumsGridMode()
{
    if (LibraryView *v = albumsView()) {
        v->setGridMode(!v->gridMode());
    }
}

void LibraryPager::openPlaylistSortDialog(QWidget *parent)
{
    const int playlistsIndex = indexOfTitle(QStringLiteral("Playlists"));
    if (playlistsIndex < 0 || playlistsIndex >= m_models.size()) return;
    LibraryCategoryModel *model = m_models.at(playlistsIndex);
    const int current = model->playlistSortOrder();
    QDialog dlg(parent ? parent : this);
    dlg.setWindowTitle(QStringLiteral("Sort order")); // strings.xml:888
    auto *layout = new QVBoxLayout(&dlg);
    auto *alpha = new QRadioButton(QStringLiteral("Alphabetical"), &dlg); // strings.xml:887
    auto *recent = new QRadioButton(QStringLiteral("Recently updated"), &dlg); // strings.xml:689
    alpha->setChecked(current == 0);
    recent->setChecked(current == 1);
    layout->addWidget(alpha);
    layout->addWidget(recent);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (dlg.exec() == QDialog::Accepted) {
        model->setPlaylistSortOrder(recent->isChecked() ? 1 : 0);
    }
}

bool LibraryPager::handleBack()
{
    const int i = currentIndex();
    if (i < 0 || i >= m_views.size()) return false;
    LibraryView *v = m_views.at(i);
    if (v->inDetail()) {
        v->backFromDetail();
        return true;
    }
    return false;
}
