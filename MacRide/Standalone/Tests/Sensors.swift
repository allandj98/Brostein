import Foundation

// Exercise the actual sandboxed helper. No Bluetooth device or account is opened.
@main enum SensorCheck {
    @MainActor static func main() {
        do { try check() }
        catch { print(error); exit(1) }
    }

    @MainActor static func check() throws {
        let all = CommandLine.arguments.count == 3 && CommandLine.arguments.last == "--all"
        guard CommandLine.arguments.count == 2 || all else { throw InstallIssue("Expected Brostein.app [--all]") }
        try Trainer.check()
        let fm = FileManager.default
        let bundle = URL(fileURLWithPath:CommandLine.arguments[1]).appendingPathComponent("Contents")
        let root = Installation.cache.appendingPathComponent("Sensor check " + UUID().uuidString)
        defer { try? fm.removeItem(at:root) }
        let install = try Installation.load(bundle.appendingPathComponent("Resources/Routes"),root:root)
        for route in install.snapshot.manifest.routes where all || route.id == "tryvann" {
            try ride(install, bundle:bundle, id:route.id, title:route.title)
        }
    }

    @MainActor static func ride(_ install:Installation, bundle:URL, id:String, title:String) throws {
        let fm = FileManager.default
        print("Testing",id)
        fflush(stdout)
        let transfer = try install.transfer(id)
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
        var existing = ResultLog(id:UUID(), started:Date(), route:"Existing")
        existing.seconds = 60
        existing.saved = true
        try other.save(existing)
        let original = try Data(contentsOf:other.folder.appendingPathComponent(existing.id.uuidString + ".json"))
        guard RideDiary("guest",storage:storage) == nil, RideDiary("",storage:storage) == nil else { throw InstallIssue("Guest diary") }
        for diary in [nil,mine] {
            let session = try SensorSession(name:title,diary:diary)
            let task = PackagedGame.process(helpers:helpers,content:transfer,watts:0,bridge:session.directory)
            defer {
                if task.isRunning { task.terminate(); task.waitUntilExit() }
                try? fm.removeItem(at:session.directory)
            }
            task.arguments = task.arguments!.filter { !$0.hasPrefix("-saveddirsuffix=") }
                + ["-saveddirsuffix=BrosteinSensorTest" + session.result.id.uuidString,"-nullrhi","-nosound","-unattended","-NoCrashDialog"]
            try task.run()
            let stats = session.directory.appendingPathComponent("stats.csv")
            func awaitState(_ watts:Int, paused:Bool, silent:Bool = false) throws -> [String] {
                let limit = Date().addingTimeInterval(25)
                while task.isRunning && Date() < limit {
                    if !silent { try session.sample(watts,85,140,watts>0) }
                    Thread.sleep(forTimeInterval:0.15)
                    guard let text = try? String(contentsOf:stats,encoding:.utf8) else { continue }
                    let fields = text.trimmingCharacters(in:.whitespacesAndNewlines).components(separatedBy:",")
                    if fields.count == 14, fields[2] == String(watts), fields[5] == (paused ? "1" : "0"),
                       (Double(fields[0]) ?? 0) >= 2, (Double(fields[1]) ?? 0) > 0 { return fields }
                }
                print("Last sample", (try? String(contentsOf:stats,encoding:.utf8)) ?? "missing")
                throw InstallIssue("Missing game telemetry at \(watts) W")
            }
            _ = try awaitState(250,paused:false)
            // Test explicit disconnect as guest and a stalled producer as profile.
            let stopped = try awaitState(0,paused:true,silent:diary != nil)
            let connected = try awaitState(210,paused:true)
            guard stopped.prefix(2) == connected.prefix(2) else { throw InstallIssue("Unwanted restart") }
            task.terminate()
            task.waitUntilExit()
            try session.end(normal:task.terminationStatus == 0)
            guard task.terminationStatus == 0, !fm.fileExists(atPath:session.directory.path),
                  other.read().map({$0.id}) == [existing.id],
                  try Data(contentsOf:other.folder.appendingPathComponent(existing.id.uuidString + ".json")) == original,
                  mine.read().count == (diary == nil ? 0 : 1),
                  diary == nil || (mine.read().first?.saved == true && mine.read().first?.route == title) else { throw InstallIssue("Session cleanup") }
            print("PASS packaged start, movement, dropout, paused reconnect and cleanup",diary == nil ? "guest" : "profile")
        }
    }
}
