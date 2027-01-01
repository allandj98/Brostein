import Foundation

@main
enum Smoke {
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
                if !ready {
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
