# BAG 04 - Queue

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menampilkan antrian putar (play queue).

## File utama
- `src/ui/queue/QueueView.cpp`
- `src/ui/queue/QueueView.h`

## Wiring
- Dipasang oleh `MainWindow` sebagai halaman Queue.
- Judul/aksi toolbar untuk queue dikendalikan shell (`LibraryToolbarActionsController`).
- Interaksi queue berhubungan dengan state playback (BAG-09).

## Diagram garis besar
```mermaid
flowchart LR
    A[MainWindow / BAG-06] --> B[QueueView]
    B --> C[Daftar antrian]
    C --> D[PlaybackController / state playback]
    A --> E[Toolbar actions
Play queue title]
```

## Dokumen terkait
- [Feature Comparison Table](BAG-04-Queue-Feature-Table.md)
