# Outside-KDE-Widget - Feature Comparison Table

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

This table compares APK reference/code vs Qt desktop implementation for this part.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| KDE Plasma widget skeleton | [res/xml/musicwidgetinfo.xml](../../../SonyMusic/res/xml/musicwidgetinfo.xml) | [src/kdewidget/metadata.json](../../src/kdewidget/metadata.json) | Desktop adaptation draft/skeleton only; not build-verified. | Not |
| KDE widget QML placeholder | [res/layout/musicwidget.xml](../../../SonyMusic/res/layout/musicwidget.xml) | [src/kdewidget/contents/ui/main.qml](../../src/kdewidget/contents/ui/main.qml) | Placeholder QML; no full APK widget parity. | Not |

## Notes
- Status legend: `PASS` = matches/reference aligned, `Implemented` = exists in desktop, `Adapted` = implemented with desktop-specific adaptation, `Mismatch` = known mismatch, `Not` = not implemented.
- APK links point to decompiled/source files in this repo when available.
- This document is additive and does not change the frozen diagrams.
