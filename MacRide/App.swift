import SwiftUI
import AppKit

private let mint = Color(red:0.53,green:0.94,blue:0.79)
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
    private let loading = false
    private var ready: Bool { !busy && (trainer.active || manual) }
#else
    @State private var installation: Installation?
    @State private var loading = false
    @State private var selected = "tryvann"
    @State private var manual = false
    @State private var watts = 200
    @State private var search = ""
    @AppStorage("unreal59") private var engine = ""
    private var routes:[Route] { installation?.snapshot.manifest.routes ?? [] }
    private var route: Route? { routes.first(where: { $0.id == selected }) }
    private var filtered:[Route] {
        routes.filter { search.isEmpty || ($0.title+" "+$0.region+" "+$0.country).localizedCaseInsensitiveContains(search) }
    }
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
    private func prepare() {
        guard !busy, !loading else { return }
        if engine.isEmpty || !FileManager.default.fileExists(atPath:engine) { engine = RideRuntime.findEngine()?.path ?? "" }
        loading = true
        message = "Ser etter oppdateringer …"
        DispatchQueue.global(qos:.userInitiated).async {
            do {
                let app = try Installation.prepare { line in DispatchQueue.main.async { message = line } }
                DispatchQueue.main.async {
                    installation = app
                    loading = false
                    message = app.snapshot.offline ? "Frakoblet · velg en nylig brukt rute." : "19 ruter · kartet hentes når du starter turen."
                }
            } catch {
                let reason = error.localizedDescription
                DispatchQueue.main.async { loading = false; message = reason }
            }
        }
    }
#endif
    private func launch() {
#if BROSTEIN_PACKAGED
        guard ready else { return }
        let title = "Kongsveien"
#else
        guard ready, let install = installation, let chosen = route else { return }
        let runner = RideRuntime(project:install.project,engine:URL(fileURLWithPath:engine))
        let title = chosen.title
#endif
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
        do {
            try game.start(watts:power,bridge:ride?.directory) { issue in finish(ride,issue) }
            message = "Kongsveien · Avslutt spillet med ⌘Q for å komme tilbake."
        } catch { finish(ride,"Kunne ikke starte Kongsveien. "+error.localizedDescription) }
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
        var result = "Turen er avsluttet."
        do {
            try ride?.end(normal:issue == nil)
            if let ride = ride, ride.result.seconds >= 1 {
                result = (ride.diary == nil ? "Gjestetur · " : "Lagret på Mac · ") + ride.result.summary
            }
        } catch { result = "Kunne ikke lagre turen på Mac-en." }
        message = issue ?? result
        busy = false
        session = nil
    }

    private var list: some View {
        VStack(alignment:.leading,spacing:14) {
#if BROSTEIN_PACKAGED
            Text("BROSTEIN").font(.largeTitle.bold().italic())
            Label("Kongsveien",systemImage:"bicycle").foregroundStyle(mint)
            Spacer()
#else
            HStack {
                Text("DRIV").font(.system(size:34,weight:.black,design:.rounded).italic()).tracking(1)
                Spacer()
                Button(action:prepare) { Image(systemName:"arrow.clockwise") }
                    .help("Se etter nye ruter").disabled(loading || busy)
            }
            TextField("Søk etter rute",text:$search).textFieldStyle(.roundedBorder)
            ScrollView {
                LazyVStack(spacing:4) {
                    ForEach(filtered) { r in
                        Button { selected = r.id } label: {
                            VStack(alignment:.leading,spacing:4) {
                                Text(r.title).font(.headline).lineLimit(1)
                                Text(r.region+"   ·   "+distance(r)+"   ·   "+String(r.ascent_m)+" hm")
                                    .font(.caption).opacity(0.8)
                            }.padding(11).frame(maxWidth:.infinity,alignment:.leading)
                                .background(r.id == selected ? mint.opacity(0.17) : Color.clear,in:RoundedRectangle(cornerRadius:10))
                                .foregroundStyle(r.id == selected ? mint : Color.white)
                        }.buttonStyle(.plain).disabled(busy)
                    }
                }
            }
            Divider()
            if let app = installation {
                Text("Ruter  ·  \(String(app.snapshot.manifest.source.prefix(7)))")
                    .font(.caption.monospaced()).foregroundStyle(.secondary)
            }
#endif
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
#if !BROSTEIN_PACKAGED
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
                Text(route.region.uppercased()+"   /   "+distance(route)+"   /   \(route.ascent_m) hm")
                    .font(.caption.bold()).tracking(1.2).foregroundStyle(mint)
                Text(route.title).font(.system(size:30,weight:.bold))
            }.padding(20)
        }.frame(height:188).clipShape(RoundedRectangle(cornerRadius:16))
    }
#endif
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
                Text("FTMS og Cycling Power · DRIV leser watt. Juster motstanden separat.")
                    .font(.caption).foregroundStyle(.secondary)
            }
        }.padding(16).background(.white.opacity(0.05),in:RoundedRectangle(cornerRadius:14))
    }
    private var activity: some View {
        VStack(alignment:.leading,spacing:12) {
            HStack {
                if busy || loading { ProgressView().controlSize(.small) }
                Text(message).font(.callout).textSelection(.enabled).fixedSize(horizontal:false,vertical:true)
                Spacer()
#if !BROSTEIN_PACKAGED
                if !loading && !busy && installation == nil { Button("Prøv igjen", action:prepare) }
#endif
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
                Button(action:launch) {
                    Label(busy ? "Tur aktiv" : "Start tur",systemImage:"play.fill").font(.headline)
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
#if BROSTEIN_PACKAGED
                    if let image = NSImage(contentsOf:game.photo) {
                        Image(nsImage:image).resizable().scaledToFit().clipShape(RoundedRectangle(cornerRadius:16))
                    }
                    Text("Kongsveien").font(.largeTitle.bold())
                    Text("Oslo   ·   Innebygd rute").foregroundStyle(mint)
#else
                    if let route = route {
                        header(route)
                        if let plan = installation?.plans[route.id] {
                            let mb = String(format:"%.1f",Double(plan.startBytes)/1_000_000).replacingOccurrences(of:".",with:",")
                            Text((plan.groups.isEmpty ? "Kart ved start" : "Strømmer detaljer underveis") + "   ·   Opptil \(mb) MB før start")
                                .font(.callout.bold()).foregroundStyle(mint)
                            Text("De to siste rutene beholdes på Mac-en. Felles kart brukes om igjen.")
                                .font(.caption).foregroundStyle(.secondary)
                        }
                        Text(route.description).font(.body).foregroundStyle(.secondary)
                    } else {
                        Text("Gjør klar DRIV").font(.largeTitle.bold())
                        Text("Henter spillprosjekt og ruteliste. Kartet lastes først når du starter en tur.")
                    }
#endif
                    devices
                    activity
                }.padding(26).frame(maxWidth:.infinity,alignment:.leading)
            }
        }.background(night)
#if !BROSTEIN_PACKAGED
        .onAppear(perform:prepare)
#endif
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
