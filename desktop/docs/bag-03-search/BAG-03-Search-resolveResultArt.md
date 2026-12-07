# BAG-03-Search - resolveResultArt

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk resolusi artwork item Search.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Rantai art hasil Search (real art -> generated -> default) | [ArtDecoder.java](../../../SonyMusic/sources/com/sonyericsson/music/landingpage/ArtDecoder.java) (baris sekitar 249-255), [SearchAdapter.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchAdapter.java) (baris sekitar 200-232) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L543-L576) | `resolveResultArt()` memakai art asli dari model (`ArtPathRole`) bila ada, lalu fallback `GeneratedArtwork::generate(titleText, 256)`, lalu default artist/album icon. Artist row tanpa real-art source langsung ke generated/default artist. | Implemented |
| Pemakaian art per item di hasil Search | [SearchAdapter.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchAdapter.java) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L690-L713) | Item Track/Artist/Album memanggil `resolveResultArt()` saat dibangun dari hasil `applyFilter()`. | Implemented |

## Kode diperbaiki (cuplikan)

`desktop/src/ui/search/SearchView.cpp` (`resolveResultArt`, baris sekitar 543-576):

```cpp
QPixmap SearchView::resolveResultArt(ResultKind kind, int sourceRow,
                                     const QString &titleText, const QString &path) const
{
    // D-ADR008-BAG3-04: APK search art chain (ArtDecoder.java:249-255 +
    // SearchAdapter.java:200-232) is real art -> generated artwork seeded by the
    // displayed title text -> default icon. Artist rows have no real-art source
    // on desktop, so they go straight to generated -> default artist icon.
    int row = sourceRow;
    if (row < 0 && m_model) {
        if (kind == TrackKind && !path.isEmpty()) {
            row = findTrackRowByPath(path);
        } else if (kind == AlbumKind) {
            for (int i = 0; i < m_model->rowCount(); ++i) {
                if (m_model->data(m_model->index(i, 0), LibraryModel::AlbumRole).toString() == titleText) {
                    row = i;
                    break;
                }
            }
        }
    }
    QPixmap art;
    if (kind != ArtistKind && row >= 0 && m_model) {
        const QString artPath = m_model->data(m_model->index(row, 0), LibraryModel::ArtPathRole).toString();
        if (!artPath.isEmpty()) art = QPixmap(artPath);
    }
    if (art.isNull()) art = GeneratedArtwork::generate(titleText, 256);
    if (art.isNull()) {
        art = AssetManager::pixmap(kind == ArtistKind
                                       ? QStringLiteral("music_list_default_artist.png")
                                       : QStringLiteral("music_list_default_album.png"));
    }
    return art;
}
```

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
