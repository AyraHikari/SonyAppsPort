# BAG-03-Search - applyFilter

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk fungsi `SearchView::applyFilter` (prioritas match, sort, cap, urutan grup).

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Prioritas pencocokan hasil Search | [Search.java](../../../SonyMusic/sources/com/sonyericsson/music/search/Search.java) (baris sekitar 64-107), [SearchConstants.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchConstants.java) (priority 4..-1) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L585-L676) | `computePriority()` memetakan VERY_HIGH..NO_MATCH (starts-with, delimiter, contains, token-anywhere) sesuai logika APK. | Implemented |
| Sort prioritas lalu nama, cap 10 per tipe | [SearchQueryResult.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchQueryResult.java) (sort/crop, baris sekitar 84-103) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L677-L688) | Hasil diurutkan `priority desc, title asc` (`stable_sort`) lalu dipotong maksimal 10 per tipe. | Implemented |
| Urutan grup hasil Tracks -> Artists -> Albums | [SearchQueryResult.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchQueryResult.java) (toList order) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L690-L713) | Render hasil mengikuti urutan Tracks, lalu Artists, lalu Albums (label Songs/Artists/Albums). | Implemented |

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
