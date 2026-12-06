#pragma once

#include <QObject>
#include <functional>

class LibraryPager;
class QPushButton;
class QStackedWidget;
class QTabBar;
class QWidget;

// Qt adaptation (MW-D2): mengekstrak navigasi drawer dari MainWindow.
// Sumber APK: frag_navigation_drawer.xml, NavigationDrawerFragment.java, Page.java.
class NavigationDrawerController : public QObject
{
    Q_OBJECT
public:
    NavigationDrawerController(QWidget *root, QPushButton *menuButton,
                               QStackedWidget *stack, QTabBar *tabs,
                               LibraryPager *libraryPager, QObject *parent = nullptr,
                               std::function<void(int)> navigateToPage = {});
    QWidget *drawer() const { return m_drawer; }
    void setDrawerLocked(bool locked); // 02m: PlaylistsFragment closeAndLockDrawer/unlockDrawer

private:
    QWidget *m_drawer = nullptr;
    bool m_locked = false;
};
