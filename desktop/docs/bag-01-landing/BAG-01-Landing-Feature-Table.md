# BAG-01-Landing - Feature Comparison Table

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

This table compares APK reference/code vs Qt desktop implementation for this part.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Landing page container | res/layout/landing_page.xml | [src/ui/landing/LandingPageView.cpp](../../src/ui/landing/LandingPageView.cpp) | Landing page UI is ported as a Qt widget; visuals/assets resolved via AssetManager. | Adapted |
| Landing scroll signal for toolbar effect | [smali/com/sonyericsson/music/landingpage/LandingPageFragment.smali](../../../SonyMusic/smali/com/sonyericsson/music/landingpage/LandingPageFragment.smali) | [src/ui/landing/LandingPageView.cpp](../../src/ui/landing/LandingPageView.cpp) | Scroll events are exposed to shell for toolbar color/title behavior. | Adapted |

## Notes
- Status legend: `PASS` = matches/reference aligned, `Implemented` = exists in desktop, `Adapted` = implemented with desktop-specific adaptation, `Mismatch` = known mismatch, `Not` = not implemented.
- APK links point to decompiled/source files in this repo when available.
- This document is additive and does not change the frozen diagrams.
