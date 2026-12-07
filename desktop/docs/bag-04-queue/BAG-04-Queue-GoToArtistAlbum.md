# BAG-04-Queue - GoToArtistAlbum

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk menu konteks antrean (Go to Artist/Album).

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Menu konteks antrean: Go to Artist / Go to Album | [PlayqueueFragment.java](../../../SonyMusic/smali/com/sonyericsson/music/playqueue/PlayqueueFragment.smali) (context menu row, baris sekitar 213-243) | [src/ui/queue/QueueView.cpp](../../src/ui/queue/QueueView.cpp#L509-L536), [src/ui/shell/MainWindow.cpp](../../src/ui/shell/MainWindow.cpp#L476-L498) | Menu konteks row antrean menampilkan aksi `Artist`/`Album` bila metadata ada, lalu emit `artistActivated/albumActivated`. `MainWindow` meneruskan ke `LibraryPager::openCategoryDetail()`. Aksi backend lain (dequeue/add-to/send/edit/favourites) belum diimplementasikan. | Implemented (parsial) |

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
