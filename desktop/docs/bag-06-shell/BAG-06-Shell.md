# BAG 06 - Shell

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menjadi kerangka utama aplikasi: window, toolbar, drawer, navigasi halaman, dan koordinasi UI.

## Audit ringkas (kode QT)

- **Class utama:** `MainWindow` (QMainWindow) + controller pendukung.
- **MainWindow:** komposisi halaman (Landing/Library/Search/Queue/Player/Folders/Settings), navigasi stack, toolbar, drawer, close/key handling.
- **NavigationDrawerController:** kontrol drawer lock/open/close sesuai state halaman (mis. manage mode playlist).
- **ToolbarScrollController:** sinkron warna/alpha/animasi toolbar-statusbar terhadap scroll landing.
- **SearchToolbarHost:** expand/collapse search input di toolbar.
- **LibraryToolbarActionsController:** visibilitas/aksi toolbar untuk library/queue/folders/manage mode.
- **PlaybackUiCoordinator:** menghubungkan `PlaybackController` dengan PlayerView, MiniPlayer, QueueView, LandingPageView.
- **Wiring eksternal:** menerima model/library/playback; memakai AssetManager/icon; menjadi pusat integrasi BAG 1-7, 8-9.

## File utama
- `src/ui/shell/MainWindow.cpp/.h`
- `src/ui/shell/NavigationDrawerController.cpp/.h`
- `src/ui/shell/ToolbarScrollController.cpp/.h`
- `src/ui/shell/SearchToolbarHost.cpp/.h`
- `src/ui/shell/LibraryToolbarActionsController.cpp/.h`
- `src/ui/shell/PlaybackUiCoordinator.cpp/.h`
- `src/ui/shell/ToolbarMenuModel.cpp/.h`

## Diagram garis besar
```mermaid
flowchart TD
    MAIN[src/main.cpp] --> MW[MainWindow]
    MW --> NAV[NavigationDrawerController]
    MW --> TSC[ToolbarScrollController]
    MW --> STH[SearchToolbarHost]
    MW --> LTA[LibraryToolbarActionsController]
    MW --> PUC[PlaybackUiCoordinator]

    MW --> PAGES[Pages<br/>Landing / Library / Search / Queue / Player / Miniplayer / Settings]
    PUC --> PV[PlayerView]
    PUC --> MP[MiniPlayer]
    PUC --> QV[QueueView]
    PUC --> LP[LandingPageView]

    MW --> AM[AssetManager]
    MW --> LM[LibraryModel]
    MW --> PBC[PlaybackController]
```

## Dokumen terkait
- [Feature Comparison Table](BAG-06-Shell-Feature-Table.md)
