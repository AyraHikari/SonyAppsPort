# BAG 09 - Playback

> Dokumentasi utama: [desktop/README.md](../../README.md) | Diagram build: [keseluruhan](../../README.md#diagram-garis-besar-build-desktop)

## Tujuan
Mengelola state pemutaran (play/pause/track/posisi) sebagai backend playback desktop.

## Audit ringkas (kode QT)

- **Class utama:** `PlaybackController` (`QObject`).
- **Input/model:** `setModel(LibraryModel*)`.
- **Kontrol utama:** `playIndex`, `play/pause/togglePlayback`, `next/previous`, `seekTo`, `setQueuePosition`, `setShuffle`, `cycleRepeat`, `setVolume`.
- **State signals:** `trackChanged`, `playingChanged`, `positionChanged`, `durationChanged`, `shuffleChanged`, `repeatChanged`, `bufferingChanged`, `errorOccurred`, `volumeChanged`, `trackCountChanged`.
- **Integrasi:** dipakai oleh shell/UI coordinator; berinteraksi dengan backend Audacious (`audtool` path) dan jalur MPRIS.

## File utama
- `src/backend/playback/PlaybackController.cpp`
- `src/backend/playback/PlaybackController.h`

## Diagram garis besar
```mermaid
flowchart TD
    UI[UI actions<br/>Library / Queue / Player / Miniplayer] --> PBC[PlaybackController]
    LM[LibraryModel] --> PBC
    PBC --> STATE[Playback state<br/>track / playing / position / duration]
    STATE --> PUC[PlaybackUiCoordinator]
    STATE --> MPRIS[MprisController]
    PBC <--> AUD[Audacious / audtool]
    PUC --> UI2[Player + MiniPlayer + Queue UI]
```

## Dokumen terkait
- [Feature Comparison Table](BAG-09-Playback-Feature-Table.md)
