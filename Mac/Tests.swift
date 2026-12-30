import Foundation

/// Compile with Runtime.swift. All fixture files and subprocesses are isolated from real projects.
@main
struct RuntimeTests {
    static func main() throws {
        let fm = FileManager.default
        let root = fm.temporaryDirectory.appendingPathComponent("DRIV-test-" + UUID().uuidString)
        let project = root.appendingPathComponent("Per's DRIV ; ø")
        let engine = root.appendingPathComponent("Epic Games/UE_5.9")
        let tools = root.appendingPathComponent("test tools")
        try fm.createDirectory(at: root, withIntermediateDirectories: true)
        defer { try? fm.removeItem(at: root) }

        func write(_ base: URL, _ name: String, _ text: String = "fixture") throws {
            let file = base.appendingPathComponent(name)
            try fm.createDirectory(at: file.deletingLastPathComponent(), withIntermediateDirectories: true)
            try Data(text.utf8).write(to: file)
        }
        func script(_ base: URL, _ name: String, _ body: String) throws {
            try write(base, name, "#!/bin/sh\nset -eu\n" + body + "\n")
            try fm.setAttributes([.posixPermissions: 0o755], ofItemAtPath: base.appendingPathComponent(name).path)
        }
        func args(_ base: URL, _ name: String) throws -> [String] {
            try String(contentsOf: base.appendingPathComponent(name), encoding: .utf8)
                .split(separator: "\n").map { String($0) }
        }

        let runtime = RideRuntime(project: project, engine: engine, tools: tools)
        let module = "Source/DrivOslo/"
        let data = "Content/Rides/Norge/DrivData/"
        let direct = ["ghettodromen", "kopparen", "lysebotn-opp", "lysebotn-sirdal", "sirdal-lysebotn",
                      "sorkedalen", "maridalen", "ring3", "dawn-patrol", "enebakk", "oslo-3-kings", "oslo-spesial"]
        let newer = ["hamar-gasbu", "hamar-tangen", "torrox-competa", "torrox-gran-vuelta", "torrox-frigiliana"]
        func mode(_ ids: [String]) throws {
            try write(project, module + "DrivGameMode.cpp", "DrivNorge=\n" + ids.map { "\"\($0)\"" }.joined(separator: "\n"))
        }
        precondition(runtime.unavailable("tryvann") != nil)
        for file in ["DrivOslo.uproject", "Source/DrivOsloEditor.Target.cs", "Content/DrivData/rider.drv",
                     "Content/DrivData/tryvann.csv", "Content/DrivMaterials/M_DrivColour.uasset"] {
            try write(project, file)
        }
        for file in ["DrivOslo.Build.cs", "DrivManual.h", "VelodromePath.h", "Velodrome.inl",
                     "OsloTour.cpp", "Kong/KongDrivGameMode.cpp"] { try write(project, module + file) }
        for file in ["city.bin", "trams.bin", "trees.bin", "kongsveien.csv", "rider.drv"] {
            try write(project, "Content/Rides/DRIV-Kongsveien/DrivData/" + file)
        }
        for file in ["tryvann-tarn.csv", "kopparen.csv", "kopparen-land.bin", "lysebotn.csv",
                     "oslo-3-kings.csv", "oslo-3-kings-retur.csv", "oslo-spesial.csv", "oslo-spesial-retur.csv",
                     "enebakk-stops.csv", "enebakk-roadside.csv"] { try write(project, data + file) }
        for id in ["sorkedalen", "maridalen", "ring3", "dawn-patrol", "enebakk", "ekeberg", "grefsen"] {
            try write(project, data + id + ".csv")
            try write(project, data + id + "-scene.csv")
        }
        try mode(direct)
        for id in direct + ["tryvann", "kongsveien"] { precondition(runtime.unavailable(id) == nil, id) }
        for id in newer + ["oslo-free", "trollstigen", "dalsnibba", "../tryvann"] {
            precondition(runtime.unavailable(id) != nil, id)
        }

        for file in ["HamarRoad.inl", "HamarScene.inl", "ScenicRoutes.inl", "SpainScene.inl", "SpainGreen.inl",
                     "SpainPlaces.inl", "SpainLandscape.inl", "SpainSigns.inl"] { try write(project, module + file) }
        for id in newer {
            try write(project, data + id + ".csv")
            try write(project, data + id + ".bin")
            if id.hasPrefix("torrox-") {
                try write(project, data + id + "-green.bin")
                try write(project, data + id + "-places.bin")
            }
        }
        for i in 0...5 { try write(project, data + "hamar-extra\(i).bin") }
        for file in ["hamar-flora.bin", "hamar-arena.bin"] { try write(project, data + file) }
        precondition(runtime.unavailable("hamar-tangen") != nil, "Old game code must not accept new routes")
        try mode(direct + newer)
        precondition(runtime.unavailable("hamar-gasbu") != nil)
        precondition(runtime.unavailable("torrox-competa") != nil)
        try write(project, data + "gasbu-arena.bin")
        try write(project, data + "torrox-relief.bin")
        for id in newer { precondition(runtime.unavailable(id) == nil, id) }

        func mustFail(_ id: String, _ watts: Int, _ expected: String) {
            do {
                try runtime.launch(id, watts: watts) { _ in }
                fatalError("Unexpected launch: \(id)")
            } catch {
                precondition(error.localizedDescription.contains(expected), error.localizedDescription)
            }
        }
        mustFail("tryvann", -1, "1800")
        mustFail("tryvann", 1801, "1800")
        mustFail("unknown", 251, "ruten")
        mustFail("tryvann", 251, "UE_5.9")
        let build = "Engine/Build/BatchFiles/Mac/Build.sh"
        let editor = "Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
        try script(tools, "xcodebuild", #"[ "$1" = "-version" ]"#)
        try script(tools, "xcrun", #"[ "$1" = "--find" ] && [ "$2" = "metal" ]"#)
        try script(engine, build, "exit 7")
        try script(engine, editor, #"printf '%s\n' "$@" > play.args"#)
        mustFail("tryvann", 251, "kode 7")
        precondition(!fm.fileExists(atPath: project.appendingPathComponent("play.args").path))
        try script(engine, build, #"printf '%s\n' "$@" > build.args"#)
        let uproject = runtime.project.appendingPathComponent("DrivOslo.uproject").path
        for (id, watts) in [("tryvann", 0), ("kongsveien", 1800), ("oslo-3-kings", 251),
                            ("hamar-gasbu", 300), ("torrox-gran-vuelta", 400)] {
            var messages: [String] = []
            try runtime.launch(id, watts: watts) { messages.append($0) }
            let compiled = try args(engine, "build.args")
            precondition(compiled == ["DrivOsloEditor", "Mac", "Development", "-Project=" + uproject,
                                       "-WaitMutex", "-NoHotReloadFromIDE"])
            let played = try args(project, "play.args")
            let modeSuffix = id == "kongsveien" ? "?game=/Script/DrivOslo.KongDrivGameMode" : ""
            var expected = [uproject, "/Engine/Maps/Entry" + modeSuffix, "-game", "-DrivManualWatts=\(watts)",
                            "-DrivPersona=0", "-RiderHeight=175", "-RiderBuild=1", "-KitBike=0", "-windowed",
                            "-ResX=1440", "-ResY=810", "-NoSplash"]
            if id == "kongsveien" { expected.append("-ExecCmds=r.PSO.EvictionTime 5") }
            if id != "kongsveien" && id != "tryvann" { expected.append("-DrivNorge=" + id) }
            precondition(played == expected, id)
            precondition(messages.count == 4 && messages.last?.contains("lukket") == true)
        }
        try script(engine, editor, "exit 3")
        mustFail("tryvann", 251, "kode 3")
        try LiveTests.run(root)
        print("PASS: 14 legacy routes, 5 conditional routes, build and direct ride arguments, failure paths")
    }
}
