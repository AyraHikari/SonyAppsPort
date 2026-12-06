# Outside BAG - UI Common

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Komponen/utility UI bersama (tema, warna, gesture, artwork, kontrol play).

## File utama
- `src/ui/common/SonyTheme.cpp/.h`
- `src/ui/common/SonyColor*.h`
- `src/ui/common/TouchGestureFilter.cpp/.h`
- `src/ui/common/GeneratedArtwork.cpp/.h`
- `src/ui/common/PlayControlWidgets.cpp/.h`

## Wiring
- Dipakai lintas BAG UI (shell, player, miniplayer, library, settings).
- `SonyTheme` mengatur font/warna/mode tema.
- `PlayControlWidgets` dipakai player/miniplayer.

## Diagram garis besar
```mermaid
flowchart TD
    A[SonyTheme / SonyColor] --> B[UI components]
    C[PlayControlWidgets] --> D[Player / Miniplayer]
    E[GeneratedArtwork] --> D
    F[TouchGestureFilter] --> B
    B --> G[BAG 1-7 + Settings]
```

## Dokumen terkait
- [Feature Comparison Table](Outside-UI-Common-Feature-Table.md)
