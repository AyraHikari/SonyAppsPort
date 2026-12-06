# Outside BAG - Build & Entry

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Entry point aplikasi dan konfigurasi build/install.

## Audit ringkas (kode QT)

- **main.cpp:** bootstrap Qt app, set app/window icon, single-instance lock, install font/theme, start `MainWindow`.
- **CMakeLists.txt:** build target `sony-music-desktop`, source list BAG 1-9 + luar BAG, define `SONY_MUSIC_RES_DIR` default ke `../SonyMusic/res` (overrideable), link Qt Widgets (+DBus optional), install desktop file/icon.
- **Desktop file:** `com.sonyericsson.music.desktop` untuk integrasi launcher/icon Linux.
- **Wiring sumber:** aset diambil dari `SonyMusic/res` (AppsPort source).

## File utama
- `src/main.cpp`
- `CMakeLists.txt`
- `com.sonyericsson.music.desktop`

## Diagram garis besar
```mermaid
flowchart TD
    CMAKE[CMakeLists.txt] --> BUILD[Compile sony-music-desktop]
    MAIN[src/main.cpp] --> BUILD
    SRC[desktop/src/* BAG + luar BAG] --> BUILD
    RESDEF[SONY_MUSIC_RES_DIR -> ../SonyMusic/res] --> BUILD
    BUILD --> BIN[Binary]
    BIN --> RUN[Run app]
    RUN --> MW[MainWindow / BAG-06]
    CMAKE --> INSTALL[Install .desktop + icons]
```

## Dokumen terkait
- [Feature Comparison Table](Outside-Build-Entry-Feature-Table.md)
