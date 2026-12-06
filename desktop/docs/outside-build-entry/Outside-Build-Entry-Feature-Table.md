# Outside-Build-Entry - Feature Comparison Table

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

This table compares APK reference/code vs Qt desktop implementation for this part.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| App entry point / Qt bootstrap | [AndroidManifest.xml](../../../SonyMusic/AndroidManifest.xml) | [src/main.cpp](../../src/main.cpp) | Qt application bootstrap, icon/theme/single-instance setup. | Adapted |
| Build wiring to AppsPort source | [apktool.yml](../../../SonyMusic/apktool.yml) | [CMakeLists.txt](../../CMakeLists.txt) | CMake defines SONY_MUSIC_RES_DIR to ../SonyMusic/res and builds desktop target. | Implemented |
| Desktop file/app id | [AndroidManifest.xml](../../../SonyMusic/AndroidManifest.xml) | [com.sonyericsson.music.desktop](../../com.sonyericsson.music.desktop) | Linux desktop entry for app id/icon integration. | Adapted |

## Notes
- Status legend: `PASS` = matches/reference aligned, `Implemented` = exists in desktop, `Adapted` = implemented with desktop-specific adaptation, `Mismatch` = known mismatch, `Not` = not implemented.
- APK links point to decompiled/source files in this repo when available.
- This document is additive and does not change the frozen diagrams.
