> **Notice:** Project ini masih mungkin memiliki bug dan fitur yang belum selesai. Status fitur yang sudah/belum diimplementasikan bisa dilihat di dokumentasi per bagian (Feature Comparison Table).

# Sony Music Desktop (Port)

Port desktop Sony Music (Qt6/C++) berbasis sumber aset Sony Music dari repo ini (`SonyMusic/res`).

- Backend playback desktop saat ini menggunakan **Audacious** (integrasi via `audtool`/MPRIS).
- Dokumentasi utama desktop: [`desktop/README.md`](desktop/README.md)
- Dokumentasi per bagian (BAG 1-9 + luar BAG): [`desktop/docs/`](desktop/docs/)

## Diagram build desktop (garis besar)

```mermaid
flowchart TD
    A[SonyMusic AppsPort source\n../SonyMusic/res + apktool source] --> B[CMake configure\nSONY_MUSIC_RES_DIR=../SonyMusic/res]
    C[desktop/src/main.cpp\nEntry point] --> D[Build C++/Qt6\nWidgets + optional DBus/MPRIS]
    E[desktop/src/*\nBAG 1-9 + luar BAG] --> D
    B --> D
    D --> F[sony-music-desktop binary]
    F --> G[MainWindow / Shell]
    G --> H[UI Pages\nLanding, Library, Search, Queue, Player, Miniplayer, Settings]
    G --> I[Backend\nPlaybackController + MPRIS/DBus + Audacious/audtool]
    G --> J[Assets/Model/Common\nAssetManager -> SonyMusic/res]
```

## Screenshot desktop

> Screenshot dari aplikasi desktop yang sedang berjalan.

#### MPRIS & Widget

<p align="center">
  <img src="desktop/docs/screenshots/Mpris%20Widget.png" alt="MPRIS Widget" width="700">
</p>

#### Screenshot lainnya

<div align="center">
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
</div>

## Build (Desktop)

### Dependensi

- Qt6 (`Widgets`, opsional `DBus`)
- CMake + compiler C++ (GCC/Clang)
- **Audacious** + `audtool` (backend playback, instalasi terpisah)

Contoh instalasi:
- Debian/Ubuntu: `sudo apt install audacious audacious-plugins build-essential cmake qt6-base-dev qt6-base-dev-tools libgl1-mesa-dev`
- Fedora: `sudo dnf install audacious audacious-plugins cmake gcc-c++ qt6-qtbase-devel`
- Arch: `sudo pacman -S audacious audacious-plugins base-devel cmake qt6-base`

### Cara build

```bash
cmake -S desktop -B build-desktop -DCMAKE_BUILD_TYPE=Release
cmake --build build-desktop -j$(nproc)
```

### Jalankan

```bash
./build-desktop/sony-music-desktop
```

> Catatan: resource default diambil dari `../SonyMusic/res` (relatif dari folder `desktop/`). Jika perlu override:
> `cmake -S desktop -B build-desktop -DSONY_MUSIC_RES_DIR=/path/ke/SonyMusic/res`
