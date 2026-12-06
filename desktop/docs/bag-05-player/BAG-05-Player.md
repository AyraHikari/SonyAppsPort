# BAG 05 - Player

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menampilkan full player (artwork, kontrol play/pause/next/prev, swipe/halaman art).

## Audit ringkas (kode QT)

- **Class utama:** `PlayerView`, `ArtPagerView`, `SwipeView`, `BackPlateView`.
- **PlayerView:** pusat UI player; menerima `setLibraryModel()`, `setTrackInfo()`, `setTrackCount()`, `setPlaying()`; mengelola kontrol dan metadata track.
- **ArtPagerView:** menampilkan artwork per posisi (`setCurrentPixmap`, `setUserPosition`).
- **SwipeView:** gesture/swipe antar item (`scrolledToPosition`, `swipeDown`, `scrolling`).
- **BackPlateView:** background/art plate dengan crossfade/image update.
- **Wiring eksternal:** `MainWindow` memasang player; `PlaybackUiCoordinator` menghubungkan `PlaybackController` ke `PlayerView`/miniplayer; aset via `AssetManager`/common widgets.

## File utama
- `src/ui/player/PlayerView.cpp/.h`
- `src/ui/player/SwipeView.cpp/.h`
- `src/ui/player/ArtPagerView.cpp/.h`
- `src/ui/player/BackPlateView.cpp/.h`

## Diagram garis besar
```mermaid
flowchart TD
    PBC[PlaybackController / BAG-09] --> PUC[PlaybackUiCoordinator / BAG-06]
    PUC --> PV[PlayerView]
    PV --> AP[ArtPagerView]
    PV --> SW[SwipeView]
    PV --> BP[BackPlateView]
    PV --> CW[PlayControlWidgets / common]
    AP --> AM[AssetManager]
    BP --> AM
    CW --> AM
```

## Dokumen terkait
- [Feature Comparison Table](BAG-05-Player-Feature-Table.md)
