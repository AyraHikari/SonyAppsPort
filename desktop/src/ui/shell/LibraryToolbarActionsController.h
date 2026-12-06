#pragma once

#include <QObject>

class QLabel;
class QMenu;
class QPushButton;
class QStackedWidget;
class QWidget;
class LibraryPager;

// Qt adaptation (MW-D3): mengekstrak library toolbar actions dari MainWindow.
// State/domain library tetap di LibraryPager/LibraryCategoryModel.
class LibraryToolbarActionsController : public QObject
{
    Q_OBJECT
public:
    struct Widgets {
        QStackedWidget *stack = nullptr;
        LibraryPager *libraryPager = nullptr;
        QLabel *appBarTitle = nullptr;
        QPushButton *searchButton = nullptr;
        QPushButton *sortButton = nullptr;
        QPushButton *manageSaveButton = nullptr;
        QPushButton *playQueueButton = nullptr;
        QPushButton *overflowButton = nullptr;
        QWidget *parentWindow = nullptr; // untuk dialog sort
        bool launchPlayerByContentUri = false; // APK MusicActivity.isLaunchPlayerByContentURI; no Qt runtime detection yet
    };

    explicit LibraryToolbarActionsController(QObject *parent = nullptr);
    void setWidgets(const Widgets &w);
    void setupConnections();
    void update();

    QMenu *overflowMenu() const { return m_overflowMenu; }

private:
    Widgets m;
    QMenu *m_overflowMenu = nullptr;
};
