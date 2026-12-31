import SwiftUI
import AppKit

private let mint = Color(red:0.78,green:0.99,blue:0.20)
private let night = Color(red:0.038,green:0.082,blue:0.132)

private struct SetupView: View {
    @ObservedObject var account: RideAccount
    @StateObject private var trainer = Trainer()
    @State private var busy = false
    @State private var message = ""
    @State private var showDiary = false
    @State private var session: SensorSession?
    private var diary: RideDiary? { RideDiary(account.profileID) }
#if BROSTEIN_PACKAGED
    @EnvironmentObject var game: PackagedGame
    @State private var manual = true
    @State private var watts = 180
#else
    @State private var manual = false
    @State private var watts = 200
    @AppStorage("unreal59") private var engine = ""
#endif
    @State private var installation: Installation?
    @State private var loading = false
    @State private var selected = "tryvann"
#if BROSTEIN_PACKAGED
    @AppStorage("brostein.lastCourse") private var lastCourse = "tryvann"
    @State private var saved = Set<String>()
    @State private var country = ""
    @State private var offlineTransfer: CourseTransfer?
    @State private var downloadPaused = false
    @State private var budget = 1024
    @State private var usage = 0
    private func measureStorage(_ app:Installation) {
        DispatchQueue.global(qos:.utility).async {
            let mb = CourseTransfer.usageMB(app)
            let cap = CourseTransfer.budgetMB(app)
            DispatchQueue.main.async { usage = mb; budget = cap }
        }
    }
    private func setLimit(_ mb:Int) {
        guard !busy, !loading, let app = installation, let entry = route else { return }
        loading = true
        DispatchQueue.global(qos:.userInitiated).async {
            do {
                let transfer = try app.transfer(entry.id)
                defer { transfer.finish() }
                try transfer.setBudgetMB(mb)
                DispatchQueue.main.async {
                    budget = mb
                    loading = false
                    message = "Rutekart kan bruke opptil \(mb) MB."
                    measureStorage(app)
                }
            } catch {
                DispatchQueue.main.async { loading = false; message = error.localizedDescription; measureStorage(app) }
            }
        }
    }
    private var storageControls:some View {
        VStack(alignment:.leading,spacing:6) {
            HStack {
                Picker("Rutelager",selection:Binding(get:{ budget },set:setLimit)) {
                    ForEach(CourseTransfer.limits,id:\.self) { mb in Text("\(mb) MB").tag(mb) }
                }.frame(maxWidth:230).disabled(loading || busy)
                Text("\(usage) MB brukt").foregroundStyle(.secondary)
            }
            ProgressView(value:Double(min(usage,budget)),total:Double(budget)).tint(mint)
            Text("Offline-ruter beholdes. De to siste turene deler kart når det er plass.")
                .font(.caption).foregroundStyle(.secondary)
        }
    }
    private var countries:[String] {
        let order = ["Norge","Frankrike","Spania","Belgia"]
        return Set(routes.map(\.country)).sorted { a,b in
            let i = order.firstIndex(of:a) ?? 99, j = order.firstIndex(of:b) ?? 99
            return i == j ? a < b : i < j
        }
    }
    private func pinRoute() {
        guard !busy, !loading, let app = installation, let entry = route else { return }
        let enable = !saved.contains(entry.id)
        loading = true
        message = enable ? "Laster ned \(entry.title) …" : "Oppdaterer nedlastinger …"
        DispatchQueue.global(qos:.userInitiated).async {
            do {
                let transfer = try app.transfer(entry.id)
                defer { transfer.finish() }
                if enable { DispatchQueue.main.async { offlineTransfer = transfer } }
                try transfer.keepOffline(enable) { line in DispatchQueue.main.async { message = line } }
                let ids = try CourseTransfer.savedIDs(app)
                DispatchQueue.main.async {
                    offlineTransfer = nil
                    downloadPaused = false
                    measureStorage(app)
                    saved = ids
                    loading = false
                    message = enable ? "\(entry.title) er lagret for bruk uten nett." : "Ruten følger vanlig opprydding."
                }
            } catch {
                DispatchQueue.main.async {
                    offlineTransfer = nil
                    downloadPaused = false
                    measureStorage(app)
                    loading = false
                    message = error.localizedDescription
                }
            }
        }
    }
#endif
    @State private var search = ""
    private var routes:[Route] { installation?.snapshot.manifest.routes ?? [] }
    private var route: Route? { routes.first(where: { $0.id == selected }) }
    private var filtered:[Route] {
        let matches = routes.filter { search.isEmpty || ($0.title+" "+$0.region+" "+$0.country).localizedCaseInsensitiveContains(search) }
#if BROSTEIN_PACKAGED
        let order = countries
        return matches.filter { country.isEmpty || $0.country == country }.sorted { a,b in
            if a.country != b.country { return (order.firstIndex(of:a.country) ?? 99) < (order.firstIndex(of:b.country) ?? 99) }
            if a.region != b.region {
                if a.region == "Oslo" || b.region == "Oslo" { return a.region == "Oslo" }
                return a.region.localizedStandardCompare(b.region) == .orderedAscending
            }
            if a.distance_m != b.distance_m { return a.distance_m > b.distance_m }
            return a.id < b.id
        }
#else
        return matches
#endif
    }
#if BROSTEIN_PACKAGED
    private var ready: Bool { !busy && !loading && route != nil && (trainer.active || manual) }
#else
    private var ready: Bool { !busy && !loading && route != nil && (trainer.active || manual) && !engine.isEmpty }
    private func chooseEngine() {
        let panel = NSOpenPanel()
        panel.canChooseFiles = false
        panel.canChooseDirectories = true
        panel.allowsMultipleSelection = false
        panel.prompt = "Velg UE_5.9"
        panel.message = "Velg den installerte Unreal Engine 5.9-mappen som inneholder Engine."
        if panel.runModal() == .OK, let url = panel.url { engine = url.path }
    }
#endif
    private func prepare() {
        guard !busy, !loading else { return }
#if !BROSTEIN_PACKAGED
        if engine.isEmpty || !FileManager.default.fileExists(atPath:engine) { engine = RideRuntime.findEngine()?.path ?? "" }
#endif
        loading = true
        message = "Klargjør rutelisten …"
        DispatchQueue.global(qos:.userInitiated).async {
            do {
                let app = try Installation.prepare { line in DispatchQueue.main.async { message = line } }
                DispatchQueue.main.async {
                    installation = app
#if BROSTEIN_PACKAGED
                    measureStorage(app)
                    saved = (try? CourseTransfer.savedIDs(app)) ?? []
                    if app.plans[lastCourse] != nil { selected = lastCourse }
#endif
                    loading = false
#if BROSTEIN_PACKAGED
                    message = app.remote.isEmpty ? "\(routes.count) ruter · tilgjengelig uten nett." : "Tryvann er inkludert. Andre kart hentes ved start."
#else
                    message = app.snapshot.offline ? "Frakoblet · velg en nylig brukt rute." : "19 ruter · kartet hentes når du starter turen."
#endif
                }
            } catch {
                let reason = error.localizedDescription
                DispatchQueue.main.async { loading = false; message = reason }
            }
        }
    }
    private func launch() {
        guard ready, let install = installation, let chosen = route else { return }
#if !BROSTEIN_PACKAGED
        let runner = RideRuntime(project:install.project,engine:URL(fileURLWithPath:engine))
#endif
        let title = chosen.title
        let ride: SensorSession?
        let power = manual ? watts : 0
        do {
            ride = manual ? nil : try SensorSession(name:title,diary:diary)
            try ride?.begin(trainer) { message = $0 }
            session = ride
        } catch {
            message = "Klarte ikke å opprette den lokale forbindelsen til rulla."
            return
        }
        busy = true
        message = "Klargjør \(title) …"
#if BROSTEIN_PACKAGED
        DispatchQueue.global(qos:.userInitiated).async {
            do {
                let content = try install.transfer(chosen.id)
                do {
                    try content.prepare { line in DispatchQueue.main.async { message = line } }
                } catch { content.finish(); throw error }
                DispatchQueue.main.async {
                    do {
                        content.monitor()
                        try game.start(content:content, watts:power, bridge:ride?.directory, savesRide:ride?.diary != nil) { issue in
                            content.finish()
                            finish(ride,issue)
                        }
                        lastCourse = chosen.id
                        message = title + " · Beveg musen eller trykk Esc for å avslutte turen."
                    } catch {
                        content.finish()
                        finish(ride,error.localizedDescription)
                    }
                }
            } catch { DispatchQueue.main.async { finish(ride,error.localizedDescription) } }
        }
#else
        DispatchQueue.global(qos:.userInitiated).async {
            let issue: String?
            do {
                let content = try install.transfer(chosen.id)
                defer { content.finish() }
                try content.prepare { line in DispatchQueue.main.async { message = line } }
                content.monitor()
                try runner.launch(chosen.id,watts:power,bridge:ride?.directory,signal:content.signal) { line in
                    DispatchQueue.main.async { message = line }
                }
                issue = nil
            } catch { issue = error.localizedDescription }
            DispatchQueue.main.async { finish(ride,issue) }
        }
#endif
    }

    private func finish(_ ride:SensorSession?,_ issue:String?) {
        var result = ride == nil ? "Manuell test avsluttet · Lagres ikke" : "Turen er avsluttet."
        do {
            try ride?.end(normal:issue == nil)
            if let ride = ride, ride.result.seconds >= 1 {
                result = (ride.diary == nil ? "Gjestetur · Ikke lagret · " : "Lagret på Mac · ") + ride.result.summary
            }
        } catch { result = "Kunne ikke lagre turen på Mac-en." }
#if BROSTEIN_PACKAGED
        if let app = installation { measureStorage(app) }
#endif
        message = issue ?? result
        busy = false
        session = nil
    }

    private func routeButton(_ r:Route) -> some View {
        let summary = "\(r.region)   ·   \(distance(r))   ·   \(r.ascent_m) hm"
        return Button { selected = r.id } label: {
            VStack(alignment:.leading,spacing:4) {
                HStack {
                    Text(r.title).font(.headline).lineLimit(1)
#if BROSTEIN_PACKAGED
                    if saved.contains(r.id) { Image(systemName:"arrow.down.circle.fill").foregroundStyle(mint) }
#endif
                }
                Text(verbatim: summary)
                    .font(.caption).opacity(0.8)
            }.padding(11).frame(maxWidth:.infinity,alignment:.leading)
                .background(r.id == selected ? mint.opacity(0.17) : Color.clear,in:RoundedRectangle(cornerRadius:10))
                .foregroundStyle(r.id == selected ? mint : Color.white)
        }.buttonStyle(.plain).disabled(busy || loading)
    }
    private var list: some View {
        VStack(alignment:.leading,spacing:14) {
#if BROSTEIN_PACKAGED
            HStack {
                Text("BROSTEIN").font(.largeTitle.bold().italic())
                Spacer()
                Text("0.5.0").font(.caption.monospaced()).foregroundStyle(mint)
            }
            Picker("Land", selection:$country) {
                Text("Alle land").tag("")
                ForEach(countries,id:\.self) { name in Text(name).tag(name) }
            }.disabled(busy || loading).onChange(of:country) { _ in
                search = ""
                if let first = filtered.first { selected = first.id }
            }
#else
            HStack {
                Text("DRIV").font(.system(size:34,weight:.black,design:.rounded).italic()).tracking(1)
                Spacer()
                Button(action:prepare) { Image(systemName:"arrow.clockwise") }
                    .help("Se etter nye ruter").disabled(loading || busy)
            }
#endif
            TextField("Søk etter rute",text:$search).textFieldStyle(.roundedBorder)
            ScrollView {
                LazyVStack(spacing:4) {
                    ForEach(filtered) { r in
                        routeButton(r)
                    }
                }
            }
            Divider()
            if let app = installation {
                Text("Ruter  ·  \(String(app.snapshot.manifest.source.prefix(7)))")
                    .font(.caption.monospaced()).foregroundStyle(.secondary)
            }
            HStack {
                Text(account.displayName).lineLimit(1)
                Spacer()
                if !account.isGuest {
                    Button { showDiary = true } label: { Image(systemName:"book") }.help("Treningsdagbok")
                }
                Button("Logg ut") { trainer.disconnect(); account.signOut() }.disabled(busy || loading)
            }
        }.padding(18).frame(width:288).background(.white.opacity(0.035))
    }
    private func distance(_ route:Route) -> String {
        if route.distance_m < 1000 { return "\(route.distance_m) m" }
        return String(format:"%.1f km",Double(route.distance_m)/1000).replacingOccurrences(of:".",with:",")
    }
    private func header(_ route:Route) -> some View {
        ZStack(alignment:.bottomLeading) {
            if let file = installation?.snapshot.object("RoutePhotos/\(route.id)-1.jpg"),
               let data = try? Data(contentsOf:file), let image = NSImage(data:data) {
                GeometryReader { size in
                    Image(nsImage:image).resizable().scaledToFill()
                        .frame(width:size.size.width,height:size.size.height).clipped()
                }
            }
            LinearGradient(colors:[.clear,.black.opacity(0.87)],startPoint:.top,endPoint:.bottom)
            VStack(alignment:.leading,spacing:5) {
                Text(verbatim:"\(route.region.uppercased())   /   \(distance(route))   /   \(route.ascent_m) hm")
                    .font(.caption.bold()).tracking(1.2).foregroundStyle(mint)
                Text(route.title).font(.system(size:30,weight:.bold))
            }.padding(20)
        }.frame(height:188).clipShape(RoundedRectangle(cornerRadius:16))
    }
    private var devices: some View {
        VStack(alignment:.leading,spacing:12) {
            HStack {
                Label("Rulle",systemImage:"bicycle").font(.title2.bold())
                Spacer()
                Picker("Kilde",selection:$manual) {
                    Text("Bluetooth").tag(false)
                    Text("Manuell test").tag(true)
                }.pickerStyle(.segmented).labelsHidden().frame(width:238).disabled(busy)
            }
            if manual {
                Stepper("\(watts) W",value:$watts,in:0...1800,step:5).font(.title2.monospacedDigit()).disabled(busy)
                Text("Mellomrom starter turen. Piltastene endrer watt. Manuelle tester lagres ikke.").foregroundStyle(.secondary)
            } else {
                HStack {
                    Text(trainer.status).font(.callout).fixedSize(horizontal:false,vertical:true)
                    Spacer()
                    if trainer.connected || trainer.connecting || trainer.scanning {
                        Button(trainer.connected ? "Koble fra" : "Avbryt") { trainer.disconnect() }
                            .disabled(busy && trainer.active)
                    } else {
                        Button("Søk etter rulle") { trainer.scan() }
                    }
                }
                if !trainer.connected && !trainer.connecting && !trainer.devices.isEmpty {
                    ScrollView {
                        ForEach(trainer.devices) { device in
                            HStack {
                                Text(device.name).lineLimit(1)
                                Spacer()
                                Button("Koble til") { trainer.connect(device) }
                            }.padding(.vertical,3)
                        }
                    }.frame(maxHeight:88)
                }
                if trainer.connected {
                    HStack(spacing:26) {
                        Text("\(trainer.watts) W").foregroundStyle(mint)
                        if trainer.cadence > 0 { Text("\(trainer.cadence) o/min") }
                        if trainer.heartRate > 0 { Text("\(trainer.heartRate) bpm") }
                    }.font(.title2.bold().monospacedDigit())
                }
                Text("FTMS og Cycling Power · Brostein leser watt. Juster motstanden separat.")
                    .font(.caption).foregroundStyle(.secondary)
                TrainerSensorPanel(trainer:trainer).disabled(busy || loading)
            }
        }.padding(16).background(.white.opacity(0.05),in:RoundedRectangle(cornerRadius:14))
    }
    private var activity: some View {
        VStack(alignment:.leading,spacing:12) {
            HStack {
                if busy || loading { ProgressView().controlSize(.small) }
                Text(message).font(.callout).textSelection(.enabled).fixedSize(horizontal:false,vertical:true)
                Spacer()
                if !loading && !busy && installation == nil { Button("Prøv igjen", action:prepare) }
            }
            HStack {
#if !BROSTEIN_PACKAGED
                VStack(alignment:.leading,spacing:4) {
                    Button(engine.isEmpty ? "Velg Unreal Engine 5.9" : "Unreal Engine 5.9   ·   Endre",action:chooseEngine)
                        .buttonStyle(.link).disabled(busy)
                    Text(engine.isEmpty ? "Installer Unreal, Xcode og Metal før første tur." :
                            account.isGuest ? "Gjesteturer lagres ikke." : "Rulleøkter lagres lokalt på denne Mac-en.")
                        .font(.caption).foregroundStyle(.secondary)
                }
#endif
                Spacer()
#if BROSTEIN_PACKAGED
                if let transfer = offlineTransfer {
                    Button(downloadPaused ? "Fortsett" : "Pause") {
                        downloadPaused.toggle()
                        transfer.pauseOffline(downloadPaused)
                    }.help("Pauser når gjeldende fil er ferdig.")
                    Button("Avbryt") { transfer.finish() }
                } else if let app = installation, !app.remote.isEmpty {
                    Button(saved.contains(selected) ? "Fjern fra offline" : "Last ned for offline bruk",action:pinRoute)
                        .disabled(loading || busy || route == nil)
                }
#endif
                Button(action:launch) {
                    Label(busy ? "Tur aktiv" : "Start Brostein",systemImage:"play.fill").font(.headline)
                        .padding(.vertical,12).padding(.horizontal,28).foregroundStyle(night)
                        .background(mint,in:Capsule())
                }.buttonStyle(.plain).disabled(!ready).opacity(ready ? 1 : 0.45).keyboardShortcut(.defaultAction)
            }
        }
    }
    var body: some View {
        HStack(spacing:0) {
            list
            ScrollView {
                VStack(alignment:.leading,spacing:18) {
                    if let route = route {
                        header(route)
                        if let plan = installation?.plans[route.id] {
#if BROSTEIN_PACKAGED
                            let extra = plan.groups.dropFirst().filter { installation?.remote.contains($0.sha256) == true }
                            let beforeStart = plan.startBytes + extra.reduce(0) { $0 + $1.size }
                            let mb = String(format:"%.1f",Double(beforeStart)/1_000_000).replacingOccurrences(of:".",with:",")
                            Text("Kart før start   ·   Opptil \(mb) MB").font(.callout.bold()).foregroundStyle(mint)
                            storageControls
#else
                            let mb = String(format:"%.1f",Double(plan.startBytes)/1_000_000).replacingOccurrences(of:".",with:",")
                            Text((plan.groups.isEmpty ? "Kart ved start" : "Strømmer detaljer underveis") + "   ·   Opptil \(mb) MB før start")
                                .font(.callout.bold()).foregroundStyle(mint)
                            Text("De to siste rutene beholdes på Mac-en. Felles kart brukes om igjen.")
                                .font(.caption).foregroundStyle(.secondary)
#endif
                        }
                        Text(route.description).font(.body).foregroundStyle(.secondary)
                    } else {
                        Text("Klargjør ruter").font(.largeTitle.bold())
                        Text(message)
                    }
                    devices
                    activity
                }.padding(26).frame(maxWidth:.infinity,alignment:.leading)
            }
        }.background(night)
#if BROSTEIN_PACKAGED
            .opacity(game.display == nil ? 1 : 0)
            .allowsHitTesting(game.display == nil)
            .accessibilityHidden(game.display != nil)
            .overlay {
                if let surface = game.display {
                    RideDisplay(surface:surface).frame(maxWidth:.infinity,maxHeight:.infinity)
                }
            }
#endif
        .onAppear { trainer.setProfile(account.profileID); prepare() }
        .onChange(of:account.profileID) { id in trainer.setProfile(id) }
        .onChange(of:manual) { value in if value && !busy { trainer.disconnect() } }
        .onReceive(NotificationCenter.default.publisher(for:NSApplication.willTerminateNotification)) { _ in
            try? session?.end(normal:false)
            trainer.disconnect()
        }
        .sheet(isPresented:$showDiary) {
            VStack(alignment:.leading,spacing:18) {
                HStack {
                    Text("Treningsdagbok").font(.title.bold())
                    Spacer()
                    Button("Lukk") { showDiary = false }.keyboardShortcut(.cancelAction)
                }
                Text("Bluetooth-økter på denne Mac-en · snittwatt er beregnet fra målinger under turen.")
                List(diary?.read() ?? []) { log in
                    VStack(alignment:.leading,spacing:5) {
                        Text(log.route+"  ·  "+log.started.formatted(date:.abbreviated,time:.shortened)).bold()
                        Text(log.summary + (log.saved ? "" : "  ·  deløkt")).monospacedDigit()
                    }.padding(.vertical,6)
                }
            }.padding(24).frame(width:590,height:400)
        }
    }
}

#if BROSTEIN_PACKAGED
private struct RideDisplay: NSViewRepresentable {
    let surface: NSView
    func makeNSView(context: Context) -> NSView { surface }
    func updateNSView(_ view: NSView, context: Context) {}
}

private struct CreditCommands: Commands {
    @Environment(\.openWindow) private var openWindow
    var body: some Commands {
        CommandGroup(after:.help) {
            Button("Kartkilder og kreditering") { openWindow(id:"credits") }
        }
    }
}
#endif

private struct DrivMacApp: App {
    @StateObject private var account = RideAccount()
#if BROSTEIN_PACKAGED
    @NSApplicationDelegateAdaptor(PackagedGame.self) var game
    private let title = "Brostein"
#else
    private let title = "DRIV"
#endif
    var body: some Scene {
        Window(title,id:"ride") {
            Group {
                if account.isLoggedIn { SetupView(account:account) }
                else { LoginView(account:account) }
            }.frame(minWidth:910,idealWidth:1000,minHeight:700,idealHeight:760)
            .preferredColorScheme(.dark)
#if BROSTEIN_PACKAGED
            .environmentObject(game)
#endif
        }.windowResizability(.contentMinSize)
#if BROSTEIN_PACKAGED
        .commands { CreditCommands() }
#endif
#if BROSTEIN_PACKAGED
        Window("Kartkilder og kreditering",id:"credits") {
            ScrollView {
                if let url = Bundle.main.url(forResource:"Kartkilder",withExtension:"txt"),
                   let text = try? String(contentsOf:url,encoding:.utf8) {
                    Text(verbatim:text).textSelection(.enabled).frame(maxWidth:.infinity,alignment:.leading)
                        .lineSpacing(3).padding(24)
                } else {
                    Text("Kunne ikke lese kartkildene fra appen.").padding()
                }
            }.frame(minWidth:420,minHeight:320)
        }.defaultSize(width:640,height:600)
#endif
    }
}

@main
enum DRIV {
    @MainActor static func main() throws {
#if BROSTEIN_PACKAGED
        DrivMacApp.main()
#else
        if CommandLine.arguments.count >= 2, CommandLine.arguments[1] == "--check" {
            try Checks.run()
        } else {
            DrivMacApp.main()
        }
#endif
    }
}
