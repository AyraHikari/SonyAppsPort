# BAG 02 - Library

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menampilkan konten library musik (tab/kategori, list/grid, folder) dan interaksi pilih track.

## Audit ringkas (kode QT)

- **Class utama:** `LibraryPager` (`QStackedWidget`), `LibraryView` (`QWidget`), `FoldersView` (`QWidget`).
- **Model/data:** `LibraryPager`/`LibraryView` memakai `LibraryModel` dan `LibraryCategoryModel`; `FoldersView` memakai `LibraryModel`.
- **LibraryPager (koordinator halaman library):** `setModel()`, `setPage()`, manage playlist (`enter/save/cancel`), grid mode, sort playlist dialog, shuffle all.
- **LibraryView:** dukung grid/list, shuffle header, playlist manage mode, sinkronisasi check playlist.
- **FoldersView:** rebuild daftar folder dari model, buka detail folder, emit aktivasi folder/track.
- **Sinyal penting:** `pageChanged`, `trackActivated`, `manageModeChanged`, `gridModeChanged`, `shuffleAllRequested`, `folderActivated`.
- **Wiring eksternal:** dipasang oleh `MainWindow`; aksi toolbar library dikontrol `LibraryToolbarActionsController`; track/folder action diteruskan ke playback/navigasi.

## File utama
- `src/ui/library/LibraryPager.cpp/.h`
- `src/ui/library/LibraryView.cpp/.h`
- `src/ui/library/FoldersView.cpp/.h`

## Diagram garis besar
```mermaid
flowchart TD
    MW[MainWindow / BAG-06 Shell] --> LP[LibraryPager]
    LP --> LV[LibraryView]
    LP --> FV[FoldersView]
    LTA[LibraryToolbarActionsController] --> LP

    LM[LibraryModel] --> LP
    LCM[LibraryCategoryModel] --> LP
    LM --> FV

    LV -->|trackActivated / shuffleAllRequested| MW
    FV -->|folderActivated / trackActivated| MW
    LP -->|pageChanged / manageModeChanged / gridModeChanged| MW

    LV --> AM[AssetManager]
    FV --> AM
    AM --> RES[SonyMusic/res]
```

## Dokumen terkait
- [Feature Comparison Table](BAG-02-Library-Feature-Table.md)
