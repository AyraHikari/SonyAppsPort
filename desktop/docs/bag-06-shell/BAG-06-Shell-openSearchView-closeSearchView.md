# BAG-06-Shell - openSearchView / closeSearchView (Search Back + Drawer)

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk perilaku Shell saat Search aktif (tombol Back/drawer lock).

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Tombol menu menjadi Back saat Search aktif | [SearchFragment.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchFragment.java) (drawer indicator BACK + close on home, baris sekitar 319, 402-404, 551-553) | [src/ui/shell/MainWindow.cpp](../../src/ui/shell/MainWindow.cpp#L704-L736), [src/ui/shell/MainWindow.cpp](../../src/ui/shell/MainWindow.cpp#L833-L838) | Saat page Search aktif, ikon menu diganti `ic_arrow_back.png`, drawer dikunci, dan klik menu memanggil `navigateBack()`. Saat keluar dari Search, ikon/lock dikembalikan. | Implemented |
| Buka halaman Search dari toolbar action | [options_base_menu.xml](../../../SonyMusic/res/menu/options_base_menu.xml) (`menu_option_search`) | [src/ui/shell/MainWindow.cpp](../../src/ui/shell/MainWindow.cpp#L1177-L1178) | Action search toolbar menavigasi ke `PageSearch`. | Implemented |

## Kode diperbaiki (cuplikan)

`desktop/src/ui/shell/MainWindow.cpp` (sync page state, baris sekitar 704-736):

```cpp
m_searchToolbarHost.setExpanded(page == PageSearch);
// D-ADR008-BAG3-05: APK SearchFragment.java:551-553 drawer indicator
// BACK while search is shown + closeAndLockDrawer on expand (:319).
// The menu button becomes Back (click handled below) and the drawer
// stays locked; leaving Search restores hamburger/manage Close icon.
{
    const bool searchActive = (page == PageSearch);
    const bool managing = m_libraryPager && m_libraryPager->playlistManageMode();
    if (m_navDrawer) m_navDrawer->setDrawerLocked(searchActive || managing);
    if (m_menuButton) {
        if (searchActive) {
            const QPixmap backPx = AssetManager::pixmap(QStringLiteral("ic_arrow_back.png"));
            if (!backPx.isNull()) m_menuButton->setIcon(QIcon(backPx));
            m_menuButton->setAccessibleName(QStringLiteral("Back"));
        } else if (managing) {
            const QPixmap closePx = AssetManager::pixmap(QStringLiteral("ic_close.png"));
            if (!closePx.isNull()) m_menuButton->setIcon(QIcon(closePx));
            m_menuButton->setAccessibleName(QStringLiteral("Close"));
        } else {
            m_menuButton->setIcon(m_hamburgerIcon);
            m_menuButton->setAccessibleName(QStringLiteral("Open navigation menu"));
        }
    }
}
```

`desktop/src/ui/shell/MainWindow.cpp` (menu click handler, baris sekitar 833-846):

```cpp
// D-ADR008-BAG3-05: while Search is active the menu button is Back
// (APK SearchFragment.java:402-404 home collapses the search action view
// -> closeFragment pops "search_result"). Drawer toggle is locked in
// this state (syncTabsForPage), so this handler effectively owns it.
QObject::connect(m_menuButton, &QPushButton::clicked, this, [this]() {
    if (m_stack && m_stack->currentIndex() == PageSearch) navigateBack();
});
...
if (m_navDrawer) m_navDrawer->setDrawerLocked(managing || (m_stack && m_stack->currentIndex() == PageSearch)); // D-ADR008-BAG3-05: stay locked while Search active
```

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Nama file mengikuti fungsi/area kode yang diperbaiki pada alur buka/tutup Search; implementasi aktual berada di `syncTabsForPage` + handler menu button `MainWindow`.
- Tautan kode menunjuk ke kode terbaru di repo ini.
