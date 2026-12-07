# Outside-Model - durationMs / estimateMp3Duration

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk durasi track di model library.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Sentinel durasi unknown = -1 | [MediaStore/PlayQueueCursorAdapter.java](../../../SonyMusic/sources/com/sonyericsson/music/ui/PlayQueueCursorAdapter.java) (durasi unknown tidak ditampilkan) | [src/model/library/LibraryModel.h](../../src/model/library/LibraryModel.h#L67-L73), [src/model/library/LibraryModel.cpp](../../src/model/library/LibraryModel.cpp#L589-L600) | `Track::durationMs` default `-1` (unknown). Parser yang gagal (`duration <= 0`) diset ke `-1` agar UI menyembunyikan durasi, bukan menampilkan `0:00`. | Implemented |
| Perbaikan satuan durasi MP3 (ms) | [StringUtils.java](../../../SonyMusic/sources/com/sonyericsson/music/common/StringUtils.java) (format durasi detik) / sumber durasi metadata MP3 | [src/model/library/LibraryModel.cpp](../../src/model/library/LibraryModel.cpp#L181-L215), [src/model/library/LibraryModel.cpp](../../src/model/library/LibraryModel.cpp#L577-L589) | `estimateMp3Duration()` mengembalikan milidetik (`payload*8/bitrate` detik * 1000). Hasil disimpan ke field `durationMs` dan dipakai UI dengan `/1000` saat format. | Implemented |

## Kode diperbaiki (cuplikan)

`desktop/src/model/library/LibraryModel.h` (baris sekitar 67-73):

```cpp
qint64 durationMs = -1; // D-ADR008-DURATION-02: -1 = unknown (APK MediaStore), 0 is a real duration
```

`desktop/src/model/library/LibraryModel.cpp` (baris sekitar 181-215):

```cpp
qint64 estimateMp3Duration(QFile &file, qint64 tagBytes)
{
    ...
            // payload*8/bitrate is seconds; durationMs field is milliseconds
            return (seconds > 0) ? (seconds * 1000) : 0;
    ...
}
```

`desktop/src/model/library/LibraryModel.cpp` (baris sekitar 577-600):

```cpp
if (isMp3) {
    QFile again(path);
    if (again.open(QIODevice::ReadOnly)) {
        duration = estimateMp3Duration(again, tagBytes);
    }
} else if (path.endsWith(QLatin1String(".wav"), Qt::CaseInsensitive)) {
    QFile again(path);
    if (again.open(QIODevice::ReadOnly)) duration = wavDuration(again);
} else if (path.endsWith(QLatin1String(".flac"), Qt::CaseInsensitive)) {
    QFile again(path);
    if (again.open(QIODevice::ReadOnly)) duration = flacDuration(again);
}
if (duration <= 0) duration = -1; // parsers return 0 on failure -> unknown sentinel
...
m_tracks.append({title.isEmpty() ? base : title,
                 artist.isEmpty() ? QStringLiteral("Unknown artist") : artist,
                 album.isEmpty() ? QStringLiteral("Unknown album") : album,
                 genre.trimmed(),
                 nativePath,
                 artPath,
                 duration});
```

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
