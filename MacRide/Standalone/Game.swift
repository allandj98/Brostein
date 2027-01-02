import AppKit

// IDs match the Windows CSV and FDrivOutfit. No user-entered text reaches Unreal.
struct MacRideSetup: Codable, Equatable {
    static let slots = ["Bike", "Helmet", "Glasses", "Jersey", "Bibs", "Gloves", "Socks", "Shoes"]
    var choices: [String:Int] = [:]
    var weight = 90
    var kg: Int { min(200, max(35, weight)) }
    subscript(slot:String) -> Int {
        get {
            let value = choices[slot] ?? 0
            return (0...(slot == "Bike" ? 2 : 9)).contains(value) ? value : 0
        }
        set { choices[slot] = newValue }
    }
    var arguments: [String] { arguments(for:.original) }
    func arguments(for kit:RideKit) -> [String] {
        // Match Karriere.Aero in RideProgress.cs, including the TT multiplier.
        let jersey = self["Jersey"], socks = self["Socks"]
        let tenths = (jersey == 9 ? 20 : 2 * jersey) + (socks == 9 ? 10 : socks)
        let aero = self["Bike"] == 2 ? 2000 + 8 * tenths : 10 * tenths
        let slots = Self.slots.filter { kit == .original || ($0 != "Jersey" && $0 != "Bibs") }
        return kit.arguments + slots.map { "-Kit" + $0 + "=" + String(self[$0]) }
            + ["-RiderWeight=\(kg)", String(format:"-DrivAero=%d.%02d",aero / 100,aero % 100)]
    }
}

struct ManualSummary {
    let seconds:UInt32
    let metres:UInt32
    let watts:UInt32
    let ascent:UInt32
}

// Rendering IDs match DRIV-Start/Plagg.cs and DrivOutfit.h. Store stable
// names, never raw command-line values supplied by a preferences file.
enum RideKit: String, CaseIterable {
    case original, brostein, primapelle, aeroRace, evade, training, mechanism, unoMobility, unoNorway, unoDenmark

    var appearance: (name: String, shirt: Int, bibs: Int, renderID: Int) {
        switch self {
        case .original: return ("Oslo · Pro", 0xFA531C, 0x161B2A, 0)
        case .brostein: return ("Brostein", 0xF3F1E9, 0x15171C, 1)
        case .primapelle: return ("Pissei Primapelle Ultra", 0xF5F3EB, 0x17191F, -101)
        case .aeroRace: return ("Castelli Aero Race 7.0", 0xCD2135, 0x20171E, -103)
        case .evade: return ("MAAP Evade Pro Base", 0x375996, 0x14253D, -104)
        case .training: return ("MAAP Training", 0xB9A7DA, 0x302336, -107)
        case .mechanism: return ("Pas Normal Studios Mechanism Pro", 0x12625E, 0x29342A, -108)
        case .unoMobility: return ("Uno-X Mobility", 0xE51320, 0x11131B, -102)
        case .unoNorway: return ("Uno-X Norge", 0xDB1028, 0x11131B, -105)
        case .unoDenmark: return ("Uno-X Danmark", 0xDB1028, 0x11131B, -106)
        }
    }

    var arguments: [String] {
        guard self != .original else { return [] }
        return ["-KitJersey=\(appearance.renderID)", "-KitBibs=\(appearance.renderID)"]
    }

    private static func key(_ profile: String) -> String? {
        UUID(uuidString: profile).map { "rideKit.v1." + $0.uuidString }
    }

    static func load(_ profile: String, from defaults: UserDefaults = .standard) -> RideKit {
        guard let key = key(profile), let value = defaults.string(forKey: key) else { return .original }
        return RideKit(rawValue: value) ?? .original
    }

    func save(_ profile: String, to defaults: UserDefaults = .standard) {
        guard let key = Self.key(profile) else { return }
        defaults.set(rawValue, forKey: key)
    }
}

@MainActor
final class PackagedGame: NSObject, NSApplicationDelegate, ObservableObject {
    @Published var display: NSView?
    private var child: Process?
    private var quitting = false
    private let helpers = Bundle.main.bundleURL.appendingPathComponent("Contents/Helpers")
    // Closures keep room credentials, sensors and controls in the launcher.
    var stopResistance: ((@escaping () -> Void) -> Void)?
    private var stopping = false
    var roomSend: ((String) -> Void)?
    var roomReceive: (() -> String?)?
    var backup = false
    var setup = MacRideSetup()
    var english = false
    private(set) var manualSummary:ManualSummary?
    func key(_ name:String) { (display as? RideSurface)?.press(name) }
    func focusRide() { if let display { display.window?.makeFirstResponder(display) } }
    var shift: ((Int) -> Void)?
    func start(content: CourseTransfer, watts: Int, bridge: URL?, savesRide: Bool, kit: RideKit = .original, finished: @escaping (String?) -> Void) throws {
        guard child == nil, !stopping else { throw CocoaError(.executableLoad) }
        manualSummary = nil
        let task = Self.process(helpers:helpers,content:content,watts:watts,bridge:bridge,setup:setup,english:english,kit:kit)
        if bridge != nil && savesRide {
            task.arguments?.append("-BrosteinDiary")
            if backup { task.arguments?.append("-BrosteinSync") }
        }
        let surface = try RideSurface(.zero)
        surface.showLoading(title:content.files.id, english:english)
        task.environment?["BROSTEIN_VIEW"] = surface.file.path
        surface.shift = shift
        if let send = roomSend, let receive = roomReceive {
            surface.roomSend = send
            surface.roomReceive = receive
            Self.enableGroup(task, route:content.files.id)
        }
        task.arguments?.append(contentsOf:["-RenderOffscreen", "-ForceRes", "-unattended"])
        task.terminationHandler = { process in
            DispatchQueue.main.async {
                self.display = nil
                if bridge == nil { self.manualSummary = surface.manualSummary }
                surface.finish()
                self.child = nil
                let ok = process.terminationReason == .exit && process.terminationStatus == 0
                self.stopping = true
                let complete = {
                    self.stopping = false
                    finished(ok ? nil : "Spillet stoppet (kode \(process.terminationStatus)).")
                    if self.quitting { NSApp.reply(toApplicationShouldTerminate:true) }
                    else { NSApp.activate(ignoringOtherApps:true) }
                }
                if let stop = self.stopResistance { stop(complete) }
                else { complete() }
            }
        }
        do { try task.run() }
        catch { surface.finish(); throw error }
        child = task
        display = surface
        surface.start(task)
    }

    static func enableGroup(_ task:Process, route:String) {
        // DrivGroupPort is an activation flag. Only the per-ride mapping carries data.
        task.arguments?.append(contentsOf:["-DrivGroupPort=45671", "-DrivPrivate5A", "-DrivRoute=" + route])
    }

    static func process(helpers:URL,content:CourseTransfer,watts:Int,bridge:URL?,
                        setup:MacRideSetup = MacRideSetup(),english:Bool = false,kit:RideKit = .original) -> Process {
        let task = Process()
        task.executableURL = helpers.appendingPathComponent("DrivOslo.app/Contents/MacOS/DrivOslo")
        task.currentDirectoryURL = helpers
        // UE 5.9 starts memory tracking before parsing arguments. Keep it
        // active so AppKit allocations cannot race tracker teardown at launch.
        var args = ["-LLM", "-DrivPersona=0", "-RiderHeight=175", "-RiderBuild=1", english ? "-BrosteinEnglish" : "-BrosteinNorwegian",
                    "-windowed", "-ResX=1440", "-ResY=810",
                    "-nosplash", "-noanalytics", "-saveddirsuffix=Brostein"]
        args += setup.arguments(for:kit)
        var env = ProcessInfo.processInfo.environment
        let id = content.files.id
        let level = "/Engine/Maps/Entry"
        // UE 5.9's default cache clips daylight above 12 EV. Offset the
        // lighting cache to cover -4...16 EV without changing camera exposure.
        var rendering = ["r.EyeAdaptation.CachedLightingPreExposure=8"]
        if id == "kongsveien" {
            args.insert(level + "?game=/Script/DrivOslo.KongDrivGameMode",at:0)
            args.append("-ExecCmds=r.PSO.EvictionTime 5")
            // Large procedural city meshes span many VSM levels. Limit the
            // marking work to five levels, keeping a 655 m outer radius.
            rendering += ["r.Shadow.Virtual.Clipmap.FirstLevel=11",
                          "r.Shadow.Virtual.Clipmap.LastLevel=15"]
        } else {
            args.insert(level,at:0)
            if id != "tryvann" { args.append("-DrivNorge=" + id) }
        }
        args.append("-DPCVars=" + rendering.joined(separator:","))
        env["BROSTEIN_CONTENT"] = content.install.project.appendingPathComponent("Content").path
        env["DRIV_STREAM_SIGNAL"] = content.signal?.path
        env["BROSTEIN_VIEW"] = nil
        env["DRIV_MAC_BRIDGE"] = nil
        env["BROSTEIN_SENSOR_ROOT"] = nil
        if let bridge {
            env["DRIV_MAC_BRIDGE"] = bridge.path
            env["BROSTEIN_SENSOR_ROOT"] = Installation.cache.path
            args += ["-DrivSensorOnly", "-DrivMacBridge=" + bridge.path]
        } else {
            args.append("-DrivManualWatts=\(watts)")
        }
        task.arguments = args
        task.environment = env
        task.standardInput = FileHandle.nullDevice
        task.standardOutput = FileHandle.nullDevice
        task.standardError = FileHandle.nullDevice
        return task
    }

    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool { true }

    func applicationShouldTerminate(_ sender: NSApplication) -> NSApplication.TerminateReply {
        if stopping { quitting = true; return .terminateLater }
        guard let child else { return .terminateNow }
        quitting = true
        if child.isRunning { child.terminate() }
        return .terminateLater
    }
}

// One NSWindow owns the menu and the active game. Only pixels and input
// cross this mapping. Profile, Bluetooth and diary stay in the Swift app.
@MainActor
final class RideSurface: NSView {
    static let width = 1440, height = 810, header = 4096
    static let bytes = width * height * 4 + header
    let file = Installation.cache.appendingPathComponent("View-" + UUID().uuidString)
    private let fd: Int32
    private let map: UnsafeMutableRawPointer
    var roomSend: ((String) -> Void)?
    var roomReceive: (() -> String?)?
    var shift: ((Int) -> Void)?
    private(set) var currentFrame:CGImage?
    private var frameID: UInt32 = 0
    private var timer: Timer?
    private var queued = [(String, CGPoint)]()
    private var pointer = CGPoint(x:-1,y:-1)
    private var oldMoves = false
    private let image = CALayer()
    private let loading = NSTextField(labelWithString:"Gjør klar turen …")
    override var acceptsFirstResponder: Bool { true }
    override var isFlipped: Bool { true }

    init(_ area: NSRect) throws {
        let handle = open(file.path, O_RDWR | O_CREAT | O_EXCL | O_CLOEXEC, 0o600)
        guard handle >= 0 else { throw CocoaError(.fileWriteUnknown) }
        guard ftruncate(handle, off_t(Self.bytes)) == 0,
              let address = mmap(nil,Self.bytes,PROT_READ|PROT_WRITE,MAP_SHARED,handle,0),
              address != MAP_FAILED else {
            close(handle)
            unlink(file.path)
            throw CocoaError(.fileWriteUnknown)
        }
        fd = handle
        map = address
        super.init(frame:area)
        autoresizingMask = [.width,.height]
        wantsLayer = true
        layer?.backgroundColor = NSColor.black.cgColor
        layer?.addSublayer(image)
        loading.textColor = .white
        loading.font = .systemFont(ofSize:21,weight:.medium)
        loading.alignment = .center
        addSubview(loading)
    }

    required init?(coder:NSCoder) { nil }

    func showLoading(title:String,english:Bool) {
        loading.stringValue = "Brostein    /    " + title + (english ? "    ·    Preparing your ride …" : "    ·    Gjør klar turen …")
    }

    // The helper never writes a diary, FIT or records. Swift can save an
    // isolated manual summary for a signed-in rider.
    var manualSummary:ManualSummary? {
        let data = map.assumingMemoryBound(to:UInt32.self)
        guard data[20] == 1, data[21] > 0 else { return nil }
        return ManualSummary(seconds:data[21],metres:data[22],watts:data[23],ascent:data[24])
    }
    func press(_ name:String) {
        guard !name.isEmpty, name.utf8.count < 32, queued.count < 12 else { return }
        queued.append((name,pointer))
        window?.makeFirstResponder(self)
    }
    private var picture: CGRect {
        let factor = min(bounds.width / CGFloat(Self.width),bounds.height / CGFloat(Self.height))
        let w = CGFloat(Self.width)*factor, h = CGFloat(Self.height)*factor
        return CGRect(x:(bounds.width-w)/2,y:(bounds.height-h)/2,width:w,height:h)
    }

    override func layout() {
        super.layout()
        image.frame = picture
        loading.frame = CGRect(x:0,y:bounds.midY-18,width:bounds.width,height:36)
    }

    override func viewDidMoveToWindow() {
        super.viewDidMoveToWindow()
        guard let window else { return }
        oldMoves = window.acceptsMouseMovedEvents
        window.acceptsMouseMovedEvents = true
        window.makeFirstResponder(self)
    }

    func start(_ task: Process) {
        let deadline = Date().addingTimeInterval(90)
        let clock = Timer(timeInterval:1/60,repeats:true) { [weak self] _ in
            MainActor.assumeIsolated {
                guard let self else { return }
                self.refresh()
                if self.frameID == 0 && Date() > deadline && task.isRunning { task.terminate() }
            }
        }
        timer = clock
        RunLoop.main.add(clock,forMode:.common)
    }

    func finish() {
        timer?.invalidate()
        window?.acceptsMouseMovedEvents = oldMoves

        munmap(map,Self.bytes)
        close(fd)
        unlink(file.path)
    }

    func refresh() {
        guard flock(fd,LOCK_EX|LOCK_NB)==0 else { return }
        let words = map.assumingMemoryBound(to:UInt32.self)
        let now = UInt32(truncatingIfNeeded:Int64(Date().timeIntervalSince1970 * 1000))
        var sample:String?
        if words[16] > 0 {
            if words[16] <= 256 && (now &- words[18]) < 800 {
                sample = String(data:Data(bytes:map.advanced(by:128),count:Int(words[16])),encoding:.utf8)
            }
            words[16] = 0
        }
        // A delayed Unreal tick must consume the one-time start position before
        // the next network frame replaces it. The helper clears word 17 on read.
        if words[17] == 0, let frame = roomReceive?() {
            let bytes = Array(frame.utf8)
            if !bytes.isEmpty && bytes.count < 2048 {
                bytes.withUnsafeBytes { buffer in
                    map.advanced(by:512).copyMemory(from:buffer.baseAddress!,byteCount:buffer.count)
                }
                words[19] = now
                words[17] = UInt32(bytes.count)
            }
        }
        var point = pointer
        let available = words[3] == 0
        if available, !queued.isEmpty {
            let (key, position) = queued.removeFirst()
            point = position
            key.withCString { _ = strlcpy(map.advanced(by:16).assumingMemoryBound(to:CChar.self),$0,32) }
            words[3] = 1
        }
        if available {
            words[1] = UInt32(bitPattern:Int32(point.x))
            words[2] = UInt32(bitPattern:Int32(point.y))
        }
        let toggle = words[12] != 0
        words[12] = 0
        let number = words[0]
        let pixels = number == frameID ? nil : Data(bytes:map.advanced(by:Self.header),count:Self.bytes-Self.header)
        flock(fd,LOCK_UN)
        if let sample { roomSend?(sample) }
        if toggle { window?.toggleFullScreen(nil) }
        guard let pixels, let provider = CGDataProvider(data:pixels as CFData),
              let frame = CGImage(width:Self.width,height:Self.height,bitsPerComponent:8,bitsPerPixel:32,
                bytesPerRow:Self.width*4,space:CGColorSpaceCreateDeviceRGB(),
                bitmapInfo:[.byteOrder32Little,CGBitmapInfo(rawValue:CGImageAlphaInfo.noneSkipFirst.rawValue)],
                provider:provider,decode:nil,shouldInterpolate:true,intent:.defaultIntent) else { return }
        currentFrame = frame
        frameID = number
        loading.isHidden = true
        CATransaction.begin()
        CATransaction.setDisableActions(true)
        image.contents = frame
        CATransaction.commit()
    }

    override func mouseMoved(with event: NSEvent) {
        let p = convert(event.locationInWindow,from:nil)
        let r = picture
        pointer = r.contains(p) ? CGPoint(x:(p.x-r.minX)*CGFloat(Self.width)/r.width,
                                          y:(p.y-r.minY)*CGFloat(Self.height)/r.height) : CGPoint(x:-1,y:-1)
    }
    override func mouseDown(with event: NSEvent) {
        window?.makeFirstResponder(self)
        mouseMoved(with:event)
        if pointer.x >= 0 { press("LeftMouseButton") }
    }

    func adjustPower(_ direction:Int) {
        if let shift { shift(direction) }
        else { press(direction > 0 ? "Up" : "Down") }
    }

    override func keyDown(with event:NSEvent) {
        if event.modifierFlags.contains(.command) { super.keyDown(with:event); return }
        if event.isARepeat && ![123,124,125,126].contains(event.keyCode) { return }
        // The embedded ride can receive Option-M directly when the menu
        // shortcut does not consume it. Never fall through to master mute.
        if event.modifierFlags.contains(.option),
           event.charactersIgnoringModifiers?.lowercased() == "m" {
            press("F8")
            return
        }
        if event.keyCode == 103 { window?.toggleFullScreen(nil); return }
        // Resolve navigation before trainer arrows, including compact keyboards.
        let navigation: [UInt16:String] = [115:"Home",119:"End",116:"PageUp",121:"PageDown"]
        if let key = navigation[event.keyCode] {
            press(key)
            return
        }
        if event.keyCode == 125 || event.keyCode == 126 {
            if shift == nil || !event.isARepeat { adjustPower(event.keyCode == 126 ? 1 : -1) }
            return
        }
        if event.keyCode == 48 && event.modifierFlags.contains(.shift) {
            press("Shift+Tab")
            return
        }
        let keys: [UInt16:String] = [48:"Tab",49:"SpaceBar",53:"Escape",123:"Left",124:"Right",
            36:"Enter",122:"F1",120:"F2",99:"F3",118:"F4",96:"F5",97:"F6",98:"F7",100:"F8",101:"F9",109:"F10",111:"F12"]
        let raw = event.charactersIgnoringModifiers?.uppercased() ?? ""
        if raw == "," || raw == "." {
            press(raw == "," ? "Comma" : "Period")
            return
        }
        let digits = ["Zero","One","Two","Three","Four","Five","Six","Seven","Eight","Nine"]
        let key = keys[event.keyCode] ?? (Int(raw).flatMap { digits.indices.contains($0) ? digits[$0] : nil } ?? raw)
        guard keys[event.keyCode] != nil || (raw.utf8.count == 1 && raw.allSatisfy({ $0.isLetter || $0.isNumber })) else { return }
        press(key)
    }
}
