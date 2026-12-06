# BAG-06-Shell - Feature Comparison Table

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

This table compares APK reference/code vs Qt desktop implementation for this part.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Main window/app shell | [AndroidManifest.xml](../../../SonyMusic/AndroidManifest.xml) | [src/ui/shell/MainWindow.cpp](../../src/ui/shell/MainWindow.cpp) | Main window composes pages, toolbar, drawer, and navigation; desktop lifecycle differs from Android Activity. | Adapted |
| Toolbar/menu model | [res/menu/options_base_menu.xml](../../../SonyMusic/res/menu/options_base_menu.xml) | [src/ui/shell/ToolbarMenuModel.cpp](../../src/ui/shell/ToolbarMenuModel.cpp) | Menu state/visibility modeled in Qt according to page/context. | Adapted |
| Toolbar scroll/color behavior | [smali/com/sonyericsson/music/ToolbarControl.smali](../../../SonyMusic/smali/com/sonyericsson/music/ToolbarControl.smali) | [src/ui/shell/ToolbarScrollController.cpp](../../src/ui/shell/ToolbarScrollController.cpp) | Scroll-driven toolbar transparency/title behavior adapted. | Adapted |
| Navigation drawer/controller | [res/layout/music.xml](../../../SonyMusic/res/layout/music.xml) | [src/ui/shell/NavigationDrawerController.cpp](../../src/ui/shell/NavigationDrawerController.cpp) | Drawer navigation implemented for desktop shell. | Adapted |
| Playback UI coordinator | [smali/com/sonyericsson/music/](../../../SonyMusic/smali/com/sonyericsson/music) | [src/ui/shell/PlaybackUiCoordinator.cpp](../../src/ui/shell/PlaybackUiCoordinator.cpp) | Coordinates playback state to player/miniplayer UI components. | Implemented |

## Notes
- Status legend: `PASS` = matches/reference aligned, `Implemented` = exists in desktop, `Adapted` = implemented with desktop-specific adaptation, `Mismatch` = known mismatch, `Not` = not implemented.
- APK links point to decompiled/source files in this repo when available.
- This document is additive and does not change the frozen diagrams.
