# BAG-04-Queue - GoToArtistAlbum

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk menu konteks antrean (Go to Artist/Album).

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Menu konteks antrean: Go to Artist / Go to Album | [PlayqueueFragment.java](../../../SonyMusic/sources/com/sonyericsson/music/ui/PlayqueueFragment.java) (context menu row, baris sekitar 213-243) | [src/ui/queue/QueueView.cpp](../../src/ui/queue/QueueView.cpp#L509-L536), [src/ui/shell/MainWindow.cpp](../../src/ui/shell/MainWindow.cpp#L476-L498) | Menu konteks row antrean menampilkan aksi `Artist`/`Album` bila metadata ada, lalu emit `artistActivated/albumActivated`. `MainWindow` meneruskan ke `LibraryPager::openCategoryDetail()`. Aksi backend lain (dequeue/add-to/send/edit/favourites) belum diimplementasikan. | Implemented (parsial) |

## Kode diperbaiki (cuplikan)

`desktop/src/ui/queue/QueueView.cpp` (baris sekitar 509-536):

```cpp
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
```

`desktop/src/ui/shell/MainWindow.cpp` (baris sekitar 476-498):

```cpp
// D-ADR008-BAG4-02 (partial): Go to artist/album from the queue row menu
// opens the specific detail, same handlers as Search activation above.
connect(queueView, &QueueView::artistActivated, this, [this, libraryPager, tabs](const QString &artist) {
    navigateToPage(PageLibrary);
    if (!artist.isEmpty()) {
        libraryPager->openCategoryDetail(LibraryCategoryModel::Artists, artist);
    } else {
        libraryPager->setPage(libraryPager->indexOfTitle(QStringLiteral("Artists")));
        if (tabs) tabs->setCurrentIndex(libraryPager->indexOfTitle(QStringLiteral("Artists")));
    }
});
connect(queueView, &QueueView::albumActivated, this, [this, libraryPager, tabs](const QString &album) {
    navigateToPage(PageLibrary);
    if (!album.isEmpty()) {
        libraryPager->openCategoryDetail(LibraryCategoryModel::Albums, album);
    } else {
        libraryPager->setPage(libraryPager->indexOfTitle(QStringLiteral("Albums")));
        if (tabs) tabs->setCurrentIndex(libraryPager->indexOfTitle(QStringLiteral("Albums")));
    }
});
```

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
