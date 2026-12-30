import Foundation
import CryptoKit

struct InstallIssue: LocalizedError {
    let description: String
    init(_ text: String) { description = text }
    var errorDescription: String? { description }
}

struct Package: Decodable {
    let tag: String
    let size: Int
    let sha256: String
    let files: [String:String]
    let ids: [String]

    static func load() throws -> Self {
        guard let url = Bundle.main.url(forResource:"project",withExtension:"json") else {
            throw InstallIssue("Prosjektlisten mangler. Last ned DRIV igjen.")
        }
        let package = try JSONDecoder().decode(Self.self, from:Data(contentsOf:url))
        guard package.tag == "mac-ride-beta-2", package.sha256.count == 64,
              (1...500_000_000).contains(package.size), Set(package.ids).count == 19 else {
            throw InstallIssue("Ukjent prosjektversjon.")
        }
        return package
    }
    func validate(_ bytes: Data) throws {
        guard bytes.count == size && liveDigest(bytes) == sha256 else {
            throw InstallIssue("Feil kontrollsum for spillprosjektet. Prøv igjen.")
        }
    }
    func checkProject(_ folder: URL) throws {
        let fm = FileManager.default
        guard let items = fm.enumerator(at:folder,includingPropertiesForKeys:[.isSymbolicLinkKey,.isDirectoryKey]) else {
            throw InstallIssue("Spillmappen kan ikke leses.")
        }
        var remaining = files
        for case let url as URL in items {
            let path = String(url.path.dropFirst(folder.path.count+1))
            if ["Intermediate","Binaries","Saved","DerivedDataCache"].contains(path) {
                items.skipDescendants()
                continue
            }
            if try url.resourceValues(forKeys:[.isSymbolicLinkKey,.isDirectoryKey]).isSymbolicLink == true {
                throw InstallIssue("Spillmappen inneholder en uventet lenke.")
            }
            if try url.resourceValues(forKeys:[.isDirectoryKey]).isDirectory == true { continue }
            if let expected = remaining.removeValue(forKey:path) {
                guard liveDigest(try Data(contentsOf:url,options:.mappedIfSafe)) == expected else {
                    throw InstallIssue("En fil i prosjektet er endret.")
                }
            } else if !path.hasPrefix("Content/") {
                throw InstallIssue("En ukjent fil ligger i spillmappen.")
            }
        }
        guard remaining.isEmpty else { throw InstallIssue("En spillfil mangler.") }
    }
}

struct Installation {
    let project: URL
    let snapshot: LiveSnapshot
    static let home = FileManager.default.urls(for:.applicationSupportDirectory,in:.userDomainMask)[0]
        .appendingPathComponent("no.driv.mac.ride", isDirectory:true)
    static func prepare(root:URL = home, testArchive:URL? = nil, offline: Bool = false,
                        fresh:Bool = false, status: @escaping (String)->Void) throws -> Installation {
        let fm = FileManager.default
        let pkg = try Package.load()
        let projects = root.appendingPathComponent("Projects",isDirectory:true)
        try fm.createDirectory(at:projects,withIntermediateDirectories:true,attributes:[.posixPermissions:0o700])
        let archive = projects.appendingPathComponent(pkg.sha256 + ".zip")
        let install = projects.appendingPathComponent(pkg.sha256, isDirectory:true)
        let project = install.appendingPathComponent("DRIV-Mac",isDirectory:true)
        status("Kontrollerer spillfilene …")
        if (try? pkg.checkProject(project)) == nil {
            if (try? pkg.validate(Data(contentsOf:archive,options:.mappedIfSafe))) == nil {
                guard !offline else { throw InstallIssue("Prosjektet er ikke lastet ned.") }
                status("Henter Unreal-prosjektet fra GitHub · \(max(1,pkg.size/1_000_000)) MB")
                let url = URL(string:"https://github.com/allandj98/DRIV/releases/download/\(pkg.tag)/DRIV-Mac-Project.zip")!
                let data = try testArchive.map { try Data(contentsOf:$0) } ?? LiveHTTP.get(url,pkg.size)
                try pkg.validate(data)
                try data.write(to:archive,options:.atomic)
            }
            status("Pakker ut og kontrollerer prosjektet …")
            let tmp = projects.appendingPathComponent("stage-"+UUID().uuidString,isDirectory:true)
            try fm.createDirectory(at:tmp,withIntermediateDirectories:false)
            defer { try? fm.removeItem(at:tmp) }
            let task = Process()
            task.executableURL = URL(fileURLWithPath:"/usr/bin/ditto")
            task.arguments = ["-x","-k",archive.path,tmp.path]
            try task.run()
            task.waitUntilExit()
            guard task.terminationStatus == 0 else { throw InstallIssue("Kunne ikke pakke ut prosjektet.") }
            try pkg.checkProject(tmp.appendingPathComponent("DRIV-Mac",isDirectory:true))
            if fm.fileExists(atPath:install.path) {
                let previous = projects.appendingPathComponent("reserve-"+UUID().uuidString)
                try fm.moveItem(at:install,to:previous)
                do { try fm.moveItem(at:tmp,to:install) }
                catch { try? fm.moveItem(at:previous,to:install); throw error }
            } else { try fm.moveItem(at:tmp,to:install) }
        }
        status("Henter ruter, terreng og kart fra GitHub. Første gang kan ta litt tid.")
        let fail: LiveStore.Fetch = { _,_ in throw InstallIssue("Frakoblet") }
        let store = LiveStore(ids:Set(pkg.ids),root:root.appendingPathComponent("Routes"),fetch:offline ? fail : nil)
        let live = try store.sync(project:project,smoke:fresh,full:true)
        status("Klargjør \(live.manifest.routes.count) ruter i Unreal …")
        for file in live.assets.values where !file.visual {
            let to = project.appendingPathComponent(file.destination)
            if let current = try? Data(contentsOf:to,options:.mappedIfSafe), liveDigest(current) == file.sha256 { continue }
            let raw = try Data(contentsOf:live.objects.appendingPathComponent(file.sha256),options:.mappedIfSafe)
            try file.verify(raw)
            try fm.createDirectory(at:to.deletingLastPathComponent(),withIntermediateDirectories:true)
            try raw.write(to:to,options:.atomic)
        }
        let runtime = RideRuntime(project:project,engine:project)
        for route in live.manifest.routes {
            if let issue = runtime.unavailable(route.id) { throw InstallIssue(route.title + " · " + issue) }
        }
        return Self(project:project,snapshot:live)
    }
}
