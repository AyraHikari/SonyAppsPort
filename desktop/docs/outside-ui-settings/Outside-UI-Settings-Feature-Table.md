# Outside-UI-Settings - Feature Comparison Table

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

This table compares APK reference/code vs Qt desktop implementation for this part.

| Nama Fitur | Kode APK | Kode di QT | Keterangan | Status |
|---|---|---|---|---|
| Settings screen structure (categories/items) | [res/xml/settings_preferences.xml](../../../SonyMusic/res/xml/settings_preferences.xml) | [src/ui/settings/SettingsView.cpp](../../src/ui/settings/SettingsView.cpp) | Category/item structure follows APK preferences XML order. | Adapted |
| Music quality category | [res/xml/settings_preferences.xml](../../../SonyMusic/res/xml/settings_preferences.xml) | [src/ui/settings/SettingsView_CategoryMusicQuality.cpp](../../src/ui/settings/SettingsView_CategoryMusicQuality.cpp) | ClearAudio+/Sound enhancements mapped; desktop backend behavior limited. | Adapted |
| General category | [res/xml/settings_preferences.xml](../../../SonyMusic/res/xml/settings_preferences.xml) | [src/ui/settings/SettingsView_CategoryGeneral.cpp](../../src/ui/settings/SettingsView_CategoryGeneral.cpp) | General items mapped from APK; some actions are desktop-limited. | Adapted |
| Customize category | [res/xml/settings_preferences.xml](../../../SonyMusic/res/xml/settings_preferences.xml) | [src/ui/settings/SettingsView_CategoryCustomize.cpp](../../src/ui/settings/SettingsView_CategoryCustomize.cpp) | Customize items mapped from APK. | Adapted |
| Music information category | [res/xml/settings_preferences.xml](../../../SonyMusic/res/xml/settings_preferences.xml) | [src/ui/settings/SettingsView_CategoryMusicInformation.cpp](../../src/ui/settings/SettingsView_CategoryMusicInformation.cpp) | Delete artwork row mapped. | Adapted |
| Service settings category | [res/xml/settings_preferences.xml](../../../SonyMusic/res/xml/settings_preferences.xml) | [src/ui/settings/SettingsView_CategoryServiceSettings.cpp](../../src/ui/settings/SettingsView_CategoryServiceSettings.cpp) | Empty APK category represented. | PASS |
| About category (version/license/accessibility) | [res/xml/settings_preferences.xml](../../../SonyMusic/res/xml/settings_preferences.xml) | [src/ui/settings/SettingsView_CategoryAbout.cpp](../../src/ui/settings/SettingsView_CategoryAbout.cpp) | Version wired to AppsPort source (9.4.10.A.0.22); accessibility row added. | Adapted |
| Beta category | [res/xml/settings_preferences.xml](../../../SonyMusic/res/xml/settings_preferences.xml) | [src/ui/settings/SettingsView_CategoryBeta.cpp](../../src/ui/settings/SettingsView_CategoryBeta.cpp) | Empty APK category represented. | PASS |
| Audacious backend settings (desktop adaptation) | N/A (desktop adaptation) | [src/ui/settings/SettingsView_CategoryAudaciousBackend.cpp](../../src/ui/settings/SettingsView_CategoryAudaciousBackend.cpp) | Desktop-only backend settings kept through Gapless playback; mini MPRIS player removed from Settings. | Implemented |

## Notes
- Status legend: `PASS` = matches/reference aligned, `Implemented` = exists in desktop, `Adapted` = implemented with desktop-specific adaptation, `Mismatch` = known mismatch, `Not` = not implemented.
- APK links point to decompiled/source files in this repo when available.
- This document is additive and does not change the frozen diagrams.
