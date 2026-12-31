import Foundation
import Combine
import CoreBluetooth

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
    private var canRetry = false
    private var timer: Timer?
    private var deadline = Double.infinity
    private var telemetry = TrainerTelemetry()
    private var now: Double { ProcessInfo.processInfo.systemUptime }
    private let ftms = CBUUID(string: "1826"), cps = CBUUID(string: "1818")
    private let bike = CBUUID(string: "2AD2"), power = CBUUID(string: "2A63")

    func scan() {
        dispatchPrecondition(condition: .onQueue(.main))
        guard peripheral == nil else { return }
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
        central.scanForPeripherals(withServices: services, options: nil)
    }

    private func add(_ p: CBPeripheral, name: String?) {
        guard scanning, found[p.identifier] == nil else { return }
        let title = name ?? p.name ?? "Bluetooth-rulle"
        found[p.identifier] = p
        devices.append(TrainerDevice(id: p.identifier, name: title))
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
        canRetry = false
        reconnectAt = .infinity
        p.delegate = self
        status = "Kobler til \(device.name) …"
        deadline = now + 18
        startTimer()
        central.connect(p, options: nil)
    }
    func disconnect() {
        dispatchPrecondition(condition: .onQueue(.main))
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
        canRetry = false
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
        guard p === peripheral else { return }
        reset("Kunne ikke koble til. Lukk andre treningsapper og prøv på nytt.")
    }
    func centralManager(_ central: CBCentralManager, didDisconnectPeripheral p: CBPeripheral, error: Error?) {
        guard p === peripheral else { return }
        if canRetry && central.state == .poweredOn {
            // Reconnect only to a previously working, explicitly selected
            // peripheral. No substitute device and no phantom watts while waiting.
            clearStream()
            connecting = true
            canRetry = false
            reconnectAt = now + 1.5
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
            else if now >= reconnectAt, let p = peripheral, let central = manager, central.state == .poweredOn {
                reconnectAt = .infinity
                central.connect(p, options: nil)
            }
            return
        }
        let values = telemetry.snapshot(now)
        if values.active { canRetry = true }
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
        print("PASS FTMS, Cycling Power, split packets, coasting, timeout, wrap and truncation")
    }
}
