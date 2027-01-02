import Foundation
import Darwin

struct InstallIssue: LocalizedError {
    let description: String
    init(_ text: String) { description = text }
    var errorDescription: String? { description }
}

// The published catalog names every dependency, using Windows-style IDs. The
// same road and atlas data are also consumed by the Unreal project on macOS.
struct CourseFiles {
    let id: String
    let start: [LiveFile]
    let groups: [LiveFile]
    let step: Int
    var all: [LiveFile] { start + Array(groups.dropFirst()) }
    var startBytes: Int { start.reduce(0) { $0 + $1.size } }

    static func catalog(_ manifest:LiveManifest) throws -> [String:Self] {
        let issue = InstallIssue("Ufullstendig rutekatalog. Prøv å oppdatere rutelisten.")
        var index = [String:LiveFile]()
        var total = 0
        for file in manifest.files where !file.visual {
            let path = file.path
            let split = path.range(of:#"\ANorge/DrivData/(?:hamar-(?:gasbu|tangen)|torrox-(?:competa|frigiliana|gran-vuelta))(?:-(?:green|places))?(?:\.base|\.[0-9]{3}\.dhd)\z"#,options:.regularExpression) != nil
#if BROSTEIN_PACKAGED
            let terrain = ["rvvblue","rvvred","rvvyellow"].contains { path == "Norge/DrivData/" + $0 + ".be" }
            guard file.permitted || split || terrain else { continue }
#else
            guard file.permitted || split else { continue }
#endif
            let maxSize = path.hasSuffix(".dhd") ? 16_000_000 : 80_000_000
            let key = path.lowercased().replacingOccurrences(of:"/",with:".")
            guard (1...maxSize).contains(file.size), index[key] == nil,
                  file.sha256.range(of:#"\A[0-9a-f]{64}\z"#,options:.regularExpression) != nil else { throw issue }
            index[key] = file
            total += file.size
        }
#if BROSTEIN_PACKAGED
        // The 67-ride library already uses 649 MB. Allow updates within a fixed bound.
        guard total <= 1_024_000_000 else { throw issue }
#else
        guard total <= 650_000_000 else { throw issue }
#endif
        var plans = [String:Self]()
        let bundled = Set(["forest.pcm","numbers.bgra","oslo.json","peloton.drv","rider.drv"].map { "driv-kongsveien.drivdata." + $0 })
        for r in manifest.routes {
            guard var keys = r.depends, !keys.isEmpty, keys.count <= 256, Set(keys).count == keys.count else { throw issue }
            if r.id == "tryvann" && !keys.contains("norge.drivdata.tryvann.csv") { keys.append("norge.drivdata.tryvann.csv") }
            let step = r.id.hasPrefix("hamar-") ? 2048 : r.id.hasPrefix("torrox-") ? 2560 : 0
            var core = [LiveFile](), detail = [LiveFile]()
            for key in keys {
                if r.id == "kongsveien" && bundled.contains(key) { continue }
                guard let file = index[key] else { throw issue }
                if file.path.hasSuffix(".dhd") { detail.append(file) }
                else { core.append(file) }
            }
            guard !core.isEmpty else { throw issue }
            if step > 0 {
                guard !detail.isEmpty, core.contains(where: { $0.path.hasSuffix(".base") }) else { throw issue }
                detail.sort { $0.path < $1.path }
                for (i,file) in detail.enumerated() {
                    guard file.path == "Norge/DrivData/" + r.id + String(format:".%03d.dhd",i) else { throw issue }
                }
                core.append(detail[0])
            } else if !detail.isEmpty { throw issue }
            plans[r.id] = Self(id:r.id,start:core,groups:detail,step:step)
        }
        return plans
    }

    // UE reports course, station in metres, speed in m/s, repeat-climb flag and movement.
    func ahead(_ line:String) -> [LiveFile] {
        guard step > 0, line.utf8.count < 180 else { return [] }
        let fields = line.trimmingCharacters(in:.newlines).split(separator:"\t",omittingEmptySubsequences:false)
        guard fields.count == 5, fields[0] == id, fields[4] == "1",
              let station = Int(fields[1]), (0...step*groups.count).contains(station),
              let speed = Int(fields[2]), (0...150).contains(speed) else { return [] }
        let reach = min(16_000,5000 + speed*140)
        var order = [Int]()
        func add(_ position:Int) {
            for n in (position/step)...((position+reach)/step) where n > 0 && n < groups.count && !order.contains(n) {
                order.append(n)
            }
        }
        add(station)
        if id == "hamar-gasbu" && fields[3] == "1" && station+reach >= 22486 { add(8956) }
        if station+reach >= step*(groups.count-1) { add(0) }
        return order.map { groups[$0] }
    }
}

// Only the private, generated stream project is managed. Saved, source,
// user profiles, previous betas and other installations are never evicted.
final class CourseTransfer: @unchecked Sendable {
    let install: Installation
    let files: CourseFiles
    private let fetch: LiveStore.Fetch
    private let fm = FileManager.default
    private let queue = DispatchQueue(label:"no.driv.mac.detail",qos:.utility)
    private let lock = NSLock()
    private var stopped = false
    private var ready = Set<String>()
    private var retry = [String:Date]()
    private var running: DispatchSourceTimer?
    private let token = UUID().uuidString
    private var work:URL { install.project.deletingLastPathComponent() }
    var signal:URL? { files.groups.isEmpty ? nil : work.appendingPathComponent("position-" + token) }
    private var closed:Bool { lock.lock(); defer { lock.unlock() }; return stopped }

    init(install: Installation, files:CourseFiles, fetch: LiveStore.Fetch?) {
        self.install = install
        self.files = files
        self.fetch = fetch ?? LiveHTTP.get
    }
    private func valid(_ file: LiveFile, _ url: URL) -> Data? {
        guard let values = try? url.resourceValues(forKeys:[.isRegularFileKey,.isSymbolicLinkKey,.fileSizeKey]),
              values.isRegularFile == true, values.isSymbolicLink != true, values.fileSize == file.size,
              let data = try? Data(contentsOf:url,options:.mappedIfSafe),
              (try? file.verify(data)) != nil else { return nil }
        return data
    }
    private func obtain(_ file:LiveFile) throws {
        if ready.contains(file.path) { return }
        let to = install.project.appendingPathComponent(file.destination)
        if valid(file,to) == nil {
            let old = install.root.appendingPathComponent("Routes/objects/" + file.sha256)
            let data: Data
            if let previous = valid(file,old) { data = previous }
            else {
#if BROSTEIN_PACKAGED
                if install.remote.contains(file.sha256) {
                    let base = URL(string:"https://github.com/allandj98/Brostein/releases/download/driv-data-1/")!
                    data = try fetch(base.appendingPathComponent(file.sha256),file.size)
                } else {
                    data = try Data(contentsOf:install.snapshot.objects.appendingPathComponent(file.sha256))
                }
#else
                guard !install.snapshot.offline else { throw InstallIssue("Denne ruten er ikke klar uten nett. Koble til og oppdater rutelisten.") }
                let url = URL(string:"https://github.com/allandj98/DRIV/releases/download/driv-data-1/"+file.sha256)!
                data = try fetch(url,file.size)
#endif
                try file.verify(data)
            }
            guard !closed else { throw InstallIssue("Turen er avsluttet.") }
            try fm.createDirectory(at:to.deletingLastPathComponent(),withIntermediateDirectories:true)
            try data.write(to:to,options:.atomic)
        }
        ready.insert(file.path)
    }
#if BROSTEIN_PACKAGED
    // The application bundle, shared runtime files and diaries are separate.
    static let limits = [128, 256, 512, 1024]
    static func budgetMB(_ app:Installation) -> Int {
        let url = app.root.appendingPathComponent("limit-v1.json")
        if let data = try? Data(contentsOf:url), let mb = try? JSONDecoder().decode(Int.self,from:data),
           limits.contains(mb) { return mb }
        return limits.last!
    }
    private static func uniqueFiles(_ app:Installation, ids:Set<String>) -> [String:LiveFile] {
        var result = [String:LiveFile]()
        for key in ids {
            for file in app.plans[key]?.all ?? [] { result[file.destination] = file }
        }
        return result
    }
    static func storageMB(_ app:Installation, ids:Set<String>) -> Int {
        let bytes = uniqueFiles(app,ids:ids).values.reduce(0) { $0 + $1.size }
        return (bytes + 999_999) / 1_000_000
    }
    static func usageMB(_ app:Installation) -> Int {
        let files = uniqueFiles(app,ids:Set(app.plans.keys))
        var count = 0
        for path in files.keys {
            let url = app.project.appendingPathComponent(path)
            guard let values = try? url.resourceValues(forKeys:[.isRegularFileKey,.isSymbolicLinkKey,.fileSizeKey]),
                  values.isRegularFile == true, values.isSymbolicLink != true else { continue }
            count += values.fileSize ?? 0
        }
        return (count + 999_999) / 1_000_000
    }
    // Always reserve every group of the upcoming ride, including late scenery.
    // Prefer the two most recent routes if they fit. Never delete a pinned ride,
    // an unrecognized file or a symlink to make a new ride fit.
    private func reserve(_ mb:Int, incoming:Bool, adding:Set<String> = []) throws {
        guard Self.limits.contains(mb) else { throw InstallIssue("Ugyldig lagringsgrense.") }
        var protected = try Self.savedIDs(install)
        if incoming { protected.insert(files.id) }
        protected.formUnion(adding)
        let capacity = mb * 1_000_000
        func bytes(_ ids:Set<String>) -> Int {
            Self.uniqueFiles(install,ids:ids).values.reduce(0) { $0 + $1.size }
        }
        guard bytes(protected) <= capacity else {
            throw InstallIssue("Frigjør en offline-rute eller øk grensen på \(mb) MB.")
        }
        let recent = work.appendingPathComponent("recent-routes.json")
        let past = (try? JSONDecoder().decode([String].self,from:Data(contentsOf:recent))) ?? []
        for id in past.prefix(2) where install.plans[id] != nil {
            let candidate = protected.union([id])
            if bytes(candidate) <= capacity { protected = candidate }
        }
        let all = Self.uniqueFiles(install,ids:Set(install.plans.keys))
        let saved = Self.uniqueFiles(install,ids:protected)
        var total = bytes(protected)
        var candidates = [(LiveFile,URL)]()
        for (path,file) in all where saved[path] == nil {
            let url = install.project.appendingPathComponent(path)
            guard let values = try? url.resourceValues(forKeys:[.isRegularFileKey,.isSymbolicLinkKey,.fileSizeKey]),
                  values.isRegularFile == true, values.isSymbolicLink != true else { continue }
            total += values.fileSize ?? 0
            candidates.append((file,url))
        }
        for (file,url) in candidates.sorted(by:{ $0.0.size > $1.0.size }) where total > capacity {
            if valid(file,url) != nil { try fm.removeItem(at:url); total -= file.size }
        }
        guard total <= capacity else { throw InstallIssue("Kontroller kartfilene før du reduserer grensen.") }
    }
    func setBudgetMB(_ mb:Int) throws {
        try reserve(mb,incoming:false)
        try JSONEncoder().encode(mb).write(to:work.appendingPathComponent("limit-v1.json"),options:.atomic)
    }
    private let pauseGate = NSCondition()
    private var paused = false
    func pauseOffline(_ value:Bool) {
        pauseGate.lock()
        paused = value
        pauseGate.broadcast()
        pauseGate.unlock()
    }
    private func nextObject() throws {
        pauseGate.lock()
        defer { pauseGate.unlock() }
        while paused && !closed { pauseGate.wait() }
        if closed { throw InstallIssue("Nedlastingen er avsluttet.") }
    }
    // Keep only identifiers here. Every destination still comes from a verified plan.
    static func savedIDs(_ app: Installation) throws -> Set<String> {
        let file = app.root.appendingPathComponent("offline-v1.json")
        guard FileManager.default.fileExists(atPath:file.path) else { return [] }
        let ids = try JSONDecoder().decode(Set<String>.self, from:Data(contentsOf:file))
        return ids.intersection(Set(app.plans.keys))
    }
    func keepOffline(_ enabled:Bool, status:(String)->Void) throws {
        try keepOffline(enabled, ids:[files.id], status:status)
    }
    // A whole country is one transaction. Preflight all shared maps together,
    // verify every object, then atomically publish the pins, even after retry.
    func keepOffline(_ enabled:Bool, ids:Set<String>, status:(String)->Void) throws {
        guard !ids.isEmpty, ids.contains(files.id), ids.isSubset(of:Set(install.plans.keys)) else {
            throw InstallIssue("Ukjent rute.")
        }
        try nextObject()
        var pinned = try Self.savedIDs(install)
        if enabled {
            try reserve(Self.budgetMB(install),incoming:true,adding:ids)
            let items = Self.uniqueFiles(install,ids:ids).values.sorted { $0.path < $1.path }
            let bytes = items.reduce(0) { $0 + $1.size }
            let started = ProcessInfo.processInfo.systemUptime
            var done = 0
            for file in items {
                try nextObject()
                try obtain(file)
                done += file.size
                let elapsed = ProcessInfo.processInfo.systemUptime - started
                let eta = done > 0 ? Int(elapsed * Double(bytes - done) / Double(done)) : 0
                status("\(done * 100 / max(1,bytes)) %  ·  \(done / 1000000) / \(bytes / 1000000) MB  ·  ca. \(eta) s")
            }
            try nextObject()
            pinned.formUnion(ids)
        } else { pinned.subtract(ids) }
        try JSONEncoder().encode(pinned.sorted()).write(to:install.root.appendingPathComponent("offline-v1.json"),options:.atomic)
        // Add this ID to the eviction candidates when unpinning an older course.
        try remember(released:enabled ? [] : Array(ids), riding:false)
    }
#endif
    private func remember(released:[String] = [], riding:Bool = true) throws {
        let list = work.appendingPathComponent("recent-routes.json")
        let past = (try? JSONDecoder().decode([String].self,from:Data(contentsOf:list))) ?? []
        let keep = riding ? [files.id] + Array(past.filter { $0 != files.id && install.plans[$0] != nil }.prefix(1)) : Array(past.prefix(2))
        var retained = Set(keep)
#if BROSTEIN_PACKAGED
        // Fail closed on a damaged preferences file: never evict an unknown pin.
        guard let pinned = try? Self.savedIDs(install) else { return }
        retained.formUnion(pinned)
#endif
        let protected = Set(retained.compactMap { install.plans[$0] }.flatMap { $0.all.map(\.destination) })
        for id in past + released where !retained.contains(id) {
            for file in install.plans[id]?.all ?? [] where !protected.contains(file.destination) {
                let url = install.project.appendingPathComponent(file.destination)
                if valid(file,url) != nil { try? fm.removeItem(at:url) }
            }
        }
        try JSONEncoder().encode(keep).write(to:list,options:.atomic)
    }
    func prepare(status:(String)->Void) throws {
        var initial = files.start
#if BROSTEIN_PACKAGED
        try reserve(Self.budgetMB(install),incoming:true)
        // Finish remote detail downloads before launch. Never depend on connectivity mid-ride.
        initial += files.groups.dropFirst().filter { install.remote.contains($0.sha256) }
#endif
        let total = initial.count
        for (n,item) in initial.enumerated() {
            status("Klargjør valgt rute · \(n+1) av \(total) filer")
            try obtain(item)
        }
        // UE looks up the sidecars by filename. Never expose stale groups
        // from an earlier manifest, even if this ride starts offline.
        for item in files.groups.dropFirst() {
            let url = install.project.appendingPathComponent(item.destination)
            if valid(item,url) != nil { ready.insert(item.path) }
            else if fm.fileExists(atPath:url.path) { try fm.removeItem(at:url) }
        }
#if !BROSTEIN_PACKAGED
        let runtime = RideRuntime(project:install.project,engine:install.project)
        if let reason = runtime.unavailable(files.id,streaming:signal != nil) { throw InstallIssue(reason) }
#endif
        try remember()
    }

    func update(_ line:String) {
        for file in files.ahead(line) where !ready.contains(file.path) {
            if closed { return }
            if let date = retry[file.path], date > Date() { continue }
            do { try obtain(file) }
            catch { retry[file.path] = Date().addingTimeInterval(8); return }
        }
    }
    func monitor() {
        guard let url = signal else { return }
        let task = DispatchSource.makeTimerSource(queue:queue)
        task.setEventHandler { [weak self] in
            guard let self = self, !self.closed,
                  let size = try? url.resourceValues(forKeys:[.fileSizeKey]).fileSize, size < 180,
                  let row = try? String(contentsOf:url,encoding:.utf8) else { return }
            self.update(row)
        }
        task.schedule(deadline:.now(),repeating:.milliseconds(600))
        running = task
        task.resume()
    }
    func finish() {
        lock.lock(); stopped = true; lock.unlock()
#if BROSTEIN_PACKAGED
        pauseOffline(false)
#endif
        running?.cancel()
        running = nil
        if let url = signal {
            try? fm.removeItem(at:url)
            try? fm.removeItem(at:url.appendingPathExtension("log"))
        }
    }
}
