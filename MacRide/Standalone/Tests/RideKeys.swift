import AppKit

// Exercise the native event translation and read the same header as BrosteinView.
@main
enum RideKeys {
    @MainActor static func main() throws {
        _ = NSApplication.shared
        for (code, text, shifted, repeated, expected) in [
            (48, "\t", false, false, "Tab"), (48, "\t", true, false, "Shift+Tab"),
            (53, "", false, false, "Escape"), (99, "", false, false, "F3"),
            (115, "", false, false, "Home"), (119, "", false, false, "End"),
            (116, "", false, false, "PageUp"), (121, "", false, false, "PageDown"),
            (43, ",", false, false, "Comma"), (47, ".", false, false, "Period"),
            (34, "i", false, false, "I"), (31, "o", false, false, "O"),
            (40, "k", false, false, "K"), (16, "y", false, false, "Y"),
            (32, "u", false, false, "U"), (125, "", false, false, "Down"),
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
        let trainer = try RideSurface(.zero)
        defer { trainer.finish() }
        var shifts = [Int]()
        trainer.shift = { shifts.append($0) }
        for code:UInt16 in [126,125,116,121] {
            for repeated in [false,true] {
                trainer.keyDown(with:NSEvent.keyEvent(with:.keyDown,location:.zero,modifierFlags:[],
                    timestamp:0,windowNumber:0,context:nil,characters:"",charactersIgnoringModifiers:"",
                    isARepeat:repeated,keyCode:code)!)
            }
        }
        precondition(shifts == [1,-1])
        print("PASS Mac key events, modifiers, repeat suppression and UE command header")
    }
}
