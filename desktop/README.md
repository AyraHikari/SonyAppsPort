# Sony Music Desktop (Port)

Dokumentasi garis besar untuk project **desktop** Sony Music di repo ini.

Project ini adalah port desktop (Qt/C++) yang memakai aset/sumber dari APK Sony Music yang ada di repo AppsPort (`../SonyMusic`).

## Status wiring saat ini

- Sumber APK AppsPort: `../SonyMusic` (SonyMusic.apk decompile/apktool)
- Versi sumber Sony Music: **9.4.10.A.0.22** (`versionCode 19480598`, targetSdk 31, minSdk 17)
- Resource default build: `../SonyMusic/res` (di-set lewat `SONY_MUSIC_RES_DIR` di CMake)
- Build system: CMake + Qt6 (`Widgets`, opsional `DBus` untuk MPRIS)
- Backend playback desktop: **Audacious** (kontrol/integrasi melalui `audtool`, dengan dukungan MPRIS/DBus bila tersedia)

## Diagram garis besar build desktop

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

## Peta bagian (BAG 1-9 + luar BAG)

| Bagian | Lokasi kode | Ringkasan |
|---|---|---|
| BAG 1 | `src/ui/landing/` | Landing/home page |
| BAG 2 | `src/ui/library/` | Library (tab/list/grid/folder) |
| BAG 3 | `src/ui/search/` | Pencarian |
| BAG 4 | `src/ui/queue/` | Play queue |
| BAG 5 | `src/ui/player/` | Full player |
| BAG 6 | `src/ui/shell/` | Shell/window/toolbar/drawer/navigasi |
| BAG 7 | `src/ui/miniplayer/` | Mini player |
| BAG 8 | `src/backend/mpris/`, `src/ui/mpris/` | Integrasi MPRIS (adaptasi desktop) |
| BAG 9 | `src/backend/playback/` | Backend playback |
| Luar BAG | `src/assets/`, `src/model/`, `src/ui/common/`, `src/ui/settings/`, `src/kdewidget/`, `main.cpp`, `CMakeLists.txt` | Pendukung/build/entry/adaptasi |

## Dokumentasi per bagian

### BAG 1-9
- [BAG 01 - Landing](docs/bag-01-landing/BAG-01-Landing.md)
- [BAG 02 - Library](docs/bag-02-library/BAG-02-Library.md)
- [BAG 03 - Search](docs/bag-03-search/BAG-03-Search.md)
- [BAG 04 - Queue](docs/bag-04-queue/BAG-04-Queue.md)
- [BAG 05 - Player](docs/bag-05-player/BAG-05-Player.md)
- [BAG 06 - Shell](docs/bag-06-shell/BAG-06-Shell.md)
- [BAG 07 - Miniplayer](docs/bag-07-miniplayer/BAG-07-Miniplayer.md)
- [BAG 08 - MPRIS](docs/bag-08-mpris/BAG-08-MPRIS.md)
- [BAG 09 - Playback](docs/bag-09-playback/BAG-09-Playback.md)

### Di luar BAG
- [Outside - Assets](docs/outside-assets/Outside-Assets.md)
- [Outside - Model](docs/outside-model/Outside-Model.md)
- [Outside - UI Common](docs/outside-ui-common/Outside-UI-Common.md)
- [Outside - UI Settings](docs/outside-ui-settings/Outside-UI-Settings.md)
- [Outside - KDE Widget](docs/outside-kdewidget/Outside-KDE-Widget.md)
- [Outside - Build & Entry](docs/outside-build-entry/Outside-Build-Entry.md)

## Dependensi (desktop)

- Qt6 (`Widgets`, opsional `DBus`)
- CMake + compiler C++ (GCC/Clang)
- **Audacious** (backend playback, terpisah dari repo ini)
- `audtool` (biasanya paket/plugin Audacious; dipakai untuk kontrol backend)

Contoh instalasi (sesuaikan distro):
- Debian/Ubuntu: `sudo apt install audacious audacious-plugins build-essential cmake qt6-base-dev qt6-base-dev-tools libgl1-mesa-dev`
- Fedora: `sudo dnf install audacious audacious-plugins cmake gcc-c++ qt6-qtbase-devel`
- Arch: `sudo pacman -S audacious audacious-plugins base-devel cmake qt6-base`

## Cara build (ringkas)

```bash
cmake -S desktop -B build-desktop -DCMAKE_BUILD_TYPE=Release
cmake --build build-desktop -j$(nproc)
```

## Jalankan

```bash
./build-desktop/sony-music-desktop
```

Override sumber resource (opsional):

```bash
cmake -S desktop -B /tmp/sony-desktop-build -DSONY_MUSIC_RES_DIR=/path/ke/SonyMusic/res
```

## Catatan

- Ini dokumentasi garis besar (bukan spesifikasi perilaku lengkap).
- Wiring aset mengikuti sumber APK AppsPort; jangan menyalin aset APK ke bundle tanpa keputusan eksplisit.
- Bagian MPRIS/KDE widget adalah adaptasi desktop, bukan parity APK 1:1.
