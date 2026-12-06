#include "NavigationDrawerController.h"

#include "assets/AssetManager.h"
#include "ui/library/LibraryPager.h"
#include "ui/common/SonyTheme.h"

#include <QDebug>
#include <QHBoxLayout>
#include <QIcon>
#include <QImage>
#include <QLabel>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QStackedWidget>
#include <QTabBar>
#include <QVBoxLayout>
#include <QWidget>
#include <QApplication>

namespace {
constexpr int kDp = 2;
constexpr int kViewportWidth = 720;
constexpr int kViewportHeight = 1280;
constexpr int kDrawerWidth = 288 * kDp;
constexpr int kDrawerTopSpacing = 8 * kDp;
constexpr int kDrawerItemHeight = 48 * kDp;
constexpr int kDrawerItemPadding = 16 * kDp;
constexpr int kDrawerIconSize = 24 * kDp;
constexpr int kDividerHeight = 1 * kDp;
constexpr int kDrawerMargin = 16 * kDp;
// Token APK pusat (res/values/colors.xml) via SonyTheme. (theme-aware)
inline QString kTextPrimary() { return sony::activePrimaryText().name(QColor::HexArgb); }     // :18/105,:53
inline QString kTextSecondary() { return sony::activeSecondaryText().name(QColor::HexArgb); } // :17/109,:57
inline QString kDrawerOverlay() { return sony::activeDrawerOverlay().name(QColor::HexArgb); }  // :114/:62
inline QString kDrawerSelected() { return sony::activeDrawerSelected().name(QColor::HexArgb); } // :116/:64
inline QString kDrawerPressed() { return sony::activeDrawerPressed().name(QColor::HexArgb); }  // :115/:63
inline QString kListDivider() { return sony::activeListDivider().name(QColor::HexArgb); }      // :96/:44

struct DrawerItem {
    QString label;
    QString icon;
    int stackPage = -1;
    int libraryPage = -1;
    bool divider = false;
    bool visible = true;
};

static bool isDarkTheme()
{
    const QColor w = qApp ? qApp->palette().color(QPalette::Window) : QColor(Qt::white);
    return w.lightness() < 128;
}

QIcon tintedIcon(const QPixmap &source, const QColor &color)
{
    if (source.isNull()) {
        return QIcon();
    }
    QImage image = source.toImage().convertToFormat(QImage::Format_ARGB32);
    QPainter painter(&image);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(image.rect(), color);
    painter.end();
    return QIcon(QPixmap::fromImage(image));
}
} // namespace

NavigationDrawerController::NavigationDrawerController(QWidget *root, QPushButton *menuButton,
                                                       QStackedWidget *stack, QTabBar *tabs,
                                                       LibraryPager *libraryPager, QObject *parent,
                                                       std::function<void(int)> navigateToPage)
    : QObject(parent)
{
    // ---- frag_navigation_drawer.xml: drawer overlay (288dip) ----
    // Sibling dari content group pada music.xml, bukan widget di dalam layout utama.
    auto *drawer = new QWidget(root);
    drawer->setObjectName(QStringLiteral("navigationDrawer"));
    m_drawer = drawer;
    drawer->setFixedWidth(kDrawerWidth);
    drawer->setStyleSheet(QStringLiteral("QWidget#navigationDrawer { background: %1; }").arg(kDrawerOverlay()));

    // @id/blurred_background — BlurredDrawerContainer (frag_navigation_drawer.xml).
    auto *blurredBackground = new QWidget(drawer);
    blurredBackground->setObjectName(QStringLiteral("blurred_background"));
    blurredBackground->setGeometry(0, 0, kDrawerWidth, kViewportHeight);
    blurredBackground->lower();

    auto *drawerLayout = new QVBoxLayout(drawer);
    drawerLayout->setContentsMargins(0, 0, 0, 0);
    drawerLayout->setSpacing(0);

    // navigation_drawer_top_item.xml: View tinggi @dimen/navigation_space_between_content_areas.
    auto *drawerTopSpacer = new QWidget(drawer);
    drawerTopSpacer->setObjectName(QStringLiteral("drawerTopSpacer"));
    drawerTopSpacer->setFixedHeight(kDrawerTopSpacing);
    drawerLayout->addWidget(drawerTopSpacer);

    // @id/navigation_drawer_top_shade: View background=#33000000, tinggi 0.0dip.
    auto *topShade = new QWidget(drawer);
    topShade->setObjectName(QStringLiteral("navigation_drawer_top_shade"));
    topShade->setFixedHeight(0);
    topShade->setStyleSheet(QStringLiteral("QWidget#navigation_drawer_top_shade { background: %1; }")
                                .arg(sony::navigationDrawerTopShadeColor().name(QColor::HexArgb))); // APK fixed value (frag_navigation_drawer.xml:5)
    topShade->hide();
    drawerLayout->addWidget(topShade);

    auto *drawerList = new QWidget(drawer);      // recyclerView @id/drawer_list
    drawerList->setObjectName(QStringLiteral("drawerList"));
    auto *listLayout = new QVBoxLayout(drawerList);
    listLayout->setContentsMargins(0, 0, 0, 0);
    listLayout->setSpacing(0);

    const bool googleDriveAvailable = false;
    const bool moraEnabled = false;
    const bool podcastAvailable = false;

    QVector<DrawerItem> drawerItems;
    drawerItems.push_back({QStringLiteral("Home"), QStringLiteral("drawer_home.png"), 0, -1, false, true});
    drawerItems.push_back({QStringLiteral("Play queue"), QStringLiteral("drawer_playqueue.png"), 3, -1, false, true});
    const struct { const char *label; const char *icon; int libPage; } pages[] = {
        {"Playlists","drawer_playlists.png",0}, {"Artists","drawer_artist.png",1},
        {"Albums","drawer_album.png",2}, {"Songs","drawer_track.png",3}, {"Genres","drawer_genre.png",4}
    };
    for (const auto &pg : pages) {
        drawerItems.push_back({QString::fromLatin1(pg.label), QString::fromLatin1(pg.icon), 1, pg.libPage, false, true});
    }
    drawerItems.push_back({QStringLiteral("Folders"), QStringLiteral("drawer_folders.png"), 6, -1, false, true}); // APK FoldersFragment (separate page)
    if (googleDriveAvailable)
        drawerItems.push_back({QStringLiteral("Google Drive"), QStringLiteral("drawer_drive.png"), 1, -1, false, true});
    if (moraEnabled) {
        drawerItems.push_back({QStringLiteral("New releases"), QStringLiteral("drawer_new_releases.png"), 1, -1, false, true});
        drawerItems.push_back({QStringLiteral("Charts"), QStringLiteral("drawer_charts.png"), 1, -1, false, true});
    }
    if (podcastAvailable)
        drawerItems.push_back({QStringLiteral("Podcast"), QStringLiteral("drawer_podcast.png"), 1, -1, false, true});
    drawerItems.push_back({QString(), QString(), -1, -1, true, true});
    drawerItems.push_back({QStringLiteral("Settings"), QStringLiteral("drawer_settings.png"), 5, -1, false, true});

    drawer->setStyleSheet(drawer->styleSheet()
        + QStringLiteral("QPushButton#drawerItem { border: 0; text-align: left; padding-left: %1px; "
                         "font-size: %2px; color: %3; background: transparent; }"
                         "QPushButton#drawerItem:checked { background: %4; }"
                         "QPushButton#drawerItem:pressed { background: %5; }")
              .arg(kDrawerItemPadding)
              .arg(sony::kTextBodySp * sony::kPxPerSp)
              .arg(kTextPrimary())
              .arg(kDrawerSelected())
              .arg(kDrawerPressed()));

    QVector<QPushButton *> drawerButtons;
    drawerButtons.reserve(drawerItems.size());
    for (const DrawerItem &entry : drawerItems) {
        if (entry.divider) {
            auto *div = new QWidget(drawerList);
            div->setFixedHeight(kDividerHeight);
            div->setStyleSheet(QStringLiteral("QWidget { background: %1; }").arg(kListDivider()));
            listLayout->addWidget(div);
            drawerButtons.append(nullptr);
            continue;
        }
        auto *button = new QPushButton(entry.label, drawerList);
        button->setObjectName(QStringLiteral("drawerItem"));
        button->setFixedHeight(kDrawerItemHeight);
        button->setCheckable(true);
        const QPixmap itemIcon = AssetManager::pixmap(entry.icon);
        if (!itemIcon.isNull()) {
            // APK DrawerItemView.setIcon(drawable, mThemeIcon): tint white ONLY when mThemeIcon==true AND dark theme.
            // NavigationMenuListItem static items use mThemeIcon=false (default) -> no tint in light/dark.
            button->setIcon(QIcon(itemIcon));
        }
        button->setIconSize(QSize(kDrawerIconSize, kDrawerIconSize));
        listLayout->addWidget(button);
        drawerButtons.append(button);
    }
    listLayout->addStretch(1);
    drawerLayout->addWidget(drawerList, 1);

    auto *extensionsWrap = new QWidget(drawer);
    extensionsWrap->setObjectName(QStringLiteral("extensions_wrap"));
    auto *extensionsLayout = new QVBoxLayout(extensionsWrap);
    extensionsLayout->setContentsMargins(0, 0, 0, 0);
    extensionsLayout->setSpacing(0);
    auto *extensionsDivider = new QWidget(extensionsWrap);
    extensionsDivider->setFixedHeight(kDividerHeight);
    extensionsDivider->setStyleSheet(QStringLiteral("QWidget { background: %1; }").arg(kListDivider()));
    extensionsLayout->addWidget(extensionsDivider);
    auto *servicesLabel = new QLabel(QStringLiteral("Services"), extensionsWrap);
    servicesLabel->setObjectName(QStringLiteral("servicesLabel"));
    servicesLabel->setContentsMargins(kDrawerMargin, 0, kDrawerMargin, 0);
    servicesLabel->setStyleSheet(QStringLiteral("QLabel#servicesLabel { color: %1; font-size: %2px; }")
                                     .arg(kTextSecondary())
                                     .arg(sony::kTextSmallSp * sony::kPxPerSp));
    extensionsLayout->addWidget(servicesLabel);
    auto *extensionsList = new QWidget(extensionsWrap);
    extensionsList->setObjectName(QStringLiteral("extensions_list"));
    extensionsLayout->addWidget(extensionsList);
    extensionsWrap->hide();
    drawerLayout->addWidget(extensionsWrap);

    drawer->setGeometry(0, 0, kDrawerWidth, kViewportHeight);
    drawer->raise();
    drawer->hide();

    for (int i = 0; i < drawerButtons.size(); ++i) {
        QPushButton *button = drawerButtons.at(i);
        if (!button) continue;
        const DrawerItem entry = drawerItems.at(i);
        QObject::connect(button, &QPushButton::clicked, root,
                         [drawerButtons, button, entry, drawer, stack, tabs, libraryPager, navigateToPage]() {
            for (QPushButton *other : drawerButtons) {
                if (other) other->setChecked(other == button);
            }
            if (qEnvironmentVariableIsSet("SONY_MUSIC_VERBOSE")) {
                qDebug().noquote() << QStringLiteral("DRAWER_ITEM=%1 PAGE=%2 LIB=%3")
                                          .arg(button->text()).arg(entry.stackPage).arg(entry.libraryPage);
            }
            if (entry.stackPage >= 0) {
                if (navigateToPage) navigateToPage(entry.stackPage);
                else stack->setCurrentIndex(entry.stackPage);
            }
            if (entry.libraryPage >= 0) {
                libraryPager->setPage(entry.libraryPage);
                if (tabs->currentIndex() != entry.libraryPage) {
                    tabs->setCurrentIndex(entry.libraryPage);
                }
            } else if (entry.stackPage == 1) {
            }
            drawer->hide();
        });
    }

    if (menuButton) {
        QObject::connect(menuButton, &QPushButton::clicked, root, [this, drawer, menuButton]() {
            if (m_locked) return; // 02m: closeAndLockDrawer while manage mode
            const bool opening = !drawer->isVisible();
            drawer->setVisible(opening);
            if (opening) drawer->raise();
            menuButton->setAccessibleName(opening ? QStringLiteral("Close navigation menu")
                                                  : QStringLiteral("Open navigation menu"));
        });
    }
}

void NavigationDrawerController::setDrawerLocked(bool locked)
{
    m_locked = locked;
    if (locked && m_drawer) m_drawer->hide(); // APK closeAndLockDrawer
}
