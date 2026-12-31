import Foundation

// Simulate two app versions sharing a fresh local cache. No launcher account or
// live storage is opened. Only the two app resource directories are read.
@main enum UpdateCheck {
    static func main() {
        do { try check() }
        catch { print(error); exit(1) }
    }

    static func check() throws {
        guard CommandLine.arguments.count == 3 else { throw InstallIssue("Expected old.app new.app") }
        try Trainer.check()
        let fm = FileManager.default
        let home = fm.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        try fm.createDirectory(at:home,withIntermediateDirectories:false)
        defer { try? fm.removeItem(at:home) }
        let cache = home.appendingPathComponent("PackagedRoutes-v1")
        let apps = CommandLine.arguments.dropFirst().map {
            URL(fileURLWithPath:$0).appendingPathComponent("Contents/Resources/Routes")
        }
        var snapshots = [URL:Data]()
        for name in ["Tryvann","Kongsveien"] {
            let diary = RideDiary(UUID().uuidString,storage:home)!
            let entry = ResultLog(id:UUID(),started:Date(),route:name,seconds:120,metres:550,work:18000,saved:true)
            try diary.save(entry)
            let url = diary.folder.appendingPathComponent(entry.id.uuidString + ".json")
            snapshots[url] = try Data(contentsOf:url)
        }
        var previous = [String]()
        for (label, index) in [("install",0),("restart",0),("update",1),("restart",1),("rollback",0)] {
            let app = try Installation.load(apps[index],root:cache)
            guard app.snapshot.offline else { throw InstallIssue("Expected offline package") }
            let replacing = label == "update" || label == "rollback"
            let order = replacing ? ["torrox-competa","tryvann","kongsveien"] : ["tryvann","kongsveien","torrox-competa"]
            for id in order {
                let transfer = try app.transfer(id)
                defer { transfer.finish() }
                let plan = transfer.files
                if replacing, let stale = plan.groups.last {
                    // Simulate a leftover group from another version in this
                    // temporary cache, even when the real maps are identical.
                    let url = app.project.appendingPathComponent(stale.destination)
                    guard fm.fileExists(atPath:url.path) else { throw InstallIssue("Missing previous group") }
                    try Data("stale".utf8).write(to:url,options:.atomic)
                }
                try transfer.prepare { _ in }
                for n in plan.groups.indices {
                    transfer.update("\(id)\t\(n*plan.step)\t10\t0\t1")
                }
                for file in plan.all {
                    try file.verify(Data(contentsOf:app.project.appendingPathComponent(file.destination)))
                }
                previous = [id] + previous.filter { $0 != id }.prefix(1)
                let bytes = try Data(contentsOf:cache.appendingPathComponent("recent-routes.json"))
                guard try JSONDecoder().decode([String].self,from:bytes) == previous else {
                    throw InstallIssue("Wrong route cache after " + label)
                }
            }
            let files = fm.enumerator(at:home.appendingPathComponent("Diary"),includingPropertiesForKeys:nil)!
            let entries = (files.allObjects as? [URL] ?? []).filter { $0.pathExtension == "json" }
            let actual = entries.map { $0.resolvingSymlinksInPath().path }
            let expected = snapshots.keys.map { $0.resolvingSymlinksInPath().path }
            guard Set(actual) == Set(expected) else { throw InstallIssue("Profile files changed") }
            for (url, expected) in snapshots {
                guard try Data(contentsOf:url) == expected else { throw InstallIssue("Ride changed") }
            }
            print("PASS",label,"routes, streamed details and two diaries")
        }
    }
}
