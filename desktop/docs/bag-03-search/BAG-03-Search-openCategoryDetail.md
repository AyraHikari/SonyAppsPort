# BAG-03-Search - openCategoryDetail

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk navigasi Search ke detail Artist/Album.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Buka detail Artist/Album spesifik dari hasil Search | [SearchFragment.java](../../../SonyMusic/smali/com/sonyericsson/music/search/SearchFragment.smali) (openArtist/openAlbum ke detail spesifik) | [src/ui/library/LibraryPager.cpp](../../src/ui/library/LibraryPager.cpp#L156-L165), [src/ui/shell/MainWindow.cpp](../../src/ui/shell/MainWindow.cpp#L447-L466) | `LibraryPager::openCategoryDetail()` memilih page kategori lalu memanggil `enterDetail(key)`. `MainWindow` menghubungkan `SearchView::artistActivated/albumActivated` ke `openCategoryDetail()` dengan key artis/album. | Implemented |
| Sinyal navigasi kategori detail dari LibraryView | [ArtistFragment.java](../../../SonyMusic/smali/com/sonyericsson/music/library/artist/ArtistFragment.smali), [AlbumFragment.java](../../../SonyMusic/smali/com/sonyericsson/music/library/AlbumFragment.smali) | [src/ui/library/LibraryPager.cpp](../../src/ui/library/LibraryPager.cpp#L132-L145) | `LibraryView::navigateToCategoryDetail` diteruskan ke `LibraryPager::openCategoryDetail`. | Implemented |

## Catatan
- Fungsi `openCategoryDetail` berada di `LibraryPager` (BAG-02 Library), tetapi file ini ditempatkan di BAG-03 Search karena perbaikan navigasi dipicu dari alur Search.
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
