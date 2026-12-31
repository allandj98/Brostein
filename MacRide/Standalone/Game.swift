import AppKit

@MainActor
final class PackagedGame: NSObject, NSApplicationDelegate, ObservableObject {
    @Published var display: NSView?
    private var child: Process?
    private var quitting = false
    private let helpers = Bundle.main.bundleURL.appendingPathComponent("Contents/Helpers")
    func start(content: CourseTransfer, watts: Int, bridge: URL?, savesRide: Bool, finished: @escaping (String?) -> Void) throws {
        guard child == nil else { throw CocoaError(.executableLoad) }
        let task = Self.process(helpers:helpers,content:content,watts:watts,bridge:bridge)
        if bridge != nil && savesRide { task.arguments?.append("-BrosteinDiary") }
        let surface = try RideSurface(.zero)
        task.environment?["BROSTEIN_VIEW"] = surface.file.path
        task.arguments?.append(contentsOf:["-RenderOffscreen", "-ForceRes", "-unattended"])
        task.terminationHandler = { process in
            DispatchQueue.main.async {
                self.display = nil
                surface.finish()
                self.child = nil
                let ok = process.terminationReason == .exit && process.terminationStatus == 0
                finished(ok ? nil : "Spillet stoppet (kode \(process.terminationStatus)).")
                if self.quitting { NSApp.reply(toApplicationShouldTerminate:true) }
                else {
                    NSApp.activate(ignoringOtherApps:true)
                }
            }
        }
        do { try task.run() }
        catch { surface.finish(); throw error }
        child = task
        display = surface
        surface.start(task)
    }

    static func process(helpers:URL,content:CourseTransfer,watts:Int,bridge:URL?) -> Process {
        let task = Process()
        task.executableURL = helpers.appendingPathComponent("DrivOslo.app/Contents/MacOS/DrivOslo")
        task.currentDirectoryURL = helpers
        var args = ["-DrivPersona=0", "-RiderHeight=175", "-RiderBuild=1", "-KitBike=0",
                    "-windowed", "-ResX=1440", "-ResY=810",
                    "-nosplash", "-noanalytics", "-saveddirsuffix=Brostein"]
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
        guard let child else { return .terminateNow }
        quitting = true
        if child.isRunning { child.terminate() }
        return .terminateLater
    }
}

// One NSWindow owns the menu and the active game. Only pixels and input
// cross this mapping. Profile, Bluetooth and diary stay in the Swift app.
@MainActor
private final class RideSurface: NSView {
    static let width = 1440, height = 810, header = 4096
    static let bytes = width * height * 4 + header
    let file = Installation.cache.appendingPathComponent("View-" + UUID().uuidString)
    private let fd: Int32
    private let map: UnsafeMutableRawPointer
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

    private func refresh() {
        guard flock(fd,LOCK_EX|LOCK_NB)==0 else { return }
        let words = map.assumingMemoryBound(to:UInt32.self)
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
        if toggle { window?.toggleFullScreen(nil) }
        guard let pixels, let provider = CGDataProvider(data:pixels as CFData),
              let frame = CGImage(width:Self.width,height:Self.height,bitsPerComponent:8,bitsPerPixel:32,
                bytesPerRow:Self.width*4,space:CGColorSpaceCreateDeviceRGB(),
                bitmapInfo:[.byteOrder32Little,CGBitmapInfo(rawValue:CGImageAlphaInfo.noneSkipFirst.rawValue)],
                provider:provider,decode:nil,shouldInterpolate:true,intent:.defaultIntent) else { return }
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
        mouseMoved(with:event)
        if pointer.x >= 0 { queued.append(("LeftMouseButton",pointer)) }
    }
    override func keyDown(with event:NSEvent) {
        if event.modifierFlags.contains(.command) { super.keyDown(with:event); return }
        if event.keyCode == 103 { window?.toggleFullScreen(nil); return }
        let keys: [UInt16:String] = [49:"SpaceBar",53:"Escape",123:"Left",124:"Right",125:"Down",126:"Up",
            36:"Enter",122:"F1",120:"F2",99:"F3",118:"F4",96:"F5",97:"F6",98:"F7",100:"F8",101:"F9",109:"F10",111:"F12"]
        let raw = event.charactersIgnoringModifiers?.uppercased() ?? ""
        let digits = ["Zero","One","Two","Three","Four","Five","Six","Seven","Eight","Nine"]
        let key = keys[event.keyCode] ?? (Int(raw).flatMap { digits.indices.contains($0) ? digits[$0] : nil } ?? raw)
        guard keys[event.keyCode] != nil || (raw.utf8.count == 1 && raw.allSatisfy({ $0.isLetter || $0.isNumber })) else { return }
        if !key.isEmpty && queued.count < 12 { queued.append((key,pointer)) }
    }
}
