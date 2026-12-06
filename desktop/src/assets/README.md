# Asset Manager (ADR-008)

Komponen: `AssetManager.h/.cpp`  
Peran: layer wiring aset **APK Sony asli** (`res/` dekompilasi, read-only) → Qt UI.  
Status: **ADAPTED**. Perilaku resolve tidak diubah tanpa izin.

## Sumber kebenaran

- Aset: `res/drawable*`, `res/mipmap*`, `res/color*`, `res/values*` (APK dekompilasi).
- Aturan: `AGENTS.md`, `docs/decisions/ADR-003-mobile-viewport-assets.md`, `docs/decisions/ADR-008-apk-flow-restructure.md`.

## Peta pakai (ADR-008)

| BAG | Area Qt | Contoh aset |
|---:|---|---|
| 1 | `ui/landing/*` | header, card, drawer/menu icon terkait landing |
| 2 | `ui/library/*` | list/grid, tab, icons library |
| 3 | `ui/search/*` | search icon/background |
| 4 | `ui/queue/*` | queue icons/indicators |
| 5 | `ui/player/*` | full player controls, art, background |
| 6 | `ui/shell/*` | toolbar, drawer, nav icons |
| 7 | `ui/miniplayer/*` | miniplayer controls/background |
| 8 | `backend/mpris/*`, `ui/mpris/*` | ikon/status MPRIS (desktop adaptation) |
| 9 | `backend/playback/*` | tidak dominan aset UI; metadata/art lewat model |

## Catatan edit

- Jangan salin aset APK ke bundle desktop tanpa keputusan.
- Jangan ubah perilaku resolve tanpa bukti APK + konfirmasi.
- Untuk aset baru/berubah, catat provenance (path `res/...`, kegunaan, BAG).