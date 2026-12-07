# BAG-05-Player - formatDuration

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk formatting durasi Player.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Format durasi Player memakai formatter kanonis | [StringUtils.java](../../../SonyMusic/sources/com/sonyericsson/music/common/StringUtils.java) (formatDuration, baris sekitar 22-33) | [src/ui/player/PlayerView.cpp](../../src/ui/player/PlayerView.cpp#L106-L111), [src/ui/common/SonyTheme.h](../../src/ui/common/SonyTheme.h#L42-L43) | `PlayerView::formatElapsed()` mendelegasikan ke `sony::formatDuration(seconds)` (port kanonis StringUtils) agar perilaku durasi konsisten dengan Queue/Library. | Implemented |

## Kode diperbaiki (cuplikan)

`desktop/src/ui/player/PlayerView.cpp` (baris sekitar 106-111):

```cpp
QString formatElapsed(int seconds)
{
    // D-ADR008-DURATION-03: canonical formatter lives in SonyTheme
    // (identical StringUtils port; kept as a local alias for call sites).
    return sony::formatDuration(seconds);
}
```

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
