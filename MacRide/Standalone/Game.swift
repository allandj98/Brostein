import AppKit

// Keep the same local diary as Beta 3, without linking its installer.
enum Installation {
    static let home = FileManager.default.urls(for:.applicationSupportDirectory,in:.userDomainMask)[0]
        .appendingPathComponent("no.driv.mac.ride",isDirectory:true)
}

@MainActor
final class PackagedGame: NSObject, NSApplicationDelegate, ObservableObject {
    private var child: Process?
    private var quitting = false
    private let helpers = Bundle.main.bundleURL.appendingPathComponent("Contents/Helpers")
    private var contents: URL { helpers.appendingPathComponent("DrivOslo.app/Contents") }
    var photo: URL { contents.appendingPathComponent("UE/DrivOslo/Content/Rides/RoutePhotos/kongsveien-1.jpg") }

    func start(watts: Int, bridge: URL?, finished: @escaping (String?) -> Void) throws {
        guard child == nil else { throw CocoaError(.executableLoad) }
        let task = Process()
        task.executableURL = contents.appendingPathComponent("MacOS/DrivOslo")
        task.currentDirectoryURL = helpers
        var args = ["-DrivPersona=0", "-RiderHeight=175", "-RiderBuild=1", "-KitBike=0",
                    "-windowed", "-ResX=1440", "-ResY=810", "-ExecCmds=r.PSO.EvictionTime 5",
                    "-nosplash", "-noanalytics", "-saveddirsuffix=KongPilot"]
        var env = ProcessInfo.processInfo.environment
        env["DRIV_STREAM_SIGNAL"] = nil
        env["DRIV_MAC_BRIDGE"] = nil
        if let bridge {
            env["DRIV_MAC_BRIDGE"] = bridge.path
            env["TMPDIR"] = bridge.deletingLastPathComponent().path + "/"
            args += ["-DrivSensorOnly", "-DrivMacBridge=" + bridge.path]
        } else {
            args.append("-DrivManualWatts=\(watts)")
        }
        task.arguments = args
        task.environment = env
        task.standardInput = FileHandle.nullDevice
        task.standardOutput = FileHandle.nullDevice
        task.standardError = FileHandle.nullDevice
        task.terminationHandler = { process in
            DispatchQueue.main.async {
                self.child = nil
                let ok = process.terminationReason == .exit && process.terminationStatus == 0
                finished(ok ? nil : "Spillet stoppet (kode \(process.terminationStatus)).")
                if self.quitting { NSApp.reply(toApplicationShouldTerminate:true) }
                else { NSApp.activate(ignoringOtherApps:true) }
            }
        }
        try task.run()
        child = task
    }

    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool { true }

    func applicationShouldTerminate(_ sender: NSApplication) -> NSApplication.TerminateReply {
        guard let child else { return .terminateNow }
        quitting = true
        if child.isRunning { child.terminate() }
        return .terminateLater
    }
}
