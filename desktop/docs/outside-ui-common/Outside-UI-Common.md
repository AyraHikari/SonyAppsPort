# Outside BAG - UI Common

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Komponen/utility UI bersama (tema, warna, gesture, artwork, kontrol play).

## Audit ringkas (kode QT)

- **SonyTheme / SonyColor*:** helper warna/font/mode tema untuk UI.
- **PlayControlWidgets:** widget kontrol playback reusable (play/pause/next/prev).
- **GeneratedArtwork:** fallback/generasi artwork.
- **TouchGestureFilter:** adaptasi gesture sentuh ke interaksi desktop.
- **Wiring:** dipakai lintas BAG 1-7, shell, dan settings.

## File utama
- `src/ui/common/SonyTheme.cpp/.h`
- `src/ui/common/SonyColorBase.h`, `SonyColorSemantic.h`, `SonyColorTheme.h`
- `src/ui/common/PlayControlWidgets.cpp/.h`
- `src/ui/common/GeneratedArtwork.cpp/.h`
- `src/ui/common/TouchGestureFilter.cpp/.h`

## Diagram garis besar
```mermaid
flowchart TD
    THEME[SonyTheme / SonyColor] --> UI[UI Components]
    PCW[PlayControlWidgets] --> PLAYER[Player / Miniplayer]
    ART[GeneratedArtwork] --> PLAYER
    GESTURE[TouchGestureFilter] --> UI
    UI --> BAGS[BAG 1-7 + Shell + Settings]
```

## Dokumen terkait
- [Feature Comparison Table](Outside-UI-Common-Feature-Table.md)
