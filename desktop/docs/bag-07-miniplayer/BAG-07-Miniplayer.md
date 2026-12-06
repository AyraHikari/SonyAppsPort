# BAG 07 - Miniplayer

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menampilkan kontrol pemutar ringkas (mini player).

## Audit ringkas (kode QT)

- **Class utama:** `MiniPlayer` (`QWidget`).
- **Input/state:** `setTrackInfo()`, `setPlaying()`, `setProgress()`, `setControlsEnabled()`, `setBuffering()`, `showTimerBanner()`, `setTimerCountdown()`.
- **Aksi user (signals):** `openPlayerRequested`, `playPauseRequested`, `nextRequested`, `previousRequested`, `timerCancelRequested`, `timerSettingRequested`.
- **Wiring eksternal:** dikontrol oleh `PlaybackUiCoordinator` / shell; memakai play control widgets & aset.

## File utama
- `src/ui/miniplayer/MiniPlayer.cpp`
- `src/ui/miniplayer/MiniPlayer.h`

## Diagram garis besar
```mermaid
flowchart TD
    PBC[PlaybackController / BAG-09] --> PUC[PlaybackUiCoordinator / BAG-06]
    PUC --> MP[MiniPlayer]
    MP --> CW[PlayControlWidgets / common]
    CW --> AM[AssetManager]
    MP -->|play/pause/next/prev/open| PUC
```

## Dokumen terkait
- [Feature Comparison Table](BAG-07-Miniplayer-Feature-Table.md)
