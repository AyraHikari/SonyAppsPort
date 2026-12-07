# BAG-03-Search - applyFilter

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk fungsi `SearchView::applyFilter` (prioritas match, sort, cap, urutan grup).

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Prioritas pencocokan hasil Search | [Search.java](../../../SonyMusic/sources/com/sonyericsson/music/search/Search.java) (baris sekitar 64-107), [SearchConstants.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchConstants.java) (priority 4..-1) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L585-L676) | `computePriority()` memetakan VERY_HIGH..NO_MATCH (starts-with, delimiter, contains, token-anywhere) sesuai logika APK. | Implemented |
| Sort prioritas lalu nama, cap 10 per tipe | [SearchQueryResult.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchQueryResult.java) (sort/crop, baris sekitar 84-103) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L677-L688) | Hasil diurutkan `priority desc, title asc` (`stable_sort`) lalu dipotong maksimal 10 per tipe. | Implemented |
| Urutan grup hasil Tracks -> Artists -> Albums | [SearchQueryResult.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchQueryResult.java) (toList order) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L690-L713) | Render hasil mengikuti urutan Tracks, lalu Artists, lalu Albums (label Songs/Artists/Albums). | Implemented |

## Kode diperbaiki (cuplikan)

`desktop/src/ui/search/SearchView.cpp` (`applyFilter`, baris sekitar 585-713):

```cpp
// D-ADR008-BAG3-03: APK Search.java:64-107 (per-type gating + match
// priority), SearchQueryResult.java:84-103 (sort by priority then name,
// crop 10 per type, toList order Tracks->Artists->Albums). Priority values
// from SearchConstants.java:17-23 (VERY_HIGH=4 .. NO_MATCH=-1); delimiters
// from Search.java:12 ("[-\\., ]+").
...
const auto computePriority = [&](const QString &primary, const QString &secondary,
                                 const QString &concat) -> int {
    if (primary.startsWith(needle, Qt::CaseInsensitive)) return 4;      // VERY_HIGH
    if (matchAfterDelimiter(primary, needle)) return 3;                 // HIGH
    if (primary.contains(needle, Qt::CaseInsensitive)) return 1;        // LOW
    if (secondary.startsWith(needle, Qt::CaseInsensitive)) return 2;    // MEDIUM
    if (allTokensAnywhere(concat, needle)) return 2;                    // MEDIUM
    if (matchAfterDelimiter(secondary, needle)) return 1;               // LOW
    if (secondary.contains(needle, Qt::CaseInsensitive)) return 0;      // VERY_LOW
    return -1;                                                          // NO_MATCH
};
...
const auto byPriorityThenName = [](const Hit &a, const Hit &b) {
    if (a.priority != b.priority) return a.priority > b.priority;
    return a.title.compare(b.title, Qt::CaseInsensitive) < 0;
};
std::stable_sort(tracks.begin(), tracks.end(), byPriorityThenName);
std::stable_sort(artists.begin(), artists.end(), byPriorityThenName);
std::stable_sort(albums.begin(), albums.end(), byPriorityThenName);
if (tracks.size() > 10) tracks.resize(10);
if (artists.size() > 10) artists.resize(10);
if (albums.size() > 10) albums.resize(10);

// SearchQueryResult.toList() order: Tracks -> Artists -> Albums.
if (!tracks.isEmpty()) { addLabelItem(QStringLiteral("Songs")); /* ... */ }
if (!artists.isEmpty()) { addLabelItem(QStringLiteral("Artists")); /* ... */ }
if (!albums.isEmpty()) { addLabelItem(QStringLiteral("Albums")); /* ... */ }
```

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
