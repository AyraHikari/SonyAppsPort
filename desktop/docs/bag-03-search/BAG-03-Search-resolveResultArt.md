# BAG-03-Search - resolveResultArt

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk resolusi artwork item Search.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Rantai art hasil Search (real art -> generated -> default) | [ArtDecoder.java](../../../SonyMusic/sources/com/sonyericsson/music/landingpage/ArtDecoder.java) (baris sekitar 249-255), [SearchAdapter.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchAdapter.java) (baris sekitar 200-232) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L543-L576) | `resolveResultArt()` memakai art asli dari model (`ArtPathRole`) bila ada, lalu fallback `GeneratedArtwork::generate(titleText, 256)`, lalu default artist/album icon. Artist row tanpa real-art source langsung ke generated/default artist. | Implemented |
| Pemakaian art per item di hasil Search | [SearchAdapter.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchAdapter.java) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L690-L713) | Item Track/Artist/Album memanggil `resolveResultArt()` saat dibangun dari hasil `applyFilter()`. | Implemented |

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
