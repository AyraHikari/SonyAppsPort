# Outside-Model - durationMs / estimateMp3Duration

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk durasi track di model library.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Sentinel durasi unknown = -1 | [PlayqueueAdapter.smali](../../../SonyMusic/smali/com/sonyericsson/music/playqueue/PlayqueueAdapter.smali) | [src/model/library/LibraryModel.h](../../src/model/library/LibraryModel.h#L67-L73), [src/model/library/LibraryModel.cpp](../../src/model/library/LibraryModel.cpp#L589-L600) | `Track::durationMs` default `-1` (unknown). Parser yang gagal (`duration <= 0`) diset ke `-1` agar UI menyembunyikan durasi, bukan menampilkan `0:00` (selaras dengan perilaku adapter yang hanya menampilkan durasi valid). | Implemented |
| Perbaikan satuan durasi MP3 (ms) | [StringUtils.smali](../../../SonyMusic/smali/com/sonyericsson/music/common/StringUtils.smali) | [src/model/library/LibraryModel.cpp](../../src/model/library/LibraryModel.cpp#L181-L215), [src/model/library/LibraryModel.cpp](../../src/model/library/LibraryModel.cpp#L577-L589) | Kontrak formatter APK memakai detik (`formatDuration`), sedangkan field model adalah `durationMs`. `estimateMp3Duration()` diperbaiki agar mengembalikan milidetik (`payload*8/bitrate * 1000`) sehingga konversi `/1000` di UI menghasilkan nilai benar. | Implemented |

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
