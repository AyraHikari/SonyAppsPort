# BAG-04-Queue - Feature Comparison Table

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

This table compares APK reference/code vs Qt desktop implementation for this part.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Play queue screen | res/layout/playqueue.xml | [src/ui/queue/QueueView.cpp](../../src/ui/queue/QueueView.cpp) | Queue screen exists as Qt view; playback queue semantics depend on PlaybackController. | Implemented |
| Play queue toolbar title/action | [res/menu/player_options.xml](../../../SonyMusic/res/menu/player_options.xml) | [src/ui/shell/LibraryToolbarActionsController.cpp](../../src/ui/shell/LibraryToolbarActionsController.cpp) | Queue title/action visibility handled in shell toolbar controller. | Adapted |

## Notes
- Status legend: `PASS` = matches/reference aligned, `Implemented` = exists in desktop, `Adapted` = implemented with desktop-specific adaptation, `Mismatch` = known mismatch, `Not` = not implemented.
- APK links point to decompiled/source files in this repo when available.
- This document is additive and does not change the frozen diagrams.
