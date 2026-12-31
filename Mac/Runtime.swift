import Foundation

/// Direct source-project rides only. Unreal builds its own editor module in the chosen project.
struct RideRuntime {
    let project: URL
    let engine: URL
    private let tools: URL
    private let franceMaps: [String:String]
    private static let build = "Engine/Build/BatchFiles/Mac/Build.sh"
    private static let editor = "Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
    private static let module = "Source/DrivOslo/"
    private static let projectName = "DrivOslo.uproject"

    init(project: URL, engine: URL, tools: URL = URL(fileURLWithPath: "/usr/bin"), franceMaps: [String:String] = [:]) {
        self.project = project.standardizedFileURL
        self.engine = engine.standardizedFileURL
        self.tools = tools
        self.franceMaps = franceMaps
    }

    private struct Issue: LocalizedError {
        let message: String
        init(_ message: String) { self.message = message }
        var errorDescription: String? { message }
    }

    private static func present(_ file: URL) -> Bool {
        guard file.isFileURL, let info = try? file.resourceValues(forKeys: [.isRegularFileKey, .fileSizeKey]) else {
            return false
        }
        return info.isRegularFile == true && (info.fileSize ?? 0) > 0 && FileManager.default.isReadableFile(atPath: file.path)
    }

    private static func engineReady(_ root: URL) -> Bool {
        let binary = root.appendingPathComponent(editor)
        return present(root.appendingPathComponent(build)) && present(binary)
            && FileManager.default.isExecutableFile(atPath: binary.path)
    }

    static func findEngine() -> URL? {
        let custom = ProcessInfo.processInfo.environment["DRIV_UE"] ?? ""
        for path in [custom, "/Users/Shared/Epic Games/UE_5.9", "/Users/Shared/Epic Games/UE_5.9.0",
                     "/Applications/Epic Games/UE_5.9", "/Applications/Epic Games/UE_5.9.0"] where !path.isEmpty {
            let expanded = (path as NSString).expandingTildeInPath
            guard expanded.hasPrefix("/") else { continue }
            let root = URL(fileURLWithPath: expanded, isDirectory: true).resolvingSymlinksInPath()
            if engineReady(root) { return root }
        }
        return nil
    }

    /// Validate only the selected project. Having a catalog entry or a preview image is insufficient.
    func unavailable(_ id: String, live: LiveSnapshot? = nil, streaming: Bool = false) -> String? {
        let module = Self.module
        var required = [Self.projectName, "Source/DrivOsloEditor.Target.cs", module + "DrivOslo.Build.cs",
                        module + "DrivGameMode.cpp", module + "DrivManual.h",
                        "Content/DrivData/rider.drv", "Content/DrivMaterials/M_DrivColour.uasset"]
        var data: [String] = []
        switch id {
        case "tryvann":
            required.append("Content/DrivData/tryvann.csv")
            data = ["tryvann-tarn.csv"]
        case "kongsveien":
            required.append(module + "Kong/KongDrivGameMode.cpp")
            required += ["kongsveien.csv", "city.bin", "trams.bin", "trees.bin", "rider.drv"].map {
                "Content/Rides/DRIV-Kongsveien/DrivData/" + $0
            }
        case "ghettodromen":
            required += [module + "VelodromePath.h", module + "Velodrome.inl"]
        case "kopparen":
            data = ["kopparen.csv", "kopparen-land.bin"]
        case "lysebotn-opp", "lysebotn-sirdal", "sirdal-lysebotn":
            data = ["lysebotn.csv"]
        case "oslo-3-kings", "oslo-spesial":
            required.append(module + "OsloTour.cpp")
            data = [id + ".csv", id + "-retur.csv", "tryvann-tarn.csv"]
            for leg in ["sorkedalen", "ring3", "grefsen"] + (id == "oslo-spesial" ? ["ekeberg"] : []) {
                data += [leg + ".csv", leg + "-scene.csv"]
            }
        case "sorkedalen", "maridalen", "ring3", "dawn-patrol", "enebakk":
            data = [id + ".csv", id + "-scene.csv"]
            if id == "sorkedalen" { data.append("tryvann-tarn.csv") }
            if id == "enebakk" { data += ["enebakk-stops.csv", "enebakk-roadside.csv"] }
        case "hamar-gasbu", "hamar-tangen":
            required += ["HamarRoad.inl", "HamarScene.inl", "ScenicRoutes.inl"].map { module + $0 }
            data = [id + ".csv", id + (streaming ? ".base" : ".bin"), "hamar-arena.bin", "hamar-flora.bin"]
            if streaming { data.append(id + ".000.dhd") }
            data += (0...5).map { "hamar-extra\($0).bin" }
            if id == "hamar-gasbu" { data.append("gasbu-arena.bin") }
        case "torrox-frigiliana", "torrox-competa", "torrox-gran-vuelta":
            required += ["SpainScene.inl", "SpainLandscape.inl", "SpainPlaces.inl", "SpainGreen.inl",
                         "SpainSigns.inl", "ScenicRoutes.inl"].map { module + $0 }
            let ext = streaming ? ".base" : ".bin"
            data = [id + ".csv", id + ".bin", id + "-green" + ext, id + "-places" + ext, "torrox-relief.bin"]
            if streaming { data.append(id + ".000.dhd") }
        case let key where franceMaps[key] != nil:
            guard let map = franceMaps[key], !streaming else { return "Ugyldig kartvalg." }
            required += ["Network47.h", "Norway47.inl", "FranceScene.inl", "DrivMacBridge.h",
                         "DrivMacUE.h", "DrivMacSample.h"].map { module + $0 }
            required.append("Content/Rides/Maps/" + map + ".dmap")
            data = [key + ".csv", key + ".bin", map + ".bin"]
        default:
            return "Denne ruten er ikke tilgjengelig i Mac-prosjektet."
        }
        func exists(_ path: String) -> Bool {
            if let live = live, live.assets.values.contains(where: { $0.destination == path }) { return true }
            return Self.present(project.appendingPathComponent(path))
        }
        if let missing = required.first(where: { !exists($0) }) {
            return "Mac-prosjektet mangler \(missing)."
        }
        if id != "tryvann" && id != "kongsveien" {
            let mode = project.appendingPathComponent(module + "DrivGameMode.cpp")
            // Network47 reads the exact French ID from the course header.
            let marker = franceMaps[id] == nil ? "\"\(id)\"" : "Course.StartsWith(TEXT(\"fr-\"))"
            guard let code = try? String(contentsOf: mode, encoding: .utf8),
                  code.contains("DrivNorge="), code.contains(marker) else {
                return "Spillkoden i dette Mac-prosjektet støtter ikke denne ruten."
            }
        }
        for file in data where !exists("Content/Rides/Norge/DrivData/" + file) && !exists("Content/DrivData/" + file) {
            return "Mac-prosjektet mangler rutedata for \(file)."
        }
        return nil
    }

    private func run(_ binary: URL, _ arguments: [String], in directory: URL, signal: URL? = nil, failure: String) throws {
        let task = Process()
        task.executableURL = binary
        task.arguments = arguments
        task.currentDirectoryURL = directory
        var environment = ProcessInfo.processInfo.environment
        environment.removeValue(forKey:"DRIV_MAC_BRIDGE")
        environment.removeValue(forKey:"DRIV_STREAM_SIGNAL")
        if let signal = signal { environment["DRIV_STREAM_SIGNAL"] = signal.path }
        if let option = arguments.first(where: { $0.hasPrefix("-DrivMacBridge=") }) {
            let bridge = URL(fileURLWithPath: String(option.dropFirst("-DrivMacBridge=".count)))
            environment["DRIV_MAC_BRIDGE"] = bridge.path
            environment["TMPDIR"] = bridge.deletingLastPathComponent().path + "/"
        }
        task.environment = environment
        task.standardInput = FileHandle.nullDevice
        do {
            try task.run()
        } catch {
            throw Issue("\(failure) \(error.localizedDescription)")
        }
        task.waitUntilExit()
        guard task.terminationReason == .exit && task.terminationStatus == 0 else {
            throw Issue("\(failure) (kode \(task.terminationStatus))")
        }
    }

    /// Blocking. Call off the main thread and dispatch UI updates back to the main queue.
    func launch(_ id: String, watts: Int, bridge: URL? = nil, signal: URL? = nil, status: @escaping (String) -> Void) throws {
        guard (0...1800).contains(watts) else { throw Issue("Velg fra 0 til 1800 watt.") }
        if let reason = unavailable(id,streaming:signal != nil) { throw Issue(reason) }
        guard Self.engineReady(engine) else {
            throw Issue("Velg UE_5.9-mappen med Build.sh og UnrealEditor for Mac.")
        }
        status("Sjekker Xcode og Metal …")
        try run(tools.appendingPathComponent("xcodebuild"), ["-version"], in: project,
                failure: "Åpne Xcode og fullfør oppsettet av utviklerverktøyene.")
        try run(tools.appendingPathComponent("xcrun"), ["--find", "metal"], in: project,
                failure: "Installer Metal Toolchain under Xcode → Settings → Components.")

        let uproject = project.appendingPathComponent(Self.projectName).path
        status("Bygger spillmodulen. Første oppstart kan ta tid.")
        // Pass the fixed script and each argument separately, including paths with spaces.
        try run(URL(fileURLWithPath: "/bin/bash"),
                [engine.appendingPathComponent(Self.build).path, "DrivOsloEditor", "Mac", "Development",
                 "-Project=" + uproject, "-WaitMutex", "-NoHotReloadFromIDE"], in: engine,
                failure: "Unreal klarte ikke å bygge DrivOsloEditor. Sjekk Xcode og prosjektfilene.")

        var level = "/Engine/Maps/Entry"
        if id == "kongsveien" { level += "?game=/Script/DrivOslo.KongDrivGameMode" }
        var args = [uproject, level, "-game", "-DrivManualWatts=\(watts)", "-DrivPersona=0",
                    "-RiderHeight=175", "-RiderBuild=1", "-KitBike=0", "-windowed",
                    "-ResX=1440", "-ResY=810", "-NoSplash"]
        // Keep Metal PSO eviction batches small to avoid stalls every minute.
        if id == "kongsveien" { args.append("-ExecCmds=r.PSO.EvictionTime 5") }
        if id != "tryvann" && id != "kongsveien" { args.append("-DrivNorge=" + id) }
        if let bridge = bridge {
            args.removeAll { $0.hasPrefix("-DrivManualWatts=") }
            args += ["-DrivSensorOnly", "-DrivMacBridge=" + bridge.path]
            status("Tråkk for å starte. Mellomrom setter turen på pause.")
        } else {
            status("Starter Brostein på \(watts) W. Trykk mellomrom når du ser rytteren.")
        }
        try run(engine.appendingPathComponent(Self.editor), args, in: project, signal:signal,
                failure: "Spillet stoppet. Se Saved/Logs/DrivOslo.log i prosjektmappen.")
        status("Spillet er lukket. Du kan velge en ny tur.")
    }
}
