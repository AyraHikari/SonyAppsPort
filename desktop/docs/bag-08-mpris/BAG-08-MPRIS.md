# BAG 08 - MPRIS

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Adaptasi desktop untuk integrasi media control (MPRIS/DBus). Bukan parity APK.

## Audit ringkas (kode QT)

- **Class utama:** `MprisController` (backend DBus/MPRIS), `MprisWidget` (UI kontrol/status).
- **MprisController:** update playback/track/position/capability, expose signals request (play/pause/next/prev/seek/raise/quit/openUri), emit connectionChanged.
- **MprisWidget:** menampilkan status/kontrol MPRIS dan meneruskan aksi user ke controller.
- **Kondisi build:** aktif saat `Qt6::DBus` tersedia (`SONY_MUSIC_HAVE_MPRIS`).
- **Status saat ini:** wiring backend ada; widget MPRIS tidak ditampilkan di Settings (sesuai permintaan sebelumnya).

## File utama
- `src/backend/mpris/MprisController.cpp/.h`
- `src/ui/mpris/MprisWidget.cpp/.h`

## Diagram garis besar
```mermaid
flowchart TD
    PBC[PlaybackController / BAG-09] --> MPRIS[MprisController]
    MW[MainWindow / BAG-06] --> MPRIS
    MPRIS <--> DBUS[DBus / MPRIS interface]
    MPRIS --> W[MprisWidget<br/>optional UI]
    W -->|play/pause/next/prev| MPRIS
```

## Dokumen terkait
- [Feature Comparison Table](BAG-08-MPRIS-Feature-Table.md)
