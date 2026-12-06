# Outside BAG - UI Settings

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menampilkan menu Settings (parity arah APK + adaptasi desktop).

## File utama
- `src/ui/settings/SettingsView.cpp/.h`
- `src/ui/settings/SettingsView_Internal.h`
- `src/ui/settings/SettingsView_Category*.cpp`

## Wiring
- Dipasang oleh `MainWindow` sebagai halaman Settings.
- Struktur kategori mengikuti `SonyMusic/res/xml/settings_preferences.xml` (APK AppsPort).
- Menyimpan preferensi via `QSettings`.
- Kategori Audacious backend adalah adaptasi desktop (dipertahankan sampai Gapless playback).

## Diagram garis besar
```mermaid
flowchart TD
    A[MainWindow / BAG-06] --> B[SettingsView]
    B --> C[Category builders
Music Quality/General/Customize/.../About/Beta/Audacious]
    C --> D[QSettings / actions]
    B --> E[APK reference
settings_preferences.xml]
```

## Dokumen terkait
- [Feature Comparison Table](Outside-UI-Settings-Feature-Table.md)
