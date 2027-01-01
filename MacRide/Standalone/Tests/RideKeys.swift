import AppKit

// Exercise the native event translation and read the same header as BrosteinView.
@main
enum RideKeys {
    @MainActor static func main() throws {
        _ = NSApplication.shared
        for (code, text, shifted, repeated, expected) in [
            (48, "\t", false, false, "Tab"), (48, "\t", true, false, "Shift+Tab"),
            (100, "", false, false, "F8"), (118, "", false, false, "F4"),
            (46, "m", false, true, ""), (46, "µ", false, false, "F8"), (46, "m", false, false, "M"),
            (8, "c", false, false, "C"), (37, "l", false, false, "L"),
            (45, "n", false, false, "N"), (4, "h", false, false, "H"),
            (49, " ", false, false, "SpaceBar"), (126, "", false, true, "Up")
        ] {
            let surface = try RideSurface(.zero)
            defer { surface.finish() }
            let event = NSEvent.keyEvent(with:.keyDown, location:.zero,
                modifierFlags:shifted ? .shift : (text == "µ" ? .option : []), timestamp:0, windowNumber:0,
                context:nil, characters:text, charactersIgnoringModifiers:text == "µ" ? "m" : text,
                isARepeat:repeated, keyCode:UInt16(code))!
            surface.keyDown(with:event)
            surface.refresh()
            let file = try FileHandle(forReadingFrom:surface.file)
            defer { try? file.close() }
            let header = try file.read(upToCount:48)!
            let key = String(decoding:header.dropFirst(16).prefix { $0 != 0 }, as:UTF8.self)
            precondition(header[12] == (expected.isEmpty ? 0 : 1) && key == expected,
                         "Unexpected command for key code \(code): \(key)")
        }
        print("PASS Mac key events, modifiers, repeat suppression and UE command header")
    }
}
