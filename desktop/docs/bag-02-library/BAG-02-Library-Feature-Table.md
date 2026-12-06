# BAG-02-Library - Feature Comparison Table

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

This table compares APK reference/code vs Qt desktop implementation for this part.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| My Library pager/tabs | res/layout/frag_my_library.xml | [src/ui/library/LibraryPager.cpp](../../src/ui/library/LibraryPager.cpp) | Library pager/tabs implemented in Qt; tab/page wiring handled by shell. | Adapted |
| Library list/grid content | [res/layout/](../../../SonyMusic/res/layout)<br>smali library fragments | [src/ui/library/LibraryView.cpp](../../src/ui/library/LibraryView.cpp) | Library view renders categories/content using local model; not 1:1 Android fragment lifecycle. | Adapted |
| Folders view / folder detail | smali/com/sonyericsson/music/folders/ | [src/ui/library/FoldersView.cpp](../../src/ui/library/FoldersView.cpp) | Folder navigation and detail title integration implemented in desktop shell/library views. | Implemented |

## Notes
- Status legend: `PASS` = matches/reference aligned, `Implemented` = exists in desktop, `Adapted` = implemented with desktop-specific adaptation, `Mismatch` = known mismatch, `Not` = not implemented.
- APK links point to decompiled/source files in this repo when available.
- This document is additive and does not change the frozen diagrams.
