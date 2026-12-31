import Foundation

struct Installation {
    static let home = FileManager.default.urls(for:.applicationSupportDirectory,in:.userDomainMask)[0]
        .appendingPathComponent("no.driv.mac.ride",isDirectory:true)
    static let cache = home.appendingPathComponent("PackagedRoutes-v1")
    private struct Delivery: Decodable { let remote: Set<String>? }
    let remote: Set<String>
    let root: URL
    let snapshot: LiveSnapshot
    let plans: [String:CourseFiles]
    var project: URL { root.appendingPathComponent("Library") }

    static func prepare(status:(String)->Void) throws -> Self {
        guard let library = Bundle.main.resourceURL else { throw CocoaError(.fileNoSuchFile) }
        let bundled = try load(library.appendingPathComponent("Routes"),root:cache)
        guard !bundled.remote.isEmpty else { return bundled }
        status("Ser etter nye kart på GitHub …")
        return bundled.refreshed()
    }

    static func load(_ library:URL,root:URL) throws -> Self {
        let bytes = try Data(contentsOf:library.appendingPathComponent("manifest.json"))
        let manifest = try JSONDecoder().decode(LiveManifest.self,from:bytes)
        let issue = InstallIssue("Ugyldig rutepakke. Installer Brostein på nytt.")
        let flanders: Set<String> = ["rvvblue","rvvred","rvvyellow"]
        let ids = Set(manifest.routes.map { $0.id })
        let belgian = ids.intersection(flanders)
        guard manifest.schema == 1, ids.count == manifest.routes.count,
              ids.contains("tryvann"), belgian.isEmpty || belgian == flanders else { throw issue }
        let plans = try CourseFiles.catalog(manifest)
        guard plans.count == ids.count, ids.allSatisfy({
            $0.range(of:#"\A[a-z0-9-]{1,80}\z"#,options:.regularExpression) != nil
        }) else { throw issue }
        for id in belgian {
            let required: Set<String> = ["Maps/belgia.dmap", "Norge/DrivData/" + id + ".csv", "Norge/DrivData/" + id + ".be"]
            guard let plan = plans[id], Set(plan.all.map { $0.path }) == required else { throw issue }
        }
        var assets = [String:LiveFile]()
        let objects = library.appendingPathComponent("objects")
        for file in manifest.files {
            guard assets[file.path] == nil, file.sha256.range(of:#"\A[0-9a-f]{64}\z"#,options:.regularExpression) != nil else { throw issue }
            assets[file.path] = file
            if file.visual { try file.verify(Data(contentsOf:objects.appendingPathComponent(file.sha256))) }
        }
        let remote = try JSONDecoder().decode(Delivery.self,from:bytes).remote ?? []
        let downloadable = Set(plans.values.flatMap { $0.all.map { $0.sha256 } })
        guard remote.isSubset(of:downloadable) else { throw issue }
        let snapshot = LiveSnapshot(manifest:manifest,assets:assets,objects:objects,offline:remote.isEmpty)
        let app = Self(remote:remote,root:root,snapshot:snapshot,plans:plans)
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

// The bundled catalog describes what this specific cooked game can open.
// A verified feed can update matching routes, never add arbitrary engine inputs.
extension Installation {
    func refreshed(fetch:LiveStore.Fetch = LiveHTTP.get) -> Self {
        let file = root.appendingPathComponent("catalog-v1.json")
        func validated(_ bytes:Data) throws -> Self {
            let feed = try JSONDecoder().decode(LiveManifest.self,from:bytes)
            let ids = Set(feed.routes.map { $0.id })
            try feed.validate(ids)
            guard feed.sequence > snapshot.manifest.sequence, ids.count == feed.routes.count, feed.routes.count <= 256 else {
                throw InstallIssue("Ugyldig ruteliste")
            }
            let updates = Dictionary(uniqueKeysWithValues:feed.routes.map { ($0.id,$0) })
            var paths = [String:LiveFile]()
            for item in feed.files {
                guard paths.updateValue(item,forKey:item.path) == nil else { throw InstallIssue("Duplikat i kartlisten") }
            }
            let base = snapshot.manifest
            var routes = base.routes.map { original -> Route in
                guard let update = updates[original.id], update.depends == original.depends else { return original }
                return update
            }
            var files = base.files.map { old -> LiveFile in
                guard remote.contains(old.sha256), let item = paths[old.path] else { return old }
                return item
            }
            var hashes = Set(zip(base.files,files).compactMap { remote.contains($0.0.sha256) ? $0.1.sha256 : nil })
            // The 0.4.9 game accepts data-driven French routes. A legacy
            // binary with no French course must never offer these choices.
            let existing = Set(base.routes.map { $0.id })
            if existing.contains("fr-champs") {
                var known = Set(files.map { $0.path })
                let byKey = Dictionary(grouping:feed.files.filter { $0.permitted && !$0.visual }) {
                    $0.path.lowercased().replacingOccurrences(of:"/",with:".")
                }
                for route in feed.routes where !existing.contains(route.id) {
                    guard route.id.range(of:#"\Afr-[a-z0-9-]{1,64}\z"#,options:.regularExpression) != nil,
                          let deps = route.depends, (4...32).contains(deps.count),
                          deps.contains("norge.drivdata." + route.id + ".csv"),
                          deps.contains("norge.drivdata." + route.id + ".bin") else { continue }
                    let items = deps.compactMap { byKey[$0]?.first }
                    guard items.count == deps.count,
                          items.allSatisfy({ $0.path.hasPrefix("Norge/DrivData/fr-") ||
                              $0.path.range(of:#"\A(?:Maps/[a-z]+48\.dmap|Norge/DrivData/[a-z]+48\.bin)\z"#,options:.regularExpression) != nil }),
                          items.contains(where:{ $0.path.hasSuffix("48.dmap") }),
                          items.contains(where:{ $0.path.hasSuffix("48.bin") }) else { continue }
                    for item in items where known.insert(item.path).inserted {
                        files.append(item)
                        hashes.insert(item.sha256)
                    }
                    routes.append(route)
                }
            }
            let catalog = LiveManifest(schema:1,sequence:feed.sequence,source:feed.source,routes:routes,files:files)
            let updated = try CourseFiles.catalog(catalog)
            let live = LiveSnapshot(manifest:catalog,assets:Dictionary(uniqueKeysWithValues:files.map { ($0.path,$0) }),
                                    objects:snapshot.objects,offline:false)
            return Self(remote:hashes,root:root,snapshot:live,plans:updated)
        }
        var fallback = self
        var digest: String?
        if let data = try? Data(contentsOf:file), (65...2_000_064).contains(data.count) {
            let body = Data(data.dropFirst(64))
            let hash = liveDigest(body)
            if data.prefix(64) == Data(hash.utf8), let old = try? validated(body) {
                fallback = old
                digest = hash
            }
        }
        do {
            let head = URL(string:"https://api.github.com/repos/allandj98/Brostein/commits/driv-feed")!
            let commit = try JSONDecoder().decode(LiveCommit.self,from:fetch(head,2_000_000))
            let (sequence, hash) = try commit.release()
            guard sequence > fallback.snapshot.manifest.sequence, hash != digest else { return fallback }
            let url = URL(string:"https://raw.githubusercontent.com/allandj98/Brostein/\(commit.sha)/live.json")!
            let bytes = try fetch(url,2_000_000)
            guard bytes.count <= 2_000_000, liveDigest(bytes) == hash else { return fallback }
            let next = try validated(bytes)
            guard next.snapshot.manifest.sequence == sequence else { return fallback }
            // Do not strand offline riders if an update changes pinned objects.
            // Keep serving the validated cache until the user releases those pins.
            for id in try CourseTransfer.savedIDs(fallback) {
                guard let old = fallback.plans[id], let fresh = next.plans[id],
                      old.all.map(\.sha256) == fresh.all.map(\.sha256) else { return fallback }
            }
            try (Data(hash.utf8) + bytes).write(to:file,options:.atomic)
            return next
        } catch { return fallback }
    }
}
