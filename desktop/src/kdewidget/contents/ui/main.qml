import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.components as PlasmaComponents
import org.kde.kirigami as Kirigami
import org.kde.plasma.private.mpris as Mpris

/*
 * Sony Music KDE Plasma widget — ADAPTED (bukan APK parity).
 * Visual source: res/layout/musicwidget.xml + res/drawable/widget_* (see contents/assets/PROVENANCE.md).
 *
 * Padanan jalur APK (musicwidget):
 * - MusicWidgetProvider.onUpdate      -> PlasmoidItem/load + requestPopulate()
 * - MediaBrowserConnection/Service    -> bind langsung ke service app Sony Music (org.mpris.MediaPlayer2.sony_music)
 * - MusicWidgetManager.populateAllViews/handlePlaybackIntent -> applyTrack/applyPlayStatus/applyArt
 * - RemoteViewsManager.setupIntents   -> setupIntents() (prev/play_pause/next/open player)
 * - RemoteViewsManager.setTrack/setAlbumArt/setPlayStatus -> binding state dari app Sony Music
 */
PlasmoidItem {
    id: root

    // APK musicwidgetinfo.xml: min 250x40dp, resize horizontal.
    preferredRepresentation: compactRepresentation
    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    Layout.minimumWidth: 250
    Layout.minimumHeight: 40
    Layout.preferredWidth: 380
    Layout.preferredHeight: 72

    Mpris.Mpris2Model { id: mpris2Model }

    // Bind Sony Music atau Audacious (sesuai konfirmasi user).
    function isSupportedPlayer(p) {
        if (!p) return false;
        const id = String(p.identity || "");
        const de = String(p.desktopEntry || "").toLowerCase();
        const name = String(p.name || "").toLowerCase();
        const isSony = id === "Sony Music" || de === "com.sonyericsson.music" || de.indexOf("sony") >= 0 || name.indexOf("sonymusic") >= 0;
        const isAudacious = id.toLowerCase().indexOf("audacious") >= 0 || de.indexOf("audacious") >= 0 || name.indexOf("audacious") >= 0;
        return isSony || isAudacious;
    }
    function playerPriority(p) {
        if (!p) return -1;
        const id = String(p.identity || "").toLowerCase();
        const de = String(p.desktopEntry || "").toLowerCase();
        const name = String(p.name || "").toLowerCase();
        const isSony = id === "sony music" || de === "com.sonyericsson.music" || de.indexOf("sony") >= 0 || name.indexOf("sonymusic") >= 0;
        if (isSony) return 2;
        const isAudacious = id.indexOf("audacious") >= 0 || de.indexOf("audacious") >= 0 || name.indexOf("audacious") >= 0;
        if (isAudacious) return 1;
        return 0;
    }

    // Mekanisme: pilih player yang didukung (Sony prioritas, lalu Audacious).
    // Scan aman: currentPlayer + launcherUrl candidates; rescan saat model berubah.
    property var _scannedPlayer: null
    function rescanPlayers() {
        const candidates = [
            mpris2Model.currentPlayer,
            _directSony,
            mpris2Model.playerForLauncherUrl ? mpris2Model.playerForLauncherUrl("application://com.sonyericsson.music.desktop", 0) : null,
            mpris2Model.playerForLauncherUrl ? mpris2Model.playerForLauncherUrl("application://audacious.desktop", 0) : null,
        ];
        let best = null;
        let bestPrio = -1;
        for (let i = 0; i < candidates.length; i++) {
            const p = candidates[i];
            const prio = playerPriority(p);
            if (isSupportedPlayer(p) && prio > bestPrio) {
                best = p;
                bestPrio = prio;
            }
        }
        _scannedPlayer = best;
    }

    readonly property var _directSony: mpris2Model.playerForLauncherUrl
        ? (mpris2Model.playerForLauncherUrl("application://com.sonyericsson.music.desktop", 0)
           || mpris2Model.playerForLauncherUrl("application://audacious.desktop", 0)
           || mpris2Model.playerForLauncherUrl("file:///usr/share/applications/com.sonyericsson.music.desktop", 0))
        : null
    readonly property var sonyPlayer: _scannedPlayer
                                         || (isSupportedPlayer(_directSony) ? _directSony : null)
                                         || (isSupportedPlayer(mpris2Model.currentPlayer) ? mpris2Model.currentPlayer : null)

    Connections {
        target: mpris2Model
        function onCurrentPlayerChanged() { root.rescanPlayers() }
        function onRowsInserted() { root.rescanPlayers() }
        function onRowsRemoved() { root.rescanPlayers() }
        function onModelReset() { root.rescanPlayers() }
    }

    // --- State (padanan RemoteViewsManager/MusicWidgetManager fields) ---
    property bool hasWidgets: true
    property bool playing: false
    property bool buffering: false
    property string trackTitle: "No music available"
    property string trackArtist: ""
    property url artworkUrl: ""
    property bool hasTrack: false

    function asset(name) { return Qt.resolvedUrl("../assets/" + name) }

    // APK: RemoteViewsManager.setupIntents() / PendingIntents.
    function setupIntents() {
        // prev=88, play_pause=85, next=87, album art -> launch player
    }

    // APK: MusicWidgetManager.createTrackAndIconBuilder().setTrack(...)
    function applyTrack() {
        const p = root.sonyPlayer;
        const hasTrack = !!(p && p.track);
        root.hasTrack = hasTrack;
        // APK: when track null/uri null -> title = music_library_empty_txt, artist empty.
        root.trackTitle = hasTrack ? String(p.track) : "No music available";
        root.trackArtist = hasTrack ? String(p.artist || "") : "";
    }

    // APK: setPlayStatus(boolean)
    function applyPlayStatus() {
        const p = root.sonyPlayer;
        root.playing = !!(p && p.playbackStatus === Mpris.PlaybackStatus.Playing);
    }

    // APK: setBufferingSpinnerState(boolean) - RemoteViewsManager/WidgetRemoteViewBuilder
    // Desktop adaptation: belum ada sinyal buffering eksplisit dari app Sony; default false.
    function applyBufferingSpinnerState(isBuffering) {
        root.buffering = !!isBuffering;
    }

    // APK: requestAlbumArtAndGetSourceIcon / setAlbumArt(Bitmap)
    function applyArt() {
        const p = root.sonyPlayer;
        root.artworkUrl = (p && p.artUrl) ? p.artUrl : "";
    }

    // APK: MusicWidgetProvider.onUpdate -> populate request (full update).
    function populateAllViews() {
        applyTrack();
        setupIntents();
        applyPlayStatus();
        applyArt();
        applyBufferingSpinnerState(false);
    }

    // APK: handlePlaybackIntent() partial updates by intent type.
    // Desktop adaptation (mekanisme): MPRIS signals dipetakan ke intent APK.
    function handlePlaybackIntent(intentName) {
        if (intentName === "TRACK_STARTED" || intentName === "TRACK_PAUSED") {
            // APK: builder (new or track builder) + setBufferingSpinnerState(false) + setPlayStatus(z)
            applyPlayStatus();
            applyArt();
            applyBufferingSpinnerState(false);
            return;
        }
        if (intentName === "TRACK_SKIPPED" || intentName === "TRACK_TO_BE_PREPARED") {
            // APK: createTrackAndIconBuilder(track) [+ buffering false for PREPARED]
            applyTrack();
            applyArt();
            if (intentName === "TRACK_TO_BE_PREPARED")
                applyBufferingSpinnerState(false);
            return;
        }
        if (intentName === "PLAYBACK_ERROR") {
            // APK: track+icon + buffering false + playStatus false
            applyTrack();
            applyArt();
            applyBufferingSpinnerState(false);
            root.playing = false;
            return;
        }
        // Default/full refresh (padanan populate)
        populateAllViews();
    }

    // Backward-compatible name (jalur lama memanggil requestPopulate)
    function requestPopulate() {
        populateAllViews();
    }

    // APK: klik album art -> MusicActivity INTENT_EXTRA_LAUNCH_PLAYER
    function openPlayer() {
        // Mekanisme desktop: Raise() dulu (MPRIS), fallback buka desktop file lokal.
        if (root.sonyPlayer && root.sonyPlayer.canRaise) {
            try { root.sonyPlayer.Raise(); return; } catch (eRaise) {}
        }
        try {
            Qt.openUrlExternally("file:///home/antomay/.local/share/applications/com.sonyericsson.music.desktop");
        } catch (e1) {
            try { Qt.openUrlExternally("file:///home/antomay/Projects/SonyAppsPort/desktop/com.sonyericsson.music.desktop"); } catch (e2) {}
        }
    }

    // APK: PendingIntent media button 88/85/87
    function sendPrevious() { if (root.sonyPlayer) root.sonyPlayer.Previous(); }
    function sendPlayPause() { if (root.sonyPlayer) root.sonyPlayer.PlayPause(); }
    function sendNext() { if (root.sonyPlayer) root.sonyPlayer.Next(); }

    // React to Sony app state changes (padanan service push -> widget update).
    Connections {
        target: root.sonyPlayer
        function onPlaybackStatusChanged() { root.handlePlaybackIntent("TRACK_STARTED_OR_PAUSED"); }
        function onTrackChanged() { root.handlePlaybackIntent("TRACK_SKIPPED"); }
        function onMetadataChanged() { root.handlePlaybackIntent("TRACK_SKIPPED"); }
        function onArtUrlChanged() { root.applyArt(); }
        function onTitleChanged() { root.applyTrack(); }
        function onArtistChanged() { root.applyTrack(); }
    }
    onSonyPlayerChanged: populateAllViews()
    Component.onCompleted: { rescanPlayers(); populateAllViews(); }

    // Mekanisme desktop: re-resolve/populate bila player belum terdeteksi (hindari stuck sampai reapply).
    Timer {
        interval: 2000
        running: root.hasWidgets && !root.sonyPlayer
        repeat: true
        onTriggered: { root.rescanPlayers(); root.populateAllViews(); }
    }

    compactRepresentation: Item {
        id: compactRoot
        implicitWidth: 380
        implicitHeight: 72
        clip: true

        // Lock shape: all components scale uniformly by same ratio.
        readonly property real refW: 380
        readonly property real refH: 72
        readonly property real uiScale: Math.min(width / refW, height / refH)

        Item {
            id: canvas
            width: compactRoot.refW
            height: compactRoot.refH
            anchors.centerIn: parent
            scale: compactRoot.uiScale
            transformOrigin: Item.Center

            // APK widget_plate as background reference; solid dark background to avoid 9-patch corner artifacts.
            Rectangle {
                anchors.fill: parent
                radius: 0
                color: "transparent" // no APK token
                border.width: 0
            }

            // APK structure (musicwidget.xml):
            // Root horizontal: [album art] [vertical container (weight=1): [source+title/artist top] [buttons row weight=1]]
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 0
                anchors.rightMargin: 8
                anchors.topMargin: 0
                anchors.bottomMargin: 0
                spacing: 6

                // APK: widget_album_art_container (wrap_content x fill_parent), left side.
                Item {
                    id: albumArtContainer
                    Layout.preferredWidth: 72
                    Layout.preferredHeight: 72
                    Layout.alignment: Qt.AlignVCenter

                    Image {
                        id: defaultArt
                        anchors.fill: parent
                        source: root.asset("musicplayer_library_default_album.png")
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }
                    Image {
                        id: actualArt
                        anchors.fill: parent
                        source: root.artworkUrl
                        fillMode: Image.PreserveAspectFit
                        asynchronous: true
                        visible: status === Image.Ready
                        smooth: true
                    }
                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.openPlayer()
                    }
                }

                // APK: widget_song_control_container (vertical, weight 1).
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 0

                    // APK: widget_source_and_song (top, wrap_content)
                    // paddingTop=1.5dp, paddingStart=4dp, paddingEnd=4dp (dimens). Title/artist start-aligned, same row.
                    Item {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 22
                        Layout.topMargin: 2
                        Layout.leftMargin: 2

                        Row {
                            id: titleArtistRow
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 4

                            Text {
                                id: titleLabel
                                width: Math.min(implicitWidth, parent.width * 0.60)
                                text: root.trackTitle
                                elide: Text.ElideRight
                                maximumLineCount: 1
                                font.pixelSize: 13
                                font.weight: Font.Medium
                                color: "white"
                            }
                            Text {
                                id: artistLabel
                                width: Math.max(0, parent.width - titleLabel.width - parent.spacing)
                                text: root.trackArtist
                                elide: Text.ElideRight
                                maximumLineCount: 1
                                font.pixelSize: 13
                                font.weight: Font.Normal
                                color: "white"
                                visible: text.length > 0
                            }
                        }
                    }

                    // APK: widget_buttons row (weight 1, fills remaining), weightSum 9, prev/play/next 3/3/3.
                    RowLayout {
                        id: controlsRow
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.bottomMargin: 2
                        spacing: 0

                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Image {
                                anchors.centerIn: parent
                                width: 28
                                height: 28
                                source: root.asset(prevMouse.pressed ? "widget_previous_pressed.png"
                                                 : prevMouse.containsMouse ? "widget_previous_focused.png"
                                                 : "widget_previous_normal.png")
                                fillMode: Image.PreserveAspectFit
                                opacity: root.sonyPlayer ? 1.0 : 0.45
                                MouseArea {
                                    id: prevMouse; anchors.fill: parent; hoverEnabled: true
                                    enabled: !!root.sonyPlayer
                                    onClicked: root.sendPrevious()
                                }
                            }
                        }

                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Image {
                                id: playPauseBtn
                                anchors.centerIn: parent
                                width: 30
                                height: 30
                                readonly property string base: root.playing ? "widget_pause" : "widget_play"
                                source: root.asset(playMouse.pressed ? base + "_pressed.png"
                                                 : playMouse.containsMouse ? base + "_focused.png"
                                                 : base + "_normal.png")
                                fillMode: Image.PreserveAspectFit
                                opacity: (root.sonyPlayer && !root.buffering) ? 1.0 : 0.45
                                MouseArea {
                                    id: playMouse; anchors.fill: parent; hoverEnabled: true
                                    enabled: !!root.sonyPlayer && !root.buffering
                                    onClicked: root.sendPlayPause()
                                }
                            }
                            // APK: widget_loading_spinner visible saat buffering.
                            Image {
                                anchors.centerIn: parent
                                width: 24
                                height: 24
                                source: root.asset("widget_loading.png")
                                visible: root.buffering
                                fillMode: Image.PreserveAspectFit
                                RotationAnimator on rotation {
                                    from: 0; to: 720; duration: 1200
                                    loops: Animation.Infinite
                                    running: root.buffering
                                }
                            }
                        }

                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Image {
                                anchors.centerIn: parent
                                width: 28
                                height: 28
                                source: root.asset(nextMouse.pressed ? "widget_next_pressed.png"
                                                 : nextMouse.containsMouse ? "widget_next_focused.png"
                                                 : "widget_next_normal.png")
                                fillMode: Image.PreserveAspectFit
                                opacity: root.sonyPlayer ? 1.0 : 0.45
                                MouseArea {
                                    id: nextMouse; anchors.fill: parent; hoverEnabled: true
                                    enabled: !!root.sonyPlayer
                                    onClicked: root.sendNext()
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    fullRepresentation: compactRepresentation
}
