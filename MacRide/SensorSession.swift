import Foundation

struct ResultLog: Codable, Identifiable {
    let id: UUID
    let started: Date
    let route: String
    var seconds = 0.0
    var metres = 0.0
    var work = 0.0
    var saved = false
    var average: Int { seconds > 0 ? Int((work/seconds).rounded()) : 0 }
    var summary: String {
        String(format:"%02d:%02d:%02d  ·  %.2f km  ·  %d W",Int(seconds)/3600,Int(seconds/60)%60,Int(seconds)%60,metres/1000,average)
    }
}

struct RideDiary {
    let folder: URL
    init?(_ id:String, storage: URL = Installation.home) {
        guard let owner = UUID(uuidString:id) else { return nil }
        folder = storage.appendingPathComponent("Diary").appendingPathComponent(owner.uuidString)
    }
    func save(_ log:ResultLog) throws {
        guard log.seconds >= 1 else { return }
        try FileManager.default.createDirectory(at:folder,withIntermediateDirectories:true,attributes:[.posixPermissions:0o700])
        try JSONEncoder().encode(log).write(to:folder.appendingPathComponent(log.id.uuidString + ".json"),options:.atomic)
    }
    func read() -> [ResultLog] {
        let list = (try? FileManager.default.contentsOfDirectory(at:folder,includingPropertiesForKeys:nil)) ?? []
        return list.compactMap { item -> ResultLog? in
            guard item.pathExtension == "json", let data = try? Data(contentsOf:item), data.count < 32_768,
                  let log = try? JSONDecoder().decode(ResultLog.self,from:data), (0...1_000_000).contains(log.seconds),
                  (0...999_999_999).contains(log.work) else { return nil }
            return log
        }.sorted { $0.started > $1.started }
    }
}

// Owned by the launcher on its main run loop. Unreal never receives user identifiers or login credentials.
final class SensorSession {
    let directory: URL
    let diary: RideDiary?
    private(set) var result: ResultLog
    private var checkpoint = 0
    private var timer: Timer?
    private var activity: NSObjectProtocol?
    private(set) var failed = false
    private var previousPower: Double?
    init(name:String, diary:RideDiary?) throws {
        let key = UUID()
        result = ResultLog(id:key,started:Date(),route:name)
        self.diary = diary
#if BROSTEIN_PACKAGED
        let parent = Installation.cache
#else
        let parent = FileManager.default.temporaryDirectory
#endif
        directory = parent.appendingPathComponent("DRIV-BLE-"+key.uuidString,isDirectory:true)
        try FileManager.default.createDirectory(at:directory,withIntermediateDirectories:false,attributes:[.posixPermissions:0o700])
    }
    func sample(_ watts:Int,_ rpm:Int,_ bpm:Int,_ active:Bool) throws {
        let stamp = Int64(Date().timeIntervalSince1970*1000)
        let row = active ? "\(stamp),\(watts),\(rpm),\(bpm),1\n" : "\(stamp),0,0,0,0\n"
        try Data(row.utf8).write(to:directory.appendingPathComponent("input.csv"),options:.atomic)
        try collect()
    }
    private func collect() throws {
        let url = directory.appendingPathComponent("stats.csv")
        guard let text = try? String(contentsOf:url,encoding:.utf8), text.count < 256 else { return }
        let p = text.trimmingCharacters(in:.whitespacesAndNewlines).split(separator:",")
        guard p.count == 6, let t = Double(p[0]), let metres = Double(p[1]), let w = Double(p[2]),
              (0...3500).contains(w), t.isFinite, t <= 604800, t > result.seconds,
              (0...10000000).contains(metres) else { return }
        let delta = t-result.seconds
        result.work += delta * ((previousPower ?? w)+w)*0.5
        result.seconds = t
        result.metres = max(result.metres,metres)
        previousPower = w
        if Int(t) > checkpoint {
            try diary?.save(result)
            checkpoint = Int(t) + 9
        }
    }
    func begin(_ trainer:Trainer, warning:@escaping (String)->Void) throws {
        try sample(trainer.watts,trainer.cadence,trainer.heartRate,trainer.active)
        activity = ProcessInfo.processInfo.beginActivity(options:[.userInitiated,.idleSystemSleepDisabled],reason:"DRIV Bluetooth")
        let next = Timer(timeInterval:0.25,repeats:true) { [weak self] _ in
            guard let self = self else {return}
            do { try self.sample(trainer.watts,trainer.cadence,trainer.heartRate,trainer.active) }
            catch {
                if !self.failed { warning("Kunne ikke oppdatere rulledata eller lagre turen. Sjekk ledig plass.") }
                self.failed = true
            }
        }
        RunLoop.main.add(next,forMode:.common)
        timer = next
    }
    func end(normal:Bool) throws {
        timer?.invalidate()
        timer = nil
        if let activity = activity { ProcessInfo.processInfo.endActivity(activity) }
        activity = nil
        defer { try? FileManager.default.removeItem(at:directory) }
        try collect()
        result.saved = normal
        try diary?.save(result)
    }
}
