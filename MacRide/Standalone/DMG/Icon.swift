import AppKit

// Finder stores the download's custom icon separately from the mounted volume.
guard CommandLine.arguments.count == 3,
      let image = NSImage(contentsOfFile: CommandLine.arguments[1]),
      NSWorkspace.shared.setIcon(image, forFile: CommandLine.arguments[2], options: []) else {
    throw CocoaError(.fileWriteUnknown)
}
