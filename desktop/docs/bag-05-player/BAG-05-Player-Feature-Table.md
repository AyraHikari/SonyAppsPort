# BAG-05-Player - Feature Comparison Table

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

This table compares APK reference/code vs Qt desktop implementation for this part.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Full player view | res/layout/frag_player.xml | [src/ui/player/PlayerView.cpp](../../src/ui/player/PlayerView.cpp) | Full player UI ported to Qt widgets with custom layout/controls. | Adapted |
| Artwork pager/swipe area | res/layout/player_art_pager.xml | [src/ui/player/ArtPagerView.cpp](../../src/ui/player/ArtPagerView.cpp) | Art pager/swipe behavior implemented as desktop adaptation. | Adapted |
| Back plate / visual background | [res/drawable/](../../../SonyMusic/res/drawable) | [src/ui/player/BackPlateView.cpp](../../src/ui/player/BackPlateView.cpp) | Background/plate rendering uses APK assets via AssetManager. | Adapted |

## Notes
- Status legend: `PASS` = matches/reference aligned, `Implemented` = exists in desktop, `Adapted` = implemented with desktop-specific adaptation, `Mismatch` = known mismatch, `Not` = not implemented.
- APK links point to decompiled/source files in this repo when available.
- This document is additive and does not change the frozen diagrams.
