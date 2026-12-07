# Outside-UI-Common - formatDuration

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk formatter durasi kanonis.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Formatter durasi kanonis (port StringUtils) | [StringUtils.java](../../../SonyMusic/sources/com/sonyericsson/music/common/StringUtils.java) (formatDuration, baris sekitar 22-33) | [src/ui/common/SonyTheme.h](../../src/ui/common/SonyTheme.h#L42-L43), [src/ui/common/SonyTheme.cpp](../../src/ui/common/SonyTheme.cpp#L78-L95) | `sony::formatDuration(int seconds)` menjadi formatter kanonis yang dipakai Queue/Library/Player. Menangani negatif->0, clamp 360000 detik, format `mm:ss` atau `hh:mm:ss`. | Implemented |

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
