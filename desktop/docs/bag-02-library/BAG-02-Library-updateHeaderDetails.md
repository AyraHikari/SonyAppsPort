# BAG-02-Library - updateHeaderDetails

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk fungsi `LibraryView::updateHeaderDetails` (detail header Artist/Album).

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Subtitle detail Artist dipisah (album count + track count) | [ArtistFragment.java](../../../SonyMusic/smali/com/sonyericsson/music/library/artist/ArtistFragment.smali) (count album/lagu, baris sekitar 213-214, 406-434) | [src/ui/library/LibraryView.cpp](../../src/ui/library/LibraryView.cpp#L1154-L1197) | `updateHeaderDetails()` sekarang mengisi `subtitle1` = jumlah album dan `subtitle2` = jumlah lagu; `subtitle2` disembunyikan bila 0. Sebelumnya track count dipakai sebagai subtitle utama. | Implemented |
| Subtitle detail Album (artist + track count) | [AlbumFragment.java](../../../SonyMusic/smali/com/sonyericsson/music/library/AlbumFragment.smali) (title/subtitle1/subtitle2, baris sekitar 549-572) | [src/ui/library/LibraryView.cpp](../../src/ui/library/LibraryView.cpp#L1208-L1241) | `subtitle1` = nama artis (fallback `Unknown artist` untuk kosong/`<unknown>`), `subtitle2` = jumlah lagu. | Implemented |
| Reset subtitle2 saat pindah konteks | [ArtistFragment.java](../../../SonyMusic/smali/com/sonyericsson/music/library/artist/ArtistFragment.smali) | [src/ui/library/LibraryView.cpp](../../src/ui/library/LibraryView.cpp#L1157-L1164) | `subtitle2` selalu di-clear/hide lebih dulu agar tidak stale saat pindah detail/halaman. | Implemented |

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
