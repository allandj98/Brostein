import SwiftUI
import AppKit
import UniformTypeIdentifiers

private let mint = RideStyle.mint
private let night = RideStyle.ink

private struct TrackPreview: View {
    let samples:[[Double]]
    let profile:Bool

    var body: some View {
        Canvas { context, size in
            guard size.width > 24, size.height > 24, (2...512).contains(samples.count),
                  samples.allSatisfy({ $0.count == 3 && $0.allSatisfy { $0.isFinite && abs($0) <= 1e7 } }) else { return }
            let x = samples.map { CGFloat($0[0]) }
            let y = samples.map { CGFloat($0[1]) }
            let z = samples.map { CGFloat($0[2]) }
            let dx = x.max()! - x.min()!, dy = y.max()! - y.min()!
            let bottom = z.min()!, dz = max(1,z.max()! - bottom)
            let inner = CGRect(origin:.zero,size:size).insetBy(dx:11,dy:9)
            let scale = min(inner.width / max(1,dx), inner.height / max(1,dy))
            let midX = x.min()! + dx / 2, midY = y.min()! + dy / 2
            let points = samples.indices.map { i -> CGPoint in
                if profile {
                    return CGPoint(x:inner.minX + inner.width * CGFloat(i) / CGFloat(samples.count-1),
                                   y:inner.maxY - inner.height * (z[i] - bottom) / dz)
                }
                return CGPoint(x:inner.midX + (x[i] - midX) * scale,
                               y:inner.midY - (y[i] - midY) * scale)
            }
            var grid = Path()
            for i in 1..<8 {
                let column = size.width * CGFloat(i) / 8
                grid.move(to:CGPoint(x:column,y:0))
                grid.addLine(to:CGPoint(x:column,y:size.height))
            }
            context.stroke(grid,with:.color(.white.opacity(0.07)),lineWidth:1)
            var trace = Path()
            trace.addLines(points)
            context.stroke(trace,with:.color(RideStyle.paper),lineWidth:1.7)
            if profile {
                trace.addLine(to:CGPoint(x:inner.maxX,y:inner.maxY))
                trace.addLine(to:CGPoint(x:inner.minX,y:inner.maxY))
                trace.closeSubpath()
                context.fill(trace,with:.color(RideStyle.paper.opacity(0.16)))
            } else {
                for (point,color) in [(points.last!,Color.orange),(points[0],mint)] {
                    context.fill(Path(ellipseIn:CGRect(x:point.x-4,y:point.y-4,width:8,height:8)),with:.color(color))
                }
            }
        }.background(.black.opacity(0.35),in:RoundedRectangle(cornerRadius:10))
    }
}

private struct RoutePreferences:Codable {
    var favorites = Set<String>()
    var recent = [String]()
#if BROSTEIN_PACKAGED
    var equipment = MacRideSetup()
#endif
}

#if BROSTEIN_PACKAGED
private extension Color {
    init(kit rgb:Int) {
        self.init(.sRGB,red:Double(rgb >> 16)/255,green:Double(rgb >> 8 & 255)/255,blue:Double(rgb & 255)/255)
    }
}

private struct KitPreview: View {
    let kit: RideKit
    let back: Bool
    var body: some View {
        Canvas { ctx,size in
            ctx.scaleBy(x:size.width/360,y:size.height/390)
            let fabric = Color(kit:kit.appearance.shirt)
            let trim = Color(kit:kit.appearance.bibs)
            let ink:Color = [.brostein,.primapelle,.training].contains(kit) ? trim : .white
            func box(_ x:Double,_ y:Double,_ w:Double,_ h:Double,_ r:Double = 0) -> Path {
                Path(roundedRect:CGRect(x:x,y:y,width:w,height:h),cornerRadius:r)
            }
            func shape(_ points:[CGPoint]) -> Path {
                var path = Path()
                path.addLines(points)
                path.closeSubpath()
                return path
            }
            var bib = Path()
            bib.addLines([CGPoint(x:92,y:197),CGPoint(x:268,y:197),CGPoint(x:279,y:363),CGPoint(x:192,y:368),CGPoint(x:180,y:289),CGPoint(x:168,y:368),CGPoint(x:81,y:363)])
            bib.closeSubpath()
            ctx.fill(bib,with:.color(trim))
            ctx.stroke(bib,with:.color(.white.opacity(0.15)),lineWidth:1)
            ctx.fill(bib,with:.linearGradient(Gradient(colors:[.black.opacity(0.5),.white.opacity(0.1),.black.opacity(0.8),.white.opacity(0.1),.black.opacity(0.5)]),startPoint:.init(x:85,y:0),endPoint:.init(x:275,y:0)))
            for x in [84.0,193] { ctx.fill(box(x,345,82,2),with:.color(fabric.opacity(0.65))) }
            let outline = [(140,29),(220,29),(228,43),(293,63),(341,148),(282,177),(264,145),(259,197),(268,246),(92,246),(101,197),(96,145),(78,177),(19,148),(67,63),(132,43)]
            let shirt = shape(outline.map { CGPoint(x:$0.0,y:$0.1) })
            ctx.fill(shirt,with:.color(fabric))
            ctx.clip(to:shirt)
            let team = kit == .unoMobility || kit == .unoNorway || kit == .unoDenmark
            let accent = kit == .unoMobility ? Color(kit:0xFFD000) : Color.white
            if team {
                for x in stride(from:80.0,to:280,by:12) {
                    ctx.fill(box(x,30,2,216),with:.color(.black.opacity(0.055)))
                }
                if kit == .unoMobility {
                    ctx.fill(box(82,81,196,62),with:.color(accent))
                    ctx.fill(box(90,205,180,7),with:.color(accent))
                } else {
                    ctx.fill(box(82,90,196,45),with:.color(.white))
                    ctx.fill(box(130,42,30,204),with:.color(.white))
                    if kit == .unoNorway {
                        let navy = Color(kit:0x03245E)
                        ctx.fill(box(82,101,196,23),with:.color(navy))
                        ctx.fill(box(137,42,16,204),with:.color(navy))
                    }
                }
            }
            for side in [false,true] {
                var sleeve = ctx
                if side { sleeve.translateBy(x:360,y:0); sleeve.scaleBy(x:-1,y:1) }
                sleeve.fill(shape([.init(x:10,y:125),.init(x:82,y:160),.init(x:82,y:185),.init(x:10,y:155)]),with:.color(team ? accent : trim.opacity(kit == .brostein ? 1 : 0.35)))
                var seam = Path()
                seam.move(to:.init(x:134,y:44))
                seam.addQuadCurve(to:.init(x:95,y:150),control:.init(x:88,y:90))
                sleeve.stroke(seam,with:.color(.black.opacity(0.16)),lineWidth:1.2)
            }
            ctx.fill(box(135,20,90,34,15),with:.color(trim.opacity(0.8)))
            ctx.fill(box(90,236,180,12),with:.color(trim.opacity(0.6)))
            if back {
                ctx.fill(box(103,176,154,52,4),with:.color(trim.opacity(0.12)))
                for x in [154.0,206] { ctx.fill(box(x,176,1,52),with:.color(ink.opacity(0.45))) }
            } else {
                ctx.fill(box(179,52,2,184),with:.color(.black.opacity(0.24)))
            }
            if team {
                let club = kit == .unoMobility
                ctx.draw(Text("UNO-X").font(.system(size:club ? 36 : 21,weight:.black)).foregroundStyle(club ? trim : .white),
                         at:CGPoint(x:club ? 180 : 208,y:club ? 112 : 151))
                if club {
                    ctx.draw(Text("MOBILITY").font(.system(size:13,weight:.bold)).foregroundStyle(.white),at:CGPoint(x:180,y:155))
                }
            } else {
                let mark = kit == .brostein ? "B" : String(kit.appearance.name.prefix(1))
                ctx.draw(Text(mark).font(.system(size:back ? 48 : 20,weight:.heavy)).foregroundStyle(ink),
                         at:CGPoint(x:back ? 180 : 220,y:back ? 109 : 101))
            }
            for y in [151.0,162,218,235] {
                var crease = Path()
                crease.move(to:.init(x:88,y:y))
                crease.addQuadCurve(to:.init(x:272,y:y-3),control:.init(x:170,y:y+14))
                ctx.stroke(crease,with:.color(.black.opacity(0.08)),lineWidth:2)
            }
            ctx.fill(shirt,with:.linearGradient(Gradient(colors:[.black.opacity(0.16),.white.opacity(0.1),.black.opacity(0.24),.clear,.white.opacity(0.14),.clear,.black.opacity(0.24),.white.opacity(0.1),.black.opacity(0.16)]),startPoint:.init(x:20,y:0),endPoint:.init(x:340,y:0)))
        }.aspectRatio(360/390.0,contentMode:.fit).shadow(color:.black.opacity(0.4),radius:16,y:12)
            .accessibilityLabel(kit.appearance.name)
    }
}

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
    @AppStorage("brostein.english") private var english = false
    @State private var preferences = RoutePreferences()
    @State private var collection = 0
    @FocusState private var searchFocus:Bool
    @State private var message = ""
    private func tr(_ no:String,_ en:String) -> String { english ? en : no }
    private var prefKey:String? {
        guard let directory = diary?.folder else { return nil }
        return "brostein.routePrefs." + liveDigest(Data(directory.path.utf8))
    }
    private func restorePreferences() {
        guard let key = prefKey, let data = UserDefaults.standard.data(forKey:key),
              let stored = try? JSONDecoder().decode(RoutePreferences.self,from:data) else { return }
        preferences = stored
    }
    private func savePreferences() {
        guard let key = prefKey, let data = try? JSONEncoder().encode(preferences) else { return }
        UserDefaults.standard.set(data,forKey:key)
    }
    private func noteStart(_ id:String) {
        preferences.recent = [id] + Array(preferences.recent.filter { $0 != id }.prefix(11))
        savePreferences()
    }
    private func toggleFavorite(_ id:String) {
        if !preferences.favorites.insert(id).inserted { preferences.favorites.remove(id) }
        savePreferences()
    }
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
    @State private var kit = RideKit.original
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
    private enum Tab { case ride, routes, equipment, online, storage }
    @State private var tab:Tab = .ride
    @State private var showTools = false
    @State private var summary:ResultLog?
    @State private var summarySaved = false
    @State private var manualResult:ManualTestRecord?
    @State private var manualDiary = false
    @State private var testStarted = Date()
    @State private var groupTest = false
    @State private var confirmCountry = false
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
            Text(tr("Offline-ruter beholdes. De to siste turene deler kart når det er plass.",
                    "Pinned routes are kept. The last two rides share cached maps when space permits."))
                .font(.caption).foregroundStyle(.secondary)
            if let app = installation, let entry = route {
                let group = Set(routes.filter { $0.country == entry.country }.map(\.id))
                let size = CourseTransfer.storageMB(app,ids:group)
                let pinned = group.intersection(saved).count
                Text(entry.title).font(.headline).padding(.top,8)
                Text("\(CourseTransfer.storageMB(app,ids:[entry.id])) MB")
                Text("\(countryTitle(entry.country)) · \(group.count) " + tr("rutevalg","routes") + " · \(size) MB")
                if !app.remote.isEmpty {
                    HStack {
                        Button(saved.contains(entry.id) ? tr("Fjern fra offline","Unpin route") : tr("Lagre rute offline","Pin route")) {
                            pinRoute()
                        }
                        Button(group.isSubset(of:saved) ? tr("Fjern hele landet fra offline","Unpin country") : tr("Lagre hele landet offline","Pin country")) {
                            if group.isSubset(of:saved) { confirmCountry = true }
                            else { pinRoute(countryGroup:true) }
                        }
                    }.disabled(loading || busy || room.attached)
                    Text("\(pinned) / \(group.count) " + tr("lagret offline","pinned offline")).foregroundStyle(.secondary)
                } else {
                    Label(tr("Alle ruter følger med appen.","All routes are bundled with the app."),systemImage:"checkmark.circle")
                }
            }
        }
    }
    private func pinRoute(countryGroup:Bool = false) {
        guard !busy, !loading, let app = installation, let entry = route else { return }
        let ids = countryGroup ? Set(routes.filter { $0.country == entry.country }.map(\.id)) : Set([entry.id])
        let subject = countryGroup ? entry.country : entry.title
        let enable = !ids.isSubset(of:saved)
        loading = true
        message = enable ? tr("Laster ned ","Downloading ") + subject + " …" : tr("Oppdaterer nedlastinger …","Updating downloads …")
        DispatchQueue.global(qos:.userInitiated).async {
            do {
                let transfer = try app.transfer(entry.id)
                defer { transfer.finish() }
                if enable { DispatchQueue.main.async { offlineTransfer = transfer } }
                try transfer.keepOffline(enable,ids:ids) { line in DispatchQueue.main.async { message = line } }
                let current = try CourseTransfer.savedIDs(app)
                DispatchQueue.main.async {
                    offlineTransfer = nil
                    downloadPaused = false
                    measureStorage(app)
                    saved = current
                    loading = false
                    message = enable ? subject + tr(" er lagret for bruk uten nett."," is available offline.") : tr("Kart følger vanlig opprydding.","Normal cache limits apply.")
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
    private enum RouteOrder: String { case title = "Rute", length = "Lengde", ascent = "Høyde" }
    @State private var sortBy: RouteOrder = .length
    @State private var descending = true
    private var routes:[Route] { installation?.snapshot.manifest.routes ?? [] }
    private var route: Route? { routes.first(where: { $0.id == selected }) }

    // Match the Windows area order while keeping every individual variant selectable.
    private static let countryOrder = ["Norge", "Belgia", "Spania", "Frankrike"]
    private static let regionOrder = [
        "Oslo", "Hamar", "Fosen", "Lysebotn og Sirdal", "Trollstigen og Valldal",
        "Geiranger og Dalsnibba", "Flandern", "Calpe", "Torrox", "Paris og Montmartre",
        "Roubaix og Arenberg", "Nice, Monaco og Menton", "Mont Ventoux",
        "Alpe d’Huez og Oisans", "Télégraphe og Galibier"
    ]
    private func precedes(_ a:String, _ b:String, in order:[String]) -> Bool {
        let i = order.firstIndex(of:a) ?? order.count
        let j = order.firstIndex(of:b) ?? order.count
        return i == j ? a.localizedStandardCompare(b) == .orderedAscending : i < j
    }
    private var countries:[String] {
        Set(routes.map(\.country)).sorted { precedes($0,$1,in:Self.countryOrder) }
    }
    private func region(_ r:Route) -> String {
        switch r.region {
        case "Oslo og omegn": return "Oslo"
        case "Sirdal": return "Lysebotn og Sirdal"
        case "Vlaanderen": return "Flandern"
        default: return r.country == "Frankrike" ? r.region.replacingOccurrences(of:" et ",with:" og ") : r.region
        }
    }
    private func ordered(_ a:Route, _ b:Route) -> Bool {
        if sortBy == .length && a.distance_m != b.distance_m {
            return descending ? a.distance_m > b.distance_m : a.distance_m < b.distance_m
        }
        if sortBy == .ascent && a.ascent_m != b.ascent_m {
            return descending ? a.ascent_m > b.ascent_m : a.ascent_m < b.ascent_m
        }
        let names = a.title.localizedStandardCompare(b.title)
        if names == .orderedSame { return a.id < b.id }
        return names == (sortBy == .title && descending ? .orderedDescending : .orderedAscending)
    }
    private struct RouteSection: Identifiable {
        let country, region:String
        let rows:[Route]
        var id:String { country + "/" + region }
    }
    private var sections:[RouteSection] {
        let terms = search.split(whereSeparator:\.isWhitespace).map(String.init)
        let matches = routes.filter { r in
#if BROSTEIN_PACKAGED
            if !country.isEmpty && country != r.country { return false }
#endif
            if collection == 1 && !preferences.favorites.contains(r.id) { return false }
            if collection == 2 && !preferences.recent.contains(r.id) { return false }
            if terms.isEmpty { return true }
            let words = [r.title, r.region, region(r), r.country].joined(separator:" ")
            return terms.allSatisfy { words.localizedStandardContains($0) }
        }
        if collection == 2 {
            let rows = preferences.recent.compactMap { id in matches.first { $0.id == id } }
            return rows.isEmpty ? [] : [RouteSection(country:tr("Nylig kjørt","Recent"),region:"",rows:rows)]
        }
        var result = [RouteSection]()
        for name in countries {
            let areas = Dictionary(grouping:matches.filter { $0.country == name }, by:region)
            let keys = areas.keys.sorted { precedes($0,$1,in:Self.regionOrder) }
            for key in keys {
                let rows = (areas[key] ?? []).sorted(by:ordered)
                result.append(RouteSection(country:name,region:key,rows:rows))
            }
        }
        return result
    }
#if BROSTEIN_PACKAGED
    private var ready: Bool {
        !busy && !loading && route != nil && (trainer.active || manual) && room.allowed &&
        (!room.attached || room.route == selected) && !controls.shuttingDown
    }

    private func enterRoom(_ host:String?, pick:OnlineRide? = nil) {
        guard !busy, !loading, let app = installation else { return }
        room.open(host,installation:app,pick:pick) { id in
            collection = 0
            country = ""
            search = ""
            selected = id
        }
    }
    private func listedRide(_ ride:OnlineRide, app:Installation) -> some View {
        let compatible = room.compatible(ride,installation:app)
        let title = routes.first(where:{ $0.id == ride.route })?.title ?? ride.route
        let names = ride.displayNames
        return HStack(spacing:12) {
            VStack(alignment:.leading,spacing:4) {
                Text(verbatim:title).font(.headline).lineLimit(1).help(title)
                Text(verbatim:names).fixedSize(horizontal:false,vertical:true).help(names)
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
                Button { room.browse() } label: { Label(tr("Gå online","Go online"),systemImage:"person.3") }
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
                HStack {
                    TextField(tr("Visningsnavn i rommet","Display name"),text:$room.nickname).frame(maxWidth:230)
                    TextField(tr("Vekt (kg)","Weight (kg)"),text:$room.weightKG).frame(width:100)
                }
                Text(tr("Tomt felt skjuler W/kg. Watt og W/kg sammen kan avsløre vekten din.",
                        "Leave blank to hide W/kg. Watts and W/kg together may reveal your weight."))
                    .font(.caption).foregroundStyle(.secondary)
                Toggle(tr("Del posisjon, watt og eventuell W/kg i listen","Share position, watts and optional W/kg in the list"),
                       isOn:$room.shareMetrics).disabled(!room.visible)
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
    private var launchLabel:String {
        if busy { return tr("Tur aktiv","Ride active") }
        return room.attached ? tr("Klar","Ready") : tr("Start tur","Start ride")
    }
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
                    if let lastCourse = preferences.recent.first(where:{ app.plans[$0] != nil }) { selected = lastCourse }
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
#if BROSTEIN_UPDATES
        guard !BrosteinUpdates.shared.installing else { return }
#endif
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
#if BROSTEIN_UPDATES
        BrosteinUpdates.shared.riding = true
#endif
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
                        game.english = english
                        game.setup = preferences.equipment
                        testStarted = Date()
                        groupTest = room.attached
                        showTools = false
                        try game.start(content:content, watts:power, bridge:ride?.directory, savesRide:ride?.diary != nil, kit:kit) { issue in
                            content.finish()
                            finish(ride,issue)
                        }
                        noteStart(chosen.id)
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
        var result = ride == nil ? tr("Testen er avsluttet uten gyldige målinger.","Test ended without valid measurements.") :
            tr("Turen er avsluttet.","Ride ended.")
#if !BROSTEIN_PACKAGED
        if ride == nil { result = tr("Manuell test avsluttet.","Manual test ended.") }
#endif
        do {
            try ride?.end(normal:issue == nil)
            if let ride = ride, ride.result.seconds >= 1 {
                let stored = ride.diary != nil
                let label = !stored ? tr("Gjestetur · Ikke lagret","Guest ride · Not saved") :
                    (ride.result.saved ? tr("Lagret på Mac","Saved on Mac") : tr("Deløkt på Mac","Partial ride on Mac"))
                result = label + " · " + ride.result.summary
#if BROSTEIN_PACKAGED
                summarySaved = stored
                manualResult = nil
                manualDiary = false
                summary = ride.result
#endif
            }
#if BROSTEIN_PACKAGED
            if ride == nil, issue == nil, let data = game.manualSummary, let route {
                let test = ManualTestRecord(id:UUID(),started:testStarted,course:route.id,title:route.title,
                                            seconds:data.seconds,metres:data.metres,watts:data.watts,ascent:data.ascent,
                                            group:groupTest,assisted:groupTest && room.assisted)
                summarySaved = false
                if account.isLoggedIn, !account.isGuest, let diary {
                    do {
                        try diary.saveManual(test)
                        summarySaved = true
                    } catch {
                        result = tr("Kunne ikke lagre testen på Mac-en.","Unable to save this test on Mac.")
                    }
                }
                manualResult = test
                manualDiary = summarySaved
                if summarySaved || account.isGuest {
                    result = manualStatus + " · " + test.display.summary
                }
                summary = test.display
            }
#endif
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
#if BROSTEIN_UPDATES
        BrosteinUpdates.shared.riding = false
#endif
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
        let active = r.id == selected
        let favorite = preferences.favorites.contains(r.id)
        return HStack(spacing:0) {
            Button { toggleFavorite(r.id) } label: {
                Image(systemName:favorite ? "star.fill" : "star").frame(width:25,height:32)
                    .foregroundStyle(favorite ? Color.orange : Color.secondary)
            }.buttonStyle(.plain).help(tr("Favoritt","Favorite"))
            Button { selected = r.id } label: {
            HStack(spacing:6) {
                Text(verbatim:r.title).fontWeight(.medium).lineLimit(2)
                    .multilineTextAlignment(.leading).frame(maxWidth:.infinity,alignment:.leading)
#if BROSTEIN_PACKAGED
                if saved.contains(r.id) {
                    Image(systemName:"arrow.down.circle.fill").foregroundStyle(mint)
                        .accessibilityLabel("Lagret uten nett")
                }
#endif
                Text(verbatim:distance(r)).frame(width:64,alignment:.trailing)
                Text(verbatim:"\(r.ascent_m) m").frame(width:57,alignment:.trailing)
                    .accessibilityLabel("\(r.ascent_m) høydemeter")
            }.monospacedDigit().padding(.horizontal,9).frame(minHeight:41)
                .foregroundStyle(active ? mint : Color.white)
                .background(active ? mint.opacity(0.14) : Color.clear,in:RoundedRectangle(cornerRadius:8))
                .contentShape(Rectangle())
        }.buttonStyle(.plain).help(r.title).accessibilityAddTraits(active ? .isSelected : [])
        }.disabled(busy || loading)
    }
    private func column(_ field:RouteOrder) -> some View {
        Button {
            if sortBy == field { descending.toggle() }
            else { sortBy = field; descending = field != .title }
        } label: {
            HStack(spacing:3) {
                Text(english ? (field == .title ? "Route" : field == .length ? "Distance" : "Ascent") : field.rawValue)
                if sortBy == field {
                    Image(systemName:descending ? "chevron.down" : "chevron.up")
                        .accessibilityLabel(descending ? "Synkende" : "Stigende")
                }
            }.foregroundStyle(sortBy == field ? mint : Color.secondary)
        }.buttonStyle(.plain).help("Sorter etter \(field.rawValue.lowercased()) i hvert område")
    }
    private func areaHeading(_ group:RouteSection) -> some View {
        HStack {
            Text(verbatim:group.region.isEmpty ? group.country : group.country + "  /  " + group.region).lineLimit(2)
            Spacer()
            Text("\(group.rows.count)").monospacedDigit()
        }.font(.caption.bold()).foregroundStyle(mint)
            .padding(.horizontal,9).padding(.vertical,7)
            .background(night)
    }
    private var routeList:some View {
        let groups = sections
        let ids = groups.flatMap { $0.rows.map(\.id) }
        return VStack(spacing:6) {
            HStack(spacing:6) {
                column(.title).frame(maxWidth:.infinity,alignment:.leading)
                column(.length).frame(width:64,alignment:.trailing)
                column(.ascent).frame(width:57,alignment:.trailing)
            }.font(.caption.bold()).padding(.horizontal,9)
            Divider()
            ScrollViewReader { proxy in
                ScrollView {
                    LazyVStack(spacing:2,pinnedViews:[.sectionHeaders]) {
                        if groups.isEmpty {
                            Text(tr("Ingen ruter passer","No matching routes")).foregroundStyle(.secondary).padding(.top,12)
                            Button(tr("Nullstill søk","Clear filters")) { search = ""; collection = 0 }
                        }
                        ForEach(groups) { group in
                            Section(header:areaHeading(group)) {
                                ForEach(group.rows) { r in
                                    routeButton(r)
#if BROSTEIN_PACKAGED
                                        .disabled(room.loading || room.attached)
#endif
                                }
                            }
                        }
                    }
                }
                .onAppear { proxy.scrollTo(selected,anchor:.center) }
                .onChange(of:selected) { id in proxy.scrollTo(id,anchor:.center) }
                .onChange(of:ids) { visible in
                    if visible.contains(selected) {
                        proxy.scrollTo(selected,anchor:.center)
                    } else if let first = visible.first {
                        proxy.scrollTo(first,anchor:.center)
                    }
                }
            }
        }
    }
    private var collectionPicker:some View {
        Picker(tr("Utvalg","Filter"),selection:$collection) {
            Text(tr("Alle","All")).tag(0)
            Text(tr("Favoritter","Favorites")).tag(1)
            Text(tr("Nylig kjørt","Recent")).tag(2)
        }.labelsHidden().pickerStyle(.segmented)
    }

    private var list: some View {
        VStack(alignment:.leading,spacing:12) {
#if BROSTEIN_PACKAGED
            let countryPicker = Picker(tr("Land","Country"), selection:$country) {
                Text(tr("Alle","All")).tag("")
                ForEach(countries,id:\.self) { name in Text(countryTitle(name)).tag(name) }
            }
            ViewThatFits(in:.horizontal) {
                countryPicker.labelsHidden().pickerStyle(.segmented).controlSize(.small).fixedSize()
                countryPicker.pickerStyle(.menu)
            }.disabled(busy || loading || room.attached || room.loading).onChange(of:country) { _ in
                guard !room.attached else { return }
                search = ""
                if !country.isEmpty, route?.country != country, let first = sections.first?.rows.first {
                    selected = first.id
                }
            }
#else
            HStack {
                Text("Brostein").font(.title.bold())
                Spacer()
                Button(action:prepare) { Image(systemName:"arrow.clockwise") }
                    .help("Se etter nye ruter").disabled(loading || busy)
            }
#endif
            collectionPicker
            HStack {
                TextField(tr("Søk etter rute eller område   ⌘F","Find a route or area   ⌘F"),text:$search)
                    .textFieldStyle(.roundedBorder).focused($searchFocus)
                if !search.isEmpty {
                    Button { search = "" } label: { Image(systemName:"xmark.circle.fill") }
                        .buttonStyle(.plain).accessibilityLabel(tr("Nullstill søk","Clear search"))
                }
            }
            if installation != nil { routeList } else { Spacer() }
#if !BROSTEIN_PACKAGED
            Divider()
            HStack {
                Text(account.displayName).lineLimit(1)
                Spacer()
                if !account.isGuest {
                    Button { showDiary = true } label: { Image(systemName:"book") }.help("Treningsdagbok")
                }
                Button("Logg ut",action:logOut).disabled(busy || loading)
            }
#endif
        }.padding(14).background(RideStyle.card,in:RoundedRectangle(cornerRadius:16))
    }
    private func countryTitle(_ name:String) -> String {
        if !english { return name }
        return ["Norge":"Norway","Belgia":"Belgium","Spania":"Spain","Frankrike":"France"][name] ?? name
    }

    private func distance(_ route:Route) -> String {
        if route.distance_m < 1000 { return "\(route.distance_m) m" }
        return String(format:"%.1f km",Double(route.distance_m)/1000).replacingOccurrences(of:".",with:",")
    }
    private func referenceTime(_ route:Route) -> (time:String, basis:String)? {
        var value = Double(route.seconds220 ?? 0)
        var basis = tr("Landevei","Road") + " · 220 W / 90 kg"
#if BROSTEIN_PACKAGED
        let kg = preferences.equipment.kg
        let power = manual ? watts : 250
        if let seconds = route.plan?.estimate(kg:kg,bike:preferences.equipment["Bike"],watts:power) {
            value = seconds
            basis = "\(power) W / \(kg) kg"
        }
#endif
        guard (1...604800).contains(value) else { return nil }
        if value < 60 { return ("\(Int(value.rounded())) s",basis) }
        let minutes = Int(ceil(value / 60))
        return (minutes < 60 ? "\(minutes) min" : "\(minutes / 60)" + tr(" t "," h ") + "\(minutes % 60) min",basis)
    }

    @ViewBuilder private func photo(_ route:Route) -> some View {
        if let file = installation?.snapshot.object("RoutePhotos/\(route.id)-1.jpg"),
           let image = NSImage(contentsOf:file) {
            GeometryReader { size in
                Image(nsImage:image).resizable().scaledToFill()
                    .frame(width:size.size.width,height:size.size.height).clipped()
            }.clipShape(RoundedRectangle(cornerRadius:10))
        }
    }
    private func metric(_ title:String,_ value:String) -> some View {
        VStack(alignment:.leading,spacing:4) {
            Text(title.uppercased()).font(.caption2.weight(.medium)).foregroundStyle(.secondary)
            Text(verbatim:value).font(.title3.bold().monospacedDigit())
        }.lineLimit(1).minimumScaleFactor(0.8).frame(maxWidth:.infinity,alignment:.leading)
    }
    private func header(_ route:Route) -> some View {
        VStack(alignment:.leading,spacing:12) {
            Text(countryTitle(route.country).uppercased() + "  /  " + region(route).uppercased())
                .font(.caption.bold()).foregroundStyle(mint).tracking(1)
            Text(verbatim:route.title).font(.system(size:26,weight:.bold)).italic().lineLimit(2)
            HStack(spacing:10) {
                photo(route)
                if let samples = route.line {
                    TrackPreview(samples:samples,profile:false)
                        .accessibilityLabel(tr("Rutekart","Course map"))
                }
            }.frame(height:170)
            HStack {
                metric(tr("Distanse","Distance"),distance(route))
                metric(tr("Stigning","Ascent"),"\(route.ascent_m) m")
                if let duration = referenceTime(route) {
                    VStack(alignment:.leading,spacing:1) {
                        metric(tr("Anslått tid","Estimated time"),duration.time)
                        Text(duration.basis).font(.caption.monospacedDigit()).foregroundStyle(.secondary)
                    }
                }
            }
            if let samples = route.line {
                TrackPreview(samples:samples,profile:true).frame(height:65)
                    .accessibilityLabel(tr("Høydeprofil","Elevation profile"))
                Text("© OpenStreetMap contributors · ODbL   /   " + tr("Kartkilder under Hjelp","Map credits in Help"))
                    .font(.caption2).foregroundStyle(.secondary)
            }
            Text(route.description).foregroundStyle(.secondary).fixedSize(horizontal:false,vertical:true)
        }.padding(17).background(RideStyle.card,in:RoundedRectangle(cornerRadius:16))
    }
    private var devices: some View {
        VStack(alignment:.leading,spacing:12) {
            HStack {
                Label(tr("Rulle","Trainer"),systemImage:"bicycle").font(.title2.bold())
                Spacer()
                Picker("Kilde",selection:$manual) {
                    Text("Bluetooth").tag(false)
                    Text(tr("Manuell test","Manual test")).tag(true)
                }.pickerStyle(.segmented).labelsHidden().frame(width:238).disabled(busy)
            }
            if manual {
                HStack {
                    Stepper("\(watts) W",value:$watts,in:0...1800,step:1).font(.title2.monospacedDigit())
                    Button("−25") { watts = max(0,watts - 25) }
                    Button("+25") { watts = min(1800,watts + 25) }
                }.disabled(busy)
                Text(tr("Mellomrom starter turen. Piltastene endrer watt.","Space starts the ride. Arrow keys adjust power."))
                    .foregroundStyle(.secondary)
#if BROSTEIN_PACKAGED
                Text(account.isGuest ? tr("Gjesteturer lagres ikke.","Guest rides are temporary.") :
                     tr("Testene lagres separat på Mac-en. Ingen rekorder, FIT eller synkronisering.",
                        "Tests are saved separately on this Mac. No records, FIT or sync."))
                    .font(.caption).foregroundStyle(.secondary)
#else
                Text(tr("I denne eldre utviklerutgaven er manuelle tester midlertidige.",
                        "Manual tests are temporary in this older developer build.")).foregroundStyle(.secondary)
#endif
            } else {
                HStack {
                    Text(trainer.status).font(.callout).fixedSize(horizontal:false,vertical:true)
                    Spacer()
                    if trainer.connected || trainer.connecting || trainer.scanning {
                        Button(trainer.connected ? "Koble fra" : "Avbryt") { trainer.disconnect() }
                            .disabled(busy && trainer.active)
                    } else {
                        Button(tr("Søk etter rulle","Find trainer")) { trainer.scan() }
                    }
                }
                if !trainer.connected && !trainer.connecting && !trainer.devices.isEmpty {
                    ScrollView {
                        ForEach(trainer.devices) { device in
                            HStack {
                                Text(device.name).lineLimit(1)
                                Spacer()
                                Button(tr("Koble til","Connect")) { trainer.connect(device) }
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
                } else if let route {
                    Text(route.title).lineLimit(1).font(.headline).help(route.title)
                }
#endif
                Button(action:launch) {
                    Label(launchLabel,systemImage:"play.fill").font(.headline)
                        .padding(.vertical,12).padding(.horizontal,32).foregroundStyle(night)
                        .background(RideStyle.paper,in:Capsule())
                }.buttonStyle(.plain).disabled(!ready).opacity(ready ? 1 : 0.45).keyboardShortcut(.defaultAction)
            }
        }
    }
#if BROSTEIN_PACKAGED
    private func nav(_ page:Tab,_ title:String) -> some View {
        Button { tab = page } label: {
            Text(title).font(.headline).lineLimit(1).padding(.vertical,10).padding(.horizontal,5)
                .foregroundStyle(tab == page ? RideStyle.paper : Color.secondary)
                .overlay(alignment:.bottom) {
                    if tab == page { Capsule().fill(mint).frame(height:2) }
                }
        }.buttonStyle(.plain)
    }
    private var navigation:some View {
        HStack(spacing:12) {
            Image(nsImage:NSApp.applicationIconImage).resizable().frame(width:32,height:32).accessibilityHidden(true)
            Text("Brostein").font(.title2.bold())
            Spacer()
            nav(.ride,tr("Sykle","Ride"))
            nav(.routes,tr("Ruter","Routes")).keyboardShortcut("r",modifiers:.command)
            nav(.equipment,tr("Garasje","Garage"))
            nav(.online,tr("Fellestur","Group ride"))
            nav(.storage,tr("Kartlager","Storage"))
            if !account.isGuest {
                Button(tr("Dagbok","Diary")) { showDiary = true }
                    .buttonStyle(.plain).font(.headline).keyboardShortcut("d",modifiers:.command)
            }
            Spacer()
            Button(english ? "NO" : "EN") { english.toggle() }
            Button(tr("Logg ut","Sign out"),action:logOut).disabled(loading || room.loading)
        }.disabled(busy).padding(.horizontal,18).padding(.vertical,9)
    }
    private func browse(_ filter:Int) {
        country = ""
        search = ""
        collection = filter
        tab = .routes
    }
    private var home:some View {
        HStack(alignment:.top,spacing:22) {
            VStack(alignment:.leading,spacing:20) {
                Text(tr("NY TUR","NEW RIDE")).font(.caption.bold()).foregroundStyle(mint)
                Text(tr("Hei, ","Hi, ") + (account.isGuest ? tr("Gjest","Guest") : account.displayName) + "!")
                    .font(.system(size:36,weight:.bold)).italic().lineLimit(2)
                devices
                HStack {
                    Button(tr("Favoritter","Favorites") + "  \(preferences.favorites.count)") { browse(1) }
                    Button(tr("Nylig kjørt","Recent") + "  \(preferences.recent.count)") { browse(2) }
                }.disabled(room.attached || room.loading)
            }.frame(maxWidth:.infinity,alignment:.leading)
            VStack(alignment:.leading,spacing:12) {
                if let route {
                    Text(tr("VALGT RUTE","SELECTED ROUTE")).font(.caption.bold())
                    header(route)
                    HStack {
                        Button(tr("Velg rute","Choose route")) { browse(0) }
                            .disabled(room.attached || room.loading)
                        Button { toggleFavorite(route.id) } label: {
                            Label(tr("Favoritt","Favorite"),systemImage:preferences.favorites.contains(route.id) ? "star.fill" : "star")
                        }
                    }
                }
            }.frame(maxWidth:.infinity,alignment:.leading)
        }.disabled(busy).padding(22)
    }

    // Only trust numeric IDs in the same ranges as FDrivOutfit. Labels
    // come from the Windows catalog embedded at app signing.
    private static let names:[String:[Int:String]] = {
        guard let url = Bundle.main.url(forResource:"Utstyr",withExtension:"csv"),
              let table = try? String(contentsOf:url,encoding:.utf8) else { return [:] }
        var result = [String:[Int:String]]()
        for row in table.split(whereSeparator:\.isNewline).dropFirst() {
            let fields = row.split(separator:";",omittingEmptySubsequences:false)
            guard fields.count >= 3, let id = Int(fields[1]) else { continue }
            result[fields[0].lowercased(),default:[:]][id] = String(fields[2])
        }
        return result
    }()
    private func gearPicker(_ slot:String,_ label:String) -> some View {
        let choices = Self.names[slot.lowercased()] ?? [:]
        let ids = (0...(slot == "Bike" ? 2 : 9)).filter { choices[$0] != nil || $0 == 0 }
        let pick = Binding<Int>(get:{ preferences.equipment[slot] },set:{ preferences.equipment[slot] = $0 })
        return Picker(label,selection:pick) {
            ForEach(ids,id:\.self) { id in
                Text(choices[id] ?? tr("Standard","Default")).tag(id)
            }
        }.frame(maxWidth:400)
    }

    private var garage:some View {
        VStack(alignment:.leading,spacing:16) {
            Text(tr("Garasje","Garage")).font(.largeTitle.bold()).italic()
            Stepper(tr("Ryttervekt","Rider weight") + " · \(preferences.equipment.kg) kg",
                    value:$preferences.equipment.weight,in:35...200)
                .frame(maxWidth:400)
            gearPicker("Bike",tr("Sykkel","Bike"))
            gearPicker("Helmet",tr("Hjelm","Helmet"))
            gearPicker("Glasses",tr("Briller","Glasses"))
            HStack {
                KitSwatch(kit:kit)
                Picker(tr("Sykkeltøy","Cycling kit"),selection:Binding(get:{ kit },set:{ choice in
                    kit = choice
                    choice.save(account.profileID)
                })) {
                    ForEach(RideKit.allCases,id:\.self) { choice in
                        Text(choice == .original ? tr("Eget valg","Custom") : choice.appearance.name).tag(choice)
                    }
                }
            }.frame(maxWidth:400)
            if kit != .original {
                DisclosureGroup(tr("Vis drakten","Preview kit")) {
                    HStack {
                        KitPreview(kit:kit,back:false)
                        KitPreview(kit:kit,back:true)
                    }
                    .accessibilityElement(children:.ignore)
                    .accessibilityLabel(kit.appearance.name)
                    .padding(.vertical,8)
                }.frame(maxWidth:400)
            }
            if kit == .original {
                gearPicker("Jersey",tr("Trøye","Jersey"))
                gearPicker("Bibs",tr("Bukse","Bibs"))
            }
            gearPicker("Gloves",tr("Hansker","Gloves"))
            gearPicker("Socks",tr("Sokker","Socks"))
            gearPicker("Shoes",tr("Sko","Shoes"))
            Text(account.isGuest ? tr("Utstyret gjelder bare denne gjesteøkten.","Guest equipment resets at sign-out.") :
                    tr("Utstyret lagres for denne profilen på Mac-en.","Equipment is saved for this Mac profile."))
                .font(.caption).foregroundStyle(.secondary)
        }.padding(20).background(RideStyle.card,in:RoundedRectangle(cornerRadius:16))
            .disabled(busy || loading)
            .onChange(of:preferences.equipment) { _ in savePreferences() }
    }

    private var online:some View {
        VStack(alignment:.leading,spacing:16) {
            together
            CommunityPanel(account:account,community:community,room:room,backup:$backup,
                           manual:manual,route:selected,model:controls.reportModel) { code in
                guard !busy, !loading, !room.attached, !room.loading else { return }
                room.invitation = code
                enterRoom(nil)
            }.disabled(busy || loading || room.loading)
        }
    }
    private var catalogLabel:String {
        guard let manifest = installation?.snapshot.manifest else { return "" }
        let heading = tr("Rutepakke","Catalog")
        return "Brostein \(BrosteinAbout.version) · \(heading) \(manifest.sequence) · \(manifest.source.prefix(7))"
    }

    private var storagePage:some View {
        VStack(alignment:.leading,spacing:16) {
            Text(tr("Kartlager","Map storage")).font(.title.bold())
            storageControls
            Text(verbatim:catalogLabel).font(.caption.monospaced()).foregroundStyle(.secondary)
        }.confirmationDialog(tr("Fjern alle lagrede ruter i landet fra offline?","Unpin every route in this country?"),
                             isPresented:$confirmCountry) {
            Button(role:.destructive,action:{ pinRoute(countryGroup:true) }) {
                Text(tr("Fjern fra offline","Unpin all"))
            }
        }
    }

    @ViewBuilder private var details:some View {
        switch tab {
        case .routes:
            if let route { header(route) }
            Button(tr("Søk etter rute   ⌘F","Find a route   ⌘F")) { searchFocus = true }
        case .equipment: garage
        case .online: online
        case .storage: storagePage
        case .ride: EmptyView()
        }
    }

    private var splitMenu:some View {
        HStack(alignment:.top,spacing:18) {
            list.frame(minWidth:335,idealWidth:390,maxWidth:480,maxHeight:.infinity)
                .disabled(busy || room.attached || room.loading || loading)
            ScrollView {
                VStack(alignment:.leading,spacing:16) { details }
                    .frame(maxWidth:.infinity,alignment:.leading)
            }.frame(maxWidth:.infinity)
        }.padding(18)
    }

    private var findShortcut:some View {
        Button("Find") {
            tab = .routes
            DispatchQueue.main.async { searchFocus = true }
        }.keyboardShortcut("f",modifiers:.command)
            .opacity(0).accessibilityHidden(true)
            .disabled(busy || room.attached || room.loading)
    }

    private var menu:some View {
        VStack(spacing:0) {
            navigation
            Divider()
            if tab == .ride {
                ScrollView { home }
            } else {
                splitMenu
            }
            Divider()
            activity.padding(.horizontal,22).padding(.vertical,12).background(RideStyle.card)
        }.background(RideBackground().opacity(0.42)).background(night)
            .background(findShortcut)
    }

    private func rideScreen(_ surface:NSView) -> some View {
        VStack(spacing:0) {
            HStack(spacing:0) {
                RideDisplay(surface:surface).frame(maxWidth:.infinity,maxHeight:.infinity)
                if showTools {
                    ScrollView { inRideTools.padding(8) }.frame(width:302)
                }
            }
            HStack {
                Button(tr("Start / pause","Start / pause")) { game.key("SpaceBar") }
                Button(tr("Kart","Map")) { game.key("Tab") }
                Button(tr("Lykt","Lamp")) { game.key("L") }
                Button(tr("Kamera","Camera")) { game.key("C") }
                Button("HUD") { game.key("H") }
                if manual {
                    Button("− W") { game.key("Down") }
                    Button("+ W") { game.key("Up") }
                }
                Spacer()
                if room.attached || !manual {
                    Button(showTools ? tr("Skjul kontrollene","Hide controls") : tr("Rulle og rom","Trainer and room")) {
                        showTools.toggle()
                        game.focusRide()
                    }.keyboardShortcut("t",modifiers:.command)
                }
                Button(tr("Avslutt tur","End ride")) { game.key("Escape") }
            }.padding(.horizontal,12).padding(.vertical,6)
        }.background(night)
    }

    private var manualStatus:String {
        if summarySaved { return tr("Manuell test · lagret lokalt","Manual test · saved locally") }
        if account.isGuest { return tr("Manuell gjestetest · ikke lagret","Guest test · not saved") }
        return tr("Manuell test · lagring mislyktes","Manual test · unable to save")
    }

    private func previousTrainer(_ log:ResultLog) -> ResultLog? {
        guard manualResult == nil, summarySaved, log.saved, log.assisted != true else { return nil }
        return diary?.read().first { previous in
            previous.id != log.id && previous.route == log.route && previous.started < log.started &&
            previous.saved && previous.assisted != true
        }
    }

    @ViewBuilder private func previousRide(_ log:ResultLog) -> some View {
        if summarySaved, let test = manualResult, let previous = diary?.previousTest(test) {
            Text(tr("Forrige manuelle test på ruten","Previous manual test on this route")).font(.headline)
            Text(previous.display.summary).monospacedDigit()
        } else if let previous = previousTrainer(log) {
            Text(tr("Forrige tur på ruten","Previous ride on this route")).font(.headline)
            Text(previous.summary).monospacedDigit()
        }
    }

    private func rideSummary(_ log:ResultLog) -> some View {
        VStack(alignment:.leading,spacing:18) {
            Text(log.route).font(.largeTitle.bold()).italic()
            if manualResult != nil {
                Text(manualStatus).foregroundStyle(summarySaved || account.isGuest ? mint : Color.orange)
                Text(tr("Ingen treningsrekorder, FIT eller synkronisering.","No training records, FIT or sync."))
                    .font(.caption).foregroundStyle(.secondary)
            } else {
                Text(summarySaved ? (log.saved ? tr("Rulleøkt · lagret på Mac","Trainer ride · saved on Mac") :
                    tr("Deløkt","Partial ride")) : tr("Gjestetur · ikke lagret","Guest ride · not saved")).foregroundStyle(mint)
            }
            HStack {
                metric(tr("Aktiv tid","Time"),String(format:"%02d:%02d:%02d",Int(log.seconds)/3600,Int(log.seconds/60)%60,Int(log.seconds)%60))
                metric(tr("Distanse","Distance"),String(format:"%.2f km",log.metres / 1000))
                metric(tr("Snitteffekt","Avg power"),"\(log.average) W")
                if let ascent = manualResult?.ascent { metric(tr("Stigning","Ascent"),"\(ascent) m") }
            }.padding(14).background(RideStyle.card,in:RoundedRectangle(cornerRadius:12))
            if log.assisted == true { Text(tr("Assistert distanse","Assisted distance")) }
            previousRide(log)
            HStack {
                if manualResult == nil, summarySaved, let file = diary?.url(log.id,"fit"), FileManager.default.fileExists(atPath:file.path) {
                    Button(tr("Vis FIT","Show FIT")) { NSWorkspace.shared.activateFileViewerSelecting([file]) }
                }
                Spacer()
                Button(tr("Tilbake til menyen","Back to menu")) { summary = nil }.keyboardShortcut(.defaultAction)
            }
        }.padding(24).frame(width:610).background(night)
    }
    @ViewBuilder private var manualEntries:some View {
        let entries = diary?.manualTests() ?? []
        Text(tr("Bare på denne Mac-en. Ingen treningsrekorder, FIT eller synkronisering.",
                "Only on this Mac. No training records, FIT or sync.")).font(.callout)
        if entries.isEmpty {
            Text(tr("Ingen manuelle tester ennå.","No manual tests yet.")).foregroundStyle(.secondary)
                .frame(maxWidth:.infinity,maxHeight:.infinity)
        } else {
            List(entries) { test in
                VStack(alignment:.leading,spacing:5) {
                    Text(test.title + "  ·  " + test.started.formatted(date:.abbreviated,time:.shortened)).bold()
                    Text(test.display.summary + "  ·  \(test.ascent) m").monospacedDigit()
                    if test.group { Text(tr("Fellestur","Group ride")).font(.caption) }
                }.padding(.vertical,6)
            }
        }
    }
#endif
    @ViewBuilder private var trainerEntries:some View {
        Text(tr("Bluetooth-økter på denne Mac-en · snittwatt er beregnet fra målinger under turen.",
                "Bluetooth rides on this Mac · average power from ride samples."))
        List(diary?.read() ?? []) { log in
            VStack(alignment:.leading,spacing:5) {
                Text(log.route+"  ·  "+log.started.formatted(date:.abbreviated,time:.shortened)).bold()
                HStack {
                    Text(log.summary + (log.saved ? "" : "  ·  deløkt")).monospacedDigit()
                    Spacer()
                    if let file = diary?.url(log.id,"fit"), FileManager.default.fileExists(atPath:file.path) {
                        Button(tr("Vis FIT","Show FIT")) { NSWorkspace.shared.activateFileViewerSelecting([file]) }
                    }
                }
            }.padding(.vertical,6)
        }
    }

    var body: some View {
        Group {
#if BROSTEIN_PACKAGED
            menu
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
                .overlay { if let surface = game.display { rideScreen(surface) } }
                .sheet(item:$summary) { log in rideSummary(log) }
#else
            HStack(spacing:16) {
                list.frame(width:335)
                VStack(spacing:12) {
                    ScrollView {
                        VStack(alignment:.leading,spacing:16) {
                            if let route { header(route) }
                            devices
                        }.frame(maxWidth:.infinity,alignment:.leading)
                    }
                    activity
                }
            }.padding(16).background(night)
#endif
        }
        .onAppear { trainer.setProfile(account.profileID); restorePreferences(); prepare() }
        .onChange(of:account.profileID) { id in
            trainer.setProfile(id)
            preferences = RoutePreferences()
            restorePreferences()
        }
#if BROSTEIN_PACKAGED
        .onChange(of:account.profileID, initial:true) { _, id in kit = RideKit.load(id) }
#endif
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
            VStack(spacing:0) {
                Picker(tr("Type","Type"),selection:$manualDiary) {
                    Text(tr("Rulleøkter","Trainer rides")).tag(false)
                    Text(tr("Manuelle tester","Manual tests")).tag(true)
                }.pickerStyle(.segmented).labelsHidden().padding([.top,.horizontal])
                if manualDiary {
                    VStack(alignment:.leading,spacing:14) {
                        HStack {
                            Text(tr("Manuelle tester","Manual tests")).font(.title.bold())
                            Spacer()
                            Button(tr("Lukk","Close")) { showDiary = false }.keyboardShortcut(.cancelAction)
                        }
                        manualEntries
                    }.padding(22).frame(width:720,height:510)
                } else if let diary {
                    TrainingDiary(account:account,diary:diary)
                }
            }
#else
            VStack(alignment:.leading,spacing:18) {
                HStack {
                    Text(tr("Treningsdagbok","Ride diary")).font(.title.bold())
                    Spacer()
                    Button(tr("Lukk","Close")) { showDiary = false }.keyboardShortcut(.cancelAction)
                }
                trainerEntries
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
                Text("0.5.2.0 · macos · " + preview.route + " · " + preview.trainer).monospaced()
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
        Bundle.main.object(forInfoDictionaryKey:"CFBundleShortVersionString") as? String ?? "0.5.2"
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

private struct RideCommands: Commands {
    @ObservedObject var game: PackagedGame
    private var surface: RideSurface? { game.display as? RideSurface }
    private func action(_ title:String, _ key:String) -> some View {
        Button(title) { surface?.press(key) }.disabled(surface == nil)
    }
    var body: some Commands {
        CommandMenu("Tur") {
            action("Start / pause / fortsett    ·    Mellomrom", "SpaceBar")
            action("Pausemeny    ·    Esc", "Escape")
            Button("Øk watt eller gir    ·    ↑") { surface?.adjustPower(1) }.disabled(surface == nil)
            Button("Senk watt eller gir    ·    ↓") { surface?.adjustPower(-1) }.disabled(surface == nil)
            Divider()
            action("Vis / skjul kart    ·    Tab", "Tab")
            action("Oversiktskart / minikart    ·    ⇧Tab", "Shift+Tab")
            action("Sykkellykt av / på    ·    L", "L")
            action("Bytt kamera    ·    C", "C")
            action("Vis / skjul HUD    ·    H", "H")
            Menu("På støttede Oslo-ruter") {
                action("Automatiske dronebilder    ·    N", "N")
                action("Vis statistikk    ·    K", "K")
                action("Drikk    ·    I", "I")
                action("Juster brillene    ·    O", "O")
                action("Høydepunkter på solotur    ·    Y", "Y")
                action("Utsikt ved utsiktspunkt    ·    U", "U")
            }
            action("Bytt treningsvisning    ·    F3", "F3")
            action("Rullehjelp der tilgjengelig    ·    F4", "F4")
            Divider()
            action("All spilllyd av / på    ·    M", "M")
            action("Musikk av / på    ·    F8", "F8").keyboardShortcut("m", modifiers: .option)
        }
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
#if BROSTEIN_UPDATES
    @StateObject private var updates = BrosteinUpdates.shared
    @AppStorage("brostein.english") private var english = false
#endif
#if BROSTEIN_PACKAGED
    @NSApplicationDelegateAdaptor(PackagedGame.self) var game
    private let title = "Brostein"
#else
    private let title = "Brostein"
#endif
    var body: some Scene {
        Window(title,id:"ride") {
            Group {
                if account.isLoggedIn { SetupView(account:account) }
                else { LoginView(account:account) }
            }.frame(minWidth:910,idealWidth:1180,minHeight:590,idealHeight:760)
            .preferredColorScheme(.dark)
#if BROSTEIN_UPDATES
            .onAppear { updates.start() }
            .safeAreaInset(edge: .bottom) {
                if updates.ready && !updates.riding {
                    Button(english ? "Restart and update" : "Start på nytt og oppdater") {
                        updates.check()
                    }.padding(8)
                }
            }
#endif
#if BROSTEIN_PACKAGED
            .environmentObject(game)
#endif
        }.windowResizability(.contentMinSize)
#if BROSTEIN_PACKAGED
        .commands {
            CreditCommands()
            RideCommands(game: game)
#if BROSTEIN_UPDATES
            UpdateCommands(updates: updates)
#endif
        }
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
