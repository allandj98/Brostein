import Foundation
import CryptoKit

struct Route: Identifiable, Decodable {
    let id, region, country, title, description, platform: String
    let distance_m, ascent_m: Int
    let depends: [String]?
    // Full Mac bundles carry the Windows road-bike reference for a 90 kg rider.
    // Older manifests and data updates without a matching time omit it.
    let seconds220: Int?
    // Optional display-only samples from the packaged catalog. Legacy and
    // refreshed routes may not carry geometry for the exact revision.
    let line: [[Double]]?
    let plan: RouteEstimate?
}

// Same two-dimensional interpolation as SDrivLobby::SolvePlan. Only use a
// stamped estimate when all four source values match the rider and bicycle.
// A missing plan falls back to an explicitly labelled 90 kg / 220 W reference.
struct RouteEstimate: Decodable {
    let mass, power: [Int]
    let seconds: [[[Int]]]

    func estimate(kg:Int, bike:Int, watts:Int) -> Double? {
        guard (0...2).contains(bike), seconds.count == 3, mass.count >= 2, power.count >= 2,
              kg >= mass[0], watts >= power[0],
              let i = mass.indices.dropFirst().first(where:{ mass[$0] >= kg }),
              let j = power.indices.dropFirst().first(where:{ power[$0] >= watts }),
              mass[i] > mass[i-1], power[j] > power[j-1] else { return nil }
        let rows = seconds[bike]
        guard rows.count == mass.count, rows[i].count == power.count,
              rows[i-1].count == power.count else { return nil }
        let m = (Double(kg) - Double(mass[i-1])) / (Double(mass[i]) - Double(mass[i-1]))
        let w = (Double(watts) - Double(power[j-1])) / (Double(power[j]) - Double(power[j-1]))
        func at(_ n:Int) -> Double { Double(rows[n][j-1]) * (1-w) + Double(rows[n][j]) * w }
        let total = at(i-1) * (1-m) + at(i) * m
        return (1...604800).contains(total) ? total : nil
    }
}

private struct LiveError: LocalizedError {
    let reason: String
    init(_ reason: String) { self.reason = reason }
    var errorDescription: String? { reason }
}

private func requireLive(_ condition: Bool, _ reason: String = "Ugyldig ruteoppdatering.") throws {
    if !condition { throw LiveError(reason) }
}

func liveDigest(_ bytes: Data) -> String {
    SHA256.hash(data: bytes).map { String(format: "%02x", $0) }.joined()
}

private func isHex(_ value: String, _ count: Int) -> Bool {
    value.utf8.count == count && value.utf8.allSatisfy { (48...57).contains($0) || (97...102).contains($0) }
}

// Each request runs on a worker, with one serial URLSession callback queue and a bounded response.
final class LiveHTTP: NSObject, URLSessionDataDelegate, @unchecked Sendable {
    private let done = DispatchSemaphore(value: 0)
    private var buffer = Data()
    private var limit = 0
    private var success = false
    private func allowed(_ url: URL?) -> Bool {
        guard let url = url, url.scheme == "https", url.user == nil, url.password == nil,
              url.port == nil || url.port == 443, let host = url.host?.lowercased() else { return false }
        return ["api.github.com", "raw.githubusercontent.com", "github.com",
                "release-assets.githubusercontent.com", "objects.githubusercontent.com"].contains(host)
    }
    static func get(_ url: URL, _ limit: Int) throws -> Data {
        let client = LiveHTTP()
        client.limit = limit
        try requireLive(client.allowed(url))
        let config = URLSessionConfiguration.ephemeral
        config.timeoutIntervalForRequest = 12
        config.timeoutIntervalForResource = url.lastPathComponent.hasSuffix(".zip") ? 480 : 100
        config.httpShouldSetCookies = false
        config.urlCache = nil
        let session = URLSession(configuration: config, delegate: client, delegateQueue: nil)
        defer { session.invalidateAndCancel() }
        var request = URLRequest(url: url)
        request.setValue("DRIV-Mac/0.4", forHTTPHeaderField: "User-Agent")
        session.dataTask(with: request).resume()
        guard client.done.wait(timeout: .now() + (url.lastPathComponent.hasSuffix(".zip") ? 485 : 105)) == .success, client.success else {
            throw LiveError("Fikk ikke hentet rutedata fra GitHub.")
        }
        return client.buffer
    }
    func urlSession(_ session: URLSession, task: URLSessionTask, willPerformHTTPRedirection response: HTTPURLResponse,
                    newRequest request: URLRequest, completionHandler: @escaping (URLRequest?) -> Void) {
        completionHandler(allowed(request.url) ? request : nil)
    }
    func urlSession(_ session: URLSession, dataTask: URLSessionDataTask, didReceive response: URLResponse,
                    completionHandler: @escaping (URLSession.ResponseDisposition) -> Void) {
        let ok = (response as? HTTPURLResponse)?.statusCode == 200 && allowed(response.url)
            && response.expectedContentLength <= Int64(limit)
        completionHandler(ok ? .allow : .cancel)
    }
    func urlSession(_ session: URLSession, dataTask: URLSessionDataTask, didReceive data: Data) {
        if data.count > limit - buffer.count { dataTask.cancel(); return }
        buffer.append(data)
    }
    func urlSession(_ session: URLSession, task: URLSessionTask, didCompleteWithError error: Error?) {
        success = error == nil && (task.response as? HTTPURLResponse)?.statusCode == 200
        done.signal()
    }
}

struct LiveCommit: Decodable {
    struct User: Decodable { let login: String }
    struct Info: Decodable {
        struct Verification: Decodable { let verified: Bool }
        let verification: Verification
        let message: String
    }
    let sha: String
    let author: User
    let commit: Info

    func release() throws -> (Int64, String) {
        try requireLive(isHex(sha, 40) && author.login == "github-actions[bot]" && commit.verification.verified,
                        "GitHub kunne ikke bekrefte utgiveren.")
        let line = commit.message.components(separatedBy: .newlines)[0]
        let fields = line.components(separatedBy: " ")
        guard fields.count == 4, let number = Int64(fields[2]), number > 0, isHex(fields[3], 64),
              line == "DRIV live \(number) \(fields[3])" else { throw LiveError("Ukjent utgave.") }
        return (number, fields[3])
    }
}

struct LiveFile: Decodable {
    let path, sha256: String
    let size: Int
    var visual: Bool { path.hasPrefix("RoutePhotos/") || path.hasPrefix("Profiles/") }
    var destination: String {
        path == "Norge/DrivData/tryvann.csv" ? "Content/DrivData/tryvann.csv" : "Content/Rides/" + path
    }
    // Only data subdirectories. No code, config, executable assets or user paths.
    var permitted: Bool {
        let pattern = #"\A(?:(?:Norge|DRIV-Kongsveien)/DrivData/[a-z0-9-]+\.(?:bin|csv)|Maps/[a-z0-9-]+\.dmap|RoutePhotos/[a-z0-9-]+-[12]\.jpg|Profiles/[a-z0-9-]+\.svg)\z"#
        return path.utf8.count <= 128 && path.range(of: pattern, options: .regularExpression) != nil
    }
    func verify(_ bytes: Data) throws {
        try requireLive(bytes.count == size && liveDigest(bytes) == sha256, "Feil kontrollsum for " + path)
        if path.hasSuffix(".jpg") {
            try requireLive(bytes.starts(with: [0xff, 0xd8, 0xff]))
        } else if path.hasSuffix(".svg") {
            guard let svg = String(data: bytes, encoding: .utf8), svg.hasPrefix("<svg "),
                  svg.range(of: #"<(?!/?(?:svg|title|desc|defs|linearGradient|stop|rect|path|g|text|circle)\b)|\bon[a-z]+\s*=|\bhref|\bstyle\s*=|url\((?!#fill\))"#,
                            options: [.regularExpression, .caseInsensitive]) == nil else {
                throw LiveError("Profilen inneholder ukjente elementer.")
            }
        } else if path.hasSuffix(".csv") {
            // Old Mac game modes require these precise station counts.
            let counts = ["tryvann": 2796, "tryvann-tarn": 424, "kopparen": 4865, "maridalen": 8852,
                          "ring3": 7110, "oslo-3-kings": 18038, "oslo-3-kings-retur": 10604,
                          "oslo-spesial": 28049, "oslo-spesial-retur": 653, "hamar-gasbu": 16193,
                          "hamar-tangen": 39764, "torrox-competa": 22977, "torrox-frigiliana": 15354,
                          "torrox-gran-vuelta": 34086]
            let key = String(path.split(separator: "/").last!.dropLast(4))
            let limits = ["kongsveien": 3000...7500, "dawn-patrol": 16000...21000, "enebakk": 40000...43000,
                          "sorkedalen": 8000...35001, "lysebotn": 8000...35001]
            if counts[key] != nil || limits[key] != nil {
                let n = bytes.reduce(0) { $0 + ($1 == 10 ? 1 : 0) } + (bytes.last == 10 ? 0 : 1)
                try requireLive(counts[key] == n || limits[key]?.contains(n) == true,
                                "Veifilen krever en annen spillversjon: " + path)
            }
        }
    }
}

struct LiveManifest: Decodable {
    let schema: Int
    let sequence: Int64
    let source: String
    let routes: [Route]
    let files: [LiveFile]
    func validate(_ ids: Set<String>) throws {
        try requireLive(schema == 1 && sequence > 0 && isHex(source, 40) && !ids.isEmpty)
        try requireLive(routes.count == ids.count && Set(routes.map(\.id)) == ids && routes.allSatisfy {
            $0.platform == "windows" && $0.distance_m > 0 && $0.ascent_m >= 0
                && !$0.title.isEmpty && $0.title.count <= 120 && $0.description.count <= 2000
        })
        let known = files.filter(\.permitted)
        try requireLive(files.count <= 1024 && !known.isEmpty && Set(known.map(\.path)).count == known.count)
        var total = 0
        for file in known {
            let max = file.visual ? 2_000_000 : 80_000_000
            try requireLive(isHex(file.sha256, 64) && (1...max).contains(file.size))
            total += file.size
        }
        try requireLive(total <= 650_000_000)
        let paths = Set(known.map(\.path))
        let available = Set(paths.map { $0.lowercased().replacingOccurrences(of: "/", with: ".") })
        try requireLive(paths.contains("Norge/DrivData/tryvann.csv"))
        for route in routes {
            for dependency in route.depends ?? [] {
                let key = dependency.hasSuffix(".base") ? String(dependency.dropLast(5)) + ".bin" : dependency
                if key.hasSuffix(".bin") || key.hasSuffix(".csv") || key.hasSuffix(".dmap") {
                    try requireLive(available.contains(key), "Mangler rutedata for " + route.title)
                }
            }
        }
        for id in ids {
            try requireLive(paths.contains("Profiles/\(id).svg") && paths.contains("RoutePhotos/\(id)-1.jpg")
                && paths.contains("RoutePhotos/\(id)-2.jpg"))
        }
    }
}

struct LiveSnapshot {
    let manifest: LiveManifest
    let assets: [String: LiveFile]
    let objects: URL
    let offline: Bool

    func object(_ path: String) -> URL? {
        guard let entry = assets[path] else { return nil }
        return objects.appendingPathComponent(entry.sha256)
    }

    // Reuse the trusted local source, never Saved, Intermediate, credentials or compiled modules.
    func withProject<T>(_ original: URL, perform: (URL) throws -> T) throws -> T {
        let fm = FileManager.default
        let run = fm.temporaryDirectory.appendingPathComponent("DRIV-" + UUID().uuidString)
        try fm.createDirectory(at: run, withIntermediateDirectories: false)
        defer { try? fm.removeItem(at: run) }
        for part in ["DrivOslo.uproject", "Source", "Content", "Config"] {
            let src = original.appendingPathComponent(part)
            let dest = run.appendingPathComponent(part)
            try fm.copyItem(at: src, to: dest)
            // A link in the copied Content hierarchy could point back into the original.
            let keys: Set<URLResourceKey> = [.isSymbolicLinkKey]
            try requireLive(try dest.resourceValues(forKeys: keys).isSymbolicLink != true)
            if part != "DrivOslo.uproject" {
                var failed = false
                guard let walk = fm.enumerator(at: dest, includingPropertiesForKeys: Array(keys),
                                               errorHandler: { _, _ in failed = true; return false }) else {
                    throw LiveError("Kan ikke kontrollere prosjektkopien.")
                }
                for case let url as URL in walk {
                    try requireLive(try url.resourceValues(forKeys: keys).isSymbolicLink != true,
                                    "Bruk et komplett prosjekt uten symbolske lenker.")
                }
                try requireLive(!failed)
            }
        }
        for file in assets.values where !file.path.hasPrefix("Profiles/") {
            let data = try Data(contentsOf: objects.appendingPathComponent(file.sha256), options: .mappedIfSafe)
            try file.verify(data)
            let target = run.appendingPathComponent(file.destination)
            try fm.createDirectory(at: target.deletingLastPathComponent(), withIntermediateDirectories: true)
            try data.write(to: target, options: .atomic)
        }
        return try perform(run)
    }
}

struct LiveStore {
    typealias Fetch = (URL, Int) throws -> Data
    enum Scope: String, CaseIterable {
        case previews, legacy, oslo, all
        func includes(_ file: LiveFile) -> Bool {
            guard file.permitted else { return false }
            if file.visual || self == .all { return true }
            if self == .previews || (self == .legacy && file.path.hasPrefix("Maps/")) { return false }
            return !["hamar", "gasbu", "torrox"].contains { file.path.contains($0) }
        }
    }
    private let root: URL
    private let fetch: Fetch
    private let ids: Set<String>
    private let fm = FileManager.default
    private var objects: URL { root.appendingPathComponent("objects") }
    private func index(_ scope: Scope) -> URL { root.appendingPathComponent(scope.rawValue + ".cache") }

    private func cached(_ scope: Scope) -> Data? {
        guard let state = try? Data(contentsOf: index(scope)), (65...2_000_064).contains(state.count) else { return nil }
        let bytes = Data(state.dropFirst(64))
        guard Data(liveDigest(bytes).utf8) == state.prefix(64) else { return nil }
        return bytes
    }

    init(ids: Set<String>, root: URL? = nil, fetch: Fetch? = nil) {
        self.ids = ids
        self.root = root ?? FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask)[0]
            .appendingPathComponent("no.driv.mac.launcher/Live-1", isDirectory: true)
        self.fetch = fetch ?? LiveHTTP.get
    }

    private func decode(_ data: Data) throws -> LiveManifest {
        try requireLive(data.count <= 2_000_000)
        let manifest = try JSONDecoder().decode(LiveManifest.self, from: data)
        try manifest.validate(ids)
        return manifest
    }

    private func latest(_ old: Data?) throws -> Data {
        let head = URL(string: "https://api.github.com/repos/allandj98/DRIV/commits/driv-feed?per_page=1")!
        let commit = try JSONDecoder().decode(LiveCommit.self, from: fetch(head, 2_000_000))
        let (number, hash) = try commit.release()
        if let old = old {
            let previous = try decode(old)
            try requireLive(number >= previous.sequence, "Eldre ruteutgave ble avvist.")
            if number == previous.sequence {
                try requireLive(liveDigest(old) == hash, "Samme versjon har fått nytt innhold.")
                return old
            }
        }
        let url = URL(string: "https://raw.githubusercontent.com/allandj98/DRIV/\(commit.sha)/live.json")!
        let bytes = try fetch(url, 2_000_000)
        try requireLive(liveDigest(bytes) == hash)
        try requireLive(try decode(bytes).sequence == number)
        return bytes
    }

    private func ensure(_ file: LiveFile, project: URL?, offline: Bool) throws {
        let target = objects.appendingPathComponent(file.sha256)
        func valid(_ url: URL) -> Data? {
            guard let size = try? url.resourceValues(forKeys: [.fileSizeKey]).fileSize, size == file.size,
                  let bytes = try? Data(contentsOf: url, options: .mappedIfSafe),
                  (try? file.verify(bytes)) != nil else { return nil }
            return bytes
        }
        if valid(target) != nil { return }
        if file.visual, let resource = Bundle.main.resourceURL?.appendingPathComponent((file.path as NSString).lastPathComponent),
           let bytes = valid(resource) {
            try bytes.write(to: target, options: .atomic)
            return
        }
        if let project = project {
            let local = project.appendingPathComponent(file.destination)
            if let bytes = valid(local) {
                try bytes.write(to: target, options: .atomic)
                return
            }
            // Git stores LF. Several OsloPluss exports use CRLF, but have identical game content.
            if file.path.hasSuffix(".csv"), let size = try? local.resourceValues(forKeys: [.fileSizeKey]).fileSize,
               size > file.size, size <= 2 * file.size, let text = try? String(contentsOf: local, encoding: .utf8) {
                let bytes = Data(text.replacingOccurrences(of: "\r\n", with: "\n").utf8)
                if (try? file.verify(bytes)) != nil {
                    try bytes.write(to: target, options: .atomic)
                    return
                }
            }
        }
        try requireLive(!offline, "Siste komplette ruteutgave er ikke lagret.")
        let url = URL(string: "https://github.com/allandj98/DRIV/releases/download/driv-data-1/" + file.sha256)!
        let bytes = try fetch(url, file.size)
        try file.verify(bytes)
        try bytes.write(to: target, options: .atomic)
    }

    private final class Failure: @unchecked Sendable {
        let lock = NSLock()
        private var first: Error?
        func get() -> Error? {
            lock.lock(); defer { lock.unlock() }
            return first
        }
        func record(_ error: Error) {
            lock.lock(); defer { lock.unlock() }
            if first == nil { first = error }
        }
    }

    private func snapshot(_ bytes: Data, _ scope: Scope, project: URL?, offline: Bool) throws -> LiveSnapshot {
        let manifest = try decode(bytes)
        let files = manifest.files.filter(scope.includes)
        let failure = Failure()
        let queue = OperationQueue()
        queue.maxConcurrentOperationCount = 3
        for file in files {
            queue.addOperation {
                guard failure.get() == nil else { return }
                do { try self.ensure(file, project: project, offline: offline) }
                catch { failure.record(error) }
            }
        }
        queue.waitUntilAllOperationsAreFinished()
        if let error = failure.get() { throw error }
        let assets = Dictionary(uniqueKeysWithValues: files.map { ($0.path, $0) })
        return LiveSnapshot(manifest: manifest, assets: assets, objects: objects, offline: offline)
    }

    private func trim() {
        var keep = Set<String>()
        for mode in Scope.allCases {
            guard let bytes = cached(mode), let catalog = try? decode(bytes) else { continue }
            keep.formUnion(catalog.files.filter(mode.includes).map(\.sha256))
        }
        for name in (try? fm.contentsOfDirectory(atPath: objects.path)) ?? [] where isHex(name, 64) && !keep.contains(name) {
            let file = objects.appendingPathComponent(name)
            if (try? file.resourceValues(forKeys: [.isRegularFileKey]).isRegularFile) == true {
                try? fm.removeItem(at: file)
            }
        }
    }

    func sync(project: URL?, smoke: Bool = false, full: Bool = false, previewsOnly: Bool = false) throws -> LiveSnapshot {
        let code = project?.appendingPathComponent("Source/DrivOslo/DrivGameMode.cpp")
        let text = code.flatMap { try? String(contentsOf: $0, encoding: .utf8) } ?? ""
        let advanced = text.contains("\"hamar-gasbu\"") || text.contains("\"torrox-competa\"")
        let scope: Scope
        if previewsOnly { scope = .previews }
        else if full || smoke || advanced { scope = .all }
        else if let project = project {
            let atlas = project.appendingPathComponent("Source/DrivOslo/StreetAtlas.h")
            scope = fm.fileExists(atPath: atlas.path) ? .oslo : .legacy
        } else { scope = .previews }
        try fm.createDirectory(at: objects, withIntermediateDirectories: true)
        let old = cached(scope)
        do {
            let bytes = try latest(old)
            let ready = try snapshot(bytes, scope, project: project, offline: false)
            if old != bytes {
                let state = Data(liveDigest(bytes).utf8) + bytes
                try state.write(to: index(scope), options: .atomic)
            }
            trim()
            return ready
        } catch {
            trim()
            guard !smoke, let previous = old else { throw error }
            return try snapshot(previous, scope, project: project, offline: true)
        }
    }
}
