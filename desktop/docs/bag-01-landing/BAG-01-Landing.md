# BAG 01 - Landing

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menampilkan halaman awal (Home/Landing) aplikasi desktop.

## Audit ringkas (kode QT)

- **Class utama:** `LandingPageView` (`QWidget`).
- **Input/model:** `setModel(LibraryModel*)` untuk data konten landing; `setNowPlaying()` / `setCurrentTrack()` untuk sinkronisasi status playback.
- **UI/behavior utama:**
  - Hero/header artis + efek scroll/alpha/zoom (`handleLandingScroll`, `updateAlpha`, `stepHeroZoom`, `updateHeroLayout`).
  - Kategori/daftar konten landing (`rebuildCategories`) dan recently played (save/restore).
  - Quick Play FAB (posisi/update/scroll behavior).
  - Card action handling (`handleCardAction`).
- **Sinyal keluar (ke shell/playback/UI lain):**
  - `quickPlayRequested()`
  - `openPlayQueueRequested()`
  - `itemActivated(int sourceRow)`
  - `landingPageScrolled(int dy, int scrollY)`
  - `landingScrollIdle(int scrollY)`
  - `artistHeaderClicked(QString)`
- **Wiring eksternal:** dipasang oleh `MainWindow` (BAG-06), scroll diteruskan ke `ToolbarScrollController`, aset visual via `AssetManager` dari `SonyMusic/res`.

## File utama
- `src/ui/landing/LandingPageView.cpp`
- `src/ui/landing/LandingPageView.h`

## Diagram garis besar
```mermaid
flowchart TD
    MW[MainWindow / BAG-06 Shell] --> LP[LandingPageView<br/>BAG-01 Landing]
    LM[LibraryModel] --> LP
    PC[Playback state<br/>now playing / current track] --> LP

    LP --> HERO[Hero header + artist info<br/>scroll / alpha / zoom]
    LP --> CAT[Categories + recently played]
    LP --> FAB[Quick Play FAB]
    LP --> CARD[Landing cards / actions]

    LP -->|quickPlayRequested / itemActivated| MW
    LP -->|openPlayQueueRequested| MW
    LP -->|landingPageScrolled / landingScrollIdle| TSC[ToolbarScrollController]
    LP -->|artistHeaderClicked| MW

    LP --> AM[AssetManager]
    AM --> RES[SonyMusic/res<br/>AppsPort source]
```

## Dokumen terkait
- [Feature Comparison Table](BAG-01-Landing-Feature-Table.md)
