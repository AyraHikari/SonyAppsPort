# BAG-04-Queue - formatDurationLabel

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk tampilan durasi antrean.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Durasi track di baris antrean (mm:ss / hh:mm:ss) | [PlayQueueCursorAdapter.java](../../../SonyMusic/sources/com/sonyericsson/music/ui/PlayQueueCursorAdapter.java) (format durasi, baris sekitar 197-204) | [src/ui/queue/QueueView.cpp](../../src/ui/queue/QueueView.cpp#L428-L439) | Label durasi memakai `sony::formatDuration(durationMs/1000)` (formatter kanonis). Bila durasi unknown (`-1`), label disembunyikan. | Implemented |
| Sentinel durasi unknown dari model | [PlayQueueCursorAdapter.java](../../../SonyMusic/sources/com/sonyericsson/music/ui/PlayQueueCursorAdapter.java) (kondisi `i >= 0`) | [src/ui/queue/QueueView.cpp](../../src/ui/queue/QueueView.cpp#L560-L579) | `setModel()` membaca `DurationRole`; nilai invalid/unknown diperlakukan sebagai `-1` (bukan 0 palsu). | Implemented |

## Kode diperbaiki (cuplikan)

`desktop/src/ui/queue/QueueView.cpp` (baris sekitar 428-439):

```cpp
// APK PlayQueueCursorAdapter.java:197-204:
//   getLong(DURATION) / 1000; if (i >= 0) { text3 VISIBLE, formatDuration(i/1000) } else { text3 INVISIBLE(4) }
// Selaras: pakai durasi asli model (detik -> format). -1 = unknown -> disembunyikan (gone).
const qint64 durationMs = qVariantValue<qint64>(item->data(Qt::UserRole + 101));
// Keep text3 node stable for layout, but hide when unknown (APK visibility=INVISIBLE(4)).
const bool hasDuration = durationMs >= 0;
if (duration) {
    duration->setVisible(hasDuration);
    duration->setText(hasDuration ? sony::formatDuration(static_cast<int>(durationMs / 1000)) : QString());
}
```

`desktop/src/ui/queue/QueueView.cpp` (baris sekitar 560-579, saat bind model):

```cpp
const QVariant durVar = m_model->data(index, LibraryModel::DurationRole);
// B05-A04: sentinel -1 jika durasi unknown/tidak ada. Jangan mengarang data.
const qint64 durationMs = durVar.isValid() ? durVar.toLongLong() : -1;
```

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Nama file mengikuti fungsi/area kode yang diperbaiki (`formatDurationLabel`/label durasi baris antrean); implementasi aktual memakai `sony::formatDuration(...)` di `addRow`/`setModel`.
- Tautan kode menunjuk ke kode terbaru di repo ini.
