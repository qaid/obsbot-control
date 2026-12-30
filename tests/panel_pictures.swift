// Draws the panel to PNG files after a mute and after an unmute that did not work.
// Run it with tests/panel_pictures.sh. It is a program of its own: the app does not start, no window
// opens, and stand_in_devices.c takes the place of the camera and the microphone.

import AppKit
import SwiftUI

private func fail(_ message: String) -> Never {
    logLine("panel_pictures: \(message)")
    exit(1)
}

@MainActor
private func picture(to folder: URL, name: String, muteClick: Bool, sign: Bool, text: String) {
    standInMute = muteClick ? 0 : 1
    let model = CameraModel() // finds no camera
    model.refreshMic()        // finds the stand-in microphone
    model.setMicMuted(muteClick)
    guard model.micMuted == sign, model.micMuteError == text else {
        fail("\(name): sign muted=\(model.micMuted), text=\(model.micMuteError ?? "none")")
    }

    // The mic part above is the real code path. The rest is an example, because no camera is
    // connected: "connected", the name, the slider values, the switches and the empty preview.
    model.refresh() // a fresh time stamp, so the panel does not look for the camera again
    model.connected = true
    model.deviceName = "OBSBOT Meet 2"

    let renderer = ImageRenderer(content: PanelView(model: model, countsAppearance: false))
    renderer.scale = 2
    guard let image = renderer.cgImage,
          let png = NSBitmapImageRep(cgImage: image).representation(using: .png, properties: [:]) else { fail("\(name): no image") }
    guard model.connected, model.micAvailable, model.micMuteError == text else { fail("\(name): the state changed while drawing") }
    guard standInUnexpected == 0 else { fail("\(name): \(standInUnexpected) device calls that the stand-ins do not know") }
    do { try png.write(to: folder.appendingPathComponent(name)) } catch { fail("\(name): \(error)") }
    print("\(name) \(image.width)x\(image.height)")
}

@_cdecl("panel_pictures_main")
func panelPicturesMain() -> Int32 {
    guard CommandLine.arguments.count == 2 else { fail("give the folder for the pictures") }
    let folder = URL(fileURLWithPath: CommandLine.arguments[1], isDirectory: true)
    MainActor.assumeIsolated {
        picture(to: folder, name: "mute-did-not-work.png", muteClick: true, sign: false,
                text: "Mute did not work. Your mic may still be on.")
        picture(to: folder, name: "unmute-did-not-work.png", muteClick: false, sign: true,
                text: "Unmute did not work. Your mic may still be muted.")
    }
    return 0
}
