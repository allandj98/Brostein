import Foundation
import Combine
import CoreBluetooth
import SwiftUI

enum RideMode: String, CaseIterable { case read = "Kun måling", road = "Naturlig", erg = "ERG" }

// Click v1 and SF2 active-low ordinary button notifications. Only the edge of a single
// paddle is a shift. Other message types and simultaneous presses are ignored.
struct RidePaddles {
    private var previous:UInt32 = 0
    mutating func shift(_ packet:Data) -> Int {
        let bytes = Array(packet)
        guard (3...512).contains(bytes.count), bytes.first == 0x23 || bytes.first == 0x37 else { return 0 }
        let click = bytes[0] == 0x37
        var i = 1
        func number() -> UInt32? {
            var n:UInt32 = 0
            for bit in stride(from:0,through:28,by:7) {
                guard i < bytes.count else { return nil }
                let b = bytes[i]
                i += 1
                guard bit != 28 || b <= 15 else { return nil }
                n |= UInt32(b & 127) << bit
                if b < 128 { return n }
            }
            return nil
        }
        var keys:UInt32?, minus:UInt32?
        while i < bytes.count {
            guard let tag = number(), tag >= 8, let value = number() else { return 0 }
            if tag == 8 {
                guard keys == nil else { return 0 }
                keys = value
            } else if click && tag == 16 {
                guard minus == nil else { return 0 }
                minus = value
            } else if click {
                return 0
            } else if tag & 7 == 2 {
                guard Int(value) <= bytes.count-i else { return 0 }
                i += Int(value)
            } else if tag & 7 != 0 { return 0 }
        }
        guard let keys else { return 0 }
        let pressed:UInt32
        if click {
            guard let minus, keys <= 1, minus <= 1 else { return 0 }
            pressed = (keys == 0 ? 0x1000 : 0) | (minus == 0 ? 0x0100 : 0)
        } else {
            pressed = ~keys & 0x7700
        }
        let edge = pressed & ~previous
        previous = pressed
        guard edge != 0, pressed & 0x0700 == 0 || pressed & 0x7000 == 0 else { return 0 }
        return edge & 0x0700 == 0 ? 1 : -1
    }
}

// Match U2Metrics active-second windows using cumulative joules from the Mac bridge.
// Never interpolate across pauses, dropped samples or a break in the power feed.
struct RidePower {
    private var last:EngineState?
    private var samples = [Double]()
    private var partial = 0.0, energy = 0.0, fourth = 0.0
    private var windows = 0
    private(set) var average:Int?
    var normalized:Int? { windows == 0 ? nil : Int(sqrt(sqrt(fourth / Double(windows))).rounded()) }

    private mutating func interrupt() {
        samples.removeAll(keepingCapacity:true)
        partial = 0
        energy = 0
        last = nil
    }
    mutating func update(_ point:EngineState?, active:Bool) {
        guard active, let p = point, p.live, !p.paused, let work = p.work else {
            interrupt()
            return
        }
        if p.seconds > 0 { average = Int((work / p.seconds).rounded()) }
        defer { last = p }
        guard let prior = last, let before = prior.work else { return }
        var dt = p.seconds - prior.seconds
        if dt == 0 { return }
        guard dt > 0, dt <= 1.5, work >= before else { interrupt(); return }
        let watts = (work - before) / dt
        guard watts <= 5000 else { interrupt(); return }
        while dt > 1e-10 {
            let slice = min(dt,1 - partial)
            energy += slice * watts
            partial += slice
            dt -= slice
            if partial < 1 - 1e-9 { continue }
            samples.append(energy)
            partial = 0
            energy = 0
            if samples.count == 30 {
                let mean = samples.reduce(0,+) / 30
                fourth += mean * mean * mean * mean
                windows += 1
                samples.removeFirst()
            }
        }
    }
}

struct WattsRange {
    let minimum:Int
    let maximum:Int
    let increment:Int
    init?(_ data:Data) {
        let bytes = Array(data)
        guard bytes.count == 6 else { return nil }
        func word(_ i:Int) -> UInt16 { UInt16(bytes[i]) | (UInt16(bytes[i+1]) << 8) }
        let low = Int(Int16(bitPattern:word(0)))
        let high = min(1800,Int(Int16(bitPattern:word(2))))
        let step = Int(word(4))
        guard (1...50).contains(step) else { return nil }
        let first = low < 1 ? low + ((1-low+step-1)/step)*step : low
        guard first <= min(high,70) else { return nil }
        minimum = first
        maximum = high
        increment = step
    }
    func limit(_ value:Int) -> Int {
        minimum + (min(maximum,max(minimum,value))-minimum)/increment*increment
    }
}

struct RideDemand {
    let mode:RideMode
    let gear:Int
    let target:Int
    let grade:Int       // signed hundredths of a percent, from Unreal
    let difficulty:Int
    let speed:Double    // m/s
    let cadence:Int
    let watts:Int
    let mass:Double     // rider plus bike, kg

    var road:Int {
        let slope = Double(grade) * Double(difficulty) / 100
        let n = Double(gear-12)
        let outer = max(0,11-gear), high = max(0,gear-20)
        var ratio = pow(gear < 12 ? 1.095 : 1.046,n)
        ratio *= pow(0.995,Double(outer*outer)) * pow(1.007,Double(high*high))
        let v = min(13.5,max(4.5,speed))
        let drag = 0.605 * 0.32 * v * v / (max(43,mass)*9.80665)*10000
        let extra = (ratio-1)*(max(0,slope)+40) + (ratio*ratio*ratio-1)*drag
        // Gear 12, 100%: exact route grade within the same conservative
        // limits as the Windows bridge. Virtual gears change wheel load.
        return Int(max(-200,min(1600,slope+extra)).rounded())
    }
}

// Pure state machine. A single outstanding command needs BOTH a successful
// ATT write and a matching FTMS indication. Never queue terrain or ERG targets.
// A timed-out connection cannot be reused for a different command.
struct RideMotor {
    private enum Phase { case idle, acquired, running, stopping, resetting }
    private var phase = Phase.idle
    private var current:RideMode = .read
    private var applied = 0
    private var last = -Double.infinity
    private var deadline = Double.infinity
    private var wrote = false
    private var indication:UInt8?
    private var pending = [UInt8]()
    private var started = false
    private var neutralizing = false
    private var relief = true
    private(set) var releasing = false
    private(set) var failed = false
    var idle:Bool { phase == .idle && pending.isEmpty }
    mutating func revoke() { failed = true }
    static func command(_ mode:RideMode, _ value:Int) -> [UInt8] {
        let word = UInt16(truncatingIfNeeded:value)
        let low = UInt8(truncatingIfNeeded:word), high = UInt8(word >> 8)
        return mode == .erg ? [5,low,high] : [0x11,0,0,low,high,40,32]
    }
    mutating func acknowledged(_ success:Bool) {
        guard !pending.isEmpty else { return }
        if !success { failed = true }
        wrote = true
    }
    mutating func reply(_ data:Data) {
        let b = Array(data)
        guard b.count == 3, b[0] == 0x80, b[1] == pending.first, indication == nil else { return }
        indication = b[2]
    }
    mutating func release() { if !idle { releasing = true } }
    private mutating func complete(_ result:UInt8, _ now:Double) {
        let op = pending[0]
        guard result == 1 || (op == 7 && [2,4].contains(result)) else {
            failed = true
            return
        }
        switch op {
        case 0: phase = .acquired
        case 7: started = result == 1; phase = .running
        case 1: self = RideMotor()
        case 8: phase = .resetting
        case 5, 0x11:
            current = op == 5 ? .erg : .road
            let i = op == 5 ? 1 : 3
            applied = Int(Int16(bitPattern:UInt16(pending[i]) | (UInt16(pending[i+1]) << 8)))
            last = now
            if neutralizing { phase = .stopping }
        default: failed = true
        }
        pending = []
    }
    mutating func step(now:Double, demand:RideDemand?, sim:Bool, grid:WattsRange?) -> [UInt8]? {
        guard !failed else { return nil }
        let valid = demand?.mode == .road && sim || demand?.mode == .erg && grid != nil
        if !valid { release() }
        if !pending.isEmpty {
            if now >= deadline { failed = true; return nil }
            guard wrote, let indication else { return nil }
            complete(indication,now)
            if failed { return nil }
        }
        let cmd:[UInt8]
        if releasing {
            switch phase {
            case .idle: releasing = false; return nil
            case .running:
                if sim { cmd = Self.command(.road,0) }
                else if let grid { cmd = Self.command(.erg,grid.minimum) }
                else { failed = true; return nil }
            case .stopping: cmd = started ? [8,1] : [1]
            case .resetting, .acquired: cmd = [1]
            }
        } else {
            guard valid, let d = demand else { return nil }
            switch phase {
            case .idle: cmd = [0]
            case .acquired: cmd = [7]
            case .running:
                if d.mode == .erg, let grid {
                    relief = d.cadence > 0 ? d.cadence < (relief ? 50 : 40) : d.watts < 10
                    let goal = grid.limit(relief ? min(45,d.target) : d.target)
                    var next = grid.limit(min(goal,70))
                    if current == .erg {
                        guard applied != goal, goal < applied || now-last >= 0.2 else { return nil }
                        next = relief ? goal : grid.limit(min(goal,applied+max(20,grid.increment)))
                    }
                    cmd = Self.command(.erg,next)
                } else {
                    var next = 0
                    if current == .road {
                        guard applied != d.road, now-last >= 0.2 else { return nil }
                        next = min(applied+50,max(applied-50,d.road))
                    }
                    cmd = Self.command(.road,next)
                }
            case .stopping, .resetting: return nil
            }
        }
        neutralizing = releasing && phase == .running
        pending = cmd
        wrote = false
        indication = nil
        deadline = now + 1.8
        return cmd
    }
}

// Control is always opt-in, independent of the selected power meter, HR and
// cadence sources. This manager only connects to devices selected in this UI.
// A disconnect clears ownership and needs a fresh selection before more writes.
final class RideControls: NSObject, ObservableObject, CBCentralManagerDelegate, CBPeripheralDelegate {
    enum Role { case resistance, buttons }
    @Published var mode = RideMode.read
    @Published var difficulty = 100
    @Published var target = 180
    @Published private(set) var gear = 12
    @Published private(set) var devices = [TrainerDevice]()
    @Published private(set) var scanning:Role?
    @Published private(set) var resistance = "Kun måling"
    @Published private(set) var buttons = "↑ / ↓ eller − / +"
    @Published private(set) var sim = false
    @Published private(set) var erg = false
    @Published private(set) var hasRoller = false
    @Published private(set) var hasBars = false
    @Published private(set) var clickBattery:Int?
    @Published private(set) var shuttingDown = false
    private var manager:CBCentralManager?
    private var resultRole:Role?
    private var found = [UUID:CBPeripheral]()
    private var roller:CBPeripheral?
    private var bars:CBPeripheral?
    private var control:CBCharacteristic?
    private var status:CBCharacteristic?
    private var input:CBCharacteristic?
    private var wake:CBCharacteristic?
    private var reply:CBCharacteristic?
    private var sentWake = false
    private var wakeAttempts = 0
    private var retryWake = Double.infinity
    private var receivedButton = false
    private var warned = false
    private var features:[UInt8] = []
    private var range:WattsRange?
    private var pads = RidePaddles()
    private var motor = RideMotor()
    private var lastPoint:EngineState?
    private var power = RidePower()
    @Published private(set) var normalized:Int?
    @Published private(set) var average:Int?
    func resetPower() {
        power = RidePower()
        normalized = nil
        average = nil
    }
    private var live = false
    private var timer:Timer?
    private var deadline = Double.infinity
    private var scanEnd = Double.infinity
    private var barEnd = Double.infinity
    private var shutdown:(() -> Void)?
    private var now:Double { ProcessInfo.processInfo.systemUptime }
    private let ftms = CBUUID(string:"1826")
    private let batteryService = CBUUID(string:"180F")
    private let batteryLevel = CBUUID(string:"2A19")
    private let sf = CBUUID(string:"FC82")
    private static func pad(_ n:Int) -> CBUUID { CBUUID(string:"0000000\(n)-19CA-4651-86E5-FA29DCDD09D1") }

    var reportModel:String {
        let model = (roller?.name ?? "").uppercased()
        if model.contains("CORE 2") || model.contains("CORE2") { return "core2" }
        if model.contains("CORE") { return "core" }
        if model.contains("KICKR") { return "kickr" }
        return sim || erg ? "ftms" : "read"
    }
    deinit { timer?.invalidate() }
    func scan(_ role:Role) {
        guard scanning == nil else { return }
        found.removeAll()
        devices.removeAll()
        resultRole = role
        scanning = role
        if role == .buttons { buttons = "Trykk på + så Click blinker blått" }
        scanEnd = now + (role == .buttons ? 45 : 14)
        if timer == nil {
            let clock = Timer(timeInterval:0.10,repeats:true) { [weak self] _ in self?.pump() }
            RunLoop.main.add(clock,forMode:.common)
            timer = clock
        }
        if let manager { centralManagerDidUpdateState(manager) }
        else { manager = CBCentralManager(delegate:self,queue:.main) }
    }
    private func finishSearch() {
        guard let role = scanning else { return }
        manager?.stopScan()
        scanning = nil
        if role == .buttons {
            buttons = devices.isEmpty ? "Fant ingen gir. Vekk Click og søk igjen." : "Velg gir i listen"
        }
    }
    func stopScan() {
        if resultRole == .buttons && !hasBars { buttons = "↑ / ↓ eller − / +" }
        resultRole = nil
        if manager?.isScanning == true { manager?.stopScan() }
        scanning = nil
        devices.removeAll()
        found.removeAll()
    }
    func centralManagerDidUpdateState(_ central:CBCentralManager) {
        if central.state == .unknown { return }
        guard central.state == .poweredOn else {
            disconnect()
            resistance = "Kun måling · Sjekk Bluetooth-tilgang."
            return
        }
        guard let role = scanning else { return }
        let ids = role == .resistance ? [ftms] : [sf,Self.pad(1)]
        for item in central.retrieveConnectedPeripherals(withServices:ids) {
            if role == .resistance { add(item,name:nil) }
            else if let label = Self.buttonLabel(item.name ?? "",[],[]) { add(item,name:label) }
        }
        central.scanForPeripherals(withServices:nil,options:[CBCentralManagerScanOptionAllowDuplicatesKey:role == .buttons])
    }
    static func buttonLabel(_ name:String,_ ids:[CBUUID],_ manufacturer:[UInt8]) -> String? {
        let type = manufacturer.count >= 3 && manufacturer[0] == 0x4a && manufacturer[1] == 9 ? manufacturer[2] : 0
        let lower = name.lowercased()
        guard !lower.contains("kickr"), !ids.contains(CBUUID(string:"1826")) else { return nil }
        if type == 9 || lower.hasPrefix("zwift click") { return "Zwift Click" }
        guard [7,8].contains(type) || lower.hasPrefix("zwift ride") || lower.hasPrefix("zwift sf2")
            || ids.contains(Self.pad(1)) || (lower.hasPrefix("zwift") && ids.contains(CBUUID(string:"FC82"))) else { return nil }
        return (name.isEmpty ? "Zwift" : name) + (type == 8 ? " · Venstre" : type == 7 ? " · Høyre" : "")
    }
    private func add(_ p:CBPeripheral,name:String?) {
        guard scanning != nil, !(scanning == .buttons && p === roller), found[p.identifier] == nil, found.count < 32 else { return }
        found[p.identifier] = p
        devices.append(TrainerDevice(id:p.identifier,name:name ?? p.name ?? "Bluetooth"))
    }
    func centralManager(_ central:CBCentralManager,didDiscover p:CBPeripheral,
                        advertisementData ad:[String:Any],rssi RSSI:NSNumber) {
        let name = (ad[CBAdvertisementDataLocalNameKey] as? String) ?? p.name ?? ""
        let ids = ad[CBAdvertisementDataServiceUUIDsKey] as? [CBUUID] ?? []
        let manufacturer = Array(ad[CBAdvertisementDataManufacturerDataKey] as? Data ?? Data())
        if scanning == .resistance && (ids.contains(ftms) || name.uppercased().contains("KICKR")) {
            add(p,name:name.isEmpty ? "FTMS" : name)
        } else if scanning == .buttons, let label = Self.buttonLabel(name,ids,manufacturer) {
            add(p,name:label)
        }
    }
    func connect(_ item:TrainerDevice) {
        guard let role = resultRole, let p = found[item.id], let manager, manager.state == .poweredOn else { return }
        stopScan()
        if role == .resistance {
            guard !hasRoller, p !== bars else { return }
            roller = p
            hasRoller = true
            deadline = now+18
            resistance = "Kontrollerer FTMS …"
        } else {
            guard !hasBars, p !== roller else { return }
            bars = p
            hasBars = true
            barEnd = now+18
            buttons = "Kontrollerer girknappene …"
        }
        p.delegate = self
        manager.connect(p,options:nil)
    }
    func centralManager(_ central:CBCentralManager,didConnect p:CBPeripheral) {
        if p === roller { p.discoverServices([ftms]) }
        else if p === bars { p.discoverServices([sf,Self.pad(1),batteryService]) }
    }
    func centralManager(_ central:CBCentralManager,didFailToConnect p:CBPeripheral,error:Error?) { lost(p) }
    func centralManager(_ central:CBCentralManager,didDisconnectPeripheral p:CBPeripheral,error:Error?) { lost(p) }
    private func lost(_ p:CBPeripheral) {
        if p === roller { detachRoller("Kun måling · kontakten er brutt. Kontroller motstanden.") }
        if p === bars { detachBars() }
    }
    func detachBars() {
        let old = bars
        bars = nil
        clickBattery = nil
        old?.delegate = nil
        input = nil
        wake = nil
        reply = nil
        sentWake = false
        wakeAttempts = 0
        retryWake = .infinity
        receivedButton = false
        warned = false
        barEnd = .infinity
        pads = RidePaddles()
        hasBars = false
        buttons = "↑ / ↓ eller − / +"
        if let old, manager?.state == .poweredOn { manager?.cancelPeripheralConnection(old) }
    }
    func detachRoller(_ message:String = "Kun måling") {
        let old = roller
        roller = nil
        old?.delegate = nil
        control = nil
        status = nil
        features = []
        range = nil
        sim = false
        erg = false
        mode = .read
        gear = 12
        motor = RideMotor()
        deadline = .infinity
        lastPoint = nil
        live = false
        hasRoller = false
        resistance = message
        if let old, manager?.state == .poweredOn { manager?.cancelPeripheralConnection(old) }
        finishShutdown()
    }
    func disconnect() {
        stopScan()
        detachBars()
        detachRoller()
        timer?.invalidate()
        timer = nil
    }
    func peripheral(_ p:CBPeripheral,didDiscoverServices error:Error?) {
        guard error == nil, let services = p.services else { lost(p); return }
        if p === roller {
            guard let s = services.first(where:{ $0.uuid == ftms }) else {
                detachRoller("Kun måling · ingen FTMS-styring.")
                return
            }
            p.discoverCharacteristics(["2ACC","2AD8","2AD9","2ADA"].map { CBUUID(string:$0) },for:s)
        } else if p === bars {
            guard let s = services.first(where:{ $0.uuid == sf || $0.uuid == Self.pad(1) }) else { detachBars(); return }
            p.discoverCharacteristics([Self.pad(2),Self.pad(3),Self.pad(4)],for:s)
            if let battery = services.first(where:{ $0.uuid == batteryService }) {
                p.discoverCharacteristics([batteryLevel],for:battery)
            }
        }
    }
    func peripheral(_ p:CBPeripheral,didDiscoverCharacteristicsFor s:CBService,error:Error?) {
        if p === bars && s.uuid == batteryService {
            if let level = s.characteristics?.first(where:{ $0.uuid == batteryLevel && $0.properties.contains(.read) }) {
                p.readValue(for:level)
            }
            return
        }
        guard error == nil, let items = s.characteristics else { lost(p); return }
        if p === roller {
            func item(_ uuid:String) -> CBCharacteristic? { items.first { $0.uuid == CBUUID(string:uuid) } }
            guard let point = item("2AD9"), let change = item("2ADA"), let caps = item("2ACC"),
                  point.properties.contains([.write,.indicate]), change.properties.contains(.notify),
                  caps.properties.contains(.read) else { detachRoller("Kun måling · mangler FTMS-bekreftelse."); return }
            control = point
            status = change
            p.setNotifyValue(true,for:point)
            p.setNotifyValue(true,for:change)
            p.readValue(for:caps)
            if let grid = item("2AD8"), grid.properties.contains(.read) { p.readValue(for:grid) }
        } else if p === bars {
            guard let keys = items.first(where:{ $0.uuid == Self.pad(2) }),
                  let hello = items.first(where:{ $0.uuid == Self.pad(3) }),
                  keys.properties.contains(.notify) || keys.properties.contains(.indicate),
                  hello.properties.contains(.write) || hello.properties.contains(.writeWithoutResponse) else { detachBars(); return }
            input = keys
            wake = hello
            reply = items.first { $0.uuid == Self.pad(4) && ($0.properties.contains(.notify) || $0.properties.contains(.indicate)) }
            p.setNotifyValue(true,for:keys)
        }
    }
    private func capabilities() {
        guard features.count >= 8, control?.isNotifying == true, status?.isNotifying == true else { return }
        sim = features[5] & 0x20 != 0
        erg = features[4] & 8 != 0 && range != nil
        if sim || erg {
            deadline = .infinity
            resistance = "FTMS · " + (sim ? "Naturlig" : "") + (erg ? (sim ? " + ERG" : "ERG") : "")
        } else { resistance = "Kun måling · ingen bekreftet kontrollmodus." }
    }
    func peripheral(_ p:CBPeripheral,didUpdateNotificationStateFor c:CBCharacteristic,error:Error?) {
        guard error == nil, c.isNotifying else { lost(p); return }
        if p === roller { capabilities() }
        guard p === bars, !sentWake else { return }
        if c === input, let reply {
            p.setNotifyValue(true,for:reply)
            return
        }
        guard input?.isNotifying == true, reply?.isNotifying != false else { return }
        retryWake = now + 0.35
    }
    private func wakeButtons() {
        guard let bars, let wake, wakeAttempts < 3 else { retryWake = .infinity; return }
        let noResponse = wake.properties.contains(.writeWithoutResponse) &&
            (wakeAttempts != 1 || !wake.properties.contains(.write))
        if noResponse && !bars.canSendWriteWithoutResponse { return }
        bars.writeValue(Data("RideOn".utf8),for:wake,type:noResponse ? .withoutResponse : .withResponse)
        sentWake = true
        wakeAttempts += 1
        retryWake = now + 3
        buttons = "Venter på svar fra giret …"
    }
    func receiveButton(_ data:Data) {
        let direction = pads.shift(data)
        guard direction != 0 else { return }
        receivedButton = true
        retryWake = .infinity
        barEnd = .infinity
        shift(direction)
        if mode == .erg {
            buttons = direction < 0 ? "− registrert · lavere mål" : "+ registrert · høyere mål"
        } else { buttons = direction > 0 ? "+ registrert" : "− registrert" }
    }
    func peripheral(_ p:CBPeripheral,didWriteValueFor c:CBCharacteristic,error:Error?) {
        if p === roller && c === control { motor.acknowledged(error == nil) }
        if p === bars && c === wake && error != nil { detachBars() }
    }
    func peripheral(_ p:CBPeripheral,didUpdateValueFor c:CBCharacteristic,error:Error?) {
        guard error == nil, let data = c.value else {
            if c === control || c === status { lost(p) }
            return
        }
        if p === bars, c.uuid == batteryLevel, data.count == 1, data[0] <= 100 {
            clickBattery = Int(data[0])
            return
        }
        if p === bars, sentWake {
            if c === input || (c === reply && data.starts(with:Data("RideOn".utf8))) {
                retryWake = .infinity
                if !receivedButton && !warned { buttons = "Giret svarer · trykk + eller −" }
            }
            if c === input { receiveButton(data) }
        } else if p === roller {
            if c === control { motor.reply(data) }
            else if c === status, let op = data.first {
                if op == 3 || (!motor.releasing && [1,2,255].contains(op)) { motor.revoke() }
            } else if c.uuid == CBUUID(string:"2ACC") { features = Array(data); capabilities() }
            else if c.uuid == CBUUID(string:"2AD8") { range = WattsRange(data); capabilities() }
        }
    }
    func easy() {
        guard mode == .erg else { return }
        target = min(target,70)
    }
    func shift(_ direction:Int) {
        guard direction == 1 || direction == -1 else { return }
        if mode == .erg { target = max(30,min(1800,target+direction*5)) }
        if mode == .road { gear = max(1,min(24,gear+direction)) }
    }
    func update(_ point:EngineState?, active:Bool) {
        power.update(point,active:active)
        if normalized != power.normalized { normalized = power.normalized }
        if average != power.average { average = power.average }
        live = active
        lastPoint = point
        if !active || point?.paused != false { motor.release() }
    }
    private func demand() -> RideDemand? {
        guard !shuttingDown, live, let p = lastPoint, !p.paused, p.live,
              let age = p.age, age >= 0, age < 1.25, let slope = p.grade, let speed = p.speed else { return nil }
        return RideDemand(mode:mode,gear:gear,target:target,grade:slope,difficulty:difficulty,
                          speed:speed,cadence:p.rpm,watts:p.watts,mass:p.mass)
    }
    private func pump() {
        if now >= scanEnd && scanning != nil { finishSearch() }
        if now >= retryWake { wakeButtons() }
        if now >= barEnd {
            if sentWake {
                warned = true
                retryWake = .infinity
                barEnd = .infinity
                buttons = "Ingen knappetrykk mottatt · bruk ↑ ↓"
            } else {
                detachBars()
                buttons = "Tilkobling mislyktes · prøv igjen"
            }
        }
        if now >= deadline { detachRoller("Kun måling · ingen bekreftet FTMS-styring."); return }
        guard let p = roller, let point = control, sim || erg else { finishShutdown(); return }
        if let bytes = motor.step(now:now,demand:demand(),sim:sim,grid:erg ? range : nil) {
            p.writeValue(Data(bytes),for:point,type:.withResponse)
        }
        if motor.failed { detachRoller("Styring avbrutt. Sjekk motstanden på rulla."); return }
        if motor.idle { finishShutdown() }
    }
    func stop(_ complete:@escaping () -> Void) {
        update(nil,active:false)
        shuttingDown = true
        shutdown = complete
        if motor.idle { finishShutdown() }
    }
    private func finishShutdown() {
        if let complete = shutdown {
            shutdown = nil
            shuttingDown = false
            complete()
        }
    }
}

struct ResistanceControls: View {
    @ObservedObject var controller:RideControls
    var ride = false
    var body: some View {
        VStack(alignment:.leading,spacing:6) {
            if !ride {
                HStack {
                    Text("Kontrollerbar rulle").bold()
                    Spacer()
                    if controller.hasRoller {
                        Button("Koble fra") { controller.detachRoller() }
                    } else {
                        Button("Velg FTMS-rulle") { controller.scan(.resistance) }.disabled(controller.scanning != nil)
                    }
                }
                HStack {
                    Text("Zwift Click / Ride")
                    if let percent = controller.clickBattery {
                        Text("\(percent) %").foregroundStyle(percent <= 20 ? Color.orange : Color.secondary)
                    }
                    Text(controller.buttons).foregroundStyle(.secondary)
                    Spacer()
                    if controller.hasBars {
                        Button("Koble fra") { controller.detachBars() }
                    } else {
                        Button("Velg gir") { controller.scan(.buttons) }.disabled(controller.scanning != nil)
                    }
                }
                if controller.scanning != nil || !controller.devices.isEmpty {
                    HStack {
                        Text(controller.scanning == nil ? "Søket er ferdig" : "Søker …").foregroundStyle(.secondary)
                        Spacer()
                        Button("Avbryt") { controller.stopScan() }
                    }
                    ForEach(controller.devices) { item in
                        Button(item.name + " · " + String(item.id.uuidString.prefix(6))) { controller.connect(item) }
                    }
                }
            }
            if !ride || !controller.sim && !controller.erg {
                Text(controller.resistance).font(.caption)
            }
            if !ride && !controller.hasRoller {
                Text("Velg også KICKR som kontrollerbar rulle for å bruke gir eller ERG.")
                    .font(.caption).foregroundStyle(.secondary)
            }
            if controller.sim || controller.erg {
                HStack(spacing:5) {
                    Picker("Styring",selection:$controller.mode) {
                        Text("Kun måling").tag(RideMode.read)
                        if controller.sim { Text("Naturlig").tag(RideMode.road) }
                        if controller.erg { Text("ERG").tag(RideMode.erg) }
                    }.labelsHidden().frame(width:ride ? 105 : 125)
                    if controller.mode != .read {
                        Button("−") { controller.shift(-1) }
                        if !ride {
                            Text(controller.mode == .erg ? "\(controller.target) W" : "Gir \(controller.gear)")
                                .font(.headline.monospacedDigit())
                        }
                        Button("+") { controller.shift(1) }
                        if controller.mode == .erg {
                            Button("Lett") { controller.easy() }
                                .disabled(controller.target <= 70)
                                .help("Senk ERG-målet til 70 W")
                        }
                    }
                }
                if ride && controller.hasBars {
                    Text(controller.buttons).font(.caption)
                }
                if ride && controller.mode != .read, let average = controller.average {
                    Text("Snitt \(average) W").monospacedDigit()
                }
                if controller.mode != .read {
                    Text(controller.mode == .erg ? "↑ ↓ eller Click · mål ±5 W" : "↑ ↓ eller Click · gir 1–24")
                        .font(.caption).foregroundStyle(.secondary)
                }
                if controller.mode == .road {
                    Picker("Bakkefølelse",selection:$controller.difficulty) {
                        ForEach([0,25,50,75,100],id:\.self) { Text("\($0) %").tag($0) }
                    }.frame(width:208)
                    if !ride {
                        Text("Ved 100 % og gir 12 følger motstanden stigningen innenfor grenseverdiene.")
                            .font(.caption).foregroundStyle(.secondary)
                    }
                }
            }
        }
    }
}
