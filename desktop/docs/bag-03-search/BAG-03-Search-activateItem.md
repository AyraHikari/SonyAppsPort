# BAG-03-Search - activateItem

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk aktivasi item hasil Search (single-click mouse).

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Aktivasi hasil search dengan single click | [SearchFragment.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchFragment.java) (aktivasi item, baris sekitar 480-499) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L395-L414) | `itemClicked` dihubungkan ke `activateItem()` (mouse single click). `itemActivated` tetap dipakai untuk double-click/Enter. Klik di area konteks kanan diabaikan agar tidak bentrok. | Implemented |
| Dedupe aktivasi double-click | [SearchFragment.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchFragment.java) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L468-L503) | Guard `m_lastActivateKey` + window 700ms mencegah handler jalan dua kali saat double-click (`itemClicked` x2 + `itemActivated`). | Implemented |

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
