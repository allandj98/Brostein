import Foundation

// Simulate a release mirror without touching the player's runtime or credentials.
@main enum CompactTest {
    static func main() throws {
        let fm = FileManager.default
        let root = fm.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        defer { try? fm.removeItem(at:root) }
        let source = URL(fileURLWithPath:CommandLine.arguments[1]).appendingPathComponent("objects")
        let app = try Installation.load(URL(fileURLWithPath:CommandLine.arguments[2]),root:root)
        var fetched = Set<String>()
        let mirror: LiveStore.Fetch = { url, size in
            let hash = url.lastPathComponent
            precondition(app.remote.contains(hash))
            precondition(url.absoluteString == "https://github.com/allandj98/Brostein/releases/download/driv-data-1/" + hash)
            let data = try Data(contentsOf:source.appendingPathComponent(hash))
            precondition(data.count == size)
            fetched.insert(hash)
            return data
        }
        precondition(!app.remote.isEmpty)
        let offline: LiveStore.Fetch = { _,_ in throw InstallIssue("Unexpected network request") }
        let fallback = CourseTransfer(install:app,files:app.plans["tryvann"]!,fetch:offline)
        try fallback.prepare { _ in }
        fallback.finish()
        let plan = app.plans.values.first { plan in plan.start.contains { app.remote.contains($0.sha256) } }!
        let broken = CourseTransfer(install:app,files:plan,fetch:{ _,_ in Data([0]) })
        do {
            try broken.prepare { _ in }
            fatalError("Corrupt response accepted")
        } catch { broken.finish() }
        let cancelled = CourseTransfer(install:app,files:plan,fetch:offline)
        cancelled.pauseOffline(true)
        cancelled.finish()
        do {
            try cancelled.keepOffline(true) { _ in }
            fatalError("Cancelled transfer accepted")
        } catch {}
        let cancelledIDs = try CourseTransfer.savedIDs(app)
        precondition(cancelledIDs.isEmpty)
        let offlineCopy = CourseTransfer(install:app,files:plan,fetch:mirror)
        try offlineCopy.setBudgetMB(128)
        precondition(CourseTransfer.budgetMB(app) == 128)
        offlineCopy.pauseOffline(true)
        DispatchQueue.global().asyncAfter(deadline:.now() + 0.05) { offlineCopy.pauseOffline(false) }
        try offlineCopy.keepOffline(true) { _ in }
        precondition(CourseTransfer.usageMB(app) <= 128)
        do {
            try offlineCopy.setBudgetMB(0)
            fatalError("Zero budget accepted")
        } catch {}
        let brokenObject = plan.start.first { app.remote.contains($0.sha256) }!
        try Data([0]).write(to:app.project.appendingPathComponent(brokenObject.destination),options:.atomic)
        let repaired = CourseTransfer(install:app,files:plan,fetch:mirror)
        try repaired.prepare { _ in }
        try brokenObject.verify(Data(contentsOf:app.project.appendingPathComponent(brokenObject.destination)))
        try repaired.setBudgetMB(1024)
        repaired.finish()
        offlineCopy.finish()
        let saved = try CourseTransfer.savedIDs(app)
        precondition(saved.contains(plan.id))
        for route in app.plans.values {
            let transfer = CourseTransfer(install:app,files:route,fetch:mirror)
            try transfer.prepare { _ in }
            for file in route.all {
                try file.verify(Data(contentsOf:app.project.appendingPathComponent(file.destination)))
            }
            transfer.finish()
            let cached = CourseTransfer(install:app,files:route,fetch:offline)
            try cached.prepare { _ in }
            cached.finish()
        }
        precondition(fetched == app.remote)
        let replay = CourseTransfer(install:app,files:plan,fetch:offline)
        try replay.prepare { _ in }
        try replay.keepOffline(false) { _ in }
        replay.finish()
        let released = try CourseTransfer.savedIDs(app)
        precondition(!released.contains(plan.id))
        let country = Set(app.snapshot.manifest.routes.filter { $0.country == "Belgia" }.map(\.id))
        if let id = country.sorted().first {
            let first = app.plans[id]!
            let batch = CourseTransfer(install:app,files:first,fetch:mirror)
            let combined = CourseTransfer.storageMB(app,ids:country)
            let individual = country.reduce(0) { $0 + CourseTransfer.storageMB(app,ids:[$1]) }
            precondition(combined > 0 && combined <= individual)
            let before = try CourseTransfer.savedIDs(app)
            do {
                try batch.keepOffline(true,ids:country.union(["bad"])) { _ in }
                fatalError("Accepted unknown route")
            } catch {}
            let unchanged = try CourseTransfer.savedIDs(app)
            precondition(unchanged == before)
            try batch.keepOffline(true,ids:country) { _ in }
            let after = try CourseTransfer.savedIDs(app)
            precondition(after == before.union(country))
            batch.finish()
            for key in country {
                let local = CourseTransfer(install:app,files:app.plans[key]!,fetch:offline)
                try local.prepare { _ in }
                local.finish()
            }
            let unpin = CourseTransfer(install:app,files:first,fetch:offline)
            try unpin.keepOffline(false,ids:country) { _ in }
            let remaining = try CourseTransfer.savedIDs(app)
            precondition(remaining == before.subtracting(country))
            unpin.finish()
        }
        // A signed data-only course should appear only on a compatible engine.
        let deps = ["maps.paris48.dmap","norge.drivdata.paris48.bin","norge.drivdata.fr-demo.csv","norge.drivdata.fr-demo.bin"]
        let inputs = ["Maps/paris48.dmap","Norge/DrivData/paris48.bin","Norge/DrivData/fr-demo.csv",
                      "Norge/DrivData/fr-demo.bin","Norge/DrivData/tryvann.csv","Profiles/fr-demo.svg",
                      "RoutePhotos/fr-demo-1.jpg","RoutePhotos/fr-demo-2.jpg"]
        let files: [[String:Any]] = inputs.map { ["path":$0,"size":1,"sha256":liveDigest(Data($0.utf8))] }
        let route: [String:Any] = ["id":"fr-demo","title":"Demo","country":"Frankrike","region":"Paris",
                                   "description":"Demo","platform":"windows","distance_m":100,"ascent_m":0,"depends":deps]
        let sha = String(repeating:"a",count:40)
        let body = try JSONSerialization.data(withJSONObject:["schema":1,"sequence":42,"source":sha,"routes":[route],"files":files])
        func refresh(_ verified:Bool) -> Installation {
            app.refreshed { url,_ in
                if url.host != "api.github.com" { return body }
                let info: [String:Any] = ["verification":["verified":verified],"message":"DRIV live 42 " + liveDigest(body)]
                return try JSONSerialization.data(withJSONObject:["sha":sha,"author":["login":"github-actions[bot]"],"commit":info])
            }
        }
        // A cached manifest older than the bundled catalog must never replace it.
        if app.snapshot.manifest.sequence > 1 {
            let stale = try JSONSerialization.data(withJSONObject:["schema":1,"sequence":1,"source":sha,"routes":[route],"files":files])
            let cached = root.appendingPathComponent("catalog-v1.json")
            try (Data(liveDigest(stale).utf8) + stale).write(to:cached,options:.atomic)
            precondition(app.refreshed(fetch:offline).snapshot.manifest.sequence == app.snapshot.manifest.sequence)
        }
        precondition(refresh(false).snapshot.manifest.sequence == app.snapshot.manifest.sequence)
        let next = refresh(true)
        precondition(next.snapshot.manifest.sequence == 42)
        precondition((next.plans["fr-demo"] != nil) == (app.plans["fr-champs"] != nil))
        precondition(app.refreshed(fetch:offline).snapshot.manifest.sequence == 42)
        print("PASS",app.plans.count,"routes,",fetched.count,"remote objects, offline replay and corrupt response")
    }
}
