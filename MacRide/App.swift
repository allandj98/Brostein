import SwiftUI
import AppKit
import UniformTypeIdentifiers

private let mint = Color(red:0.78,green:0.99,blue:0.20)
private let night = Color(red:0.038,green:0.082,blue:0.132)

#if BROSTEIN_PACKAGED
private struct KitSwatch: View {
    let kit: RideKit
    private func colour(_ rgb: Int) -> Color {
        Color(red: Double(rgb >> 16) / 255, green: Double((rgb >> 8) & 255) / 255,
              blue: Double(rgb & 255) / 255)
    }
    var body: some View {
        VStack(spacing: 1) {
            colour(kit.appearance.shirt).frame(height: 17)
            colour(kit.appearance.bibs).frame(height: 9)
        }
        .frame(width: 30)
        .clipShape(RoundedRectangle(cornerRadius: 4))
        .overlay(RoundedRectangle(cornerRadius: 4).strokeBorder(.secondary, lineWidth: 0.5))
        .accessibilityHidden(true)
    }
}
#endif

private struct SetupView: View {
    @ObservedObject var account: RideAccount
    @StateObject private var trainer = Trainer()
    @State private var busy = false
    @State private var message = ""
    @State private var showDiary = false
    @State private var session: SensorSession?
#if BROSTEIN_PACKAGED
    private var diary:RideDiary? { account.privateDiary }
    @StateObject private var community = Community()
    @State private var backup = false
    @EnvironmentObject var game: PackagedGame
    @StateObject private var room = PrivateRide()
    @State private var roomSettings = false
    @State private var kit = RideKit.original
    @State private var showKit = false
    @StateObject private var controls = RideControls()
    @State private var manual = true
    @State private var watts = 180
#else
    private var diary:RideDiary? { RideDiary(account.profileID) }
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
    private var ready: Bool {
        !busy && !loading && route != nil && (trainer.active || manual) && room.allowed &&
        (!room.attached || room.route == selected) && !controls.shuttingDown
    }

    private func enterRoom(_ host:String?, pick:OnlineRide? = nil) {
        guard !busy, !loading, let app = installation else { return }
        room.open(host,installation:app,pick:pick) { id in
            country = ""
            search = ""
            selected = id
        }
    }
    private func listedRide(_ ride:OnlineRide, app:Installation) -> some View {
        let compatible = room.compatible(ride,installation:app)
        let title = routes.first(where:{ $0.id == ride.route })?.title ?? ride.route
        let names = ride.names.joined(separator:", ")
        return HStack(spacing:12) {
            VStack(alignment:.leading,spacing:4) {
                Text(verbatim:title).font(.headline).lineLimit(1).help(title)
                Text(verbatim:names).lineLimit(2).help(names)
                    .font(.callout).foregroundStyle(.secondary)
            }
            Spacer()
            VStack(alignment:.trailing,spacing:4) {
                Text("\(ride.online) på nett").monospacedDigit()
                if let started = ride.started {
                    Text(started ? "På tur" : "Venter").font(.caption).foregroundStyle(.secondary)
                }
            }
            if compatible {
                Button("Bli med") { enterRoom(nil,pick:ride) }
                    .accessibilityLabel("Bli med på \(title) med \(names)")
            } else {
                Text("Oppdater kartet").font(.caption).foregroundStyle(.secondary)
            }
        }.padding(10).background(.white.opacity(0.05),in:RoundedRectangle(cornerRadius:10))
    }
    @ViewBuilder private var rideDirectory:some View {
        HStack {
            Toggle("Vis meg på nett",isOn:$room.visible).toggleStyle(.checkbox)
            Spacer()
            if room.rides != nil {
                Button("Skjul liste") { room.hideRides() }
                Button("Oppdater") { room.browse() }
            } else {
                Button { room.browse() } label: { Label("Finn turer",systemImage:"person.3") }
            }
        }
        Text("Med «Vis meg på nett» vises navnet ditt i listen. Som vert lar du da alle med tilgang til den private serveren bli med uten kode.")
            .font(.caption).foregroundStyle(.secondary).fixedSize(horizontal:false,vertical:true)
        if let rides = room.rides, !rides.isEmpty, let app = installation {
            Text("På nett").font(.headline).foregroundStyle(mint)
            ScrollView {
                LazyVStack(spacing:6) {
                    ForEach(rides) { ride in listedRide(ride,app:app) }
                }
            }.frame(height:CGFloat(min(3,rides.count))*80)
            Text("Antallet inkluderer ryttere som har skjult navnet sitt.").font(.caption).foregroundStyle(.secondary)
        }
    }
    private var together:some View {
        VStack(alignment:.leading,spacing:8) {
            HStack {
                Label("Fellestur",systemImage:"person.2").font(.headline)
                Spacer()
                if !room.attached {
                    Text(verbatim:room.endpoint.map { $0.host + ":" + String($0.port) } ?? "Ingen server valgt")
                        .font(.caption).foregroundStyle(.secondary).lineLimit(1).truncationMode(.middle)
                    Button("Serverinnstillinger") { roomSettings = true }
                }
                if room.loading { ProgressView().controlSize(.small) }
                if room.attached {
                    if room.host {
                        Text(room.code).font(.headline.monospaced()).textSelection(.enabled)
                        Button("Lukk rom") { room.leave(close:true) }
                    } else {
                        Button("Sykle alene") { room.leave() }
                    }
                }
            }
            if !room.attached {
                TextField("Visningsnavn i rommet",text:$room.nickname).frame(maxWidth:230)
                rideDirectory
                HStack {
                    Button("Opprett fellestur") { enterRoom(selected) }
                    TextField("Bli med med kode",text:$room.invitation)
                        .textFieldStyle(.roundedBorder).frame(maxWidth:154)
                    Button("Bli med") { enterRoom(nil) }
                }
                Text("I rommet deler du visningsnavn, rute, posisjon, fart, kadens og watt. Navnene er selvvalgte.")
                    .font(.caption).foregroundStyle(.secondary)
            } else {
                Toggle("Hold sammen · assistert distanse, uten segmentrekorder",isOn:$room.hold)
                Text("Velg wattkilde og trykk Klar for å laste ruten. Nedtellingen starter når alle er klare.")
                    .font(.caption).foregroundStyle(.secondary)
            }
            if !room.status.isEmpty { Text(room.status).font(.callout).foregroundStyle(mint) }
        }.padding(14).background(.white.opacity(0.05),in:RoundedRectangle(cornerRadius:14))
        .disabled(busy || loading || room.loading || installation == nil)
        .sheet(isPresented:$roomSettings) { RoomSettings(room:room) }
    }

    private var inRideTools:some View {
        VStack(alignment:.leading,spacing:6) {
            if room.attached {
                Text(room.status).lineLimit(2)
                Toggle("Hold sammen",isOn:$room.hold)
                if room.assisted { Text("Assistert distanse").foregroundStyle(mint) }
            }
            if !manual { ResistanceControls(controller:controls,ride:true) }
        }.font(.caption).padding(9)
            .background(.black.opacity(0.58),in:RoundedRectangle(cornerRadius:12))
    }
    private var launchLabel:String { busy ? "Tur aktiv" : room.attached ? "Klar" : "Sykle alene" }
#else
    private var ready: Bool { !busy && !loading && route != nil && (trainer.active || manual) && !engine.isEmpty }
    private var launchLabel:String { busy ? "Tur aktiv" : "Start Brostein" }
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
#if BROSTEIN_PACKAGED
        room.hideRides()
#else
        let runner = RideRuntime(project:install.project,engine:URL(fileURLWithPath:engine))
#endif
        let title = chosen.title
        let ride: SensorSession?
        let power = manual ? watts : 0
        do {
            ride = manual ? nil : try SensorSession(name:title,diary:diary)
#if BROSTEIN_PACKAGED
            controls.stopScan()
            ride?.onEngine = controls.update
            game.backup = false
            if backup, account.sandboxEnabled, let ride, let diary = ride.diary {
                game.backup = true
                community.notice = ""
                ride.onComplete = { directory,log in
                    do {
                        try RideOutbox(diary:diary).stage(directory,chosen.id,log)
                        community.notice = "Turen ligger i kø på Mac-en. Velg Synkroniser kø for å sende."
                    } catch {
                        community.notice = "Fullstendige turdata mangler. Bare den lokale økten er lagret."
                    }
                }
            }
#endif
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
                        guard room.allowed, !room.attached || room.route == chosen.id else {
                            throw InstallIssue("Mistet kontakt med rommet. Prøv igjen.")
                        }
                        content.monitor()
                        game.roomSend = room.attached ? room.engine : nil
                        game.roomReceive = room.attached ? room.nextFrame : nil
                        game.shift = manual ? nil : controls.shift
                        game.stopResistance = controls.stop
                        try game.start(content:content, watts:power, bridge:ride?.directory, savesRide:ride?.diary != nil, kit:kit) { issue in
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
        game.backup = false
        backup = false
        game.roomSend = nil
        game.roomReceive = nil
        game.shift = nil
        game.stopResistance = nil
        if room.attached { room.leave(close:room.host) }
        if let app = installation { measureStorage(app) }
#endif
        message = issue ?? result
        busy = false
        session = nil
    }

    private func logOut() {
#if BROSTEIN_PACKAGED
        community.stop()
        room.leave(close:room.host)
        controls.disconnect()
#endif
        trainer.disconnect()
        account.signOut()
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
                Image(nsImage:NSApp.applicationIconImage).resizable().frame(width:44,height:44).accessibilityHidden(true)
                Text("Brostein").font(.largeTitle.bold())
                Spacer()
                Text(BrosteinAbout.version).font(.caption.monospaced()).foregroundStyle(mint)
            }
            Picker("Land", selection:$country) {
                Text("Alle land").tag("")
                ForEach(countries,id:\.self) { name in Text(name).tag(name) }
            }.disabled(busy || loading || room.attached || room.loading).onChange(of:country) { _ in
                guard !room.attached else { return }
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
#if BROSTEIN_PACKAGED
                            .disabled(room.loading || room.attached)
#endif
                    }
                }
            }
            Divider()
#if BROSTEIN_PACKAGED
            Button { showKit = true } label: {
                HStack {
                    KitSwatch(kit: kit)
                    VStack(alignment: .leading, spacing: 2) {
                        Text("Sykkeltøy").fontWeight(.semibold)
                        Text(kit.appearance.name).font(.caption).foregroundStyle(.secondary).lineLimit(1)
                    }
                    Spacer()
                    Image(systemName: "chevron.right").foregroundStyle(.secondary)
                }.padding(.vertical, 4).contentShape(Rectangle())
            }
            .disabled(busy || loading)
            .popover(isPresented: $showKit) {
                VStack(alignment: .leading, spacing: 6) {
                    Text("Sykkeltøy").font(.title2.bold())
                    Text(account.isGuest ? "Kun for denne gjesteøkten." : "Huskes for profilen din på denne Mac-en.")
                        .foregroundStyle(.secondary).padding(.bottom, 6)
                    ForEach(RideKit.allCases, id: \.self) { choice in
                        Button {
                            kit = choice
                            choice.save(account.profileID)
                            showKit = false
                        } label: {
                            HStack(spacing: 12) {
                                KitSwatch(kit: choice)
                                Text(choice.appearance.name)
                                Spacer()
                                if kit == choice { Image(systemName: "checkmark") }
                            }.padding(7).contentShape(Rectangle())
                        }
                        .buttonStyle(.plain)
                        .background(kit == choice ? Color.primary.opacity(0.10) : .clear,
                                    in: RoundedRectangle(cornerRadius: 5))
                        .accessibilityAddTraits(kit == choice ? .isSelected : [])
                    }
                }.padding(18).frame(width: 350)
            }
            .onChange(of: account.profileID, initial: true) { _, id in
                showKit = false
                kit = RideKit.load(id)
            }
#endif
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
                Button("Logg ut",action:logOut).disabled(busy || loading)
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
#if BROSTEIN_PACKAGED
                Text("Wattkilde · FTMS eller Cycling Power. Velg motstand separat.").font(.caption).foregroundStyle(.secondary)
                ResistanceControls(controller:controls).disabled(busy || loading)
#else
                Text("FTMS og Cycling Power · Brostein leser watt. Juster motstanden separat.")
                    .font(.caption).foregroundStyle(.secondary)
#endif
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
                    Label(launchLabel,systemImage:"play.fill").font(.headline)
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
#if BROSTEIN_PACKAGED
                    together
                    CommunityPanel(account:account,community:community,room:room,backup:$backup,
                                   manual:manual,route:selected,model:controls.reportModel) { code in
                        guard !busy, !loading, !room.attached, !room.loading else { return }
                        room.invitation = code
                        enterRoom(nil)
                    }.disabled(busy || loading || room.loading)
#endif
                    devices
                    activity
                }.padding(26).frame(maxWidth:.infinity,alignment:.leading)
            }
        }.background(night)
#if BROSTEIN_PACKAGED
            .onChange(of:room.joined) { _ in community.refreshPresence() }
            .opacity(game.display == nil ? 1 : 0)
            .allowsHitTesting(game.display == nil)
            .accessibilityHidden(game.display != nil)
            .overlay {
                if let surface = game.display {
                    RideDisplay(surface:surface).frame(maxWidth:.infinity,maxHeight:.infinity)
                        .overlay(alignment:.bottomTrailing) {
                            if room.attached || !manual {
                                inRideTools.frame(maxWidth:280,alignment:.trailing).padding(.trailing,16).padding(.bottom,72)
                            }
                        }
                }
            }
#endif
        .onAppear { trainer.setProfile(account.profileID); prepare() }
        .onChange(of:account.profileID) { id in trainer.setProfile(id) }
        .onChange(of:manual) { value in
            if value && !busy {
#if BROSTEIN_PACKAGED
                controls.disconnect()
#endif
                trainer.disconnect()
            }
        }
        .onReceive(NotificationCenter.default.publisher(for:NSApplication.willTerminateNotification)) { _ in
            try? session?.end(normal:false)
#if BROSTEIN_PACKAGED
            community.stop()
            room.leave(close:room.host)
            controls.disconnect()
#endif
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
                        HStack {
                            Text(log.summary + (log.saved ? "" : "  ·  deløkt")).monospacedDigit()
                            Spacer()
                            if let file = diary?.url(log.id,"fit"), FileManager.default.fileExists(atPath:file.path) {
                                Button("Vis FIT") { NSWorkspace.shared.activateFileViewerSelecting([file]) }
                            }
                        }
                    }.padding(.vertical,6)
                }
            }.padding(24).frame(width:590,height:400)
        }
    }
}

#if BROSTEIN_PACKAGED
// No background presence until a verified rider explicitly opens Friends.
// Only a host can share an invitation. A closed or expired room can never
// become an invitation for a new connection.
private final class Community:ObservableObject {
    @Published var data:RideFriends?
    @Published var active = false
    @Published var notice = ""
    private var timer:Timer?
    private var task:Task<Void,Never>?
    private weak var account:RideAccount?
    private weak var room:PrivateRide?
    private var owner = ""
    deinit { timer?.invalidate(); task?.cancel() }

    @MainActor func track(_ rider:RideAccount,_ lobby:PrivateRide) {
        stop()
        guard data?.status == true else { return }
        account = rider
        room = lobby
        owner = rider.profileID
        refreshPresence()
        let clock = Timer(timeInterval:35,repeats:true) { [weak self] _ in
            Task { @MainActor in self?.refreshPresence() }
        }
        RunLoop.main.add(clock,forMode:.common)
        timer = clock
    }
    @MainActor func refreshPresence() {
        guard let account, let room, let data, data.status, account.profileID == owner else { return }
        let value = data.presence(route:room.joined ? room.route : "",invitation:room.shareable)
        task?.cancel()
        let id = owner
        task = Task { @MainActor in
            do { _ = try await account.friends("presence",value,owner:id) }
            catch { if !Task.isCancelled { notice = "Kunne ikke oppdatere nettstatus." } }
        }
    }
    func stop() {
        timer?.invalidate()
        timer = nil
        task?.cancel()
        task = nil
        account = nil
        room = nil
        owner = ""
    }
}

private struct RoomSettings: View {
    @ObservedObject var room:PrivateRide
    @Environment(\.dismiss) private var dismiss
    @StateObject private var probe = RoomProbe()
    @State private var address = ""
    @State private var port = "443"
    @State private var warning = ""
    @State private var importing = false

    private var draft:RoomEndpoint? { RoomEndpoint(address,port) }

    private func read(_ url:URL) {
        let scoped = url.startAccessingSecurityScopedResource()
        defer { if scoped { url.stopAccessingSecurityScopedResource() } }
        do {
            guard try url.resourceValues(forKeys:[.isRegularFileKey]).isRegularFile == true else { throw CocoaError(.fileReadCorruptFile) }
            let file = try FileHandle(forReadingFrom:url)
            defer { try? file.close() }
            guard let data = try file.read(upToCount:1025), let value = RoomEndpoint.parse(data) else {
                throw CocoaError(.fileReadCorruptFile)
            }
            probe.reset()
            warning = ""
            address = value.host
            port = String(value.port)
        } catch { warning = "Velg en gyldig endpoint.json med bare host og port." }
    }

    var body:some View {
        VStack(alignment:.leading,spacing:16) {
            Label("Serverinnstillinger",systemImage:"server.rack").font(.title2.bold())
            Text("Bruk adressen fra verten. Bare fellesturer bruker denne serveren. Innstillingen lagres på denne Mac-en.")
                .foregroundStyle(.secondary).fixedSize(horizontal:false,vertical:true)
            HStack {
                VStack(alignment:.leading) {
                    Text("Serveradresse")
                    TextField("rom.dittdomene.no",text:$address).accessibilityLabel("Serveradresse")
                }
                VStack(alignment:.leading) {
                    Text("Port")
                    TextField("443",text:$port).accessibilityLabel("Port")
                }.frame(width:88)
            }.textFieldStyle(.roundedBorder)
            HStack {
                Button("Importer endpoint.json") { importing = true }
                Button("Test forbindelse") { if let draft { probe.start(draft) } }
                    .disabled(draft == nil || probe.testing)
            }
            Group {
                if !warning.isEmpty { Text(warning).foregroundStyle(.orange) }
                else if probe.testing { ProgressView("Tester TLS …").controlSize(.small) }
                else if let ok = probe.result {
                    if ok { Label("TLS-forbindelse bekreftet",systemImage:"checkmark.circle").foregroundStyle(.green) }
                    else { Text("Ingen sikker forbindelse. Sjekk server, port og privat nettverk.").foregroundStyle(.orange) }
                } else if draft == nil {
                    Text("Bruk et DNS-navn uten https:// og port 443 eller 1024–65535.")
                } else { Text("Testen sjekker TLS uten å sende navn eller turdata.") }
            }.font(.callout).frame(minHeight:36,alignment:.leading)
            Divider()
            HStack {
                Button("Tilbakestill") { if room.configure(nil) { dismiss() } }
                    .disabled(room.endpoint == nil)
                Spacer()
                Button("Avbryt") { dismiss() }.keyboardShortcut(.cancelAction)
                Button("Lagre") { if let draft, room.configure(draft) { dismiss() } }
                    .keyboardShortcut(.defaultAction).disabled(draft == nil || probe.testing || !warning.isEmpty)
            }
        }
        .padding(24).frame(width:490)
        .onAppear {
            if let current = room.endpoint { address = current.host; port = String(current.port) }
        }
        .onChange(of:address) { _ in probe.reset(); warning = "" }
        .onChange(of:port) { _ in probe.reset(); warning = "" }
        .onDisappear { probe.reset() }
        .fileImporter(isPresented:$importing,allowedContentTypes:[.json]) { result in
            if case let .success(url) = result { read(url) }
        }
    }
}

private struct CommunityPanel:View {
    @ObservedObject var account:RideAccount
    @ObservedObject var community:Community
    @ObservedObject var room:PrivateRide
    @Binding var backup:Bool
    let manual:Bool, route:String, model:String
    let join:(String)->Void
    @State private var tag = ""
    @State private var status = false
    @State private var visible = false
    @State private var training = false
    @State private var invite = false
    @State private var showIssue = false
    @State private var preview:IssuePreview?
    @State private var period = "day"
    @State private var segment = "tryvann"

    @MainActor private func run(_ action:@escaping (String) async throws -> String) {
        guard account.sandboxEnabled, !community.active else { return }
        let owner = account.profileID
        community.active = true
        community.notice = ""
        Task { @MainActor in
            defer { community.active = false }
            do {
                let result = try await action(owner)
                if owner == account.profileID { community.notice = result }
            } catch {
                if owner == account.profileID { community.notice = "Handlingen ble ikke bekreftet. Sjekk nettet eller logg inn igjen. Lokale turer beholdes." }
            }
        }
    }
    @MainActor private func social(_ operation:String,_ argument:String = "") {
        run { owner in
            var data = try await account.friends(operation,argument,owner:owner)
            let code = data.code
            data.code = nil
            community.data = data
            status = data.status
            visible = data.routeVisible
            training = data.training
            invite = data.allowJoin
            community.track(account,room)
            if operation == "join", let code, RoomCourse.validCode(code) { join(code) }
            if operation == "request" { tag = ""; return "Hvis koden er gyldig, er forespørselen registrert." }
            if operation == "settings" { return "Personvern er lagret." }
            return ""
        }
    }
    @ViewBuilder private func contacts(_ data:RideFriends) -> some View {
        Text("Din vennekode · " + data.tag).font(.headline.monospaced()).textSelection(.enabled)
        HStack {
            TextField("Vennekode",text:$tag).frame(width:148)
            Button("Send forespørsel") { social("request",tag.uppercased()) }
                .disabled(tag.uppercased().range(of:#"\A[A-F0-9]{10}\z"#,options:.regularExpression) == nil)
        }
        ForEach(data.incoming) { person in
            HStack {
                Text(person.name + " · " + person.tag)
                Spacer()
                Button("Godta") { social("accept",person.tag) }
                Button("Avslå") { social("remove",person.tag) }
            }
        }
        ForEach(data.friends) { person in
            HStack {
                Text(person.name + " · " + person.tag)
                if person.online == true { Text("Pålogget " + (person.route ?? "")).foregroundStyle(mint) }
                Spacer()
                if person.join == true {
                    Button("Bli med på turen") { social("join",person.tag) }.disabled(room.attached)
                }
                Button("Fjern") { social("remove",person.tag) }
            }
        }
    }
    private var privacy:some View {
        VStack(alignment:.leading,spacing:6) {
            Toggle("Vis nettstatus til bekreftede venner",isOn:$status)
            Toggle("Vis ruten i fellesturen",isOn:$visible).disabled(!status)
            Toggle("La venner bli med i rom jeg oppretter",isOn:$invite).disabled(!status || !visible)
            Toggle("Del segmenttider med venner som også deler",isOn:$training)
            Button("Lagre personvern") {
                let bits = [status,status && visible,training,status && visible && invite]
                social("settings",bits.map { $0 ? "1" : "0" }.joined())
            }
        }
    }
    private func boards(_ data:RideFriends) -> some View {
        let results = data.boards.filter { !$0.official && $0.period == period && $0.route == segment && $0.ms > 0 }
        return VStack(alignment:.leading,spacing:7) {
            Text("Vennetider · uoffisielle resultater").bold()
            Picker("Segment",selection:$segment) {
                Text("Gressbanen–Tryvann").tag("tryvann")
                Text("Coll de Rates").tag("calperates")
            }
            Picker("Periode",selection:$period) {
                Text("I dag").tag("day")
                Text("Denne uken").tag("week")
                Text("Totalt").tag("all")
            }.pickerStyle(.segmented)
            if results.isEmpty { Text("Ingen delte tider ennå.").foregroundStyle(.secondary) }
            ForEach(results) { entry in
                HStack {
                    if entry.ms == results.first?.ms { Image(systemName:"tshirt.fill").foregroundStyle(.yellow) }
                    Text(entry.name)
                    Spacer()
                    Text(String(format:"%d:%02d,%03d",entry.ms/60000,entry.ms/1000%60,entry.ms%1000)).monospacedDigit()
                }
            }
        }
    }
    @ViewBuilder private var options:some View {
        if account.sandboxEnabled {
            HStack {
                Button(community.data == nil ? "Vis venner" : "Oppdater venner") { social("list") }
                Button("Synkroniser kø") {
                    run { owner in
                        let amount = try await account.upload(owner:owner)
                        return amount == 0 ? "Køen er tom." : "Sikkerhetskopiert · \(amount) økter."
                    }
                }
            }
            if !manual {
                Toggle("Legg neste rulleøkt i min private synkroniseringskø",isOn:$backup)
                Text("Ved synkronisering deles rute, tidspunkt, vekt og målinger fra turen med testkontoen din. FIT-filen blir på Mac-en.")
                    .font(.caption).foregroundStyle(.secondary)
            }
            if let data = community.data {
                contacts(data)
                privacy
                if data.training { boards(data) }
            } else {
                Text("Vis venner henter bekreftede kontoer og aktiverer lagrede valg for nettstatus. Navn i rom er selvvalgte.")
                    .font(.caption).foregroundStyle(.secondary)
            }
        }
    }
    var body:some View {
        VStack(alignment:.leading,spacing:8) {
            options
            Button(showIssue ? "Avbryt rapport" : "Rapporter feil") {
                showIssue.toggle()
                preview = showIssue ? IssuePreview(route:route,trainer:manual ? "manual" : model,catalog:RoomCatalog.load()) : nil
            }
            if showIssue, let preview {
                Text("0.5.1.0 · macos · " + preview.route + " · " + preview.trainer).monospaced()
                if account.sandboxEnabled {
                    Text("Disse fire feltene sendes via testkontoen. Ingen fritekst eller romkode.").font(.caption)
                    Button("Send rapport") {
                        run { owner in
                            try await account.report(preview,owner:owner)
                            showIssue = false
                            return "Rapport mottatt."
                        }
                    }
                } else {
                    Text("Bare forhåndsvisning. Innsending krever en tilkoblet privat testkonto.").font(.caption)
                }
            }
            if !community.notice.isEmpty { Text(community.notice).font(.callout).foregroundStyle(mint) }
            if community.active { ProgressView().controlSize(.small) }
        }.disabled(community.active)
    }
}

private struct RideDisplay: NSViewRepresentable {
    let surface: NSView
    func makeNSView(context: Context) -> NSView { surface }
    func updateNSView(_ view: NSView, context: Context) {}
}

private struct BrosteinAbout: View {
    static var version: String {
        Bundle.main.object(forInfoDictionaryKey:"CFBundleShortVersionString") as? String ?? "0.5.1"
    }
    private var release: String {
        let build = Bundle.main.object(forInfoDictionaryKey:"CFBundleVersion") as? String
        return "Versjon " + Self.version + (build.map { " (" + $0 + ")" } ?? "")
    }
    var body: some View {
        VStack(spacing:0) {
            Image(nsImage:NSApp.applicationIconImage).resizable().frame(width:116,height:116)
                .accessibilityHidden(true)
            Text("Brostein").font(.system(size:34,weight:.heavy))
            Text(release).font(.callout.monospacedDigit()).opacity(0.72).padding(.top,4)
            Text("Et sykkelspill fra Oslo. Utforsk ekte ruter hjemmefra, alene eller sammen med andre.")
                .font(.system(size:15)).lineSpacing(3).frame(width:300).fixedSize(horizontal:false,vertical:true).padding(.vertical,24)
            Text("Allan DJ  ·  Oslo  ·  2027").font(.callout.weight(.medium)).opacity(0.8)
        }
        .multilineTextAlignment(.center).padding(.top,24).padding(.bottom,36).frame(width:400)
        .foregroundStyle(Color(red:238/255,green:237/255,blue:231/255))
        .background(Color(red:41/255,green:42/255,blue:41/255).ignoresSafeArea())
        .preferredColorScheme(.dark)
    }
}

private struct CreditCommands: Commands {
    @Environment(\.openWindow) private var openWindow
    var body: some Commands {
        CommandGroup(replacing:.appInfo) {
            Button("Om Brostein") { openWindow(id:"about") }
        }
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
        Window("Om Brostein",id:"about") {
            BrosteinAbout()
        }.windowStyle(.hiddenTitleBar).windowResizability(.contentSize).defaultPosition(.center)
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
