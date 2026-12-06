# BAG 06 - Shell

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menjadi kerangka utama aplikasi: window, toolbar, drawer, navigasi halaman, dan koordinasi UI.

## File utama
- `src/ui/shell/MainWindow.cpp/.h`
- `src/ui/shell/ToolbarMenuModel.cpp/.h`
- `src/ui/shell/ToolbarScrollController.cpp/.h`
- `src/ui/shell/SearchToolbarHost.cpp/.h`
- `src/ui/shell/LibraryToolbarActionsController.cpp/.h`
- `src/ui/shell/NavigationDrawerController.cpp/.h`
- `src/ui/shell/PlaybackUiCoordinator.cpp/.h`

## Wiring
- `MainWindow` adalah pusat komposisi halaman (Landing/Library/Search/Queue/Player/Folders/Settings).
- Menghubungkan model, playback, toolbar, drawer, dan transisi halaman.
- Memakai `AssetManager` untuk ikon toolbar/app.

## Diagram garis besar
```mermaid
flowchart TD
    A[main.cpp] --> B[MainWindow]
    B --> C[Toolbar + Drawer + Stack Pages]
    B --> D[NavigationDrawerController]
    B --> E[ToolbarScrollController]
    B --> F[SearchToolbarHost]
    B --> G[LibraryToolbarActionsController]
    B --> H[PlaybackUiCoordinator]
    H --> I[Player/Miniplayer]
    C --> J[BAG 1-5,7 + Settings]
```

## Dokumen terkait
- [Feature Comparison Table](BAG-06-Shell-Feature-Table.md)
