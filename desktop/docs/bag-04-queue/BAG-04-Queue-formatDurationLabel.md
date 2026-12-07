# BAG-04-Queue - formatDurationLabel

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk tampilan durasi antrean.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Durasi track di baris antrean (mm:ss / hh:mm:ss) | [PlayQueueCursorAdapter.java](../../../SonyMusic/sources/com/sonyericsson/music/ui/PlayQueueCursorAdapter.java) (format durasi, baris sekitar 197-204) | [src/ui/queue/QueueView.cpp](../../src/ui/queue/QueueView.cpp#L428-L439) | Label durasi memakai `sony::formatDuration(durationMs/1000)` (formatter kanonis). Bila durasi unknown (`-1`), label disembunyikan. | Implemented |
| Sentinel durasi unknown dari model | [PlayQueueCursorAdapter.java](../../../SonyMusic/sources/com/sonyericsson/music/ui/PlayQueueCursorAdapter.java) (kondisi `i >= 0`) | [src/ui/queue/QueueView.cpp](../../src/ui/queue/QueueView.cpp#L560-L579) | `setModel()` membaca `DurationRole`; nilai invalid/unknown diperlakukan sebagai `-1` (bukan 0 palsu). | Implemented |

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
