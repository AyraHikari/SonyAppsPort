> **Notice:** Project ini masih mungkin memiliki bug dan fitur yang belum selesai. Status fitur yang sudah/belum diimplementasikan bisa dilihat di dokumentasi per bagian (Feature Comparison Table).

# Sony Apps Port

Port/modifikasi aplikasi Sony agar bisa dipasang di perangkat non-Sony ROM.

## Isi repository

- **SonyMusic** — sumber decompile/apktool dari Sony Music (`versionName 9.4.10.A.0.22`, `versionCode 19480598`, targetSdk 31, minSdk 17).
- **SonyLauncher** — sumber decompile/apktool dari Sony Launcher.
- **Modules/SonyLauncher** — modul installer (Magisk/module style).
- **desktop/** — port desktop Sony Music (Qt6/C++), memakai sumber aset dari `SonyMusic/res` repo ini. Backend playback desktop saat ini menggunakan **Audacious** (integrasi via `audtool`/MPRIS sesuai dukungan build).

## Desktop Port (Sony Music)

Dokumentasi utama desktop: [`desktop/README.md`](desktop/README.md)

Dokumentasi per bagian (BAG 1-9 + luar BAG): [`desktop/docs/`](desktop/docs/)

### Diagram build desktop (garis besar)

```mermaid
flowchart LR
    A[Repo AppsPort\nSonyMusic/res + source] --> B[CMake configure\nSONY_MUSIC_RES_DIR=../SonyMusic/res]
    B --> C[Compile Qt6 C++\nsony-music-desktop]
    D[desktop/src/*\nBAG 1-9 + luar BAG] --> C
    C --> E[Binary\nsony-music-desktop]
    E --> F[Runtime load assets\nSonyMusic/res]
```

### Screenshot desktop

> Screenshot dari aplikasi desktop yang sedang berjalan.

#### MPRIS & Widget

<p align="center">
  <img src="desktop/docs/screenshots/Mpris%20Widget.png" alt="MPRIS Widget" width="700">
</p>

#### Screenshot lainnya

<table>
  <tr>
    <td align="center"><img src="desktop/docs/screenshots/Landing%20Page.png" alt="Landing Page" width="220"><br><sub>Landing (BAG 1)</sub></td>
    <td align="center"><img src="desktop/docs/screenshots/Library.png" alt="Library" width="220"><br><sub>Library (BAG 2)</sub></td>
    <td align="center"><img src="desktop/docs/screenshots/Search.png" alt="Search" width="220"><br><sub>Search (BAG 3)</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="desktop/docs/screenshots/Play%20queue.png" alt="Play queue" width="220"><br><sub>Queue (BAG 4)</sub></td>
    <td align="center"><img src="desktop/docs/screenshots/Player.png" alt="Player" width="220"><br><sub>Player (BAG 5)</sub></td>
    <td align="center"><img src="desktop/docs/screenshots/Settings.png" alt="Settings" width="220"><br><sub>Settings</sub></td>
  </tr>
</table>

## Download link

- [Download](https://www.pling.com/p/1545124/)

## Source Code

- [Sony Music](https://github.com/AyraHikari/SonyApps/tree/main/SonyMusic)
- [Sony Launcher](https://github.com/AyraHikari/SonyApps/tree/main/SonyLauncher)

## How to build (APK/apktool)

```bash
apktool b {target}
```

Contoh:

```bash
apktool b Weather
```

## How to build (Desktop)

```bash
cmake -S desktop -B /tmp/sony-desktop-build -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/sony-desktop-build -j4
```
