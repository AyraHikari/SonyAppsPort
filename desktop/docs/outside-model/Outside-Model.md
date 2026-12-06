# Outside BAG - Model

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menyediakan model data library untuk UI.

## Audit ringkas (kode QT)

- **Class utama:** `LibraryModel` (`QAbstractListModel`), `LibraryCategoryModel` (`QAbstractListModel`).
- **LibraryModel:** scan direktori musik, simpan tracks/playlists, persist/load playlist, emit `scanFinished/tracksReset/playlistsChanged`.
- **LibraryCategoryModel:** mapping kategori (playlists/artists/albums/songs/genres), sort/filter/detail selection, rebuild dari source model.
- **Wiring:** dipakai oleh BAG-02 Library, BAG-03 Search, shell, dan playback.

## File utama
- `src/model/library/LibraryModel.cpp/.h`
- `src/model/library/LibraryCategoryModel.cpp/.h`

## Diagram garis besar
```mermaid
flowchart TD
    FS[Local music files / Music folder] --> LM[LibraryModel]
    LM -->|scanFinished / tracksReset| LCM[LibraryCategoryModel]
    LCM --> LIB[LibraryPager / LibraryView]
    LM --> SEARCH[SearchView]
    LM --> PBC[PlaybackController]
    LIB --> UI[User actions]
```

## Dokumen terkait
- [Feature Comparison Table](Outside-Model-Feature-Table.md)
