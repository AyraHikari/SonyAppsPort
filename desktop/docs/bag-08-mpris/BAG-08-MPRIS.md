# BAG 08 - MPRIS

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Adaptasi desktop untuk integrasi media control (MPRIS/DBus). Bukan parity APK.

## File utama
- `src/backend/mpris/MprisController.cpp/.h`
- `src/ui/mpris/MprisWidget.cpp/.h`

## Wiring
- Aktif bila `Qt6::DBus` tersedia (`SONY_MUSIC_HAVE_MPRIS`).
- `MainWindow`/shell menghubungkan controller ke playback.
- Widget MPRIS ada sebagai komponen UI desktop (saat ini tidak ditampilkan di Settings).

## Diagram garis besar
```mermaid
flowchart LR
    A[PlaybackController / BAG-09] --> B[MprisController]
    B <--> C[DBus / MPRIS]
    B --> D[MprisWidget (opsional UI)]
    E[MainWindow / BAG-06] --> B
```

## Dokumen terkait
- [Feature Comparison Table](BAG-08-MPRIS-Feature-Table.md)
