import Foundation
import Combine
import Network

// Only the course data belongs to the signed bundle. Never write into the app.
struct RoomEndpoint: Equatable {
    static let key = "no.driv.mac.room.endpoint.v1"
    let host: String
    let port: UInt16

    init?(_ address:String, _ number:String) {
        let value = address.trimmingCharacters(in:.whitespacesAndNewlines)
        let text = number.trimmingCharacters(in:.whitespacesAndNewlines)
        guard value.utf8.count <= 253,
              value.range(of:#"\A(?:[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?\.)+[a-zA-Z](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?\z"#,options:.regularExpression) != nil,
              !["localhost","invalid","local","test","example"].contains(String(value.lowercased().split(separator:".").last!)),
              text.range(of:#"\A[0-9]{1,5}\z"#,options:.regularExpression) != nil,
              let port = UInt16(text), port == 443 || port >= 1024 else { return nil }
        self.host = value.lowercased()
        self.port = port
    }

    // Accept the two-field Windows export in either order. Reject duplicate
    // keys, credentials, string ports and non-integer JSON numbers.
    static func parse(_ data:Data) -> Self? {
        guard data.count <= 1024, let text = String(data:data,encoding:.utf8),
              text.filter({ $0 == ":" }).count == 2,
              let fields = try? JSONSerialization.jsonObject(with:data) as? [String:Any],
              fields.count == 2, let host = fields["host"] as? String,
              let port = fields["port"] as? NSNumber,
              text.range(of:#""port"\s*:\s*[0-9]{1,5}\s*[,}]"#,options:.regularExpression) != nil else { return nil }
        return Self(host,port.stringValue)
    }

    func apply(to catalog:RoomCatalog) -> RoomCatalog {
        RoomCatalog(host:host,port:port,courses:catalog.courses)
    }
}

final class RoomProbe: ObservableObject {
    @Published private(set) var testing = false
    @Published private(set) var result:Bool?
    private var connection:NWConnection?

    func reset() {
        connection?.cancel()
        connection = nil
        testing = false
        result = nil
    }

    func start(_ endpoint:RoomEndpoint) {
        reset()
        let link = NWConnection(host:NWEndpoint.Host(endpoint.host),port:NWEndpoint.Port(rawValue:endpoint.port)!,using:.tls)
        connection = link
        testing = true
        let finish: (Bool)->Void = { [weak self, weak link] ok in
            guard let self, let link, self.connection === link else { return }
            self.reset()
            self.result = ok
        }
        link.stateUpdateHandler = { state in
            switch state {
            case .ready: finish(true)
            case .failed, .cancelled: finish(false)
            default: break
            }
        }
        link.start(queue:.main)
        DispatchQueue.main.asyncAfter(deadline:.now()+6) { finish(false) }
    }
}

struct RoomCatalog: Decodable {
    let host: String
    let port: UInt16
    let courses: [String:RoomCourse]

    static func load() -> Self? {
        guard let url = Bundle.main.url(forResource:"Rooms",withExtension:"json"),
              let bytes = try? Data(contentsOf:url) else { return nil }
        guard let catalog = try? JSONDecoder().decode(Self.self,from:bytes),
              catalog.port == 443 || catalog.port >= 1024 else { return nil }
        return catalog
    }
}

struct RoomCourse: Decodable {
    let version: String
    let end: Double
    let loop: Bool
    let lines: [String:String]

    func matches(_ snapshot:LiveSnapshot) -> Bool {
        !lines.isEmpty && lines.allSatisfy { snapshot.assets[$0.key]?.sha256 == $0.value }
    }
    static func validName(_ name:String) -> Bool {
        name.utf16.count <= 18 && name.last != " " &&
        name.range(of:#"\A[\p{L}\p{N}][\p{L}\p{N} ._-]*\z"#,options:.regularExpression) != nil
    }
    static func validCode(_ code:String) -> Bool {
        code.range(of:#"\A[A-HJ-NP-Z2-9]{8}\z"#,options:.regularExpression) != nil
    }
    func valid(_ point:[Double]) -> Bool {
        point.count == 5 && (0...end).contains(point[0]) && (0...40).contains(point[1]) &&
        (point[2] == 1 || (!loop && point[2] == -1)) &&
        (0...260).contains(point[3]) && (0...3500).contains(point[4])
    }

    func measurement(_ text:String, id:String, hold:Bool, weight:Double? = nil) -> [String:Any]? {
        let fields = text.components(separatedBy:"|")
        let rates = id == "calperates"
        guard fields.count == (rates ? 9 : 8), fields[0] == (rates ? "D3" : "D2"), fields[1] == id,
              fields.last == "1" || fields.last == "0" else { return nil }
        var p = fields[2...6].compactMap { Double($0) }
        guard p.count == 5 else { return nil }
        if p[3] == -1 { p[3] = 0 }
        guard valid(p) else { return nil }
        // A local display name is not evidence for a competitive split.
        var result:[String:Any] = ["p":p, "ms":-1, "ratio":"-", "ready":fields.last == "1", "hold":hold]
        if let weight, (20...250).contains(weight) {
            result["ratio"] = (p[4] / weight * 100).rounded(.toNearestOrEven) / 100
        }
        return result
    }

    func gameFrame(_ reply:[String:Any], hold:Bool, allowSpawn:Bool) -> String? {
        guard let delay = reply["delay"] as? Int, (0...999_000).contains(delay),
              let online = reply["online"] as? Int, (1...100).contains(online),
              let peers = reply["peers"] as? [[Any]], peers.count <= min(8,online-1),
              let buddy = reply["buddy"] as? Int, (0...Int(Int32.max)).contains(buddy) else { return nil }
        var rows = [String](), ids = Set<Int>()
        let locale = Locale(identifier:"en_US_POSIX")
        for row in peers {
            guard row.count == 9 || row.count == 7, let id = row[0] as? Int, id > 0,
                  ids.insert(id).inserted, let name = row[1] as? String, Self.validName(name) else { return nil }
            let p = row[2...6].compactMap { $0 as? Double }
            guard valid(p) else { return nil }
            let data = String(format:"%.3f|%.3f|%.0f|%.0f|%.0f",locale:locale,p[0],p[1],p[2],p[3],p[4])
            var peer = "\(id)|\(name)|\(data)"
            if row.count == 9 {
                guard let country = row[7] as? String,
                      country.range(of:#"\A(?:[A-Z]{2}|-)\z"#,options:.regularExpression) != nil else { return nil }
                var ratio = "-"
                if row[8] as? String != "-" {
                    guard let value = row[8] as? Double, (0...175).contains(value) else { return nil }
                    ratio = String(format:"%.2f",locale:locale,value)
                }
                peer += "|\(country)|\(ratio)|0"
            }
            rows.append(peer)
        }
        guard buddy == 0 || ids.contains(buddy) else { return nil }
        var station = "-1", direction = 1
        if allowSpawn, reply["spawn"] != nil {
            guard let s = reply["spawn"] as? [Double], s.count == 2,
                  valid([s[0],0,s[1],0,0]) else { return nil }
            station = String(format:"%.3f",locale:locale,s[0])
            direction = Int(s[1])
        }
        let header = "G2|\(delay)|\(online)|\(hold ? buddy : 0)|\(station)|\(direction)|\(hold ? 1 : 0)"
        let frame = ([header]+rows).joined(separator:"\n")
        return frame.utf8.count < 2048 ? frame : nil
    }
}

// A directory entry is not an invitation. Resolve the opaque handle again
// before joining, so a closed or unlisted room cannot be opened from a stale row.
struct OnlineRide: Decodable, Identifiable, Equatable {
    struct Sample: Decodable, Equatable {
        let index, m, w: Int
        let ratio: Double?
    }
    let route, version, handle: String
    let online: Int
    let names: [String]
    let started: Bool?
    var stats: [Sample]? = nil
    var id: String { handle }
    var displayNames: String {
        guard let stats, !stats.isEmpty else { return names.joined(separator:", ") }
        return names.enumerated().map { i, name in
            guard let point = stats.first(where:{ $0.index == i }) else { return name }
            let km = String(format:"%.2f",locale:Locale.current,Double(point.m)/1000)
            let ratio = point.ratio.map { String(format:" · %.2f W/kg",locale:Locale.current,$0) } ?? ""
            return "\(name) · \(km) km · \(point.w) W\(ratio)"
        }.joined(separator:"\n")
    }

    static func list(_ reply:[String:Any]?) -> [OnlineRide]? {
        guard let rows = reply?["rides"] as? [[String:Any]], rows.count <= 64,
              let data = try? JSONSerialization.data(withJSONObject:rows),
              let rides = try? JSONDecoder().decode([OnlineRide].self,from:data) else { return nil }
        var handles = Set<String>()
        for ride in rides {
            guard ride.handle.range(of:#"\A[a-f0-9]{24}\z"#,options:.regularExpression) != nil,
                  handles.insert(ride.handle).inserted,
                  ride.route.range(of:#"\A[a-z0-9-]{1,64}\z"#,options:.regularExpression) != nil,
                  (1...64).contains(ride.version.utf8.count), (1...100).contains(ride.online),
                  !ride.names.isEmpty, ride.names.count <= min(ride.online,10),
                  ride.names.allSatisfy(RoomCourse.validName) else { return nil }
            if let stats = ride.stats {
                var indices = Set<Int>()
                guard ride.started == true, stats.count <= ride.names.count else { return nil }
                for sample in stats {
                    guard ride.names.indices.contains(sample.index), indices.insert(sample.index).inserted,
                          (0...1_000_000).contains(sample.m), (0...3500).contains(sample.w) else { return nil }
                    if let ratio = sample.ratio, !(0...175).contains(ratio) { return nil }
                }
            }
        }
        return rides
    }
}

// Serial request/reply with a hard bound on message size and time. Connection
// identity and request ids invalidate delayed callbacks after a reconnect.
private final class RoomSocket {
    private let connection:NWConnection
    private var serial = 0
    private var response: (([String:Any]?) -> Void)?
    private var buffer = Data()
    private var started = false
    private let byteLimit:Int
    init(_ catalog:RoomCatalog, directory:Bool = false) {
        byteLimit = directory ? 65_536 : 8192
        let parameters:NWParameters = catalog.host == "127.0.0.1" ? .tcp : .tls
        // NWParameters.tls validates the chain and hostname using platform trust.
        connection = NWConnection(host:NWEndpoint.Host(catalog.host),port:NWEndpoint.Port(rawValue:catalog.port)!,using:parameters)
    }
    func cancel() {
        serial += 1
        response = nil
        connection.cancel()
    }
    func leave() {
        response = nil
        serial += 1
        let old = connection
        old.send(content:Data("{\"leave\":true}\n".utf8),completion:.contentProcessed { _ in old.cancel() })
        DispatchQueue.main.asyncAfter(deadline:.now()+1) { old.cancel() }
    }
    private func finish(_ input:[String:Any]?, _ task:Int) {
        guard task == serial, let callback = response else { return }
        response = nil
        if input == nil { connection.cancel() }
        callback(input)
    }
    func send(_ body:[String:Any], timeout:Double, then:@escaping ([String:Any]?) -> Void) {
        guard response == nil, var data = try? JSONSerialization.data(withJSONObject:body),
              data.count < 768 else { then(nil); return }
        data.append(10)
        serial += 1
        let task = serial
        response = then
        buffer.removeAll(keepingCapacity:true)
        if !started {
            started = true
            connection.start(queue:.main)
        }
        DispatchQueue.main.asyncAfter(deadline:.now()+timeout) { [weak self] in self?.finish(nil,task) }
        connection.send(content:data,completion:.contentProcessed { [weak self] error in
            guard let self, self.serial == task else { return }
            if error != nil { self.finish(nil,task) }
            else { self.read(task) }
        })
    }
    private func read(_ task:Int) {
        connection.receive(minimumIncompleteLength:1,maximumLength:8192) { [weak self] data, _, done, error in
            guard let self, self.serial == task, self.response != nil else { return }
            guard let data, error == nil, self.buffer.count + data.count <= self.byteLimit else {
                self.finish(nil,task)
                return
            }
            self.buffer.append(data)
            if let newline = self.buffer.firstIndex(of:10) {
                guard newline == self.buffer.count - 1,
                      let value = try? JSONSerialization.jsonObject(with:self.buffer) as? [String:Any] else {
                    self.finish(nil,task)
                    return
                }
                self.finish(value,task)
            } else if done { self.finish(nil,task) }
            else { self.read(task) }
        }
    }
}

final class PrivateRide: ObservableObject {
    @Published var nickname = "Rytter"
    @Published var invitation = ""
    @Published var visible = false {
        didSet { if !visible { shareMetrics = false } }
    }
    @Published var shareMetrics = false
    @Published var weightKG = ""
    private var weight: Double?
    @Published private(set) var rides:[OnlineRide]?
    private var picked = false
    @Published var hold = false
    @Published private(set) var code = ""
    @Published private(set) var route = ""
    @Published private(set) var host = false
    @Published private(set) var status = ""
    @Published private(set) var joined = false
    @Published private(set) var loading = false
    @Published private(set) var assisted = false
    private let bundled:RoomCatalog?
    private let preferences:UserDefaults?
    @Published private(set) var endpoint:RoomEndpoint?
    private var catalog:RoomCatalog? {
        guard let bundled else { return nil }
        // Only explicit test fixtures can use plaintext loopback.
        if preferences == nil { return bundled }
        return endpoint?.apply(to:bundled)
    }
    private var socket:RoomSocket?
    private var token = ""
    private var name = ""
    private var timer:Timer?
    private var waiting = false
    private var retry = 0
    private var previous = -Double.infinity
    private var outbound:(String,Double)?
    private var inbound:(String,Double)?
    private var invitationExpires = Date.distantPast
    private var joinedBefore = false
    private var released = false
    private var pendingStart:[Double]?
    private var uptime:Double { ProcessInfo.processInfo.systemUptime }
    var attached:Bool { !code.isEmpty }
    var allowed:Bool { !loading && (!attached || joined) }
    var shareable:String { host && joined && Date() < invitationExpires ? code : "" }

    convenience init() { self.init(catalog:RoomCatalog.load(),preferences:.standard) }
    init(catalog:RoomCatalog?, preferences:UserDefaults? = nil) {
        bundled = catalog
        self.preferences = preferences
        if let saved = preferences?.data(forKey:RoomEndpoint.key) {
            endpoint = RoomEndpoint.parse(saved)
        } else if let catalog {
            endpoint = RoomEndpoint(catalog.host,String(catalog.port))
        }
    }

    @discardableResult
    func configure(_ value:RoomEndpoint?) -> Bool {
        guard !loading, !attached, let preferences else { return false }
        if let value {
            guard let data = try? JSONSerialization.data(withJSONObject:["host":value.host,"port":Int(value.port)]) else { return false }
            preferences.set(data,forKey:RoomEndpoint.key)
        } else {
            preferences.removeObject(forKey:RoomEndpoint.key)
        }
        // Never carry an invitation or room-specific state to another server.
        leave()
        endpoint = value ?? bundled.flatMap { RoomEndpoint($0.host,String($0.port)) }
        status = endpoint == nil ? "Velg en server for fellestur." : "Serverinnstillingene er lagret."
        return true
    }
    deinit { timer?.invalidate(); socket?.cancel() }

    private func reason(_ reply:[String:Any]?) -> String {
        switch reply?["error"] as? String {
        case "version": return "Ulik kartversjon. Oppdater Brostein før start."
        case "expired": return "Koden er utløpt. Be om en ny kode."
        case "limited": return "For mange forsøk. Vent ett minutt."
        case "invalid": return "Fant ikke rommet. Sjekk koden."
        default: return "Ingen kontakt med romtjenesten. Du kan sykle alene."
        }
    }

    func browse() {
        guard !loading, !attached else { return }
        rides = nil
        guard let catalog else { status = "Romtjenesten er ikke konfigurert."; return }
        loading = true
        status = "Henter fellesturer …"
        let link = RoomSocket(catalog,directory:true)
        socket = link
        link.send(["op":"browse", "metrics":true],timeout:6) { [weak self, weak link] reply in
            guard let self, let link, self.socket === link else { return }
            link.cancel()
            self.socket = nil
            self.loading = false
            guard let entries = OnlineRide.list(reply) else {
                self.status = reply?["error"] as? String == "invalid"
                    ? "Serveren støtter ikke turlisten. Bruk romkode." : self.reason(reply)
                return
            }
            self.rides = entries
            self.status = entries.isEmpty ? "Ingen åpne fellesturer akkurat nå." : ""
        }
    }

    func hideRides() {
        guard !loading, !attached, rides != nil else { return }
        rides = nil
        status = ""
    }

    func compatible(_ ride:OnlineRide, installation:Installation) -> Bool {
        guard let course = catalog?.courses[ride.route], course.version == ride.version,
              installation.plans[ride.route] != nil else { return false }
        return course.matches(installation.snapshot)
    }

    func open(_ requested:String?, installation:Installation, pick:OnlineRide? = nil, select:@escaping (String)->Void) {
        guard !loading, !attached else { return }
        guard let catalog else { status = "Velg Serverinnstillinger og legg inn adressen fra verten."; return }
        name = nickname.trimmingCharacters(in:.whitespacesAndNewlines)
        guard RoomCourse.validName(name) else { status = "Velg et visningsnavn på 1–18 tegn."; return }
        let mass = weightKG.trimmingCharacters(in:.whitespacesAndNewlines).replacingOccurrences(of:",",with:".")
        weight = nil
        if !mass.isEmpty {
            guard mass.range(of:#"\A[0-9]{1,3}(?:\.[0-9]{1,3})?\z"#,options:.regularExpression) != nil,
                  let kg = Double(mass), (20...250).contains(kg) else {
                status = "Velg 20–250 kg eller la feltet stå tomt for å skjule W/kg."
                return
            }
            weight = kg
        }
        token = (0..<24).map { _ in String(format:"%02x",Int.random(in:0...255)) }.joined()
        var body:[String:Any]
        let typed = invitation.trimmingCharacters(in:.whitespacesAndNewlines).uppercased()
        if let pick {
            guard requested == nil, rides?.contains(pick) == true else {
                status = "Oppdater listen og velg turen på nytt."
                return
            }
            guard compatible(pick,installation:installation) else {
                status = reason(["error":"version"])
                return
            }
            body = ["op":"pick","handle":pick.handle]
        } else if let requested {
            guard let course = catalog.courses[requested], course.matches(installation.snapshot) else {
                status = reason(["error":"version"])
                return
            }
            body = ["op":"create","token":token,"route":requested,"version":course.version,"listed":visible]
        } else {
            guard RoomCourse.validCode(typed) else { status = "Skriv inn koden på åtte tegn."; return }
            body = ["op":"resolve","code":typed]
        }
        loading = true
        status = "Sjekker rom og kart …"
        let link = RoomSocket(catalog)
        socket = link
        link.send(body,timeout:6) { [weak self, weak link] reply in
            guard let self, let link, self.socket === link else { return }
            link.cancel()
            self.socket = nil
            self.loading = false
            if let pick, let error = reply?["error"] as? String, error == "invalid" || error == "expired" {
                self.rides?.removeAll { $0.id == pick.id }
                self.status = "Turen er ikke lenger tilgjengelig. Oppdater listen."
                return
            }
            let target = requested ?? pick?.route
            guard let id = reply?["route"] as? String, let key = reply?["code"] as? String,
                  RoomCourse.validCode(key), target == nil ? key == typed : id == target else {
                self.status = self.reason(reply)
                return
            }
            guard let course = catalog.courses[id], reply?["version"] as? String == course.version,
                  course.matches(installation.snapshot), installation.plans[id] != nil else {
                self.status = self.reason(["error":"version"])
                return
            }
            if let expires = reply?["expires"] as? Double, expires.isFinite {
                self.invitationExpires = Date(timeIntervalSince1970:expires/1000)
            }
            self.code = key
            self.picked = pick != nil
            self.rides = nil
            self.invitation = ""
            self.host = requested != nil
            self.route = id
            self.assisted = false
            select(id)
            self.connect()
        }
    }

    private func connect() {
        guard let catalog, let course = catalog.courses[route], attached, socket == nil else { return }
        let link = RoomSocket(catalog)
        socket = link
        status = retry > 0 ? "Frakoblet · prøver igjen …" : "Kobler til …"
        link.send(["op":"join","code":code,"route":route,"version":course.version,"token":token,
                   "name":name,"extended":true,"country":"-","visible":visible,
                   "metrics":visible && shareMetrics], timeout:5) { [weak self, weak link] reply in
            guard let self, let link, self.socket === link else { return }
            guard let id = reply?["joined"] as? Int, id > 0 else {
                if let reply, reply["error"] != nil {
                    // A resolved code can still fail when the nickname is taken.
                    // Allow an explicit retry without detaching an existing ride.
                    if !self.host && !self.joinedBefore {
                        let retryCode = self.picked ? "" : self.code
                        self.leave()
                        self.invitation = retryCode
                        self.status = reply["error"] as? String == "invalid"
                            ? "Rommet er lukket eller navnet er opptatt. Prøv et annet navn eller finn en ny tur."
                            : self.reason(reply)
                        return
                    }
                    self.status = self.reason(reply)
                    link.cancel()
                    self.socket = nil
                    return
                }
                self.dropped()
                return
            }
            self.joinedBefore = true
            self.joined = true
            self.retry = 0
            self.previous = -.infinity
            self.outbound = nil
            self.waiting = false
            self.tick()
            let clock = Timer(timeInterval:0.05,repeats:true) { [weak self] _ in self?.tick() }
            RunLoop.main.add(clock,forMode:.common)
            self.timer = clock
        }
    }
    private func dropped() {
        socket?.cancel()
        socket = nil
        timer?.invalidate()
        timer = nil
        joined = false
        inbound = ("G1|-1|0",uptime)
        status = "Frakoblet · " + (released ? "turen fortsetter lokalt." : "venter på kontakt.")
        let attempt = token
        retry = min(5,retry+1)
        DispatchQueue.main.asyncAfter(deadline:.now()+Double(retry)) { [weak self] in
            guard let self, self.token == attempt else { return }
            self.connect()
        }
    }
    func engine(_ text:String) {
        if joined { outbound = (text,uptime) }
    }
    func nextFrame() -> String? {
        defer { inbound = nil }
        guard let (text,stamp) = inbound, uptime-stamp < 0.8 else { return nil }
        if text.hasPrefix("G2|0|") {
            released = true
            pendingStart = nil
        }
        return text
    }
    private func tick() {
        guard joined, !waiting, let link = socket, let course = catalog?.courses[route],
              uptime - previous >= 0.10 else { return }
        let sample = outbound
        outbound = nil
        let body:[String:Any]
        let hasSample:Bool
        if let (text,stamp) = sample, uptime-stamp < 0.5, let m = course.measurement(text,id:route,hold:hold,weight:weight) {
            hasSample = true
            body = m
        } else {
            guard uptime - previous >= 1 else { return }
            hasSample = false
            body = ["waiting":true]
        }
        previous = uptime
        waiting = true
        link.send(body,timeout:1.2) { [weak self, weak link] reply in
            guard let self, let link, self.socket === link else { return }
            self.waiting = false
            guard let reply, let ready = reply["members"] as? [String], let pending = reply["waiting"] as? [String],
                  ready.count + pending.count <= 100, (ready+pending).allSatisfy(RoomCourse.validName) else {
                self.dropped()
                return
            }
            if hasSample {
                // The server supplies the late start exactly once. Until the
                // game reads it, refresh peer data without losing the placement.
                var frame = reply
                let starting = !self.released && reply["delay"] as? Int == 0
                if starting, let placement = self.pendingStart { frame["spawn"] = placement }
                guard self.uptime-self.previous < 1.2,
                      let text = course.gameFrame(frame,hold:self.hold,allowSpawn:starting) else {
                    self.dropped()
                    return
                }
                if starting { self.pendingStart = frame["spawn"] as? [Double] }
                if self.hold && (reply["buddy"] as? Int ?? 0) > 0 { self.assisted = true }
                self.inbound = (text,self.uptime)
            }
            let description = [("Klar",ready),("Venter",pending)].compactMap { title,names in
                names.isEmpty ? nil : title + " · " + names.prefix(5).joined(separator:", ")
            }.joined(separator:"    ")
            if description != self.status { self.status = description }
        }
    }
    func leave(close:Bool = false) {
        timer?.invalidate()
        timer = nil
        if joined { socket?.leave() } else { socket?.cancel() }
        socket = nil
        if host && close, let catalog {
            let closing = RoomSocket(catalog)
            closing.send(["op":"close","code":code,"token":token],timeout:4) { reply in
                closing.cancel()
                if reply?["closed"] as? Bool != true && !self.attached {
                    self.status = "Kunne ikke bekrefte at rommet er lukket."
                }
            }
        }
        name = ""
        route = ""
        code = ""
        token = ""
        invitation = ""
        visible = false
        weight = nil
        weightKG = ""
        picked = false
        rides = nil
        status = ""
        host = false
        retry = 0
        hold = false
        loading = false
        joined = false
        joinedBefore = false
        invitationExpires = .distantPast
        released = false
        pendingStart = nil
        outbound = nil
        inbound = nil
    }
}
