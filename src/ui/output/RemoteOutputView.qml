import QtQuick
import QtMultimedia

Item {
    id: root
    required property var snapshot
    property bool playAudio: false
    property bool audioOnly: false
    property bool mediaEnabled: true
    property string audioOutputId: ""
    property var audioOutputChoices: []

    readonly property var mediaState: snapshot.media || ({})
    readonly property var presentationState: snapshot.presentation || ({})
    readonly property var wallpaper: snapshot.wallpaper || ({})
    readonly property var theme: presentationState.theme || ({})
    readonly property string mediaSource: mediaState.source || ""
    readonly property string mediaType: mediaState.type || ""
    // One hidden player owns audio, independent of configured screen IDs.
    // Visible players decode video only, not redundant audio-only streams.
    readonly property bool playbackEnabled: mediaSource.length > 0
        && (audioOnly ? playAudio && (mediaType === "video" || mediaType === "audio")
                      : mediaEnabled && mediaType === "video")

    function selectedAudioDevice() {
        let desiredName = ""
        for (let i = 0; i < audioOutputChoices.length; ++i) {
            if (audioOutputChoices[i].id === audioOutputId) {
                desiredName = audioOutputChoices[i].displayName
                break
            }
        }
        if (desiredName.length > 0) {
            for (let i = 0; i < devices.audioOutputs.length; ++i) {
                if (devices.audioOutputs[i].description === desiredName)
                    return devices.audioOutputs[i]
            }
        }
        return devices.defaultAudioOutput
    }

    MediaDevices { id: devices }

    function syncPlayback() {
        if (!playbackEnabled) {
            player.stop()
            return
        }
        if (mediaState.state === "playing") {
            if (player.playbackState !== MediaPlayer.PlayingState)
                player.play()
            const targetPosition = Number(mediaState.positionMs || 0)
            if (Math.abs(player.position - targetPosition) > 1200)
                player.position = targetPosition
        } else if (mediaState.state === "paused") {
            player.pause()
            const targetPosition = Number(mediaState.positionMs || 0)
            if (Math.abs(player.position - targetPosition) > 1200)
                player.position = targetPosition
        } else {
            player.stop()
        }
    }

    onMediaStateChanged: Qt.callLater(root.syncPlayback)
    onMediaSourceChanged: Qt.callLater(root.syncPlayback)
    onPlaybackEnabledChanged: Qt.callLater(root.syncPlayback)

    Rectangle { anchors.fill: parent; color: root.wallpaper.color || "#000000" }

    Image {
        anchors.fill: parent
        visible: !root.audioOnly && (root.wallpaper.source || "").length > 0
        source: root.wallpaper.source || ""
        fillMode: root.wallpaper.fit === "contain" ? Image.PreserveAspectFit
                  : root.wallpaper.fit === "stretch" ? Image.Stretch
                  : root.wallpaper.fit === "center" ? Image.Pad
                  : Image.PreserveAspectCrop
    }

    Rectangle {
        anchors.fill: parent
        visible: !root.audioOnly && presentationState.visible === true
                 && (theme.backgroundType === 0 || theme.backgroundType === 2)
        color: theme.backgroundType === 0 ? (theme.backgroundColor || "#000000") : "transparent"
        Image {
            anchors.fill: parent
            visible: root.theme.backgroundType === 2
            source: root.theme.backgroundImage || ""
            fillMode: Image.PreserveAspectCrop
        }
    }

    Image {
        anchors.fill: parent
        visible: !root.audioOnly && root.mediaEnabled && root.mediaType === "image" && root.mediaSource.length > 0
        source: root.mediaSource
        fillMode: Image.PreserveAspectFit
        asynchronous: true
    }

    MediaPlayer {
        id: player
        source: root.playbackEnabled ? root.mediaSource : ""
        audioOutput: AudioOutput {
            device: root.selectedAudioDevice()
            volume: root.playAudio
                    ? Math.max(0, Math.min(1, root.mediaState.volume === undefined
                                             ? 0.8 : root.mediaState.volume)) : 0
        }
        videoOutput: video
        onSourceChanged: Qt.callLater(root.syncPlayback)
        onErrorOccurred: function(error, errorString) {
            console.warn("remote_output_media_error", error, errorString)
        }
    }

    VideoOutput {
        id: video
        anchors.fill: parent
        visible: !root.audioOnly && root.mediaEnabled && root.mediaType === "video" && player.source.toString().length > 0
        fillMode: VideoOutput.PreserveAspectFit
    }

    Text {
        anchors.fill: parent
        anchors.margins: root.theme.margin || Math.max(36, Math.min(parent.width, parent.height) * 0.06)
        visible: !root.audioOnly && presentationState.visible === true
                 && (presentationState.slideText || "").length > 0
        text: presentationState.slideText || ""
        color: root.theme.textColor || "white"
        horizontalAlignment: root.theme.horizontalAlignment === "left" ? Text.AlignLeft
                             : root.theme.horizontalAlignment === "right" ? Text.AlignRight
                             : Text.AlignHCenter
        verticalAlignment: root.theme.verticalAlignment === "top" ? Text.AlignTop
                           : root.theme.verticalAlignment === "bottom" ? Text.AlignBottom
                           : Text.AlignVCenter
        wrapMode: Text.WordWrap
        font.family: root.theme.fontFamily || ""
        font.pixelSize: root.theme.fontSize || Math.min(parent.height * 0.09, parent.width * 0.085)
        fontSizeMode: Text.Fit
        minimumPixelSize: 22
        font.weight: root.theme.fontWeight || Font.DemiBold
        style: root.theme.outline ? Text.Outline : root.theme.shadow ? Text.Raised : Text.Normal
        styleColor: root.theme.outline ? (root.theme.outlineColor || "black")
                   : (root.theme.shadowColor || "black")
    }

    Text {
        anchors.centerIn: parent
        visible: !root.audioOnly && root.mediaEnabled && root.mediaType !== "" && root.mediaSource === ""
        text: qsTr("Mídia indisponível neste computador")
        color: "white"
        font.pixelSize: 24
        wrapMode: Text.WordWrap
    }

    // Blackout covers all visual layers, but leaves audio playing as locally.
    Rectangle {
        objectName: "remoteBlackout"
        anchors.fill: parent
        z: 1000
        color: "black"
        visible: !root.audioOnly && root.snapshot.blackout === true
    }
}
