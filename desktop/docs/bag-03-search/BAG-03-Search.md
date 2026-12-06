# BAG 03 - Search

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menyediakan UI pencarian lagu/konten di library.

## Audit ringkas (kode QT)

- **Class utama:** `SearchView` (`QWidget`).
- **Input/model:** `setModel(LibraryModel*)` untuk sumber data pencarian.
- **Perilaku utama:** filter query (`applyFilter`), mode input di-host di toolbar (`setInputHostedInToolbar`), simpan/restore query saat collapse/expand toolbar.
- **Sinyal keluar:** `trackActivated`, `artistActivated`, `albumActivated`, `contextMenuRequested`.
- **Wiring eksternal:** dipasang oleh `MainWindow`; perilaku expand/collapse search di toolbar diatur oleh `SearchToolbarHost` (BAG-06).

## File utama
- `src/ui/search/SearchView.cpp`
- `src/ui/search/SearchView.h`

## Diagram garis besar
```mermaid
flowchart TD
    MW[MainWindow / BAG-06 Shell] --> SV[SearchView]
    STH[SearchToolbarHost] --> SV
    LM[LibraryModel] --> SV

    SV --> IN[Query input / filter]
    SV --> RESL[Result list<br/>track / artist / album]

    SV -->|trackActivated| MW
    SV -->|artistActivated / albumActivated| MW
    SV -->|contextMenuRequested| MW
```

## Dokumen terkait
- [Feature Comparison Table](BAG-03-Search-Feature-Table.md)
