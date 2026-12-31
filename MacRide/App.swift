import SwiftUI
import AppKit

enum BrosteinTheme {
    static let ink = Color(red: 23.0/255, green: 23.0/255, blue: 23.0/255)
    static let card = Color(red: 32.0/255, green: 32.0/255, blue: 32.0/255)
    static let surface = Color(red: 44.0/255, green: 44.0/255, blue: 44.0/255)
    static let line = Color(red: 67.0/255, green: 67.0/255, blue: 67.0/255)
    static let paper = Color(red: 240.0/255, green: 239.0/255, blue: 236.0/255)
    static let ready = Color(red: 188.0/255, green: 245.0/255, blue: 119.0/255)
}

struct BrosteinMark: View {
    let width: CGFloat
    var body: some View {
        Group {
            if let url = Bundle.main.url(forResource: "Tempo", withExtension: "png"),
               let image = NSImage(contentsOf: url) {
                Image(nsImage: image).resizable().interpolation(.high).scaledToFit()
            } else {
                Text("BROSTEIN").font(.system(size: width / 7, weight: .black).italic())
            }
        }
        .frame(width: width, height: width * 178 / 840, alignment: .leading)
        .accessibilityElement(children: .ignore)
        .accessibilityLabel("Brostein")
    }
}

private struct SetupView: View {
    @ObservedObject var account: RideAccount
    @StateObject private var trainer = Trainer()
    @State private var installation: Installation?
    @State private var france: France?
    @State private var franceOnly = false
    @State private var loading = false
    @State private var busy = false
    @State private var message = ""
    @State private var selected = "tryvann"
    @State private var manual = false
    @State private var watts = 200
    @State private var search = ""
    @State private var showDiary = false
    @State private var session: SensorSession?
    @AppStorage("unreal59") private var engine = ""
    private var routes:[Route] {
        let standard = installation?.snapshot.manifest.routes ?? []
        return standard + (france?.cards.map { $0.primary } ?? [])
    }
    private var diary: RideDiary? { RideDiary(account.profileID) }
    private var currentCard: France.Card? { france?.card(selected) }
    private var currentRow: String { currentCard?.primary.id ?? selected }
    private var route: Route? {
        currentCard?.routes.first(where: { $0.id == selected }) ?? routes.first(where: { $0.id == selected })
    }
    private var filtered:[Route] {
        routes.filter { row in
            let card = france?.card(row.id)
            if franceOnly && card == nil { return false }
            if search.isEmpty { return true }
            return (card?.routes ?? [row]).contains { item in
                (item.title + " " + item.region + " " + item.country).localizedStandardContains(search)
            }
        }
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
        do { france = try France.load() }
        catch { message = error.localizedDescription; return }
        loading = true
        message = "Ser etter oppdateringer …"
        DispatchQueue.global(qos:.userInitiated).async {
            do {
                let app = try Installation.prepare { line in DispatchQueue.main.async { message = line } }
                DispatchQueue.main.async {
                    installation = app
                    loading = false
                    message = app.snapshot.offline ? "Frakoblet · velg en nedlastet rute." :
                        "\(routes.count) ruter · kartet hentes når du starter turen."
                }
            } catch {
                let reason = error.localizedDescription
                DispatchQueue.main.async {
                    loading = false
                    if installation == nil, currentCard == nil, let first = france?.cards.first {
                        selected = first.primary.id
                    }
                    message = "Kunne ikke oppdatere de øvrige rutene. " + reason
                }
            }
        }
    }
    private func launch() {
        guard ready, let chosen = route else { return }
        let install = installation
        let region = currentCard == nil ? nil : france
        let ue = URL(fileURLWithPath:engine)
        let ride: SensorSession?
        let power = manual ? watts : 0
        do {
            ride = manual ? nil : try SensorSession(name:chosen.title,diary:diary)
            try ride?.begin(trainer) { message = $0 }
            session = ride
        } catch {
            message = "Klarte ikke å opprette den lokale forbindelsen til rulla."
            return
        }
        busy = true
        message = "Klargjør \(chosen.title) …"
        DispatchQueue.global(qos:.userInitiated).async {
            let issue: String?
            do {
                let report: (String) -> Void = { line in DispatchQueue.main.async { message = line } }
                if let region = region {
                    let runner = try region.prepare(engine:ue,status:report)
                    try runner.launch(chosen.id,watts:power,bridge:ride?.directory,status:report)
                } else if let install = install {
                    let runner = RideRuntime(project:install.project,engine:ue)
                    let content = try install.transfer(chosen.id)
                    defer { content.finish() }
                    try content.prepare(status:report)
                    content.monitor()
                    try runner.launch(chosen.id,watts:power,bridge:ride?.directory,signal:content.signal,status:report)
                } else { throw InstallIssue("Oppdater rutelisten før du starter.") }
                issue = nil
            } catch { issue = error.localizedDescription }
            DispatchQueue.main.async {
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
        }
    }

    private var list: some View {
        VStack(alignment:.leading,spacing:14) {
            HStack {
                BrosteinMark(width: 175)
                Spacer()
                Button(action:prepare) { Image(systemName:"arrow.clockwise") }
                    .help("Se etter nye ruter").disabled(loading || busy)
            }
            Picker("Område",selection:$franceOnly) {
                Text("Alle ruter").tag(false)
                Text("Frankrike").tag(true)
            }.pickerStyle(.segmented).labelsHidden().disabled(busy)
                .onChange(of:franceOnly) { only in
                    search = ""
                    if only, currentCard == nil, let first = france?.cards.first { selected = first.primary.id }
                }
            TextField("Søk etter rute",text:$search).textFieldStyle(.roundedBorder)
            ScrollView {
                LazyVStack(spacing:4) {
                    ForEach(filtered) { r in
                        Button { selected = r.id } label: {
                            VStack(alignment:.leading,spacing:4) {
                                Text(r.title).font(.headline).lineLimit(2)
                                if let card = france?.card(r.id), card.routes.count > 1 {
                                    Text("\(r.region)   ·   \(card.routes.count) valg")
                                        .font(.caption).opacity(0.8)
                                } else {
                                    Text(r.region+"   ·   "+distance(r)+"   ·   "+String(r.ascent_m)+" hm")
                                        .font(.caption).opacity(0.8)
                                }
                            }.padding(11).frame(maxWidth:.infinity,alignment:.leading)
                                .background(r.id == currentRow ? BrosteinTheme.paper : Color.clear,in:RoundedRectangle(cornerRadius:10))
                                .foregroundStyle(r.id == currentRow ? BrosteinTheme.ink : BrosteinTheme.paper)
                        }.buttonStyle(.plain).disabled(busy)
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
        }.padding(18).frame(width:288).background(BrosteinTheme.card)
    }
    private func distance(_ route:Route) -> String {
        if route.distance_m < 1000 { return "\(route.distance_m) m" }
        return String(format:"%.1f km",Double(route.distance_m)/1000).replacingOccurrences(of:".",with:",")
    }
    private func preview(_ route:Route) -> NSImage? {
        if let card = france?.card(route.id) { return NSImage(data:card.photo) }
        guard let file = installation?.snapshot.object("RoutePhotos/\(route.id)-1.jpg"),
              let data = try? Data(contentsOf:file) else { return nil }
        return NSImage(data:data)
    }
    private func franceDetails(_ card:France.Card, _ region:France) -> some View {
        VStack(alignment:.leading,spacing:8) {
            if card.routes.count > 1 {
                Picker("Rutevalg",selection:$selected) {
                    ForEach(card.routes) { item in
                        Text("\(item.title)   ·   \(distance(item))   ·   \(item.ascent_m) hm").tag(item.id)
                    }
                }.pickerStyle(.menu).disabled(busy)
            }
            let size = (region.package.size + 999_999) / 1_000_000
            Text("Frankrike   ·   \(size) MB ved første tur")
                .font(.callout.bold()).foregroundStyle(BrosteinTheme.paper)
            Text("Alle de franske rutene lagres på Mac-en og kan brukes uten ny nedlasting.")
                .font(.caption).foregroundStyle(.secondary)
        }
    }
    private func header(_ route:Route) -> some View {
        ZStack(alignment:.bottomLeading) {
            if let image = preview(route) {
                GeometryReader { size in
                    Image(nsImage:image).resizable().scaledToFill()
                        .frame(width:size.size.width,height:size.size.height).clipped()
                }
            }
            LinearGradient(colors:[.clear,.black.opacity(0.87)],startPoint:.top,endPoint:.bottom)
            VStack(alignment:.leading,spacing:5) {
                Text(route.region.uppercased()+"   /   "+distance(route)+"   /   \(route.ascent_m) hm")
                    .font(.caption.bold()).tracking(1.2).foregroundStyle(BrosteinTheme.paper)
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
                        Text("\(trainer.watts) W").foregroundStyle(BrosteinTheme.ready)
                        if trainer.cadence > 0 { Text("\(trainer.cadence) o/min") }
                        if trainer.heartRate > 0 { Text("\(trainer.heartRate) bpm") }
                    }.font(.title2.bold().monospacedDigit())
                }
                Text("FTMS og Cycling Power · Brostein leser watt. Juster motstanden separat.")
                    .font(.caption).foregroundStyle(.secondary)
            }
        }.padding(16).background(BrosteinTheme.card,in:RoundedRectangle(cornerRadius:14))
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
                VStack(alignment:.leading,spacing:4) {
                    Button(engine.isEmpty ? "Velg Unreal Engine 5.9" : "Unreal Engine 5.9   ·   Endre",action:chooseEngine)
                        .buttonStyle(.link).disabled(busy)
                    Text(engine.isEmpty ? "Installer Unreal, Xcode og Metal før første tur." :
                            account.isGuest ? "Gjesteturer lagres ikke." : "Rulleøkter lagres lokalt på denne Mac-en.")
                        .font(.caption).foregroundStyle(.secondary)
                }
                Spacer()
                Button(action:launch) {
                    Label(busy ? "Tur aktiv" : "Start tur",systemImage:"play.fill").font(.headline)
                        .padding(.vertical,12).padding(.horizontal,28).foregroundStyle(BrosteinTheme.ink)
                        .background(BrosteinTheme.paper,in:Capsule())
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
                        if let card = currentCard, let region = france {
                            franceDetails(card,region)
                        } else if let plan = installation?.plans[route.id] {
                            let mb = String(format:"%.1f",Double(plan.startBytes)/1_000_000).replacingOccurrences(of:".",with:",")
                            Text((plan.groups.isEmpty ? "Kart ved start" : "Strømmer detaljer underveis") + "   ·   Opptil \(mb) MB før start")
                                .font(.callout.bold()).foregroundStyle(BrosteinTheme.paper)
                            Text("De to siste rutene beholdes på Mac-en. Felles kart brukes om igjen.")
                                .font(.caption).foregroundStyle(.secondary)
                        }
                        if !route.description.isEmpty {
                            Text(route.description).font(.body).foregroundStyle(.secondary)
                        }
                    } else {
                        Text("Gjør klar Brostein").font(.largeTitle.bold())
                        Text("Henter spillprosjekt og ruteliste. Kartet lastes først når du starter en tur.")
                    }
                    devices
                    activity
                }.padding(26).frame(maxWidth:.infinity,alignment:.leading)
            }
        }.background(BrosteinTheme.ink).onAppear(perform:prepare)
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
    var body: some Scene {
        Window("Brostein",id:"ride") {
            Group {
                if account.isLoggedIn { SetupView(account:account) }
                else { LoginView(account:account) }
            }.frame(minWidth:910,idealWidth:1000,minHeight:700,idealHeight:760)
            .foregroundStyle(BrosteinTheme.paper)
            .tint(BrosteinTheme.paper)
            .preferredColorScheme(.dark)
        }.windowResizability(.contentMinSize)
    }
}

@main
enum DRIV {
    @MainActor static func main() throws {
        if CommandLine.arguments.count == 3, CommandLine.arguments[1] == "--check-france" {
            try Checks.france(URL(fileURLWithPath:CommandLine.arguments[2]))
        } else if CommandLine.arguments.count >= 2, CommandLine.arguments[1] == "--check" {
            try Checks.run()
        } else {
            DrivMacApp.main()
        }
    }
}
