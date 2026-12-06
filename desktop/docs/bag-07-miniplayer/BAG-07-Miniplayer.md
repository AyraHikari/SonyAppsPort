# BAG 07 - Miniplayer

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menampilkan kontrol pemutar ringkas (mini player).

## File utama
- `src/ui/miniplayer/MiniPlayer.cpp`
- `src/ui/miniplayer/MiniPlayer.h`

## Wiring
- Dibuat/diatur dari shell (`MainWindow`/coordinator).
- Mendapat update state dari `PlaybackUiCoordinator` / `PlaybackController`.
- Memakai aset kontrol dari `AssetManager`.

## Diagram garis besar
```mermaid
flowchart LR
    A[PlaybackController / BAG-09] --> B[PlaybackUiCoordinator / BAG-06]
    B --> C[MiniPlayer]
    C --> D[PlayControlWidgets / common]
    D --> E[AssetManager]
```

## Dokumen terkait
- [Feature Comparison Table](BAG-07-Miniplayer-Feature-Table.md)
