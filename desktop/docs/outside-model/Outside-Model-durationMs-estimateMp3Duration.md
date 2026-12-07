# Outside-Model - durationMs / estimateMp3Duration

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk durasi track di model library.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Sentinel durasi unknown = -1 | [MediaStore/PlayQueueCursorAdapter.java](../../../SonyMusic/sources/com/sonyericsson/music/ui/PlayQueueCursorAdapter.java) (durasi unknown tidak ditampilkan) | [src/model/library/LibraryModel.h](../../src/model/library/LibraryModel.h#L67-L73), [src/model/library/LibraryModel.cpp](../../src/model/library/LibraryModel.cpp#L589-L600) | `Track::durationMs` default `-1` (unknown). Parser yang gagal (`duration <= 0`) diset ke `-1` agar UI menyembunyikan durasi, bukan menampilkan `0:00`. | Implemented |
| Perbaikan satuan durasi MP3 (ms) | [StringUtils.java](../../../SonyMusic/sources/com/sonyericsson/music/common/StringUtils.java) (format durasi detik) / sumber durasi metadata MP3 | [src/model/library/LibraryModel.cpp](../../src/model/library/LibraryModel.cpp#L181-L215), [src/model/library/LibraryModel.cpp](../../src/model/library/LibraryModel.cpp#L577-L589) | `estimateMp3Duration()` mengembalikan milidetik (`payload*8/bitrate` detik * 1000). Hasil disimpan ke field `durationMs` dan dipakai UI dengan `/1000` saat format. | Implemented |

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
