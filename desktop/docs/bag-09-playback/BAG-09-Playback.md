# BAG 09 - Playback

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Mengelola state pemutaran (play/pause/track/posisi) sebagai backend playback desktop.

## File utama
- `src/backend/playback/PlaybackController.cpp`
- `src/backend/playback/PlaybackController.h`

## Wiring
- Dipakai oleh `MainWindow` dan `PlaybackUiCoordinator`.
- Menerima aksi dari Library/Queue/Player/MiniPlayer.
- Menjadi sumber state untuk UI dan MPRIS.

## Diagram garis besar
```mermaid
flowchart TD
    A[UI actions
Library/Queue/Player/MiniPlayer] --> B[PlaybackController]
    B --> C[Playback state
track/playing/position]
    C --> D[PlaybackUiCoordinator]
    C --> E[MprisController]
    D --> F[Player + MiniPlayer UI]
```

## Dokumen terkait
- [Feature Comparison Table](BAG-09-Playback-Feature-Table.md)
