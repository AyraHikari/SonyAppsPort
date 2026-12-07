# Outside-UI-Common - formatDuration

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk formatter durasi kanonis.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Formatter durasi kanonis (port StringUtils) | [StringUtils.java](../../../SonyMusic/sources/com/sonyericsson/music/common/StringUtils.java) (formatDuration, baris sekitar 22-33) | [src/ui/common/SonyTheme.h](../../src/ui/common/SonyTheme.h#L42-L43), [src/ui/common/SonyTheme.cpp](../../src/ui/common/SonyTheme.cpp#L78-L95) | `sony::formatDuration(int seconds)` menjadi formatter kanonis yang dipakai Queue/Library/Player. Menangani negatif->0, clamp 360000 detik, format `mm:ss` atau `hh:mm:ss`. | Implemented |

## Kode diperbaiki (cuplikan)

`desktop/src/ui/common/SonyTheme.h` (baris sekitar 42-43):

```cpp
// StringUtils.formatDuration(int seconds) (StringUtils.java:22-33).
QString formatDuration(int seconds);
```

`desktop/src/ui/common/SonyTheme.cpp` (baris sekitar 78-95):

```cpp
QString sony::formatDuration(int seconds)
{
    // APK StringUtils.formatDuration(int): seconds input, %02d:%02d or %02d:%02d:%02d.
    if (seconds < 0) seconds = 0;
    if (seconds >= 360000) seconds = 360000 - 1;
    const int hours = seconds / 3600;
    const int minutes = (seconds / 60) % 60;
    const int secs = seconds % 60;
    if (hours > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(hours, 2, 10, QLatin1Char('0'))
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(secs, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2")
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(secs, 2, 10, QLatin1Char('0'));
}
```

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
