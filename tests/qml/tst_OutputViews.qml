import QtQuick
import QtTest
import ChurchPresenter

TestCase {
    id: testCase
    name: "OutputViews"
    width: 640
    height: 360
    visible: true
    when: windowShown

    Component {
        id: audienceComponent
        AudienceView {
            width: 640
            height: 360
            controller: presentationController
            bibleTranslationId: "nvi"
        }
    }

    Component {
        id: stageComponent
        StageOutputView {
            width: 640
            height: 360
            controller: presentationController
            bibleTranslationId: "naa"
        }
    }

    Component {
        id: broadcastComponent
        BroadcastView {
            width: 640
            height: 360
            controller: presentationController
        }
    }

    Component {
        id: remoteComponent
        RemoteOutputView {
            width: 640
            height: 360
            snapshot: ({})
        }
    }

    function test_remote_output_blackout_covers_all_visual_layers_and_restores() {
        const view = createTemporaryObject(remoteComponent, testCase)
        verify(view)
        view.snapshot = {
            wallpaper: {color: "#123456"},
            presentation: {visible: true, slideText: "Synthetic test"},
            blackout: false
        }
        waitForRendering(view)
        compare(grabImage(view).pixel(10, 10), Qt.rgba(0x12 / 255, 0x34 / 255, 0x56 / 255, 1))
        view.snapshot = {
            wallpaper: {color: "#123456"},
            presentation: {visible: true, slideText: "Synthetic test"},
            blackout: true
        }
        wait(0)
        compare(grabImage(view).pixel(10, 10), Qt.rgba(0, 0, 0, 1))
        compare(grabImage(view).pixel(320, 180), Qt.rgba(0, 0, 0, 1))
        view.snapshot = {wallpaper: {color: "#123456"}, blackout: false}
        wait(0)
        compare(grabImage(view).pixel(10, 10), Qt.rgba(0x12 / 255, 0x34 / 255, 0x56 / 255, 1))
    }

    function test_remote_output_does_not_decode_audio_in_visual_or_disabled_player() {
        const view = createTemporaryObject(remoteComponent, testCase)
        verify(view)
        view.snapshot = {media: {type: "audio", source: "file:///synthetic-unused.wav"}}
        compare(view.playbackEnabled, false)
        view.audioOnly = true
        compare(view.playbackEnabled, false)
        view.audioOnly = false
        view.mediaEnabled = false
        view.snapshot = {media: {type: "video", source: "file:///synthetic-unused.mp4"}}
        compare(view.playbackEnabled, false)
    }

    Component {
        id: windowComponent
        OutputWindow {
            targetScreenIndex: -1
            outputDisplayName: "Teste"
        }
    }

    function test_audience_view_renders_without_errors() {
        const view = createTemporaryObject(audienceComponent, testCase)
        verify(view, "a saída de público deve ser instanciável")
        compare(view.mediaEnabled, true)
    }

    function test_stage_view_shows_the_current_and_next_slide() {
        presentationController.currentPresentationType = "song"
        presentationController.currentSlideText = "Verso atual"
        presentationController.nextSlideText = "Próximo verso"
        const view = createTemporaryObject(stageComponent, testCase)
        verify(view, "a saída de palco deve ser instanciável")
        const stage = view.children[1]
        compare(stage.currentText, "Verso atual")
        compare(stage.nextText, "Próximo verso")
    }

    function test_stage_view_uses_the_translation_of_the_output() {
        presentationController.currentPresentationType = "bible"
        presentationController.currentSlideIndex = 3
        const view = createTemporaryObject(stageComponent, testCase)
        const stage = view.children[1]
        compare(stage.currentText, "naa#3")
        compare(stage.nextText, "naa#4")
        presentationController.currentPresentationType = "song"
    }

    function test_audience_view_paints_the_configured_wallpaper_color() {
        presentationController.blackout = false
        presentationController.wallpaperColor = "#123456"
        const view = createTemporaryObject(audienceComponent, testCase)
        waitForRendering(view)
        const image = grabImage(view)
        compare(image.pixel(10, 10), Qt.rgba(0x12 / 255, 0x34 / 255, 0x56 / 255, 1))

        presentationController.blackout = true
        wait(0)
        const blacked = grabImage(view)
        compare(blacked.pixel(10, 10), Qt.rgba(0, 0, 0, 1))
        presentationController.blackout = false
    }

    function test_stage_view_keeps_its_own_background_during_blackout() {
        presentationController.blackout = true
        const view = createTemporaryObject(stageComponent, testCase)
        waitForRendering(view)
        const image = grabImage(view)
        compare(image.pixel(10, 10), Qt.rgba(0x05 / 255, 0x07 / 255, 0x0b / 255, 1))
        presentationController.blackout = false
    }

    function test_broadcast_view_defaults_to_chroma() {
        const view = createTemporaryObject(broadcastComponent, testCase)
        verify(view, "a saída de transmissão deve ser instanciável")
        verify(!view.transparentBackground, "o padrão é chroma, não transparente")
        compare(String(view.chromaColor), "#00b140")
        compare(view.aspectRatio, 16 / 9)
    }

    function test_output_window_only_turns_transparent_for_transparent_broadcast() {
        const window = createTemporaryObject(windowComponent, testCase)
        window.outputRole = "audience"
        window.broadcastProfile = {"backgroundMode": "transparent"}
        verify(!window.transparentBroadcast, "público nunca fica transparente")
        compare(String(window.color), "#000000")

        window.outputRole = "broadcast"
        verify(window.transparentBroadcast, "transmissão transparente pede janela translúcida")
        compare(window.color.a, 0)

        window.broadcastProfile = {"backgroundMode": "chroma"}
        verify(!window.transparentBroadcast, "no chroma a janela volta a ser opaca")
        compare(String(window.color), "#000000")
    }

    function test_output_window_routes_each_role_to_its_renderer() {
        const window = createTemporaryObject(windowComponent, testCase)
        verify(window, "a janela de saída deve ser instanciável")

        window.outputRole = "audience"
        verify(String(window.roleView).indexOf("AudienceView") === 0,
               "papel audience deve carregar AudienceView, carregou " + window.roleView)

        window.outputRole = "stage"
        verify(String(window.roleView).indexOf("StageOutputView") === 0,
               "papel stage deve carregar StageOutputView, carregou " + window.roleView)

        window.outputRole = "broadcast"
        verify(String(window.roleView).indexOf("BroadcastView") === 0,
               "papel broadcast deve carregar BroadcastView, carregou " + window.roleView)

        window.outputRole = "confidence"
        verify(String(window.roleView).indexOf("AudienceView") === 0,
               "confidence ainda usa a composição de público, carregou " + window.roleView)

        window.outputRole = "custom"
        verify(String(window.roleView).indexOf("AudienceView") === 0,
               "custom ainda usa a composição de público, carregou " + window.roleView)
    }
}
