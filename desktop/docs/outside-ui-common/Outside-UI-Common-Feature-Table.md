# Outside-UI-Common - Feature Comparison Table

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

This table compares APK reference/code vs Qt desktop implementation for this part.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Sony theme/colors/fonts | [res/values/colors.xml](../../../SonyMusic/res/values/colors.xml) | [src/ui/common/SonyTheme.cpp](../../src/ui/common/SonyTheme.cpp) | Theme/color helpers adapted to Qt. | Adapted |
| Generated artwork fallback | [res/drawable/](../../../SonyMusic/res/drawable) | [src/ui/common/GeneratedArtwork.cpp](../../src/ui/common/GeneratedArtwork.cpp) | Fallback artwork generation/handling for desktop UI. | Adapted |
| Play control widgets | [res/drawable/](../../../SonyMusic/res/drawable) | [src/ui/common/PlayControlWidgets.cpp](../../src/ui/common/PlayControlWidgets.cpp) | Reusable playback control widgets. | Adapted |
| Touch gesture filter | N/A (desktop adaptation) | [src/ui/common/TouchGestureFilter.cpp](../../src/ui/common/TouchGestureFilter.cpp) | Desktop input adaptation for touch-like interactions. | Implemented |

## Notes
- Status legend: `PASS` = matches/reference aligned, `Implemented` = exists in desktop, `Adapted` = implemented with desktop-specific adaptation, `Mismatch` = known mismatch, `Not` = not implemented.
- APK links point to decompiled/source files in this repo when available.
- This document is additive and does not change the frozen diagrams.
