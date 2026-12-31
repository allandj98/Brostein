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
            throw InstallIssue("Prosjektlisten mangler. Last ned Brostein igjen.")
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
        // Construct relative paths as we walk. Darwin can present the same
        // temporary directory through /var or /private/var.
        var remaining = files
        let keys: Set<URLResourceKey> = [.isDirectoryKey,.isSymbolicLinkKey,.isRegularFileKey]
        func inspect(_ directory:URL, _ prefix:String) throws {
            let entries = try fm.contentsOfDirectory(at:directory,includingPropertiesForKeys:Array(keys))
            for url in entries {
                let name = url.lastPathComponent.precomposedStringWithCanonicalMapping
                let path = prefix + name
                let info = try url.resourceValues(forKeys:keys)
                guard info.isSymbolicLink != true else {
                    throw InstallIssue("Spillmappen inneholder en uventet lenke.")
                }
                if info.isDirectory == true {
                    if ["Intermediate","Binaries","Saved","DerivedDataCache"].contains(path) { continue }
                    try inspect(url,path + "/")
                    continue
                }
                guard info.isRegularFile == true else { throw InstallIssue("Ugyldig fil i spillmappen.") }
                if name == ".DS_Store" { continue }
                if let expected = remaining.removeValue(forKey:path) {
                    guard liveDigest(try Data(contentsOf:url,options:.mappedIfSafe)) == expected else {
                        throw InstallIssue("En fil i prosjektet er endret · \(path)")
                    }
                } else if tag != "mac-ride-beta-2" || !path.hasPrefix("Content/") {
                    throw InstallIssue("En ukjent fil ligger i spillmappen · \(path)")
                }
            }
        }
        let info = try folder.resourceValues(forKeys:keys)
        guard info.isDirectory == true && info.isSymbolicLink != true else { throw InstallIssue("Spillmappen kan ikke leses.") }
        try inspect(folder,"")
        if let missing = remaining.keys.first { throw InstallIssue("En spillfil mangler · \(missing)") }
    }
    // Each archive has an independent cache and project folder. Validate every
    // source file before a cached project is passed to Unreal's build tools.
    func install(root:URL, testArchive:URL?, offline:Bool, status:(String)->Void) throws -> URL {
        let fm = FileManager.default
        let france = tag == "mac-ride-beta-5"
        let folder = france ? "Brostein-France-049" : "DRIV-Mac"
        let prefix = france ? "france-1-" : "stream-1-"
        let asset = france ? "Brostein-France-049.zip" : "DRIV-Mac-Project.zip"
        let label = france ? "Frankrike" : "Unreal-prosjektet"
        let projects = root.appendingPathComponent("Projects",isDirectory:true)
        try fm.createDirectory(at:projects,withIntermediateDirectories:true,attributes:[.posixPermissions:0o700])
        let archive = projects.appendingPathComponent(self.sha256 + ".zip")
        let install = projects.appendingPathComponent(prefix + self.sha256, isDirectory:true)
        let project = install.appendingPathComponent(folder,isDirectory:true)
        status("Kontrollerer spillfilene …")
        if (try? self.checkProject(project)) == nil {
            if (try? self.validate(Data(contentsOf:archive,options:.mappedIfSafe))) == nil {
                guard !offline else { throw InstallIssue("Prosjektet er ikke lastet ned.") }
                status("Henter \(label) fra GitHub · \(max(1,self.size/1_000_000)) MB")
                let url = URL(string:"https://github.com/allandj98/Brostein/releases/download/\(self.tag)/\(asset)")!
                let data = try testArchive.map { try Data(contentsOf:$0) } ?? LiveHTTP.get(url,self.size)
                try self.validate(data)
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
            try self.checkProject(tmp.appendingPathComponent(folder,isDirectory:true))
            if fm.fileExists(atPath:install.path) {
                let previous = projects.appendingPathComponent("reserve-"+UUID().uuidString)
                try fm.moveItem(at:install,to:previous)
                do { try fm.moveItem(at:tmp,to:install) }
                catch { try? fm.moveItem(at:previous,to:install); throw error }
            } else { try fm.moveItem(at:tmp,to:install) }
        }
        return project
    }
}

struct Installation {
    let project: URL
    let snapshot: LiveSnapshot
    static let home = FileManager.default.urls(for:.applicationSupportDirectory,in:.userDomainMask)[0]
        .appendingPathComponent("no.driv.mac.ride", isDirectory:true)
    static func prepare(root:URL = home, testArchive:URL? = nil, offline: Bool = false,
                        fresh:Bool = false, status: @escaping (String)->Void) throws -> Installation {
        let pkg = try Package.load()
        let project = try pkg.install(root:root, testArchive:testArchive, offline:offline, status:status)
        status("Henter ruteliste og forhåndsvisninger …")
        let fail: LiveStore.Fetch = { _,_ in throw InstallIssue("Frakoblet") }
        let store = LiveStore(ids:Set(pkg.ids),root:root.appendingPathComponent("RouteMenu-v3"),fetch:offline ? fail : nil)
        let live = try store.sync(project:project,smoke:fresh,previewsOnly:true)
        let plans = try CourseFiles.catalog(live.manifest)
        return Self(project:project,snapshot:live,plans:plans,root:root)
    }

    let plans: [String:CourseFiles]
    let root: URL
    func transfer(_ route:String, fetch: LiveStore.Fetch? = nil) throws -> CourseTransfer {
        guard let files = plans[route] else { throw InstallIssue("Fant ikke ruten i katalogen.") }
        return CourseTransfer(install:self,files:files,fetch:fetch)
    }
}
