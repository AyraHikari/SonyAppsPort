#pragma once

#include <functional>

class QLabel;
class QPushButton;
class QWidget;
class SearchView;

// Qt adaptation (MW-D5): mengekstrak expand/collapse search toolbar dari MainWindow.
// Sumber APK: options_base_menu.xml, SearchFragment. Tidak mengubah perilaku.
class SearchToolbarHost
{
public:
    struct Widgets {
        QWidget *musicToolbar = nullptr;
        QPushButton *searchButton = nullptr;
        QLabel *appBarTitle = nullptr;
        QPushButton *sortButton = nullptr;
        QPushButton *overflowButton = nullptr;
        QPushButton *manageSaveButton = nullptr;
        SearchView *searchView = nullptr;
        std::function<void()> updateLibraryActions;
    };

    void setWidgets(const Widgets &w);
    void setExpanded(bool expanded);

private:
    Widgets m;
};
