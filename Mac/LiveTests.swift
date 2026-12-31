import Foundation

enum LiveTests {
    static func run(_ temp: URL) throws {
        let fm = FileManager.default
        let project = temp.appendingPathComponent("trusted")
        let cache = temp.appendingPathComponent("cache")
        for sub in ["Source", "Config", "Content/DrivData", "Saved"] {
            try fm.createDirectory(at: project.appendingPathComponent(sub), withIntermediateDirectories: true)
        }
        let local = project.appendingPathComponent("Content/DrivData/tryvann.csv")
        let original = Data("personal edit".utf8)
        try original.write(to: local)
        try original.write(to: project.appendingPathComponent("DrivOslo.uproject"))
        try original.write(to: project.appendingPathComponent("Saved/private-profile"))
        let name = "Norge/DrivData/tryvann.csv"
        let sha = String(repeating: "a", count: 40)
        let csv = Data(String(repeating: "1,2,3\n", count: 2796).utf8)

        func fixture(_ number: Int, trusted: Bool = true, corrupt: Bool = false, wrongHash: Bool = false,
                     rows: Data? = nil, offline: Bool = false, changed: Bool = false) throws -> LiveStore {
            let inputs = [name: rows ?? csv, "Profiles/tryvann.svg": Data("<svg width=\"1\"></svg>".utf8),
                          "RoutePhotos/tryvann-1.jpg": Data([255,216,255,1]), "RoutePhotos/tryvann-2.jpg": Data([255,216,255,2]),
                          "Norge/DrivData/../../Source/evil.swift": original, "Source/DrivOslo.cpp": original]
            let items: [[String: Any]] = inputs.keys.sorted().map { path in
                let body = inputs[path]!
                return ["path": path, "size": body.count, "sha256": liveDigest(body)]
            }
            let route: [String: Any] = ["id": "tryvann", "title": changed ? "Other" : "Tryvann", "region": "Oslo",
                "country": "Norge", "description": "Test", "platform": "windows", "distance_m": 6012, "ascent_m": 392]
            let manifest: [String: Any] = ["schema": 1, "sequence": number, "source": sha, "routes": [route], "files": items]
            let payload = try JSONSerialization.data(withJSONObject: manifest, options: .sortedKeys)
            let digest = liveDigest(wrongHash ? original : payload)
            let info: [String: Any] = ["verification": ["verified": trusted], "message": "DRIV live \(number) \(digest)\n"]
            let commit: [String: Any] = ["sha": sha, "author": ["login": "github-actions[bot]"], "commit": info]
            let head = try JSONSerialization.data(withJSONObject: commit)
            return LiveStore(ids: ["tryvann"], root: cache) { url, limit in
                if offline { throw URLError(.notConnectedToInternet) }
                if url.host == "api.github.com" {
                    precondition(url.path.hasSuffix("/commits/driv-feed") && url.query == "per_page=1")
                    return head
                }
                if url.host == "raw.githubusercontent.com" {
                    precondition(url.path.hasSuffix("/" + sha + "/live.json"))
                    return payload
                }
                precondition(url.absoluteString.hasPrefix("https://github.com/allandj98/Brostein/releases/download/driv-data-1/"))
                guard let body = inputs.values.first(where: { liveDigest($0) == url.lastPathComponent }) else {
                    throw URLError(.badURL)
                }
                precondition(body.count == limit && body != original)
                return corrupt ? Data(repeating: 0, count: limit) : body
            }
        }
        func rejected(_ store: LiveStore) {
            do { _ = try store.sync(project: project); fatalError("Unexpected acceptance") } catch {}
        }
        try rejected(fixture(1, trusted: false))
        try rejected(fixture(1, wrongHash: true))
        try rejected(fixture(1, corrupt: true))
        try rejected(fixture(1, rows: Data("0,0,0\n".utf8)))
        let first = try fixture(2).sync(project: project)
        precondition(!first.offline && first.manifest.sequence == 2 && first.assets.count == 4)
        try first.withProject(project) { copy in
            let bytes = try Data(contentsOf: copy.appendingPathComponent("Content/DrivData/tryvann.csv"))
            precondition(bytes == csv && copy != project)
            precondition(!fm.fileExists(atPath: copy.appendingPathComponent("Saved/private-profile").path))
            precondition(!fm.fileExists(atPath: copy.appendingPathComponent("Source/DrivOslo.cpp").path))
        }
        let unchanged = try Data(contentsOf: local)
        precondition(unchanged == original)
        let next = Data(String(repeating: "1,2,4\n", count: 2796).utf8)
        let blocked = try [fixture(1), fixture(2, changed: true), fixture(3, offline: true), fixture(3, trusted: false),
                           fixture(3, corrupt: true, rows: next)]
        for store in blocked {
            let saved = try store.sync(project: project)
            precondition(saved.offline && saved.manifest.sequence == 2 && saved.manifest.routes[0].title == "Tryvann")
        }
        let updated = try fixture(3, rows: next).sync(project: project)
        precondition(!updated.offline && updated.manifest.sequence == 3)
        let latest = try Data(contentsOf: updated.object(name)!)
        precondition(latest == next && !fm.fileExists(atPath: first.object(name)!.path))
        try original.write(to: updated.object(name)!)
        try rejected(fixture(3, offline: true))
        try Data(String(repeating: "1,2,4\r\n", count: 2796).utf8).write(to: local)
        let repaired = try fixture(3, offline: true).sync(project: project)
        let fromCRLF = try Data(contentsOf: repaired.object(name)!)
        precondition(repaired.offline && fromCRLF == next)
        print("PASS: GitHub proof, digests, row counts, isolation, rollback prevention, offline recovery and delta")
    }
}
