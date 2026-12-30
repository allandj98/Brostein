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
        print("PASS initial project, live updates and 19 local routes")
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
        print("PASS offline restart preserves the built game")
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
        test -f "$DRIV_MAC_BRIDGE/input.csv"
        echo '5.0,25.4,250,89,145,0' > "$DRIV_MAC_BRIDGE/stats.csv"
        """)
        let runtime = RideRuntime(project:app.project,engine:ue,tools:ue)
        for route in app.snapshot.manifest.routes {
            try runtime.launch(route.id,watts:0,bridge:sensor.directory) { _ in }
        }
        try sensor.sample(350,84,160,false)
        let stopped = try String(contentsOf:input,encoding:.utf8)
        try check(stopped.hasSuffix(",0,0,0,0\n"),"lost signal")
        try sensor.end(normal:true)
        try check(mine.read().first?.average == 250 && mine.read().first?.saved == true &&
                  mine.read().count == 1 && other.read().isEmpty && !fm.fileExists(atPath:input.path),"diary")
        print("PASS 19 simulated editor starts, trainer handoff, disconnect, guest and isolated local diary")
    }
}
