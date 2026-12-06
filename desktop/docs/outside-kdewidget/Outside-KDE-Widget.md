# Outside BAG - KDE Widget

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Skeleton/draft untuk KDE Plasma widget (adaptasi desktop). Bukan parity APK, bukan build utama.

## Audit ringkas (kode QT)

- **Status:** draft/skeleton (`metadata.json` + `main.qml` + plan doc), belum di-wire ke build CMake utama.
- **Arah integrasi:** menampilkan state player via MPRIS/DBus.
- **Batasan:** bukan implementasi Android AppWidget/RemoteViews; butuh mapping/adaptasi aset dan perilaku.
- **Sumber acuan APK:** `musicwidgetinfo.xml`, `musicwidget.xml`, audit widget/notification.

## File utama
- `src/kdewidget/metadata.json`
- `src/kdewidget/contents/ui/main.qml`
- `src/kdewidget/KDE_WIDGET_PLAN.md`

## Diagram garis besar
```mermaid
flowchart TD
    APP[Sony Music Desktop app] --> MPRIS[MPRIS / DBus state]
    MPRIS --> PLASMOID[KDE Plasma widget skeleton<br/>main.qml + metadata.json]
    APK[APK widget resources / layout<br/>reference only] -. mapping/adaptation .-> PLASMOID
```

## Dokumen terkait
- [Feature Comparison Table](Outside-KDE-Widget-Feature-Table.md)
