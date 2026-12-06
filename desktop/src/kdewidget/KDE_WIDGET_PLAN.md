# KDE Plasma Widget Plan — Sony Music (Desktop Adaptation)

**Status:** DRAFT / skeleton only. **Not parity APK. Not build-verified. Not wired into shared files.**  
**Tanggal:** 2026-12-03  
**Izin:** User explicit — "ya, lanjut integrasi MPRIS pakai aset notifikasi + siapkan KDE widget" (sesi ini).  
**Batasan:** Desktop adaptation. Android `AppWidgetProvider`/RemoteViews tidak dipetakan 1:1 ke KDE Plasma; metadata KDE adalah implementasi baru.

## 1. Sumber APK (read-only evidence)

| Sumber | Bukti | Catatan |
|---|---|---|
| Widget provider | `AndroidManifest.xml:225` — `com.sonyericsson.music.musicwidget.MusicWidgetProvider`, process `@string/music_service_process_name` | Entry point Android; **tidak** ada padanan KDE langsung. |
| Widget info | `res/xml/musicwidgetinfo.xml:1-3` | `minWidth=250dp`, `minHeight=40dp`, `minResizeWidth=250dp`, `updatePeriodMillis=0`, `initialLayout=@layout/musicwidget`, `previewImage=@drawable/widget_preview`, `resizeMode=horizontal`. |
| Widget layout | `res/layout/musicwidget.xml:1-33` | Root horizontal `@id/widget_visible_container`, bg `@drawable/widget_plate`. Album art + highlight; source+title+artist (LTR/RTL); prev/play-pause+spinner/next. |
| Audit | `docs/audit/APK_NOTIFICATION_WIDGET_ASSET_AUDIT_2026_12_03.md` | Ringkasan aset notifikasi+widget untuk MPRIS/KDE. |

## 2. Target KDE (adaptation)

- **Bentuk:** KDE Plasma 6 Plasmoid (QML) — skeleton di `metadata.json` + `contents/ui/main.qml`.
- **Data source:** MPRIS2/DBus (`org.mpris.MediaPlayer2.*`) dari pemutar desktop Sony Music. Plasmoid **tidak** membaca database APK/Android; ia menampilkan state yang diekspos pemutar.
- **Alasan pilihan:** Plasmoid adalah format native KDE widget; memudahkan packaging/install KDE nanti. Alternatif Qt Widgets prototype dapat ditambah bila dibutuhkan embedding non-Plasma, tetapi bukan default skeleton ini.

## 3. Mapping komponen Android AppWidget -> Plasma

| Android (APK) | Plasma/QML adaptation | Status |
|---|---|---|
| `musicwidgetinfo.xml` min/resize/preview | `metadata.json` KPlugin/Metadata + screenshot/preview (nanti) | Skeleton metadata saja |
| `musicwidget.xml` RemoteViews layout | `contents/ui/main.qml` RowLayout/anchors | Skeleton visual placeholder |
| `widget_plate.9.png` background | `PlasmaCore.FrameSvgItem`/`KSvg.FrameSvg` atau `BorderImage` dari 9-patch terkonversi | Belum dikonversi; lihat §5 |
| Album art `widget_default_album_art` + `widget_album_art` | MPRIS `Metadata[mpris:artUrl]` + fallback default art | Placeholder |
| `widget_source_image` | Sumber playback/icon (adaptasi; Android-specific source semantics) | TBD |
| `widget_song_title(_rtl)` / `widget_artist_name(_rtl)` | MPRIS `xesam:title`, `xesam:artist` | Placeholder binding |
| `widget_previous_button` selector | `Previous` MPRIS call | Placeholder |
| `widget_start_button` play/pause selector | `PlayPause` MPRIS call; icon swap by `PlaybackStatus` | Placeholder |
| `widget_next_button` selector | `Next` MPRIS call | Placeholder |
| `widget_loading_spinner` + `widget_spinner.xml` rotate 0→720 | BusyIndicator/animated image; gunakan `widget_loading.png` | Placeholder |
| `widget_focus_highlight.xml` + `item_focused.9.png` | QML focus/hover state; butuh konversi 9-patch | TBD |
| `MusicWidgetProvider` update logic | Plasma DataSource/DBus service monitor + MPRIS signals | Belum ada kode |

## 4. Mapping aset APK (reuse/adaptasi)

Semua path relatif terhadap root repo APK (`res/`).

| Aset APK | Tipe | Pakai | Konversi/aksi |
|---|---|---|---|
| `res/drawable-nodpi/widget_plate.9.png` | 9-patch PNG | Background plate | Konversi ke SVG/frame atau pecah 9-patch jadi BorderImage margins; verifikasi stretch/padding. |
| `res/drawable-*/widget_preview.png` (hdpi/xhdpi/xxhdpi) | PNG | Preview/screenshot plasmoid | Pilih xxhdpi/xhdpi untuk preview KDE; catat provenance. |
| `res/drawable/widget_play_buttons.xml` + `widget_play_{normal,pressed,focused,loading}.png` | selector+PNG | Play state | Map ke QML states: normal/hover/pressed/disabled-loading. |
| `res/drawable/widget_pause_buttons.xml` + `widget_pause_{normal,pressed,focused,loading}.png` | selector+PNG | Pause state | Sama. |
| `res/drawable/widget_next_buttons.xml` + `widget_next_{normal,pressed,focused}.png` | selector+PNG | Next | Sama (tanpa loading). |
| `res/drawable/widget_previous_buttons.xml` + `widget_previous_{normal,pressed,focused}.png` | selector+PNG | Previous | Sama. |
| `res/drawable/widget_spinner.xml` + `widget_loading.png` | rotate drawable | Loading/buffering | QML `RotationAnimator` 0→720 atau `NumberAnimation` infinite; pakai `widget_loading.png`. |
| `res/drawable/widget_focus_highlight.xml` + `res/drawable-*/item_focused.9.png` | selector+9-patch | Focus highlight | Konversi 9-patch; map ke `activeFocus`/hover visual. |
| `res/drawable-*/widget_default_album_art.png` (jika ada di layout referensi) | PNG | Fallback art | Reuse default album art existing project bila sudah ada; verifikasi path. |

### Nilai style/dimens token (APK)

| Token | Nilai | Sumber |
|---|---:|---|
| `widget_min_width` / `min_height` | 250dp / 40dp | `res/values/dimens.xml:357,355` |
| `widget_min_resize_width` | 250dp | `res/values/dimens.xml:356` |
| `widget_album_art_size` | 128dp | `res/values/dimens.xml:352` |
| `WidgetTextStyle` | 10dp, white, shadow black dy=1 radius=3 | `res/values/styles.xml:2563-2569`, `colors.xml:175-176`, `dimens.xml:354,366-367` |
| Button weights | sum 9, prev/play/next 3/3/3 | `res/values/integers.xml:34-36` |
| Source image | 20x11dp, paddings 4/3/4/4 | `res/values/dimens.xml:361-365` |

## 5. Konversi 9-patch / fokus

- **9-patch (`widget_plate.9.png`, `item_focused.9.png`):** Android 9-patch menyimpan stretch/padding di border 1px. Untuk QML/KDE:
  1. Ekstrak inset stretch/content dengan tool (mis. `aapt`/script/Android 9-patch parser) **saat implementasi**.
  2. Konversi ke `BorderImage` (QML) dengan `border.left/right/top/bottom` yang sesuai, atau buat SVG FrameSvg jika hasil lebih bersih.
  3. Jangan mengubah visual tanpa bukti; simpan file turunan di lokasi packaging KDE yang jelas.
- **Fokus:** Android `state_focused` selector (`widget_focus_highlight.xml` → `item_focused.9.png`) dipetakan ke keyboard focus/hover. Desktop harus tetap bisa dioperasikan keyboard; tapi efek visual harus didokumentasikan sebagai adaptasi, bukan klaim parity touch focus Android.
- **State loading:** selector `state_enabled=false` untuk play/pause memakai `*_loading.png`; spinner memakai `widget_loading.png` rotate. Bedakan "disabled loading" vs "buffering spinner" sesuai perilaku APK saat kode smali diaudit.

## 6. Metadata KDE yang dibutuhkan (nanti)

`metadata.json` (Plasma 6 / KPlugin) minimal: `KPlugin.Id`, `Name`, `Description`, `Version`, `License`, `Authors`, `Category`, `Icon`, `Website` (opsional), `BugReportUrl` (opsional). `KPackageStructure`: `Plasma/Applet`. Tambahan: `X-Plasma-API-Minimum-Version`, `X-Plasma-MainScript`, `X-Plasma-Provides` bila relevan. **Jangan klaim metadata ini berasal dari APK.**

## 7. Data source / integrasi MPRIS

- Plasmoid membaca state dari MPRIS2 player yang diekspos oleh Sony Music desktop.
- Field utama: `PlaybackStatus`, `Metadata[xesam:title]`, `Metadata[xesam:artist]`, `Metadata[mpris:artUrl]`, `CanGoNext/Previous`, `CanPlay/CanPause`.
- Aksi: `PlayPause`, `Next`, `Previous`.
- Batasan: MPRIS adalah adaptasi desktop; bukan notifikasi Android, bukan AppWidget update. Peta aset notifikasi Sony untuk MPRIS adalah hal terpisah (lihat audit §2.5).

## 8. Langkah integrasi berikutnya (belum dilakukan)

1. **Audit smali AppWidgetProvider** (`MusicWidgetProvider`, update/intent handlers) untuk memastikan mapping state/playback/loading yang akurat sebelum perilaku diklaim.
2. **Konversi 9-patch** `widget_plate.9.png` dan `item_focused.9.png` dengan bukti inset.
3. **Pilih densitas PNG** (xxhdpi disarankan) dan salin ke packaging plasmoid dengan catatan provenance ADR-003.
4. **Implement MPRIS DataEngine/DBus binding** di QML (Plasma 6 `org.kde.plasma.private.mpris` atau DBus interface).
5. **Wire state:** play/pause swap, loading spinner, disabled states, focus/hover, art fallback.
6. **Verifikasi visual** side-by-side terhadap `widget_preview.png` + `musicwidget.xml` (bukti visual untuk rendering; bukti kode sudah cukup untuk perbedaan struktur — AGENTS §23).
7. **Packaging:** CMake/install plasmoid, license/provenance check sebelum distribusi.
8. **Jangan build** sampai diminta dan gate/izin sesuai AGENTS.

## 9. Larangan / guardrails

- Jangan klaim parity APK untuk plasmoid/KDE metadata.
- Jangan wire ke shared files tanpa izin/gate.
- Jangan hapus/ubah aset APK sumber.
- Aset yang dipakai harus tetap traceable ke `res/` dan tercatat provenance-nya.
- `ADAPTED` hanya dengan batasan teknis nyata + bukti + dampak (AGENTS §25.2).
