# Outside-Model - Feature Comparison Table

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

This table compares APK reference/code vs Qt desktop implementation for this part.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Library data model | [smali/com/sonyericsson/music/library/](../../../SonyMusic/smali/com/sonyericsson/music/library) | [src/model/library/LibraryModel.cpp](../../src/model/library/LibraryModel.cpp) | Local library scan/model for desktop. | Implemented |
| Library category model | [smali/com/sonyericsson/music/library/](../../../SonyMusic/smali/com/sonyericsson/music/library) | [src/model/library/LibraryCategoryModel.cpp](../../src/model/library/LibraryCategoryModel.cpp) | Category/tab model for library pager/views. | Implemented |

## Notes
- Status legend: `PASS` = matches/reference aligned, `Implemented` = exists in desktop, `Adapted` = implemented with desktop-specific adaptation, `Mismatch` = known mismatch, `Not` = not implemented.
- APK links point to decompiled/source files in this repo when available.
- This document is additive and does not change the frozen diagrams.
