# BAG-02-Library - updateHeaderDetails

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk fungsi `LibraryView::updateHeaderDetails` (detail header Artist/Album).

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Subtitle detail Artist dipisah (album count + track count) | [ArtistFragment.java](../../../SonyMusic/sources/com/sonyericsson/music/library/ArtistFragment.java) (count album/lagu, baris sekitar 213-214, 406-434) | [src/ui/library/LibraryView.cpp](../../src/ui/library/LibraryView.cpp#L1154-L1197) | `updateHeaderDetails()` sekarang mengisi `subtitle1` = jumlah album dan `subtitle2` = jumlah lagu; `subtitle2` disembunyikan bila 0. Sebelumnya track count dipakai sebagai subtitle utama. | Implemented |
| Subtitle detail Album (artist + track count) | [AlbumFragment.java](../../../SonyMusic/sources/com/sonyericsson/music/library/AlbumFragment.java) (title/subtitle1/subtitle2, baris sekitar 549-572) | [src/ui/library/LibraryView.cpp](../../src/ui/library/LibraryView.cpp#L1208-L1241) | `subtitle1` = nama artis (fallback `Unknown artist` untuk kosong/`<unknown>`), `subtitle2` = jumlah lagu. | Implemented |
| Reset subtitle2 saat pindah konteks | [ArtistFragment.java](../../../SonyMusic/sources/com/sonyericsson/music/library/ArtistFragment.java) | [src/ui/library/LibraryView.cpp](../../src/ui/library/LibraryView.cpp#L1157-L1164) | `subtitle2` selalu di-clear/hide lebih dulu agar tidak stale saat pindah detail/halaman. | Implemented |

## Kode diperbaiki (cuplikan)

`desktop/src/ui/library/LibraryView.cpp` (fungsi `updateHeaderDetails`, baris sekitar 1154-1241):

```cpp
void LibraryView::updateHeaderDetails()
{
    const int count = m_model ? m_model->rowCount() : 0;
    // APK: @id/subtitle2 diisi AlbumFragment (jumlah lagu) dan ArtistFragment
    // (jumlah lagu; ArtistFragment.java:214,425-434). Sembunyikan lebih dulu agar
    // tidak ada teks stale saat pindah detail/halaman; cabang Albums/Artists
    // akan menampilkannya kembali bila relevan.
    if (m_subtitle2) {
        m_subtitle2->clear();
        m_subtitle2->setVisible(false);
    }
    if (m_inDetail && m_pageKind == LibraryCategoryModel::Artists) {
        auto *cat = qobject_cast<LibraryCategoryModel *>(m_model);
        if (cat && !cat->artistDetailShowsTracks()) {
            // APK ArtistFragment.java:213-214,406-411,425-434: subtitle1 = jumlah album
            // (@string/artistview_album_count / artistview_one_album, strings.xml:50-51),
            // subtitle2 = jumlah lagu (@string/music_library_nbr_of_tracks_txt,
            // strings.xml:604), gone bila 0.
            const int albums = cat->detailAlbumCount();
            const int tracks = cat->detailTrackCount();
            const QString albumsText = (albums == 1) ? QStringLiteral("1 album")
                                                     : QStringLiteral("%1 albums").arg(albums);
            const QString tracksText = (tracks == 1) ? QStringLiteral("1 song")
                                                     : QStringLiteral("%1 songs").arg(tracks);
            if (m_subtitle) {
                m_subtitle->setText(albumsText);
                m_subtitle->setVisible(true);
            }
            if (m_subtitle2 && tracks > 0) {
                m_subtitle2->setText(tracksText);
                m_subtitle2->setVisible(true);
            }
            ...
        }
    } else if (m_inDetail && m_pageKind == LibraryCategoryModel::Albums) {
        // APK AlbumFragment.java:549-567: title album, subtitle1 artist, subtitle2 track count.
        ...
        const QString artistText = (artistName.isEmpty() || artistName == QStringLiteral("<unknown>"))
                                       ? QStringLiteral("Unknown artist")
                                       : artistName;
        ...
        if (m_subtitle) { m_subtitle->setText(artistText); m_subtitle->setVisible(true); }
        if (m_subtitle2) { m_subtitle2->setText(tracksText); m_subtitle2->setVisible(true); }
    }
}
```

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
