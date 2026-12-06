# Outside BAG - Model

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menyediakan model data library untuk UI.

## File utama
- `src/model/library/LibraryModel.cpp/.h`
- `src/model/library/LibraryCategoryModel.cpp/.h`

## Wiring
- `LibraryModel` memuat/scan data lagu.
- `LibraryCategoryModel` menyajikan kategori library untuk pager/view.
- Dipakai oleh BAG-02 Library, BAG-03 Search, dan shell.

## Diagram garis besar
```mermaid
flowchart LR
    A[Music folder / scan] --> B[LibraryModel]
    B --> C[LibraryCategoryModel]
    C --> D[LibraryPager/LibraryView]
    B --> E[SearchView]
    D --> F[Playback actions]
```

## Dokumen terkait
- [Feature Comparison Table](Outside-Model-Feature-Table.md)
