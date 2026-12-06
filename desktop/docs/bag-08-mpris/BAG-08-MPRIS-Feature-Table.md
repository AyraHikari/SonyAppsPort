# BAG-08-MPRIS - Feature Comparison Table

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

This table compares APK reference/code vs Qt desktop implementation for this part.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| MPRIS controller (desktop adaptation) | N/A (desktop adaptation, no APK MPRIS) | [src/backend/mpris/MprisController.cpp](../../src/backend/mpris/MprisController.cpp) | MPRIS/DBus integration for desktop media controls. | Implemented |
| MPRIS widget UI | N/A (desktop adaptation, no APK MPRIS UI) | [src/ui/mpris/MprisWidget.cpp](../../src/ui/mpris/MprisWidget.cpp) | Optional desktop widget UI for MPRIS; currently not shown in Settings. | Implemented |

## Notes
- Status legend: `PASS` = matches/reference aligned, `Implemented` = exists in desktop, `Adapted` = implemented with desktop-specific adaptation, `Mismatch` = known mismatch, `Not` = not implemented.
- APK links point to decompiled/source files in this repo when available.
- This document is additive and does not change the frozen diagrams.
