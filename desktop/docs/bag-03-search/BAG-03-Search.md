# BAG 03 - Search

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menyediakan UI pencarian lagu/konten di library.

## File utama
- `src/ui/search/SearchView.cpp`
- `src/ui/search/SearchView.h`

## Wiring
- Dipasang oleh `MainWindow` sebagai halaman Search.
- Mode toolbar search (expand/collapse, host input di toolbar) diatur `SearchToolbarHost` (BAG-06).
- Hasil pencarian memakai data model library (luar BAG model).

## Diagram garis besar
```mermaid
flowchart LR
    A[MainWindow / BAG-06] --> B[SearchView]
    B --> C[Search input + hasil]
    C --> D[LibraryModel / data]
    A --> E[SearchToolbarHost]
    E --> B
```

## Dokumen terkait
- [Feature Comparison Table](BAG-03-Search-Feature-Table.md)
