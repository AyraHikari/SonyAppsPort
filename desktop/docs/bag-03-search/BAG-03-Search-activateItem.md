# BAG-03-Search - activateItem

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

Tabel ini mencatat **hanya kode yang diperbaiki** untuk aktivasi item hasil Search (single-click mouse).

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Aktivasi hasil search dengan single click | [SearchFragment.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchFragment.java) (aktivasi item, baris sekitar 480-499) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L395-L414) | `itemClicked` dihubungkan ke `activateItem()` (mouse single click). `itemActivated` tetap dipakai untuk double-click/Enter. Klik di area konteks kanan diabaikan agar tidak bentrok. | Implemented |
| Dedupe aktivasi double-click | [SearchFragment.java](../../../SonyMusic/sources/com/sonyericsson/music/search/SearchFragment.java) | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp#L468-L503) | Guard `m_lastActivateKey` + window 700ms mencegah handler jalan dua kali saat double-click (`itemClicked` x2 + `itemActivated`). | Implemented |

## Kode diperbaiki (cuplikan)

`desktop/src/ui/search/SearchView.cpp` (hookup, baris sekitar 395-414):

```cpp
// D-ADR008-BAG3-06: APK SearchFragment.java:480-499 activates on single tap
// (onSearchItemClicked). QListWidget::itemActivated fires only on
// double-click/Enter, so mouse single clicks use itemClicked with the same
// handler. Clicks in the right-edge context touch area are excluded here:
// their release is consumed by eventFilter (history delete / context menu).
connect(m_results, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
    if (!item) return;
    const QRect rowRect = m_results->visualItemRect(item);
    const QRect touchArea(rowRect.right() - kSmallItemHeight, rowRect.top(),
                          kSmallItemHeight, rowRect.height());
    const QPoint vpPos = m_results->viewport()->mapFromGlobal(QCursor::pos());
    if (touchArea.contains(vpPos)) return;
    activateItem(item);
});
connect(m_results, &QListWidget::itemActivated, this, [this](QListWidgetItem *item) {
    activateItem(item);
});
```

`desktop/src/ui/search/SearchView.cpp` (fungsi `activateItem`, baris sekitar 468-503):

```cpp
void SearchView::activateItem(QListWidgetItem *item)
{
    if (!item) return;
    const int kind = item->data(Qt::UserRole + 10).toInt();
    if (kind == LabelKind) return;
    ...
    // A double-click emits itemClicked (twice) followed by itemActivated; the
    // handler must run once for that gesture (single-click semantics above).
    const QString activateKey = QStringLiteral("%1|%2|%3|%4")
                                    .arg(kind).arg(sourceRow).arg(title, path);
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (activateKey == m_lastActivateKey && nowMs - m_lastActivateMs < 700) return;
    m_lastActivateKey = activateKey;
    m_lastActivateMs = nowMs;
    if (kind == TrackKind) { ... emit trackActivated(row); }
    else if (kind == ArtistKind) { ... emit artistActivated(title); }
    else if (kind == AlbumKind) { ... emit albumActivated(title); }
    ...
}
```

## Catatan
- Status legend: `PASS` = cocok/referensi selaras, `Implemented` = ada di desktop, `Adapted` = adaptasi desktop, `Mismatch` = mismatch diketahui, `Not` = belum ada.
- Tautan kode menunjuk ke kode terbaru di repo ini.
