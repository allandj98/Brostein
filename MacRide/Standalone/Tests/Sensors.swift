import Foundation

// Exercise the actual sandboxed helper. No Bluetooth device or account is opened.
@main enum SensorCheck {
    @MainActor static func main() {
        do { try check() }
        catch { print(error); exit(1) }
    }

    @MainActor static func check() throws {
        guard CommandLine.arguments.count == 2 else { throw InstallIssue("Expected Brostein.app") }
        try Trainer.check()
        let fm = FileManager.default
        let bundle = URL(fileURLWithPath:CommandLine.arguments[1]).appendingPathComponent("Contents")
        let root = Installation.cache.appendingPathComponent("Sensor check " + UUID().uuidString)
        defer { try? fm.removeItem(at:root) }
        let install = try Installation.load(bundle.appendingPathComponent("Resources/Routes"),root:root)
        let transfer = try install.transfer("tryvann")
        defer { transfer.finish() }
        try transfer.prepare { _ in }
        let helpers = bundle.appendingPathComponent("Helpers")
        let manual = PackagedGame.process(helpers:helpers,content:transfer,watts:180,bridge:nil)
        guard manual.environment?["DRIV_MAC_BRIDGE"] == nil,
              manual.arguments?.contains("-DrivManualWatts=180") == true else {
            throw InstallIssue("Manual ride requested a sensor")
        }
        let storage = fm.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        defer { try? fm.removeItem(at:storage) }
        let mine = RideDiary(UUID().uuidString,storage:storage)!
        let other = RideDiary(UUID().uuidString,storage:storage)!
        guard RideDiary("",storage:storage) == nil else { throw InstallIssue("Guest diary") }
        for diary in [nil,mine] {
            let session = try SensorSession(name:"Tryvann",diary:diary)
            let task = PackagedGame.process(helpers:helpers,content:transfer,watts:0,bridge:session.directory)
            defer {
                if task.isRunning { task.terminate(); task.waitUntilExit() }
                try? fm.removeItem(at:session.directory)
            }
            task.arguments = task.arguments!.filter { !$0.hasPrefix("-saveddirsuffix=") }
                + ["-saveddirsuffix=BrosteinSensorTest","-nullrhi","-nosound","-unattended","-NoCrashDialog"]
            try task.run()
            let stats = session.directory.appendingPathComponent("stats.csv")
            func awaitState(_ watts:Int, paused:Bool) throws -> [String] {
                let limit = Date().addingTimeInterval(25)
                while task.isRunning && Date() < limit {
                    try session.sample(watts,85,140,watts>0)
                    Thread.sleep(forTimeInterval:0.15)
                    guard let text = try? String(contentsOf:stats,encoding:.utf8) else { continue }
                    let fields = text.trimmingCharacters(in:.whitespacesAndNewlines).components(separatedBy:",")
                    if fields.count == 6, fields[2] == String(watts), fields[5] == (paused ? "1" : "0"),
                       (Double(fields[0]) ?? 0) >= 2, (Double(fields[1]) ?? 0) > 0 { return fields }
                }
                print("stats present",fm.fileExists(atPath:stats.path),session.result.seconds,session.result.metres)
                throw InstallIssue("Missing game telemetry at \(watts) W")
            }
            _ = try awaitState(250,paused:false)
            let stopped = try awaitState(0,paused:true)
            let connected = try awaitState(210,paused:true)
            guard stopped.prefix(2) == connected.prefix(2) else { throw InstallIssue("Unwanted restart") }
            task.terminate()
            task.waitUntilExit()
            try session.end(normal:task.terminationStatus == 0)
            guard task.terminationStatus == 0, !fm.fileExists(atPath:session.directory.path),
                  other.read().isEmpty, mine.read().count == (diary == nil ? 0 : 1),
                  diary == nil || mine.read().first?.saved == true else { throw InstallIssue("Session cleanup") }
            print("PASS packaged start, movement, dropout, paused reconnect and cleanup",diary == nil ? "guest" : "profile")
        }
    }
}
