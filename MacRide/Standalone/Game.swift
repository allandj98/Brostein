import AppKit

@MainActor
final class PackagedGame: NSObject, NSApplicationDelegate, ObservableObject {
    private var child: Process?
    private var quitting = false
    private let helpers = Bundle.main.bundleURL.appendingPathComponent("Contents/Helpers")
    func start(content: CourseTransfer, watts: Int, bridge: URL?, finished: @escaping (String?) -> Void) throws {
        guard child == nil else { throw CocoaError(.executableLoad) }
        let task = Self.process(helpers:helpers,content:content,watts:watts,bridge:bridge)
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

    static func process(helpers:URL,content:CourseTransfer,watts:Int,bridge:URL?) -> Process {
        let task = Process()
        task.executableURL = helpers.appendingPathComponent("DrivOslo.app/Contents/MacOS/DrivOslo")
        task.currentDirectoryURL = helpers
        var args = ["-DrivPersona=0", "-RiderHeight=175", "-RiderBuild=1", "-KitBike=0",
                    "-windowed", "-ResX=1440", "-ResY=810",
                    "-nosplash", "-noanalytics", "-saveddirsuffix=Brostein"]
        var env = ProcessInfo.processInfo.environment
        let id = content.files.id
        let level = "/Engine/Maps/Entry"
        // UE 5.9's default cache clips daylight above 12 EV. Offset the
        // lighting cache to cover -4...16 EV without changing camera exposure.
        var rendering = ["r.EyeAdaptation.CachedLightingPreExposure=8"]
        if id == "kongsveien" {
            args.insert(level + "?game=/Script/DrivOslo.KongDrivGameMode",at:0)
            args.append("-ExecCmds=r.PSO.EvictionTime 5")
            // Large procedural city meshes span many VSM levels. Limit the
            // marking work to five levels, keeping a 655 m outer radius.
            rendering += ["r.Shadow.Virtual.Clipmap.FirstLevel=11",
                          "r.Shadow.Virtual.Clipmap.LastLevel=15"]
        } else {
            args.insert(level,at:0)
            if id != "tryvann" { args.append("-DrivNorge=" + id) }
        }
        args.append("-DPCVars=" + rendering.joined(separator:","))
        env["BROSTEIN_CONTENT"] = content.install.project.appendingPathComponent("Content").path
        env["DRIV_STREAM_SIGNAL"] = content.signal?.path
        env["DRIV_MAC_BRIDGE"] = nil
        env["BROSTEIN_SENSOR_ROOT"] = nil
        if let bridge {
            env["DRIV_MAC_BRIDGE"] = bridge.path
            env["BROSTEIN_SENSOR_ROOT"] = Installation.cache.path
            args += ["-DrivSensorOnly", "-DrivMacBridge=" + bridge.path]
        } else {
            args.append("-DrivManualWatts=\(watts)")
        }
        task.arguments = args
        task.environment = env
        task.standardInput = FileHandle.nullDevice
        task.standardOutput = FileHandle.nullDevice
        task.standardError = FileHandle.nullDevice
        return task
    }

    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool { true }

    func applicationShouldTerminate(_ sender: NSApplication) -> NSApplication.TerminateReply {
        guard let child else { return .terminateNow }
        quitting = true
        if child.isRunning { child.terminate() }
        return .terminateLater
    }
}
