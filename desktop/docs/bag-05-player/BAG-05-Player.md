# BAG 05 - Player

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menampilkan full player (artwork, kontrol play/pause/next/prev, swipe/halaman art).

## File utama
- `src/ui/player/PlayerView.cpp/.h`
- `src/ui/player/SwipeView.cpp/.h`
- `src/ui/player/ArtPagerView.cpp/.h`
- `src/ui/player/BackPlateView.cpp/.h`

## Wiring
- `MainWindow` memasang `PlayerView` di stack utama.
- `PlaybackUiCoordinator` (BAG-06) menghubungkan `PlaybackController` (BAG-09) ke UI player/miniplayer.
- Aset kontrol/art/background diambil via `AssetManager`.

## Diagram garis besar
```mermaid
flowchart TD
    A[PlaybackController / BAG-09] --> B[PlaybackUiCoordinator / BAG-06]
    B --> C[PlayerView]
    C --> D[ArtPagerView / SwipeView / BackPlateView]
    C --> E[PlayControlWidgets / common]
    D --> F[AssetManager]
    E --> F
```

## Dokumen terkait
- [Feature Comparison Table](BAG-05-Player-Feature-Table.md)
