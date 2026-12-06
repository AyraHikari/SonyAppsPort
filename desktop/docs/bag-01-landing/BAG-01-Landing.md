# BAG 01 - Landing

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Menampilkan halaman awal (Home/Landing) aplikasi desktop.

## File utama
- `src/ui/landing/LandingPageView.cpp`
- `src/ui/landing/LandingPageView.h`

## Wiring
- Dipasang oleh `MainWindow` sebagai halaman Home di stack utama.
- Scroll landing dipakai oleh shell untuk efek toolbar (`ToolbarScrollController`).
- Aset visual diambil lewat `AssetManager` (resource APK SonyMusic/res).

## Diagram garis besar
```mermaid
flowchart TD
    A[MainWindow / BAG-06 Shell] --> B[LandingPageView]
    B --> C[AssetManager
ambil drawable/icon]
    B --> D[Signal scroll
landingPageScrolled]
    D --> E[ToolbarScrollController
update warna/title/overlay]
    C --> F[SonyMusic/res
(sumber AppsPort)]
```

## Dokumen terkait
- [Feature Comparison Table](BAG-01-Landing-Feature-Table.md)
