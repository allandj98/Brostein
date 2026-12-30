import Foundation

struct Installation {
    static let home = FileManager.default.urls(for:.applicationSupportDirectory,in:.userDomainMask)[0]
        .appendingPathComponent("no.driv.mac.ride",isDirectory:true)
    static let cache = home.appendingPathComponent("PackagedRoutes-v1")
    let root: URL
    let snapshot: LiveSnapshot
    let plans: [String:CourseFiles]
    var project: URL { root.appendingPathComponent("Library") }

    static func prepare(status:(String)->Void) throws -> Self {
        guard let library = Bundle.main.resourceURL else { throw CocoaError(.fileNoSuchFile) }
        return try load(library.appendingPathComponent("Routes"),root:cache)
    }

    static func load(_ library:URL,root:URL) throws -> Self {
        let bytes = try Data(contentsOf:library.appendingPathComponent("manifest.json"))
        let manifest = try JSONDecoder().decode(LiveManifest.self,from:bytes)
        let issue = InstallIssue("Ugyldig rutepakke. Installer Brostein på nytt.")
        guard manifest.schema == 1, manifest.routes.count == 19 else { throw issue }
        let plans = try CourseFiles.catalog(manifest)
        guard plans.count == 19 else { throw issue }
        var assets = [String:LiveFile]()
        let objects = library.appendingPathComponent("objects")
        for file in manifest.files {
            guard assets[file.path] == nil, file.sha256.range(of:#"\A[0-9a-f]{64}\z"#,options:.regularExpression) != nil else { throw issue }
            assets[file.path] = file
            if file.visual { try file.verify(Data(contentsOf:objects.appendingPathComponent(file.sha256))) }
        }
        let snapshot = LiveSnapshot(manifest:manifest,assets:assets,objects:objects,offline:true)
        let app = Self(root:root,snapshot:snapshot,plans:plans)
        for world in ["Norge","DRIV-Kongsveien"] {
            let dir = app.project.appendingPathComponent(world == "Norge" ? "Content/DrivData" : "Content/Rides/DRIV-Kongsveien/DrivData")
            try FileManager.default.createDirectory(at:dir,withIntermediateDirectories:true)
            for name in ["forest.pcm","numbers.bgra","oslo.json","peloton.drv","rider.drv"] {
                let key = world + "/DrivData/" + name
                guard let file = assets[key], let url = snapshot.object(key) else { throw issue }
                let target = dir.appendingPathComponent(name)
                if let old = try? Data(contentsOf:target), liveDigest(old) == file.sha256 { continue }
                let data = try Data(contentsOf:url)
                try file.verify(data)
                try data.write(to:target,options:.atomic)
            }
        }
        return app
    }

    func transfer(_ id:String) throws -> CourseTransfer {
        guard let plan = plans[id] else { throw InstallIssue("Ukjent rute.") }
        return CourseTransfer(install:self,files:plan,fetch:nil)
    }
}
