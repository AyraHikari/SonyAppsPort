# Asset Manager

Wiring aset gambar Sony Music ke Qt (sesuai porting).

- Sumber aset: `SonyMusic/res/` dari repo ini (dekompilasi SonyMusic/AppsPort).
- Aset dibaca langsung dari folder dekompilasi (tanpa salin ke bundle Qt).
- Lookup default: `SONY_MUSIC_RES_DIR` (default CMake: `../SonyMusic/res`).
- Manifest (nama logical -> path res): `manifest()` / `manifestJson()`.
- Kategori: `navigation/`, `playback_controls/`, `library/`, `landing/`, `widget/`, `branding/`.

## Peta pakai

- Navigation (toolbar/menu/search/drawer): `src/ui/shell/MainWindow.cpp`
- Library (ikon list/grid/menu/empty/header): `src/ui/library/LibraryView.cpp`, `LibraryPager.cpp`, `FoldersView.cpp`
- Landing/Home: `src/ui/landing/LandingPageView.cpp`
- Full Player: `src/ui/player/PlayerView.cpp`
- Miniplayer: `src/ui/miniplayer/MiniPlayer.cpp`
- Branding icon app: `src/ui/shell/MainWindow.cpp` (window icon), `desktop/com.sonyericsson.music.desktop`, `desktop/CMakeLists.txt` (install hicolor).

Catatan: lookup aset memilih varian drawable/drawable-xxhdpi/mipmap-* yang ada (quantized ke bucket density). Status "NOT FOUND" berasal dari `manifestJson()`.
