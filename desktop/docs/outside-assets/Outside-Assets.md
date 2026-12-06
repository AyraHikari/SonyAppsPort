# Outside BAG - Assets

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menyediakan resolusi/render aset APK Sony (resource `res/`) ke Qt.

## Audit ringkas (kode QT)

- **Class utama:** `AssetManager`.
- **Fungsi utama:** resolve resource by name/type, load pixmap/icon/color, render drawable XML sederhana, cache resolve/pixmap.
- **Sumber aset:** `SONY_MUSIC_RES_DIR` (default ke `../SonyMusic/res` dari wiring CMake).
- **Fallback:** coba path compile-time, lalu fallback layout AppsPort (`../../SonyMusic/res`) lalu `../../res`.
- **Batasan:** tidak menyalin aset APK ke bundle; perilaku resolve dijaga kompatibel.

## File utama
- `src/assets/AssetManager.cpp`
- `src/assets/AssetManager.h`
- `src/assets/README.md`

## Diagram garis besar
```mermaid
flowchart TD
    RES[SonyMusic/res<br/>AppsPort source] --> AM[AssetManager]
    CMAKE[SONY_MUSIC_RES_DIR<br/>CMake define] --> AM
    AM --> RSLV[Resolve name/type + qualifiers]
    RSLV --> OUT[Pixmap / Icon / Color / XML render]
    OUT --> UI[UI BAG 1-7 + Shell + Common]
```

## Dokumen terkait
- [Feature Comparison Table](Outside-Assets-Feature-Table.md)
