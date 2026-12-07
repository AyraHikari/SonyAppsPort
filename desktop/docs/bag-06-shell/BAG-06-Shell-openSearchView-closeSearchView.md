# BAG-06-Shell - openSearchView / closeSearchView (Search Back + Drawer)

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk perilaku Shell saat Search aktif (tombol Back/drawer lock).

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Tombol menu menjadi Back saat Search aktif | [SearchFragment.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchFragment.java) (drawer indicator BACK + close on home, baris sekitar 319, 402-404, 551-553) | [src/ui/shell/MainWindow.cpp](../../src/ui/shell/MainWindow.cpp#L704-L736), [src/ui/shell/MainWindow.cpp](../../src/ui/shell/MainWindow.cpp#L833-L838) | Saat page Search aktif, ikon menu diganti `ic_arrow_back.png`, drawer dikunci, dan klik menu memanggil `navigateBack()`. Saat keluar dari Search, ikon/lock dikembalikan. | Implemented |
| Buka halaman Search dari toolbar action | [options_base_menu.xml](../../../SonyMusic/res/menu/options_base_menu.xml) (`menu_option_search`) | [src/ui/shell/MainWindow.cpp](../../src/ui/shell/MainWindow.cpp#L1177-L1178) | Action search toolbar menavigasi ke `PageSearch`. | Implemented |

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
