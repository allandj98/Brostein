import SwiftUI
import AppKit
import UniformTypeIdentifiers

private let mint = Color(red:0.78,green:0.99,blue:0.20)
private let night = Color(red:0.038,green:0.082,blue:0.132)

private struct SetupView: View {
    @ObservedObject var account: RideAccount
    @StateObject private var trainer = Trainer()
    @State private var busy = false
    @State private var message = ""
    @State private var showDiary = false
    @State private var session: SensorSession?
    @State private var syncRides = false
#if BROSTEIN_PACKAGED
    private var personalStrava:Bool {
        account.siteEnabled && Bundle.main.object(forInfoDictionaryKey:"BrosteinPersonalStrava") as? Bool == true
    }
    @StateObject private var strava = StravaLink()
    @State private var showStrava = false
    @State private var photos:RidePhotos?
    @State private var autoPhotos = true
    @AppStorage("macLightHUD") private var lightHUD = true
    private var diary:RideDiary? { account.privateDiary }
    @StateObject private var community = Community()
    @State private var backup = false
    @EnvironmentObject var game: PackagedGame
    @StateObject private var room = PrivateRide()
    @State private var roomSettings = false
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

    private func powerField(_ label:String, _ value:Int?, _ color:Color) -> some View {
        VStack(alignment:.leading,spacing:1) {
            Text(label).font(.caption2.bold()).foregroundStyle(.secondary)
            Text(value.map(String.init) ?? "–")
                .font(.system(size:25,weight:.bold,design:.rounded).monospacedDigit())
                .foregroundStyle(color).lineLimit(1).minimumScaleFactor(0.75)
        }.frame(maxWidth:.infinity,alignment:.leading)
    }

    private var inRideTools:some View {
        VStack(alignment:.leading,spacing:6) {
            if room.attached {
                Text(room.status).lineLimit(2)
                Toggle("Hold sammen",isOn:$room.hold)
                if room.assisted { Text("Assistert distanse").foregroundStyle(mint) }
            }
            if !manual {
                HStack(spacing:12) {
                    powerField("WATT",trainer.active ? trainer.watts : nil,mint)
                    powerField("NP · W",controls.normalized,.yellow)
                    switch controls.mode {
                    case .road: powerField("GIR",controls.gear,.white)
                    case .erg: powerField("ERG · MÅL W",controls.target,.white)
                    case .read: powerField("SNITT · W",controls.average,.white)
                    }
                }
                Divider()
                ResistanceControls(controller:controls,ride:true)
                Toggle("Lysere HUD",isOn:$lightHUD).toggleStyle(.switch).controlSize(.mini)
            }
        }.font(.caption).padding(9)
            .shadow(color:.black.opacity(lightHUD ? 0.85 : 0),radius:2,y:1)
            .background(.black.opacity(lightHUD ? 0.34 : 0.58),in:RoundedRectangle(cornerRadius:12))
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
#if BROSTEIN_PACKAGED
            ride = manual ? nil : try SensorSession(name:title,diary:diary,syncWebsite:syncRides,
                stravaBinding:strava.enabled ? strava.binding : nil,stravaVisibility:strava.visibility)
            controls.stopScan()
            controls.resetPower()
            let camera = autoPhotos ? ride.flatMap { session in
                session.diary.map { RidePhotos(diary:$0,id:session.result.id) }
            } : nil
            photos = camera
            ride?.onEngine = { [weak game = game, controls = controls] point,active in
                controls.update(point,active:active)
                camera?.sample(point,active:active,frame:(game?.display as? RideSurface)?.currentFrame)
            }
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
#else
            ride = manual ? nil : try SensorSession(name:title,diary:diary)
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
        if let camera = photos, let ride, let diary = ride.diary {
            let failed = camera.finish()
            let count = diary.photos(ride.result.id).count
            if count > 0 { result += " · Bilder: \(count)" }
            if failed > 0 { result += " · Noen bilder kunne ikke lagres." }
        }
        photos = nil
        if ride?.result.saved == true && ride?.result.stravaBinding != nil { strava.resume() }
        if ride?.result.saved == true && ride?.result.syncWebsite == true {
            Task { await account.syncWebsite() }
        }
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
        strava.stop()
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
                Text("BROSTEIN").font(.largeTitle.bold().italic())
                Spacer()
                Text("0.5.1").font(.caption.monospaced()).foregroundStyle(mint)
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
#if BROSTEIN_PACKAGED
                if diary != nil {
                    Toggle("Lagre turbilder på Mac-en",isOn:$autoPhotos).disabled(busy)
                    if account.siteEnabled {
                        Toggle("Synkroniser nye turer med Brostein",isOn:$syncRides).disabled(busy)
                            .onChange(of:syncRides) { _, enabled in
                                if account.siteEnabled { UserDefaults.standard.set(enabled,forKey:"syncRides."+account.profileID) }
                            }
                        Text("Bare tur-ID, distanse og varighet sendes til profilen.").font(.caption).foregroundStyle(.secondary)
                    }
                }
#endif
            }
        }.padding(16).background(.white.opacity(0.05),in:RoundedRectangle(cornerRadius:14))
    }
    private var activity: some View {
        VStack(alignment:.leading,spacing:12) {
#if BROSTEIN_PACKAGED
            if personalStrava {
                HStack {
                    Button("Strava …") { showStrava = true }.disabled(busy)
                    Text(strava.status.isEmpty ? (strava.enabled ? "Automatisk opplasting på" : "Automatisk opplasting av") : strava.status)
                        .font(.caption).foregroundStyle(.secondary)
                }
            }
            if !account.syncStatus.isEmpty { Text(account.syncStatus).font(.callout).foregroundStyle(mint) }
#endif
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
            .sheet(isPresented:$showStrava) { StravaSettings(link:strava) }
            .task(id:account.profileID) {
                strava.activate(personalStrava ? account.profileID : "")
                guard account.siteEnabled else { syncRides = false; return }
                syncRides = UserDefaults.standard.object(forKey:"syncRides."+account.profileID) as? Bool ?? true
                if syncRides { await account.syncWebsite() }
            }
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
#if BROSTEIN_PACKAGED
            if let diary { TrainingDiary(account:account,diary:diary) }
#else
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
#endif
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

#if BROSTEIN_PACKAGED
private struct TrainingDiary: View {
    @ObservedObject var account:RideAccount
    let diary:RideDiary
    @Environment(\.dismiss) private var dismiss
    @State private var logs = [ResultLog]()
    @State private var selected:ResultLog?
    @State private var confirmSync = false
    @State private var error = false

    private func export(_ log:ResultLog) {
        let panel = NSOpenPanel()
        panel.canChooseFiles = false
        panel.canChooseDirectories = true
        panel.canCreateDirectories = true
        panel.prompt = "Eksporter hit"
        guard panel.runModal() == .OK, let parent = panel.url else { return }
        do {
            let folder = try diary.export(log,to:parent)
            NSWorkspace.shared.open(folder)
        } catch { self.error = true }
    }
    var body:some View {
        VStack(alignment:.leading,spacing:14) {
            HStack {
                Text("Treningsdagbok").font(.title.bold())
                Spacer()
                if account.siteEnabled {
                    Button("Synkroniser turer") { confirmSync = true }.disabled(account.syncing)
                }
                Button("Lukk") { dismiss() }.keyboardShortcut(.cancelAction)
            }
            if account.siteEnabled {
                Text("Profilen viser distanse, tid og datoen for synkronisering. FIT og bilder blir på Mac-en.")
                    .foregroundStyle(.secondary)
                if !account.syncStatus.isEmpty { Text(account.syncStatus).foregroundStyle(mint) }
            }
            if logs.isEmpty { Text("Ingen lagrede turer ennå.").foregroundStyle(.secondary) }
            List(logs) { log in
                let files = diary.photos(log.id)
                let fit = diary.url(log.id,"fit")
                let hasFit = FileManager.default.fileExists(atPath:fit.path)
                VStack(alignment:.leading,spacing:8) {
                    HStack {
                        Text(log.route).font(.headline)
                        Text(log.started.formatted(date:.abbreviated,time:.shortened)).foregroundStyle(.secondary)
                        Spacer()
                        if !log.saved { Text("Deløkt") }
                        else if account.siteEnabled, let ride = WebsiteRide(log) {
                            if ride.acknowledged(in:diary) {
                                Label("Synkronisert",systemImage:"checkmark.icloud").foregroundStyle(mint)
                            } else { Text("Kun på Mac").foregroundStyle(.secondary) }
                        }
                    }
                    Text(log.summary).monospacedDigit()
                    if log.stravaBinding != nil, log.saved {
                        let receipt = StravaReceipt.load(diary.url(log.id,"strava"))
                        if receipt?.state == .complete, let id = receipt?.number {
                            Link("Vis tur på Strava ↗",destination:URL(string:"https://www.strava.com/activities/\(id)")!)
                        } else if receipt?.state == .rejected {
                            Text("Strava avviste filen. Sjekk om turen allerede finnes.")
                        } else if receipt?.state == .sending || receipt?.state == .check {
                            Text("Uavklart opplasting. Sjekk Strava før du laster opp manuelt.")
                        } else {
                            Text(receipt == nil ? "Strava · Ikke sendt" : "Strava behandler turen …")
                        }
                    }
                    HStack {
                        if !files.isEmpty {
                            Button { selected = log } label: { Label("Bilder (\(files.count))",systemImage:"photo.on.rectangle") }
                        }
                        if hasFit { Button("Vis FIT") { NSWorkspace.shared.activateFileViewerSelecting([fit]) } }
                        if hasFit || !files.isEmpty {
                            Button("Eksporter …") { export(log) }.help("Kopier FIT og turbilder til en ny mappe")
                        }
                        Spacer()
                        if hasFit {
                            Link("Åpne Strava ↗",destination:URL(string:"https://www.strava.com/upload/select")!)
                                .help("Last opp FIT-filen manuelt og legg til bilder når du redigerer aktiviteten.")
                        }
                    }.buttonStyle(.bordered)
                }.padding(.vertical,8)
            }
        }.padding(22).frame(width:720,height:510)
        .onAppear { logs = diary.read() }
        .sheet(item:$selected) { log in RideGallery(log:log,files:diary.photos(log.id)) }
        .alert("Synkronisere fullførte turer?",isPresented:$confirmSync) {
            Button("Avbryt",role:.cancel) {}
            Button("Synkroniser") { Task { await account.syncWebsite(includeEarlier:true) } }
        } message: {
            Text("Sender tur-ID, distanse og varighet til din Brostein-konto, også for tidligere turer. Nettsiden setter datoen til nå. Hver tur telles én gang.")
        }
        .alert("Kunne ikke eksportere. Velg en skrivbar mappe med ledig plass.",isPresented:$error) { Button("OK") {} }
    }
}

private struct RideGallery: View {
    let log:ResultLog
    let files:[URL]
    @Environment(\.dismiss) private var dismiss
    @State private var index = 0
    @State private var error = false
    var body:some View {
        VStack(spacing:14) {
            HStack {
                Text(log.route).font(.title2.bold())
                Spacer()
                Text("\(index+1) av \(files.count)").monospacedDigit()
                Button("Lukk") { dismiss() }.keyboardShortcut(.cancelAction)
            }
            if files.indices.contains(index) {
                let url = files[index]
                let seconds = Int(url.deletingPathExtension().lastPathComponent) ?? 0
                if let image = NSImage(contentsOf:url) {
                    Image(nsImage:image).resizable().scaledToFit().clipShape(RoundedRectangle(cornerRadius:8))
                } else { Text("Bildet kan ikke åpnes.") }
                HStack {
                    Button("Forrige") { index -= 1 }.disabled(index == 0).keyboardShortcut(.leftArrow,modifiers:[])
                    Button("Neste") { index += 1 }.disabled(index+1 == files.count).keyboardShortcut(.rightArrow,modifiers:[])
                    Text(String(format:"%02d:%02d:%02d",seconds/3600,seconds/60%60,seconds%60)).monospacedDigit()
                    Spacer()
                    Button("Lagre bilde …") {
                        let panel = NSSavePanel()
                        panel.allowedContentTypes = [.jpeg]
                        panel.nameFieldStringValue = "Brostein-" + url.lastPathComponent
                        if panel.runModal() == .OK, let target = panel.url, target != url {
                            do { try Data(contentsOf:url).write(to:target,options:.atomic) }
                            catch { self.error = true }
                        }
                    }.buttonStyle(.borderedProminent)
                }
            }
        }.padding(20).frame(width:760)
        .alert("Kunne ikke lagre bildet.",isPresented:$error) { Button("OK") {} }
    }
}
#endif
