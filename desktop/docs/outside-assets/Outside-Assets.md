# Outside BAG - Assets

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menyediakan resolusi/render aset APK Sony (resource `res/`) ke Qt.

## File utama
- `src/assets/AssetManager.cpp`
- `src/assets/AssetManager.h`
- `src/assets/README.md`

## Wiring
- Membaca resource dari `SONY_MUSIC_RES_DIR` (default: `../SonyMusic/res`).
- Dipakai oleh hampir semua UI (landing/library/shell/player/miniplayer/common).
- Tidak menyalin aset APK ke bundle; resolve langsung dari sumber dekompilasi.

## Diagram garis besar
```mermaid
flowchart LR
    A[SonyMusic/res
APK AppsPort source] --> B[AssetManager]
    B --> C[Icon/Pixmap/Color resolve]
    C --> D[UI BAG 1-7 + common/shell]
    E[SONY_MUSIC_RES_DIR
(CMake define)] --> B
```

## Dokumen terkait
- [Feature Comparison Table](Outside-Assets-Feature-Table.md)
