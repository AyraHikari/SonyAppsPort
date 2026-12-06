# BAG-03-Search - Feature Comparison Table

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

This table compares APK reference/code vs Qt desktop implementation for this part.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Search UI and query handling | res/layout/search.xml | [src/ui/search/SearchView.cpp](../../src/ui/search/SearchView.cpp) | Search view implemented in Qt; toolbar-hosted search behavior adapted by shell. | Adapted |
| Search toolbar expand/collapse host | [res/menu/options_base_menu.xml](../../../SonyMusic/res/menu/options_base_menu.xml) | [src/ui/shell/SearchToolbarHost.cpp](../../src/ui/shell/SearchToolbarHost.cpp) | Collapse/expand action-view behavior adapted for QWidget toolbar. | Adapted |

## Notes
- Status legend: `PASS` = matches/reference aligned, `Implemented` = exists in desktop, `Adapted` = implemented with desktop-specific adaptation, `Mismatch` = known mismatch, `Not` = not implemented.
- APK links point to decompiled/source files in this repo when available.
- This document is additive and does not change the frozen diagrams.
