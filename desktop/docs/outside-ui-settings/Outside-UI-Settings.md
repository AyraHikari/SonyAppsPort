# Outside BAG - UI Settings

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menampilkan menu Settings (parity arah APK + adaptasi desktop).

## Audit ringkas (kode QT)

- **Class utama:** `SettingsView` + builder kategori per file.
- **Kategori APK (urutan):** Music quality, General, Customize, Music information, Service settings, About, Beta.
- **Adaptasi desktop:** kategori `Audacious backend` dipertahankan sampai `Gapless playback`; mini MPRIS player di Settings dihapus.
- **Wiring:** dipasang oleh `MainWindow`; menyimpan preferensi via `QSettings`; beberapa aksi terhubung ke backend (mis. rescan, ClearAudio+/audtool bila tersedia).
- **Sumber acuan:** `SonyMusic/res/xml/settings_preferences.xml`.

## File utama
- `src/ui/settings/SettingsView.cpp/.h`
- `src/ui/settings/SettingsView_Internal.h`
- `src/ui/settings/SettingsView_Category*.cpp`

## Diagram garis besar
```mermaid
flowchart TD
    MW[MainWindow / BAG-06] --> SV[SettingsView]
    APK[SonyMusic/res/xml/settings_preferences.xml] --> SV
    SV --> CAT[Category builders<br/>Music quality / General / Customize / Music info / Service / About / Beta / Audacious]
    CAT --> QS[QSettings / app actions]
    CAT --> AUD[Audacious backend actions<br/>rescan / backend settings]
```

## Dokumen terkait
- [Feature Comparison Table](Outside-UI-Settings-Feature-Table.md)
