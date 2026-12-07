# BAG-03-Search - openCategoryDetail

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk navigasi Search ke detail Artist/Album.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Buka detail Artist/Album spesifik dari hasil Search | [SearchFragment.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchFragment.java) (openArtist/openAlbum ke detail spesifik) | [src/ui/library/LibraryPager.cpp](../../src/ui/library/LibraryPager.cpp#L156-L165), [src/ui/shell/MainWindow.cpp](../../src/ui/shell/MainWindow.cpp#L447-L466) | `LibraryPager::openCategoryDetail()` memilih page kategori lalu memanggil `enterDetail(key)`. `MainWindow` menghubungkan `SearchView::artistActivated/albumActivated` ke `openCategoryDetail()` dengan key artis/album. | Implemented |
| Sinyal navigasi kategori detail dari LibraryView | [ArtistFragment.java](../../../SonyMusic/sources/com/sonyericsson/music/library/ArtistFragment.java), [AlbumFragment.java](../../../SonyMusic/sources/com/sonyericsson/music/library/AlbumFragment.java) | [src/ui/library/LibraryPager.cpp](../../src/ui/library/LibraryPager.cpp#L132-L145) | `LibraryView::navigateToCategoryDetail` diteruskan ke `LibraryPager::openCategoryDetail`. | Implemented |

## Kode diperbaiki (cuplikan)

`desktop/src/ui/library/LibraryPager.cpp` (baris sekitar 156-165):

```cpp
void LibraryPager::openCategoryDetail(int pageKind, const QString &key)
{
    if (key.isEmpty()) return;
    const int idx = m_pageOfIndex.indexOf(pageKind);
    if (idx < 0 || idx >= m_views.size()) return;
    setPage(idx);
    auto *v = m_views.at(idx);
    if (!v) return;
    v->setPageKind(pageKind);
    v->enterDetail(key);
}
```

`desktop/src/ui/shell/MainWindow.cpp` (baris sekitar 447-466):

```cpp
// D-ADR008-BAG3-02: APK SearchFragment.openArtist/openAlbum opens the
// specific detail (ArtistFragment/AlbumFragment.newInstance), not just
// the category tab. Empty key keeps the previous tab-only fallback.
connect(m_searchView, &SearchView::artistActivated, this, [this, libraryPager, tabs](const QString &artist) {
    navigateToPage(PageLibrary); // ADR-008 BAG-2: MyLibraryFragment navigation
    if (!artist.isEmpty()) {
        libraryPager->openCategoryDetail(LibraryCategoryModel::Artists, artist);
    } else {
        libraryPager->setPage(libraryPager->indexOfTitle(QStringLiteral("Artists")));
        if (tabs) tabs->setCurrentIndex(libraryPager->indexOfTitle(QStringLiteral("Artists")));
    }
});
connect(m_searchView, &SearchView::albumActivated, this, [this, libraryPager, tabs](const QString &album) {
    navigateToPage(PageLibrary); // ADR-008 BAG-2: MyLibraryFragment navigation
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
- Fungsi `openCategoryDetail` berada di `LibraryPager` (BAG-02 Library), tetapi file ini ditempatkan di BAG-03 Search karena perbaikan navigasi dipicu dari alur Search.
- Tautan kode menunjuk ke kode terbaru di repo ini.
