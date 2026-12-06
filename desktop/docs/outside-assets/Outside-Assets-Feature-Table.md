# Outside-Assets - Feature Comparison Table

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

This table compares APK reference/code vs Qt desktop implementation for this part.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| APK resource resolver/renderer | [res/](../../../SonyMusic/res) | [src/assets/AssetManager.cpp](../../src/assets/AssetManager.cpp) | Resolves and renders APK resources from SONY_MUSIC_RES_DIR; behavior kept compatible. | Adapted |

## Notes
- Status legend: `PASS` = matches/reference aligned, `Implemented` = exists in desktop, `Adapted` = implemented with desktop-specific adaptation, `Mismatch` = known mismatch, `Not` = not implemented.
- APK links point to decompiled/source files in this repo when available.
- This document is additive and does not change the frozen diagrams.
