import AppKit

@main
enum Smoke {
    // Run against the actual packaged helper, using its normal shared-memory path.
    // The two synthetic room replies keep this test off the network and out of the diary.
    @MainActor static func groupRide(_ transfer:CourseTransfer, bundle:URL) throws {
        _ = NSApplication.shared
        let surface = try RideSurface(.zero)
        let task = PackagedGame.process(helpers:bundle.appendingPathComponent("Helpers"),
                                        content:transfer,watts:180,bridge:nil)
        defer {
            if task.isRunning { task.terminate(); task.waitUntilExit() }
            surface.finish()
        }
        task.arguments = task.arguments!.filter { !$0.hasPrefix("-saveddirsuffix=") }
            + ["-saveddirsuffix=BrosteinGroupTest" + UUID().uuidString, "-RenderOffscreen",
               "-ForceRes", "-nosound", "-unattended", "-NoCrashDialog"]
        task.environment?["BROSTEIN_VIEW"] = surface.file.path
        PackagedGame.enableGroup(task, route:transfer.files.id)
        var waiting = 0, moved = false, early = false
        var reply:String?
        surface.roomSend = { sample in
            let fields = sample.components(separatedBy:"|")
            guard fields.count == 8, fields[0] == "D2", fields[1] == "tryvann", fields[7] == "1",
                  let metres = Double(fields[2]) else { return }
            if waiting < 4 {
                early = early || metres > 0.01
                waiting += 1
                reply = "G2|999000|2|0|-1|1|0"
            } else {
                moved = metres >= 123 && metres < 160
                reply = "G2|0|2|0|123.000|1|0\n1|Test|126.000|7.000|1|80|180"
            }
        }
        surface.roomReceive = { defer { reply = nil }; return reply }
        try task.run()
        let deadline = Date().addingTimeInterval(90)
        while task.isRunning && !moved && !early && Date() < deadline {
            autoreleasepool { surface.refresh() }
            RunLoop.current.run(until:Date().addingTimeInterval(0.02))
        }
        guard moved && !early else { throw InstallIssue("Tryvann group start or position") }
        print("PASS packaged Tryvann group gate and 123 m placement with synthetic room replies")
    }

    @MainActor static func main() throws {
        let bundle = URL(fileURLWithPath:CommandLine.arguments[1]).appendingPathComponent("Contents")
        let fm = FileManager.default
        let root = Installation.cache.appendingPathComponent("Brostein test " + UUID().uuidString)
        defer { try? fm.removeItem(at:root) }
        let install = try Installation.load(bundle.appendingPathComponent("Resources/Routes"),root:root)
        var recent = [String]()
        var streams = 0
        for route in install.snapshot.manifest.routes {
            let transfer = try install.transfer(route.id)
            defer { transfer.finish() }
            try transfer.prepare { _ in }
            if route.id == "tryvann" && CommandLine.arguments.contains("--group") {
                try groupRide(transfer,bundle:bundle)
            }
            let plan = transfer.files
            recent = [route.id] + recent.prefix(1)
            let saved = try Data(contentsOf:root.appendingPathComponent("recent-routes.json"))
            guard try JSONDecoder().decode([String].self,from:saved) == recent else { throw InstallIssue("cache") }
            print("OK",route.id,plan.groups.count)
            if CommandLine.arguments.contains("--launch") {
                let task = PackagedGame.process(helpers:bundle.appendingPathComponent("Helpers"),content:transfer,watts:180,bridge:nil)
                let log = root.appendingPathComponent(route.id + ".log")
                task.arguments = task.arguments!.filter { !$0.hasPrefix("-saveddirsuffix=") }
                task.arguments! += ["-saveddirsuffix=BrosteinSmoke" + UUID().uuidString,"-nullrhi","-nosound","-unattended","-NoCrashDialog","-FORCELOGFLUSH","-stdout","-FullStdOutLogOutput"]
                fm.createFile(atPath:log.path,contents:nil)
                let output = try FileHandle(forWritingTo:log)
                defer { try? output.close() }
                task.standardOutput = output
                task.standardError = output
                try task.run()
                var ready = false
                for _ in 0..<300 {
                    Thread.sleep(forTimeInterval:0.1)
                    let text = (try? String(contentsOf:log,encoding:.utf8)) ?? ""
                    if text.contains("DRIV: Ride ready.") {
                        if let signal = transfer.signal {
                            let row = try? String(contentsOf:signal,encoding:.utf8)
                            guard row?.hasPrefix(route.id + "\t") == true else { continue }
                        }
                        ready = text.contains("Game class is 'KongDrivGameMode'") == (route.id == "kongsveien")
                        break
                    }
                    if !task.isRunning || text.contains("Error: DRIV:") { break }
                }
                if task.isRunning { task.terminate() }
                task.waitUntilExit()
                // Confirm that UE kept the tracker active through startup.
                let logText = try String(contentsOf:log,encoding:.utf8)
                let tracking = logText.contains("LogInit: LLM enabled CsvWriter: off TraceWriter: off")
                if !ready || !tracking || task.terminationStatus != 0 {
                    print("Ready",ready,"LLM",tracking,"exit",task.terminationStatus)
                    print("FAILED",route.id)
                    try? fm.copyItem(at:log,to:URL(fileURLWithPath:route.id+".log"))
                    throw InstallIssue(route.id)
                } else { print("READY",route.id) }
            }
            if transfer.signal != nil {
                streams += 1
                for n in plan.groups.indices {
                    transfer.update("\(route.id)\t\(n*plan.step)\t10\t0\t1")
                }
            }
            for file in plan.all {
                try file.verify(Data(contentsOf:install.project.appendingPathComponent(file.destination)))
            }
            fflush(stdout)
        }
        let first = try install.transfer(recent[0])
        defer { first.finish() }
        let file = first.files.start[0]
        let target = install.project.appendingPathComponent(file.destination)
        try Data([0]).write(to:target,options:.atomic)
        try first.prepare { _ in }
        try file.verify(Data(contentsOf:target))
        print("Repaired corrupt cache")
        guard streams == 5 else { throw InstallIssue("stream count") }
    }
}
