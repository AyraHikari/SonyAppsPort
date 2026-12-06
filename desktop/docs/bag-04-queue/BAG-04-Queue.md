# BAG 04 - Queue

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menampilkan antrian putar (play queue).

## Audit ringkas (kode QT)

- **Class utama:** `QueueView` (`QWidget`).
- **Input/model:** `setModel(LibraryModel*)`; sinkron state playback (`setPlayingRow`, `setPlaying`, `setBuffering`).
- **Perilaku utama:** render row queue (`addRow`), update indikator play/buffering, empty state, hook divider expanded.
- **Sinyal keluar:** `trackActivated(int row)`, `saveQueueRequested()`.
- **Wiring eksternal:** dipasang oleh `MainWindow`; judul/aksi toolbar queue dikendalikan `LibraryToolbarActionsController`; state queue/playback berhubungan dengan `PlaybackController` via shell/coordinator.

## File utama
- `src/ui/queue/QueueView.cpp`
- `src/ui/queue/QueueView.h`

## Diagram garis besar
```mermaid
flowchart TD
    MW[MainWindow / BAG-06 Shell] --> QV[QueueView]
    LM[LibraryModel] --> QV
    PC[Playback state] --> QV
    LTA[LibraryToolbarActionsController] --> MW

    QV --> LIST[Queue rows / indicators / empty state]
    QV -->|trackActivated| MW
    QV -->|saveQueueRequested| MW
    MW --> PBC[PlaybackController / BAG-09]
```

## Dokumen terkait
- [Feature Comparison Table](BAG-04-Queue-Feature-Table.md)
