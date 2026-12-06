# Outside BAG - Build & Entry

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Entry point aplikasi dan konfigurasi build/install.

## File utama
- `src/main.cpp`
- `CMakeLists.txt`
- `com.sonyericsson.music.desktop`

## Wiring
- `main.cpp` init Qt app, icon/window name, single-instance lock, theme/font, lalu menjalankan `MainWindow`.
- `CMakeLists.txt` meng-compile sumber BAG + luar BAG dan mendefinisikan `SONY_MUSIC_RES_DIR`.
- `CMakeLists.txt` juga memasang desktop file dan ikon mipmap dari sumber SonyMusic/res.

## Diagram garis besar
```mermaid
flowchart LR
    A[CMakeLists.txt] --> B[Build sony-music-desktop]
    C[main.cpp] --> B
    D[SONY_MUSIC_RES_DIR -> ../SonyMusic/res] --> B
    B --> E[Run app]
    E --> F[MainWindow / BAG-06]
    A --> G[Install .desktop + icons]
```

## Dokumen terkait
- [Feature Comparison Table](Outside-Build-Entry-Feature-Table.md)
