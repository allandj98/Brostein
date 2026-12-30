import Foundation

enum Checks {
    @MainActor static func run() throws {
        func check(_ ok:Bool,_ reason:String) throws {
            if !ok { throw InstallIssue("Test failed · "+reason) }
        }
        setbuf(stdout,nil)
        try Trainer.check()
        let account = RideAccount()
        account.startGuest()
        try check(account.isGuest && account.isLoggedIn && RideDiary(account.profileID) == nil, "guest")
        account.signOut()
        try check(!account.isLoggedIn && account.profileID.isEmpty,"sign out")
        let fm = FileManager.default
        let root = fm.temporaryDirectory.appendingPathComponent("DRIV test "+UUID().uuidString,isDirectory:true)
        try fm.createDirectory(at:root,withIntermediateDirectories:false,attributes:[.posixPermissions:0o700])
        defer { try? fm.removeItem(at:root) }
        let archive = CommandLine.arguments.count == 3 ? URL(fileURLWithPath:CommandLine.arguments[2]) : nil
        let app = try Installation.prepare(root:root,testArchive:archive,fresh:true) { print($0) }
        try check(!app.snapshot.offline && app.snapshot.manifest.routes.count == 19,"fresh routes")
        let all = app.plans.values
        try check(all.count == 19 && all.filter { $0.step > 0 }.count == 5,"stream catalog")
        try check(app.snapshot.assets.values.allSatisfy { $0.visual },"preview scope")
        let candidate = app.project.appendingPathComponent("Content/Rides")
        let onDisk = fm.enumerator(at: candidate,includingPropertiesForKeys:nil)!
        for case let url as URL in onDisk {
            try check(!["dmap","base","dhd","bin"].contains(url.pathExtension),"route file fetched before selection")
        }
        print("PASS menu has 19 choices and zero terrain, atlas or detail downloads")
        let bad = try app.transfer("ghettodromen") { _,_ in Data([0]) }
        var rejected = false
        do { try bad.prepare { _ in } } catch { rejected = true }
        try check(rejected,"invalid selected data must not be installed")
        let track = try app.transfer("ghettodromen")
        try track.prepare { _ in }
        track.finish()
        let trackURL = app.project.appendingPathComponent(track.files.start[0].destination)
        try check(fm.fileExists(atPath:trackURL.path),"small route installed")
        print("PASS first selection only downloads \(track.files.startBytes) bytes of route data")
        let unknown = app.project.appendingPathComponent("Source/Extra.cpp")
        try Data("Unexpected".utf8).write(to:unknown)
        let pkg = try Package.load()
        var refused = false
        do { try pkg.checkProject(app.project) } catch is InstallIssue { refused = true }
        try check(refused,"unknown code rejected")
        try fm.removeItem(at:unknown)
        let marker = app.project.appendingPathComponent("Binaries/build-marker")
        try fm.createDirectory(at:marker.deletingLastPathComponent(),withIntermediateDirectories:true)
        try Data("Cached".utf8).write(to:marker)
        let cached = try Installation.prepare(root:root,offline:true) { _ in }
        try check(cached.snapshot.offline && cached.project == app.project && fm.fileExists(atPath:marker.path),"offline restart")
        let replay = try cached.transfer("ghettodromen")
        try replay.prepare { _ in }
        replay.finish()
        let cold = try cached.transfer("enebakk")
        var unavailable = false
        do { try cold.prepare { _ in } } catch { unavailable = true }
        try check(unavailable,"uncached route offline")
        print("PASS offline restart, cached ride, corrupt transfer rejection and uncached ride offline")
        let mine = RideDiary(UUID().uuidString,storage:root)!
        let other = RideDiary(UUID().uuidString,storage:root)!
        let sensor = try SensorSession(name:"Tryvann",diary:mine)
        try sensor.sample(250,89,145,true)
        let input = sensor.directory.appendingPathComponent("input.csv")
        let row = try String(contentsOf:input,encoding:.utf8)
        try check(row.hasSuffix(",250,89,145,1\n"),"trainer row")
        // Assert the game invocation without requiring Epic software on the CI host.
        let ue = root.appendingPathComponent("Mock engine")
        func tool(_ name:String, _ script:String) throws {
            let url = ue.appendingPathComponent(name)
            try fm.createDirectory(at:url.deletingLastPathComponent(),withIntermediateDirectories:true)
            try Data(("#!/bin/bash\nset -eu\n"+script+"\n").utf8).write(to:url)
            try fm.setAttributes([.posixPermissions:0o700],ofItemAtPath:url.path)
        }
        try tool("xcrun", "test \"$*\" = '--find metal'")
        try tool("xcodebuild", "test \"$1\" = -version")
        try tool("Engine/Build/BatchFiles/Mac/Build.sh", "test \"$1\" = DrivOsloEditor")
        try tool("Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor", """
        [[ "$*" == *-DrivSensorOnly* && "$*" != *-DrivManualWatts=* ]] || exit 1
        [[ "$*" == *"-DrivMacBridge=$DRIV_MAC_BRIDGE"* ]] || exit 2
        if [[ "$2" == *KongDrivGameMode ]]; then
            [[ "$*" == *"-ExecCmds=r.PSO.EvictionTime 5"* ]] || exit 3
        else
            [[ "$*" != *"r.PSO.EvictionTime"* ]] || exit 4
        fi
        test -f "$DRIV_MAC_BRIDGE/input.csv"
        if [[ "$*" == *"-DrivNorge=hamar-"* || "$*" == *"-DrivNorge=torrox-"* ]]; then
            test -n "$DRIV_STREAM_SIGNAL"
        fi
        echo '5.0,25.4,250,89,145,0' > "$DRIV_MAC_BRIDGE/stats.csv"
        """)
        let runtime = RideRuntime(project:app.project,engine:ue,tools:ue)
        for route in app.snapshot.manifest.routes {
            let content = try app.transfer(route.id)
            defer { content.finish() }
            try content.prepare { _ in }
            if content.signal != nil {
                let plan = content.files
                let idle = "\(route.id)\t0\t9\t0\t0"
                let move = "\(route.id)\t0\t9\t0\t1"
                let ahead = plan.ahead(move)
                try check(plan.ahead(idle).isEmpty && !ahead.isEmpty && ahead.count < plan.groups.count-1 &&
                          plan.ahead("other\t0\t1\t0\t1").isEmpty,"bounded look-ahead")
                let next = app.project.appendingPathComponent(ahead[0].destination)
                try check(!fm.fileExists(atPath:next.path),"no eager detail download")
                content.update(move)
                let detailBytes = try Data(contentsOf:next)
                try ahead[0].verify(detailBytes)
                try check(detailBytes.starts(with:Data("DHD1".utf8)),"Unreal detail format")
                let last = app.project.appendingPathComponent(plan.groups.last!.destination)
                try check(!fm.fileExists(atPath:last.path),"distant detail fetched at start")
                print("PASS streamed \(route.id) · \(plan.startBytes) start bytes · \(ahead.count) detail groups on movement")
            }
            try runtime.launch(route.id,watts:0,bridge:sensor.directory,signal:content.signal) { _ in }
        }
        try check(!fm.fileExists(atPath:trackURL.path),"early cache evicted")
        print("PASS two-route cache rotation")
        try sensor.sample(350,84,160,false)
        let stopped = try String(contentsOf:input,encoding:.utf8)
        try check(stopped.hasSuffix(",0,0,0,0\n"),"lost signal")
        try sensor.end(normal:true)
        try check(mine.read().first?.average == 250 && mine.read().first?.saved == true &&
                  mine.read().count == 1 && other.read().isEmpty && !fm.fileExists(atPath:input.path),"diary")
        print("PASS 19 simulated editor starts, trainer handoff, disconnect, guest and isolated local diary")
    }
}
