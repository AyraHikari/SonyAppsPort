#include "SearchToolbarHost.h"

#include "ui/search/SearchView.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

void SearchToolbarHost::setWidgets(const Widgets &w)
{
    m = w;
}

void SearchToolbarHost::setExpanded(bool expanded)
{
    if (!m.searchView) return;
    auto *musicToolbar = m.musicToolbar;
    auto *tl = qobject_cast<QHBoxLayout *>(musicToolbar ? musicToolbar->layout() : nullptr);
    QLineEdit *input = m.searchView->input();
    QWidget *hostWidget = m.searchView->inputContainer() ? m.searchView->inputContainer()
                                                         : static_cast<QWidget *>(input);
    if (!tl || !input || !hostWidget) return;

    const bool alreadyExpanded = hostWidget->parentWidget() == musicToolbar;
    if (expanded == alreadyExpanded) return;

    if (expanded) {
        // APK options_base_menu.xml:5 collapseActionView|ifRoom — query
        // action-view muncul di toolbar samping garis tiga.
        m.searchView->setInputHostedInToolbar(true);
        m.searchView->restorePreCollapseQueryIfEmpty(); // MusicSearchView/SearchFragment ADAPTED
        if (m.appBarTitle) m.appBarTitle->setVisible(false);
        if (m.searchButton) m.searchButton->setVisible(false);
        if (m.sortButton) m.sortButton->setVisible(false);
        if (m.overflowButton) m.overflowButton->setVisible(false);
        if (m.manageSaveButton) m.manageSaveButton->setVisible(false);
        // Sisipkan setelah menuButton+spacing (index 2) — di samping kanan garis tiga.
        tl->insertWidget(2, hostWidget, 1);
        hostWidget->setVisible(true);
        // SearchFragment.java:377-379: mClearFocus posted 100ms (deferred focus behavior, ADAPTED)
        QTimer::singleShot(100, input, [input]() { if (input->isVisible()) input->setFocus(); });
    } else {
        // Hindari ghosting: sembunyikan dulu sebelum reparent, lalu update layout.
        m.searchView->savePreCollapseQuery(); // MusicSearchView.java:28-31 ADAPTED
        hostWidget->hide();
        m.searchView->setInputHostedInToolbar(false);
        // Kembalikan input ke SearchView (atas halaman hasil).
        if (auto *outer = qobject_cast<QVBoxLayout *>(m.searchView->layout())) {
            // index 0: input container asli di SearchView
            outer->insertWidget(0, hostWidget);
        }
        hostWidget->setVisible(true);
        if (m.updateLibraryActions) m.updateLibraryActions();
        tl->invalidate();
        tl->activate();
        if (musicToolbar) {
            musicToolbar->update();
            musicToolbar->repaint();
        }
    }
}
