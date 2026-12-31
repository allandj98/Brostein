import Foundation
import AppKit

/// The signed app bundles only the menu, previews and checksums. The first
/// selected French course installs the complete France region in its own cache.
struct France: Decodable {
    struct Card: Decodable {
        let area: String
        let photo: Data
        let routes: [Route]
        var primary: Route { routes[0] }
    }
    let package: Package
    let cards: [Card]

    var maps: [String:String] {
        var result = [String:String]()
        for card in cards {
            for route in card.routes { result[route.id] = card.area + "48" }
        }
        return result
    }
    func card(_ id:String) -> Card? {
        cards.first { $0.routes.contains { $0.id == id } }
    }

    static func load() throws -> Self {
        guard let file = Bundle.main.url(forResource:"France",withExtension:"json") else {
            throw InstallIssue("Mangler rutelisten for Frankrike. Last ned Brostein på nytt.")
        }
        let france = try JSONDecoder().decode(Self.self,from:Data(contentsOf:file))
        let pkg = france.package
        let ids = france.cards.flatMap { $0.routes.map { $0.id } }
        let regions: Set<String> = ["paris","roubaix","azur","ventoux","oisans","galibier"]
        guard pkg.tag == "mac-ride-beta-5", (1...500_000_000).contains(pkg.size),
              pkg.sha256.range(of:"^[0-9a-f]{64}$",options:.regularExpression) != nil,
              france.cards.count == 16, Set(france.cards.map { $0.area }) == regions,
              ids == pkg.ids, ids.count == 28, Set(ids).count == 28,
              ids.allSatisfy({ $0.range(of:"^fr-[a-z0-9-]+$",options:.regularExpression) != nil })
        else { throw InstallIssue("Ukjent prosjektversjon for Frankrike.") }
        for card in france.cards {
            guard !card.routes.isEmpty,
                  pkg.files["Content/Rides/RoutePhotos/\(card.primary.id)-1.jpg"] == liveDigest(card.photo),
                  pkg.files["Content/Rides/Maps/\(card.area)48.dmap"] != nil,
                  pkg.files["Content/Rides/Norge/DrivData/\(card.area)48.bin"] != nil else {
                throw InstallIssue("Et fransk rutekort mangler kart eller bilde.")
            }
            for route in card.routes {
                let base = "Content/Rides/Norge/DrivData/" + route.id
                guard route.distance_m > 0, route.ascent_m >= 0, !route.title.isEmpty,
                      pkg.files[base + ".csv"] != nil, pkg.files[base + ".bin"] != nil else {
                    throw InstallIssue("Mangler rutedata for \(route.title).")
                }
            }
        }
        return france
    }

    func prepare(engine:URL, root:URL = Installation.home, testArchive:URL? = nil,
                 offline:Bool = false, tools:URL = URL(fileURLWithPath:"/usr/bin"),
                 status:(String)->Void) throws -> RideRuntime {
        let folder = try package.install(root:root,testArchive:testArchive,offline:offline,status:status)
        return RideRuntime(project:folder,engine:engine,tools:tools,franceMaps:maps)
    }
}

extension Checks {
    /// Exercise the same installer, game arguments and local sensor protocol
    /// used by the app. CI does not have the Epic engine or a physical trainer.
    @MainActor static func france(_ archive: URL) throws {
        func check(_ ok:Bool, _ reason:String) throws {
            if !ok { throw InstallIssue("France check failed · " + reason) }
        }
        let fm = FileManager.default
        let root = fm.temporaryDirectory.appendingPathComponent("France test " + UUID().uuidString,isDirectory:true)
        try fm.createDirectory(at:root,withIntermediateDirectories:false,attributes:[.posixPermissions:0o700])
        defer { try? fm.removeItem(at:root) }
        let fr = try France.load()
        let standard = try Package.load()
        try check(Set(standard.ids).isDisjoint(with:Set(fr.package.ids)) && standard.ids.count + fr.cards.count == 35,
                  "legacy catalog overlap")
        try check(fr.cards.allSatisfy { NSImage(data:$0.photo) != nil }, "preview decoding")
        let ue = root.appendingPathComponent("Mock engine",isDirectory:true)
        func tool(_ name:String,_ script:String) throws {
            let file = ue.appendingPathComponent(name)
            try fm.createDirectory(at:file.deletingLastPathComponent(),withIntermediateDirectories:true)
            try Data(("#!/bin/bash\nset -eu\n" + script + "\n").utf8).write(to:file)
            try fm.setAttributes([.posixPermissions:0o700],ofItemAtPath:file.path)
        }
        try tool("xcrun", "test \"$*\" = '--find metal'")
        try tool("xcodebuild", "test \"$1\" = -version")
        try tool("Engine/Build/BatchFiles/Mac/Build.sh", "test \"$1\" = DrivOsloEditor")
        try tool("Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor", """
        test -f "$1"
        test "$2" = /Engine/Maps/Entry
        if [[ "$*" == *-DrivSensorOnly* ]]; then
          [[ "$*" == *"-DrivMacBridge=$DRIV_MAC_BRIDGE"* && "$*" != *-DrivManualWatts=* ]] || exit 2
          test -f "$DRIV_MAC_BRIDGE/input.csv"
          echo '5.0,25.4,250,89,145,0' > "$DRIV_MAC_BRIDGE/stats.csv"
        else
          [[ "$*" == *-DrivManualWatts=225* && "$*" != *-DrivMacBridge=* ]] || exit 3
        fi
        for arg in "$@"; do
          case "$arg" in
            -DrivNorge=fr-*) echo "$arg" >> "Saved/starts.txt"; exit 0 ;;
          esac
        done
        exit 4
        """)
        let bad = root.appendingPathComponent("bad.zip")
        try Data("bad".utf8).write(to:bad)
        var refused = false
        do { _ = try fr.prepare(engine:ue,root:root,testArchive:bad) { _ in } }
        catch is InstallIssue { refused = true }
        try check(refused,"must reject an unverified ZIP")
        let runtime = try fr.prepare(engine:ue,root:root,testArchive:archive,tools:ue) { print($0) }
        let saved = runtime.project.appendingPathComponent("Saved",isDirectory:true)
        try fm.createDirectory(at:saved,withIntermediateDirectories:true)
        let diary = RideDiary(UUID().uuidString,storage:root)!
        let session = try SensorSession(name:"Frankrike",diary:diary)
        defer { try? fm.removeItem(at:session.directory) }
        try session.sample(250,89,145,true)
        for id in fr.package.ids {
            try runtime.launch(id,watts:0,bridge:session.directory) { _ in }
        }
        try session.end(normal:true)
        try check(diary.read().first?.average == 250, "trainer diary")
        let local = try fr.prepare(engine:ue,root:root,offline:true,tools:ue) { _ in }
        try check(local.project == runtime.project, "offline cache path")
        try local.launch("fr-champs",watts:225) { _ in }
        let log = try String(contentsOf:saved.appendingPathComponent("starts.txt"),encoding:.utf8)
        let expected = (fr.package.ids + ["fr-champs"]).map { "-DrivNorge=" + $0 + "\n" }.joined()
        try check(log == expected, "route selection and cache retention")
        try check(local.unavailable("fr-unknown") != nil && local.unavailable("fr-champs",streaming:true) != nil,
                  "unexpected route or streaming")
        let source = local.project.appendingPathComponent("Source/DrivOslo/FranceScene.inl")
        try Data("changed".utf8).write(to:source)
        refused = false
        do { try fr.package.checkProject(local.project) } catch is InstallIssue { refused = true }
        try check(refused,"modified local code")
        print("PASS France · 16 cards + 12 variants · 28 simulated BLE launches · manual offline · integrity")
    }
}
