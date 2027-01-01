import Foundation
import Combine
import CoreBluetooth
import SwiftUI

struct TrainerDevice: Identifiable, Hashable {
    let id: UUID
    let name: String
}

// Bluetooth SIG GATT Specification Supplement. Decode complete packets before
// updating the watchdog. Split FTMS cadence or pulse packets never renew power.
private struct TrainerTelemetry {
    private struct Sample {
        var value = 0
        var time = -Double.infinity
        func fresh(_ now: Double) -> Bool { now >= time && now - time < 3 }
        func read(_ now: Double) -> Int { fresh(now) ? value : 0 }
    }
    private var power = Sample(), rpm = Sample(), pulse = Sample()
    private var meter = Sample(), crankRPM = Sample()
    private var lastCrank: (count: UInt16, ticks: UInt16, time: Double)?

    func snapshot(_ now: Double) -> (active: Bool, watts: Int, cadence: Int, heartRate: Int) {
        let primary = power.fresh(now) ? power : meter
        guard primary.fresh(now) else { return (false, 0, 0, 0) }
        return (true, primary.value, rpm.fresh(now) ? rpm.value : crankRPM.read(now), pulse.read(now))
    }

    @discardableResult
    mutating func accept(_ data: Data, ftms: Bool, now: Double) -> Bool {
        let b = Array(data)
        guard b.count >= 2 else { return false }
        func u16(_ i: Int) -> UInt16 { UInt16(b[i]) | (UInt16(b[i+1]) << 8) }
        func signed(_ i: Int) -> Int { Int(Int16(bitPattern: u16(i))) }
        let flags = Int(u16(0))
        if ftms {
            // Indoor Bike Data (2AD2). More Data omits instantaneous speed.
            var i = flags & 1 == 0 ? 4 : 2
            guard b.count >= i else { return false }
            var watts: Int?, cadence: Int?, hr: Int?
            let sizes = [0,2,2,2,3,2,2,2,5,1,1,2,2]
            for bit in 1...12 where flags & (1 << bit) != 0 {
                guard b.count >= i + sizes[bit] else { return false }
                if bit == 2 { cadence = (Int(u16(i)) + 1) / 2 }
                if bit == 6 { watts = signed(i) }
                if bit == 9 { hr = Int(b[i]) }
                i += sizes[bit]
            }
            if let w = watts, (-200...3500).contains(w) { power = Sample(value: max(0, w), time: now) }
            if let c = cadence, c <= 260 { rpm = Sample(value: c, time: now) }
            if let h = hr { pulse = Sample(value: h <= 250 ? h : 0, time: now) }
        } else {
            // Cycling Power Measurement (2A63) may have wheel data before crank data.
            let sizes = [1,0,2,0,6,4,4,4,3,2,2,2]
            var length = 4, crankIndex: Int?
            for bit in sizes.indices where flags & (1 << bit) != 0 {
                if bit == 5 { crankIndex = length }
                length += sizes[bit]
            }
            guard b.count >= length, (-200...3500).contains(signed(2)) else { return false }
            meter = Sample(value: max(0, signed(2)), time: now)
            if let i = crankIndex {
                let count = u16(i), ticks = u16(i+2)
                if let old = lastCrank, now - old.time < 10 {
                    let revolutions = Int(count &- old.count)
                    let interval = Int(ticks &- old.ticks)
                    // Repeated events while coasting must not refresh cadence.
                    if revolutions == 0 && interval == 0 { return true }
                    if interval > 0 && revolutions > 0 {
                        let rate = (revolutions * 60 * 1024 + interval / 2) / interval
                        if rate <= 260 { crankRPM = Sample(value: rate, time: now) }
                    }
                }
                lastCrank = (count, ticks, now)
            }
        }
        return true
    }
}

// A profile remembers only the CoreBluetooth UUID for each role. Scans still
// require an explicit action. Guests keep their choices in memory only.
private struct SensorChoice {
    private(set) var preferred: UUID?
    private(set) var attempts = 0
    private var key: String?
    static func storageKey(_ profile: String, _ role: String) -> String? {
        guard let owner = UUID(uuidString: profile) else { return nil }
        return "Brostein.BLE.v1." + owner.uuidString + "." + role
    }
    init(_ profile: String = "", _ role: String = "power") {
        key = Self.storageKey(profile, role)
        if let key = key, let raw = UserDefaults.standard.string(forKey: key) {
            preferred = UUID(uuidString: raw)
        }
    }
    func matches(_ id: UUID) -> Bool { preferred == id }
    mutating func remember(_ id: UUID) {
        attempts = 0
        guard preferred != id else { return }
        preferred = id
        if let key = key { UserDefaults.standard.set(id.uuidString, forKey: key) }
    }
    mutating func forget() {
        preferred = nil
        attempts = 0
        if let key = key { UserDefaults.standard.removeObject(forKey: key) }
    }
    mutating func resetRetries() { attempts = 0 }
    mutating func retry(_ id: UUID) -> Double? {
        guard matches(id), attempts < 3 else { return nil }
        let delay = [1.5, 3.0, 6.0][attempts]
        attempts += 1
        return delay
    }
}

// 2A37 reports either 8 or 16 bits, optionally followed by energy and RR.
// 2A5B uses an independent, wrapping clock in units of 1/1024 second.
private struct AuxiliaryMeasurement {
    private var current = 0
    private var stamp = -Double.infinity
    private var crank: (count: UInt16, ticks: UInt16, when: Double)?
    func read(_ now: Double) -> Int {
        now >= stamp && now - stamp < 3 ? current : 0
    }
    mutating func accept(_ packet: Data, pulse: Bool, now: Double) -> Bool {
        let bytes = Array(packet)
        guard let first = bytes.first else { return false }
        let flags = Int(first)
        func short(_ i: Int) -> UInt16 {
            UInt16(bytes[i]) | (UInt16(bytes[i+1]) << 8)
        }
        if pulse {
            let wide = flags & 1 != 0
            let offset = (wide ? 3 : 2) + (flags & 8 != 0 ? 2 : 0)
            guard flags & 0xe0 == 0 else { return false }
            if flags & 16 != 0 {
                guard bytes.count >= offset + 2, (bytes.count-offset) % 2 == 0 else { return false }
            } else if bytes.count != offset { return false }
            let bpm = wide ? Int(short(1)) : Int(bytes[1])
            guard flags & 6 != 4, (1...250).contains(bpm) else {
                current = 0
                stamp = -.infinity
                return false
            }
            current = bpm
            stamp = now
            return true
        }
        guard flags == 2 || flags == 3 else { return false }
        let i = flags == 3 ? 7 : 1
        guard bytes.count == i+4 else { return false }
        let count = short(i), ticks = short(i+2)
        if let previous = crank, now >= previous.when, now - previous.when < 10 {
            let turns = Int(count &- previous.count)
            let elapsed = Int(ticks &- previous.ticks)
            // Repeated events mean coasting. Never extend a reading with them.
            if turns == 0 && elapsed == 0 { return false }
            guard turns > 0, elapsed > 0 else { return false }
            let rpm = (turns * 60 * 1024 + elapsed / 2) / elapsed
            guard (1...260).contains(rpm) else { crank = nil; return false }
            current = rpm
            stamp = now
            crank = (count, ticks, now)
            return true
        }
        crank = (count, ticks, now)
        return false
    }

    static func combine(_ primary: (active: Bool, watts: Int, cadence: Int, heartRate: Int),
                        pulse: Int, rpm: Int) -> (active: Bool, watts: Int, cadence: Int, heartRate: Int) {
        guard primary.active else { return (false, 0, 0, 0) }
        return (true, primary.watts, rpm > 0 ? rpm : primary.cadence, pulse > 0 ? pulse : primary.heartRate)
    }
}

// Independent readers keep a failed accessory from disrupting the power
// connection. Only the measurement characteristic can be subscribed to.
private final class AuxiliaryReader: NSObject, ObservableObject, CBCentralManagerDelegate, CBPeripheralDelegate {
    let pulse: Bool
    let service: CBUUID
    let measurement: CBUUID
    @Published private(set) var devices = [TrainerDevice]()
    @Published private(set) var scanning = false
    @Published private(set) var selected = false
    @Published private(set) var value = 0
    @Published private(set) var status = "Valgfri"
    @Published private var choice = SensorChoice()
    var remembered: Bool { choice.preferred != nil }
    var title: String { pulse ? "Pulsklokke eller pulsbelte" : "Kadenssensor" }
    private var manager: CBCentralManager?
    private var peripheral: CBPeripheral?
    private var found = [UUID: CBPeripheral]()
    private var stream = AuxiliaryMeasurement()
    private var timer: Timer?
    private var deadline = Double.infinity
    private var reconnectAt = Double.infinity
    private var subscribed = false
    private var now: Double { ProcessInfo.processInfo.systemUptime }

    init(pulse: Bool) {
        self.pulse = pulse
        service = CBUUID(string: pulse ? "180D" : "1816")
        measurement = CBUUID(string: pulse ? "2A37" : "2A5B")
        super.init()
    }
    deinit { timer?.invalidate() }
    func setProfile(_ profile: String) {
        disconnect()
        choice = SensorChoice(profile, pulse ? "heart" : "cadence")
        status = remembered ? "Husket på denne Mac-en" : "Valgfri"
    }
    func forget() {
        disconnect()
        choice.forget()
        status = "Valgfri"
    }
    func disconnect() { stop("Frakoblet") }
    private func clearReading() {
        subscribed = false
        stream = AuxiliaryMeasurement()
        value = 0
    }
    private func stop(_ text: String) {
        let old = peripheral
        peripheral = nil
        old?.delegate = nil
        timer?.invalidate()
        timer = nil
        if let central = manager, central.state == .poweredOn {
            if central.isScanning { central.stopScan() }
            if let old = old, old.state != .disconnected { central.cancelPeripheralConnection(old) }
        }
        scanning = false
        selected = false
        found.removeAll()
        devices.removeAll()
        clearReading()
        reconnectAt = .infinity
        deadline = .infinity
        status = text
    }
    private func watch() {
        timer?.invalidate()
        let next = Timer(timeInterval: 0.4, repeats: true) { [weak self] _ in self?.tick() }
        RunLoop.main.add(next, forMode: .common)
        timer = next
    }
    func scan() {
        guard !selected && !scanning else { return }
        scanning = true
        found.removeAll()
        devices.removeAll()
        status = "Søker …"
        deadline = now + 14
        watch()
        if let central = manager { centralManagerDidUpdateState(central) }
        else { manager = CBCentralManager(delegate: self, queue: .main) }
    }
    func centralManagerDidUpdateState(_ central: CBCentralManager) {
        if central.state == .unknown { return }
        guard central.state == .poweredOn else {
            stop("Kontroller Bluetooth-tilgangen og søk igjen.")
            return
        }
        guard scanning, !selected else { return }
        for p in central.retrieveConnectedPeripherals(withServices: [service]) { add(p, name: nil) }
        if scanning { central.scanForPeripherals(withServices: [service], options: nil) }
    }
    private func add(_ p: CBPeripheral, name: String?) {
        guard scanning, found[p.identifier] == nil else { return }
        let device = TrainerDevice(id: p.identifier, name: name ?? p.name ?? title)
        found[p.identifier] = p
        devices.append(device)
        if choice.matches(device.id) { connect(device) }
    }
    func centralManager(_ central: CBCentralManager, didDiscover p: CBPeripheral,
                        advertisementData: [String: Any], rssi RSSI: NSNumber) {
        add(p, name: advertisementData[CBAdvertisementDataLocalNameKey] as? String)
    }
    func connect(_ device: TrainerDevice) {
        guard !selected, let central = manager, central.state == .poweredOn,
              let p = found[device.id], p.identifier == device.id else { return }
        central.stopScan()
        scanning = false
        selected = true
        devices.removeAll()
        found.removeAll()
        peripheral = p
        p.delegate = self
        deadline = now + 18
        reconnectAt = .infinity
        choice.resetRetries()
        status = "Kobler til …"
        watch()
        central.connect(p, options: nil)
    }
    func centralManager(_ central: CBCentralManager, didConnect p: CBPeripheral) {
        guard p === peripheral else { return }
        p.discoverServices([service])
    }
    private func lost(_ p: CBPeripheral) {
        guard p === peripheral, !reconnectAt.isFinite else { return }
        clearReading()
        if manager?.state == .poweredOn, let delay = choice.retry(p.identifier) {
            reconnectAt = now + delay
            deadline = reconnectAt + 18
            status = "Kobler til samme sensor igjen …"
        } else { stop("Mistet kontakten. Søk igjen.") }
    }
    func centralManager(_ central: CBCentralManager, didFailToConnect p: CBPeripheral, error: Error?) { lost(p) }
    func centralManager(_ central: CBCentralManager, didDisconnectPeripheral p: CBPeripheral, error: Error?) { lost(p) }
    func peripheral(_ p: CBPeripheral, didDiscoverServices error: Error?) {
        guard p === peripheral else { return }
        guard error == nil, let s = p.services?.first(where: { $0.uuid == service }) else {
            stop("Sensoren støttes ikke.")
            return
        }
        p.discoverCharacteristics([measurement], for: s)
    }
    func peripheral(_ p: CBPeripheral, didDiscoverCharacteristicsFor s: CBService, error: Error?) {
        guard p === peripheral, s.uuid == service else { return }
        guard error == nil, let c = s.characteristics?.first(where: { $0.uuid == measurement }),
              c.properties.contains(.notify) || c.properties.contains(.indicate) else {
            stop("Ingen støttet måling.")
            return
        }
        p.setNotifyValue(true, for: c)
    }
    func peripheral(_ p: CBPeripheral, didUpdateNotificationStateFor c: CBCharacteristic, error: Error?) {
        guard p === peripheral, c.uuid == measurement, !reconnectAt.isFinite else { return }
        guard error == nil && c.isNotifying else { stop("Målingen er avbrutt. Søk igjen."); return }
        subscribed = true
        deadline = .infinity
        tick()
    }
    func peripheral(_ p: CBPeripheral, didUpdateValueFor c: CBCharacteristic, error: Error?) {
        guard p === peripheral, c.uuid == measurement, subscribed, error == nil, let data = c.value else { return }
        if stream.accept(data, pulse: pulse, now: now),
           !choice.matches(p.identifier) || choice.attempts > 0 { choice.remember(p.identifier) }
        tick()
    }
    func read(_ time: Double) -> Int { subscribed ? stream.read(time) : 0 }
    private func tick() {
        if scanning {
            if now >= deadline {
                manager?.stopScan()
                scanning = false
                timer?.invalidate()
                status = devices.isEmpty ? "Ingen funnet. Vekk sensoren og søk igjen." : "Velg en sensor."
            }
            return
        }
        if now >= deadline { stop("Ingen kontakt. Prøv igjen."); return }
        if now >= reconnectAt, let p = peripheral, choice.matches(p.identifier),
           let central = manager, central.state == .poweredOn {
            reconnectAt = .infinity
            central.connect(p, options: nil)
            return
        }
        guard subscribed else { return }
        let reading = read(now)
        if value != reading { value = reading }
        let text = reading > 0 ? (peripheral?.name ?? title) : "Tilkoblet · venter på måling"
        if status != text { status = text }
    }
}

// All delegate calls and UI actions use the main queue. No control point is
// discovered or written. Bluetooth permission is requested only on explicit scan.
final class Trainer: NSObject, ObservableObject, CBCentralManagerDelegate, CBPeripheralDelegate {
    @Published private(set) var devices: [TrainerDevice] = []
    @Published private(set) var scanning = false
    @Published private(set) var connected = false
    @Published private(set) var connecting = false
    @Published private(set) var active = false
    @Published private(set) var status = "Vekk rulla ved å tråkke og søk etter Bluetooth-enheter."
    @Published private(set) var watts = 0
    @Published private(set) var cadence = 0
    @Published private(set) var heartRate = 0
    private var manager: CBCentralManager?
    private var found: [UUID: CBPeripheral] = [:]
    private var peripheral: CBPeripheral?
    private var subscribed = Set<CBUUID>()
    private var requestedScan = false
    private var scanByNameAt = Double.infinity
    private var reconnectAt = Double.infinity
    @Published private var choice = SensorChoice()
    @Published private(set) var hasProfile = false
    fileprivate let belt = AuxiliaryReader(pulse: true)
    fileprivate let crank = AuxiliaryReader(pulse: false)
    private var currentProfile: String?
    var remembered: Bool { choice.preferred != nil }
    private var timer: Timer?
    private var deadline = Double.infinity
    private var telemetry = TrainerTelemetry()
    private var now: Double { ProcessInfo.processInfo.systemUptime }
    private let ftms = CBUUID(string: "1826"), cps = CBUUID(string: "1818")
    private let bike = CBUUID(string: "2AD2"), power = CBUUID(string: "2A63")

    func setProfile(_ id: String) {
        dispatchPrecondition(condition: .onQueue(.main))
        guard currentProfile != id else { return }
        disconnect()
        currentProfile = id
        hasProfile = UUID(uuidString: id) != nil
        choice = SensorChoice(id, "power")
        belt.setProfile(id)
        crank.setProfile(id)
        status = remembered ? "Vekk wattkilden. Ved søk kobles samme enhet til igjen." :
            "Vekk rulla ved å tråkke og søk etter Bluetooth-enheter."
    }

    func forgetPower() {
        guard !active else { return }
        reset("Velg en ny wattkilde ved neste søk.")
        choice.forget()
    }

    func scan() {
        dispatchPrecondition(condition: .onQueue(.main))
        guard peripheral == nil else { return }
        if belt.remembered { belt.scan() }
        if crank.remembered { crank.scan() }
        requestedScan = true
        devices.removeAll()
        found.removeAll()
        status = "Gjør Bluetooth klar …"
        if let central = manager {
            centralManagerDidUpdateState(central)
        } else {
            manager = CBCentralManager(delegate: self, queue: .main)
        }
    }

    private func startTimer() {
        timer?.invalidate()
        let next = Timer(timeInterval: 0.4, repeats: true) { [weak self] _ in self?.tick() }
        RunLoop.main.add(next, forMode: .common)
        timer = next
    }
    deinit { timer?.invalidate() }

    func centralManagerDidUpdateState(_ central: CBCentralManager) {
        guard central.state == .poweredOn else {
            if central.state == .unknown { return }
            let message: String
            switch central.state {
            case .poweredOff: message = "Slå på Bluetooth på Mac-en og søk igjen."
            case .unauthorized: message = "Tillat Bluetooth for Brostein i Systeminnstillinger → Personvern og sikkerhet → Bluetooth."
            case .unsupported: message = "Bluetooth LE støttes ikke på denne maskinen."
            default: message = "Bluetooth starter på nytt. Søk igjen."
            }
            reset(message)
            return
        }
        guard requestedScan, peripheral == nil else { return }
        requestedScan = false
        if central.isScanning { central.stopScan() }
        status = "Søker etter ruller og wattmålere …"
        scanning = true
        deadline = now + 14
        scanByNameAt = now + 7
        startTimer()
        let services = [ftms, cps]
        for p in central.retrieveConnectedPeripherals(withServices: services) { add(p, name: nil) }
        if scanning { central.scanForPeripherals(withServices: services, options: nil) }
    }

    private func add(_ p: CBPeripheral, name: String?) {
        guard scanning, found[p.identifier] == nil else { return }
        let title = name ?? p.name ?? "Bluetooth-rulle"
        found[p.identifier] = p
        let device = TrainerDevice(id: p.identifier, name: title)
        devices.append(device)
        if choice.matches(device.id) { connect(device) }
    }
    func centralManager(_ central: CBCentralManager, didDiscover p: CBPeripheral,
                        advertisementData: [String: Any], rssi RSSI: NSNumber) {
        let localName = advertisementData[CBAdvertisementDataLocalNameKey] as? String
        let services = advertisementData[CBAdvertisementDataServiceUUIDsKey] as? [CBUUID] ?? []
        // For the last half of a scan, also admit KICKRs with a shortened or
        // proprietary advertisement. Still enforce supported services on connect.
        if scanByNameAt.isFinite || services.contains(ftms) || services.contains(cps) ||
           (localName ?? p.name ?? "").localizedCaseInsensitiveContains("KICKR") {
            add(p, name: localName)
        }
    }

    func connect(_ device: TrainerDevice) {
        dispatchPrecondition(condition: .onQueue(.main))
        guard peripheral == nil, let central = manager, central.state == .poweredOn,
              let p = found[device.id] else { return }
        central.stopScan()
        scanning = false
        devices.removeAll()
        found.removeAll()
        peripheral = p
        connecting = true
        choice.resetRetries()
        reconnectAt = .infinity
        p.delegate = self
        status = "Kobler til \(device.name) …"
        deadline = now + 18
        startTimer()
        central.connect(p, options: nil)
    }
    func disconnect() {
        dispatchPrecondition(condition: .onQueue(.main))
        belt.disconnect()
        crank.disconnect()
        reset("Frakoblet.")
    }
    private func reset(_ reason: String) {
        let previous = peripheral
        peripheral = nil
        previous?.delegate = nil
        timer?.invalidate()
        timer = nil
        if let central = manager, central.state == .poweredOn {
            if central.isScanning { central.stopScan() }
            if let p = previous, p.state != .disconnected { central.cancelPeripheralConnection(p) }
        }
        scanning = false
        requestedScan = false
        devices.removeAll()
        found.removeAll()
        clearStream()
        connecting = false
        reconnectAt = .infinity
        status = reason
    }

    private func clearStream() {
        subscribed.removeAll()
        telemetry = TrainerTelemetry()
        active = false
        watts = 0
        cadence = 0
        heartRate = 0
        connected = false
    }

    func centralManager(_ central: CBCentralManager, didConnect p: CBPeripheral) {
        guard p === peripheral else { return }
        p.discoverServices([ftms, cps])
    }
    func centralManager(_ central: CBCentralManager, didFailToConnect p: CBPeripheral, error: Error?) {
        lost(central, p)
    }
    func centralManager(_ central: CBCentralManager, didDisconnectPeripheral p: CBPeripheral, error: Error?) {
        lost(central, p)
    }
    private func lost(_ central: CBCentralManager, _ p: CBPeripheral) {
        guard p === peripheral, !reconnectAt.isFinite else { return }
        if central.state == .poweredOn, let delay = choice.retry(p.identifier) {
            // Reconnect only to a previously working, explicitly selected
            // peripheral. No substitute device and no phantom watts while waiting.
            clearStream()
            connecting = true
            reconnectAt = now + delay
            deadline = reconnectAt + 18
            status = "Mistet kontakten. Kobler til samme rulle igjen …"
        } else {
            reset("Forbindelsen ble brutt. Søk etter rulla på nytt.")
        }
    }
    func peripheral(_ p: CBPeripheral, didDiscoverServices error: Error?) {
        guard p === peripheral else { return }
        let services = p.services?.filter { $0.uuid == ftms || $0.uuid == cps } ?? []
        guard error == nil, !services.isEmpty else {
            reset("Fant ingen støttet wattkilde. Prøv å koble til igjen.")
            return
        }
        for service in services {
            p.discoverCharacteristics([service.uuid == ftms ? bike : power], for: service)
        }
    }
    func peripheral(_ p: CBPeripheral, didDiscoverCharacteristicsFor service: CBService, error: Error?) {
        guard p === peripheral, error == nil else { return }
        for c in service.characteristics ?? [] where c.uuid == bike || c.uuid == power {
            if c.properties.contains(.notify) || c.properties.contains(.indicate) {
                p.setNotifyValue(true, for: c)
            }
        }
    }
    func peripheral(_ p: CBPeripheral, didUpdateNotificationStateFor c: CBCharacteristic, error: Error?) {
        guard p === peripheral else { return }
        guard !reconnectAt.isFinite, c.uuid == bike || c.uuid == power else { return }
        if error == nil && c.isNotifying { subscribed.insert(c.uuid) }
        else { subscribed.remove(c.uuid) }
        if !subscribed.isEmpty {
            connecting = false
            connected = true
            tick()
        } else if connected {
            reset("Mistet wattmålingen. Koble til på nytt.")
        }
    }
    func peripheral(_ p: CBPeripheral, didUpdateValueFor c: CBCharacteristic, error: Error?) {
        guard p === peripheral, error == nil, subscribed.contains(c.uuid), let data = c.value else { return }
        if telemetry.accept(data, ftms: c.uuid == bike, now: now) { tick() }
    }

    private func tick() {
        if scanning {
            if now >= scanByNameAt && now < deadline, let central = manager, central.state == .poweredOn {
                scanByNameAt = .infinity
                central.stopScan()
                central.scanForPeripherals(withServices: nil, options: nil)
            }
            guard now >= deadline else { return }
            manager?.stopScan()
            scanning = false
            timer?.invalidate()
            status = devices.isEmpty ? "Ingen rulle funnet. Tråkk litt, lukk andre treningsapper og søk igjen." : "Velg rulla di."
            return
        }
        guard connected else {
            if now >= deadline { reset("Fikk ikke kontakt med wattmåleren. Vekk rulla og prøv igjen.") }
            else if now >= reconnectAt, let p = peripheral, choice.matches(p.identifier),
                    let central = manager, central.state == .poweredOn {
                reconnectAt = .infinity
                central.connect(p, options: nil)
            }
            return
        }
        let time = now
        let values = AuxiliaryMeasurement.combine(telemetry.snapshot(time), pulse: belt.read(time), rpm: crank.read(time))
        if values.active, let id = peripheral?.identifier, !choice.matches(id) || choice.attempts > 0 {
            choice.remember(id)
        }
        if watts != values.watts { watts = values.watts }
        if cadence != values.cadence { cadence = values.cadence }
        if heartRate != values.heartRate { heartRate = values.heartRate }
        if active != values.active { active = values.active }
        let text = active ? "Tilkoblet · \(peripheral?.name ?? "Rulle")" : "Tilkoblet. Tråkk for å sende watt."
        if text != status { status = text }
    }

    static func check() throws {
        func verify(_ ok: Bool, _ step: String) throws {
            if !ok { throw NSError(domain: "DRIV.Trainer", code: 1, userInfo: [NSLocalizedDescriptionKey: step]) }
        }
        var t = TrainerTelemetry()
        let full = Data([0x44,0x02, 0,0, 181,0, 0x5e,1, 147])
        for n in 0..<full.count {
            try verify(!t.accept(Data(full.prefix(n)), ftms: true, now: 0), "truncated FTMS")
        }
        try verify(!t.snapshot(0).active, "empty")
        t.accept(full, ftms: true, now: 1)
        let result = t.snapshot(1)
        try verify(result.active && result.watts == 350 && result.cadence == 91 && result.heartRate == 147, "FTMS")
        let packed = Data([0xff, 0x1f, 0,0, 160,0, 0,0, 0,0,0, 0,0, 252,0, 0,0, 0,0,0,0,0, 155, 0, 0,0, 0,0])
        try verify(t.accept(packed, ftms: true, now: 2), "FTMS optional fields")
        try verify(t.snapshot(2).heartRate == 155 && t.snapshot(2).watts == 252 && t.snapshot(2).cadence == 80, "FTMS alignment")
        t = TrainerTelemetry()
        t.accept(full, ftms: true, now: 1)
        t.accept(Data([5,0,154,0]), ftms: true, now: 3)
        try verify(t.snapshot(3).cadence == 77 && t.snapshot(3).watts == 350, "split FTMS")
        try verify(!t.snapshot(4).active && t.snapshot(4).watts == 0, "power timeout")
        t.accept(Data([0x41,0,255,255]), ftms: true, now: 5)
        try verify(t.snapshot(5).active && t.snapshot(5).watts == 0, "zero is live")
        t = TrainerTelemetry()
        let crank = Data([0x35,0, 244,1, 32,9,9, 0,0,0,0,0,0, 255,255,0,254])
        for n in 0..<crank.count {
            try verify(!t.accept(Data(crank.prefix(n)), ftms: false, now: 0), "truncated CPS")
        }
        t.accept(crank, ftms: false, now: 1)
        let rollover = Data([0x20,0, 9,1, 0,0,0,2])
        t.accept(rollover, ftms: false, now: 2)
        try verify(t.snapshot(2).watts == 265 && t.snapshot(2).cadence == 60, "CPS counter wrap")
        t.accept(rollover, ftms: false, now: 5)
        try verify(t.snapshot(5).active && t.snapshot(5).cadence == 0, "coasting crank")
        t.accept(full, ftms: true, now: 6)
        t.accept(rollover, ftms: false, now: 7)
        try verify(t.snapshot(7).watts == 350 && t.snapshot(9).watts == 265, "FTMS priority and CPS fallback")
        var belt = AuxiliaryMeasurement()
        let complete = Data([0x1f, 151, 0, 10, 0, 7, 3, 8, 3])
        for n in [0, 1, 2, 3, 4, 5, 6, 8] {
            try verify(!belt.accept(Data(complete.prefix(n)), pulse: true, now: 0), "truncated heart rate")
        }
        try verify(belt.accept(Data([0, 140]), pulse: true, now: 1) && belt.read(1) == 140, "8 bit heart rate")
        try verify(belt.accept(complete, pulse: true, now: 2) && belt.read(2) == 151, "16 bit heart rate, energy, RR")
        try verify(!belt.accept(Data([0x04, 141]), pulse: true, now: 3) && belt.read(3) == 0, "lost skin contact")
        try verify(!belt.accept(Data([1, 0, 1]), pulse: true, now: 3), "ignore invalid heart rate")
        try verify(belt.accept(Data([6, 155]), pulse: true, now: 4) && belt.read(7) == 0, "heart rate expiry")
        var csc = AuxiliaryMeasurement()
        let first = Data([3, 0, 0, 1, 0, 5, 0, 255, 255, 0, 254])
        let next = Data([2, 0, 0, 0, 2])
        for n in 0..<first.count {
            try verify(!csc.accept(Data(first.prefix(n)), pulse: false, now: 0), "truncated CSC")
        }
        try verify(!csc.accept(Data([1, 0, 0, 0, 0, 0, 0]), pulse: false, now: 0), "wheel-only CSC")
        try verify(!csc.accept(first, pulse: false, now: 1), "CSC requires baseline")
        try verify(csc.accept(next, pulse: false, now: 2) && csc.read(2) == 60, "CSC wheel offset and wrap")
        try verify(!csc.accept(next, pulse: false, now: 4) && csc.read(5) == 0, "CSC coasting")
        try verify(!csc.accept(Data([2, 1, 0, 1, 2]), pulse: false, now: 5), "invalid crank speed")
        try verify(!csc.accept(first, pulse: false, now: 18), "CSC resynchronization")
        let selected = AuxiliaryMeasurement.combine(result, pulse: 151, rpm: 88)
        let fallback = AuxiliaryMeasurement.combine(result, pulse: 0, rpm: 0)
        let stopped = AuxiliaryMeasurement.combine(t.snapshot(20), pulse: 153, rpm: 91)
        try verify(selected.watts == 350 && selected.heartRate == 151 && selected.cadence == 88, "accessory priority")
        try verify(fallback.heartRate == 147 && fallback.cadence == 91, "trainer fallback")
        try verify(!stopped.active && stopped.watts == 0 && stopped.heartRate == 0 && stopped.cadence == 0, "accessories cannot resume power")

        let owner = UUID(), other = UUID()
        try verify(SensorChoice.storageKey("guest", "power") == nil, "no guest persistence")
        try verify(SensorChoice.storageKey(owner.uuidString, "heart") != SensorChoice.storageKey(other.uuidString, "heart"),
                   "separate owner choices")
        try verify(SensorChoice.storageKey(owner.uuidString, "heart") != SensorChoice.storageKey(owner.uuidString, "cadence"),
                   "separate role choices")
        var policy = SensorChoice()
        try verify(policy.retry(other) == nil, "no automatic discovery by name")
        policy.remember(owner)
        try verify(!policy.matches(other) && policy.retry(other) == nil, "different device never substituted")
        for seconds in [1.5, 3.0, 6.0] {
            try verify(policy.retry(owner) == seconds, "bounded exact-ID reconnect")
        }
        try verify(policy.retry(owner) == nil, "reconnect exhausted")
        policy.remember(owner)
        try verify(policy.retry(owner) == 1.5, "good measurement resets retries")
        policy.forget()
        try verify(!policy.matches(owner) && policy.retry(owner) == nil, "forget and release")
        print("PASS separate HR, CSC, role priority, identity, bounded retries and guest privacy")
        print("PASS FTMS, Cycling Power, split packets, coasting, timeout, wrap and truncation")
    }
}

private struct AuxiliaryRow: View {
    @ObservedObject var reader: AuxiliaryReader

    var body: some View {
        VStack(alignment: .leading, spacing: 5) {
            HStack {
                Label(reader.title, systemImage: reader.pulse ? "heart" : "arrow.triangle.2.circlepath")
                if reader.value > 0 {
                    Text("\(reader.value) \(reader.pulse ? "bpm" : "o/min")").monospacedDigit()
                }
                Spacer()
                if reader.selected || reader.scanning {
                    Button(reader.scanning ? "Avbryt" : "Koble fra") { reader.disconnect() }
                } else {
                    Button("Søk") { reader.scan() }
                        .accessibilityLabel("Søk etter \(reader.title.lowercased())")
                }
                if reader.remembered {
                    Button("Glem") { reader.forget() }
                        .accessibilityLabel("Glem \(reader.title.lowercased())")
                }
            }
            Text(reader.status).font(.caption).foregroundStyle(.secondary).lineLimit(2)
            if !reader.devices.isEmpty {
                ScrollView {
                    ForEach(reader.devices) { item in
                        HStack {
                            Text(item.name).lineLimit(1)
                            Text(String(item.id.uuidString.prefix(6))).font(.caption.monospaced()).foregroundStyle(.secondary)
                            Spacer()
                            Button("Koble til") { reader.connect(item) }
                        }.padding(.vertical, 2)
                    }
                }.frame(maxHeight: 88)
            }
        }
    }
}

struct TrainerSensorPanel: View {
    @ObservedObject var trainer: Trainer
    var body: some View {
        DisclosureGroup {
            VStack(alignment: .leading, spacing: 10) {
                if trainer.remembered {
                    HStack {
                        Text("Valgt wattkilde").font(.callout)
                        Spacer()
                        Button("Glem wattkilde") { trainer.forgetPower() }.disabled(trainer.active)
                    }
                }
                Text("Bruker du pulsklokke? Slå på sending av puls over Bluetooth på klokken før du søker.")
                    .font(.caption).foregroundStyle(.secondary)
                AuxiliaryRow(reader: trainer.belt)
                AuxiliaryRow(reader: trainer.crank)
                Text(trainer.hasProfile
                     ? "Ved neste søk kobles bare tidligere valgte sensorer til automatisk."
                     : "Gjestens valg glemmes ved utlogging.")
                    .font(.caption).foregroundStyle(.secondary)
            }.padding(.top, 8)
        } label: { Text("Pulsklokke, pulsbelte og kadenssensor").font(.callout.bold()) }
    }
}
