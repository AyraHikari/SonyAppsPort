# Outside BAG - KDE Widget

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Skeleton/draft untuk KDE Plasma widget (adaptasi desktop). Bukan parity APK, bukan build utama.

## File utama
- `src/kdewidget/metadata.json`
- `src/kdewidget/contents/ui/main.qml`
- `src/kdewidget/KDE_WIDGET_PLAN.md`

## Wiring
- Direncanakan memakai state MPRIS dari app desktop.
- Tidak masuk target build CMake utama saat ini.
- Aset/widget mapping mengacu ke audit APK widget/notification.

## Diagram garis besar
```mermaid
flowchart LR
    A[Sony Music Desktop
MPRIS/DBus] --> B[KDE Plasma Plasmoid
(main.qml)]
    B --> C[Tampilkan metadata/playback state]
    D[APK widget assets/reference] -. mapping .-> B
```

## Dokumen terkait
- [Feature Comparison Table](Outside-KDE-Widget-Feature-Table.md)
