# BAG 02 - Library

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menampilkan konten library musik (tab/kategori, list/grid, folder) dan interaksi pilih track.

## File utama
- `src/ui/library/LibraryView.cpp/.h`
- `src/ui/library/LibraryPager.cpp/.h`
- `src/ui/library/FoldersView.cpp/.h`

## Wiring
- `MainWindow` membuat `LibraryPager`/view dan menghubungkannya ke model library.
- `LibraryPager` memakai `LibraryCategoryModel`/`LibraryModel` untuk data.
- Aksi toolbar library (sort/manage/save/dll) dikontrol oleh `LibraryToolbarActionsController` (BAG-06).
- Aktivasi track diteruskan ke `PlaybackController` (BAG-09).

## Diagram garis besar
```mermaid
flowchart LR
    A[MainWindow / BAG-06] --> B[LibraryPager]
    B --> C[LibraryView]
    B --> D[FoldersView]
    B <--> E[LibraryCategoryModel / LibraryModel]
    C --> F[AssetManager]
    D --> F
    C -->|track/folder activated| G[Playback / Navigation]
```

## Dokumen terkait
- [Feature Comparison Table](BAG-02-Library-Feature-Table.md)
