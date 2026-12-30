import SwiftUI
import AppKit

private extension Route {
    var distance: String {
        if distance_m < 1000 { return "\(distance_m) m" }
        return String(format: "%.2f km", Double(distance_m) / 1000).replacingOccurrences(of: ".", with: ",")
    }
    func photo(_ index: Int, _ live: LiveSnapshot? = nil) -> NSImage? {
        if let url = live?.object("RoutePhotos/\(id)-\(index).jpg"), let bytes = try? Data(contentsOf: url) {
            return NSImage(data: bytes)
        }
        return Bundle.main.url(forResource: "\(id)-\(index)", withExtension: "jpg").flatMap { NSImage(contentsOf: $0) }
    }
    func diagram(_ live: LiveSnapshot? = nil) -> NSImage? {
        if let url = live?.object("Profiles/\(id).svg"), let bytes = try? Data(contentsOf: url) {
            return NSImage(data: bytes)
        }
        return Bundle.main.url(forResource: id, withExtension: "svg").flatMap { NSImage(contentsOf: $0) }
    }
}

private struct Catalog: Decodable {
    let schema: Int
    let routes: [Route]
    static func load() throws -> [Route] {
        guard let url = Bundle.main.url(forResource: "katalog", withExtension: "json") else {
            throw CocoaError(.fileNoSuchFile)
        }
        let cat = try JSONDecoder().decode(Self.self, from: Data(contentsOf: url))
        let list = cat.routes.filter { $0.platform == "windows" }
        guard cat.schema == 1, !list.isEmpty, Set(list.map(\.id)).count == list.count,
              list.allSatisfy({ $0.distance_m > 0 && $0.ascent_m >= 0 &&
                  $0.id.range(of: "^[a-z0-9-]+$", options: .regularExpression) != nil })
        else { throw CocoaError(.fileReadCorruptFile) }
        return list
    }
}

private let accent = Color(red: 0.31, green: 0.90, blue: 0.73)

private struct Launcher: View {
    @AppStorage("projectFolder") private var project = ""
    @AppStorage("engineFolder") private var engine = ""
    @AppStorage("lastRoute") private var selected = "tryvann"
    @AppStorage("manualPower") private var watts = "251"
    @AppStorage("syncRoutes") private var cloud = true
    @State private var live: LiveSnapshot?
    @State private var syncText = ""
    @State private var syncing = false
    @State private var photo = 1
    @State private var routes: [Route] = []
    @State private var unavailable: [String: String] = [:]
    @State private var busy = false
    @State private var message = ""
    @State private var query = ""

    private var runtime: RideRuntime {
        RideRuntime(project: URL(fileURLWithPath: project, isDirectory: true),
                    engine: URL(fileURLWithPath: engine, isDirectory: true))
    }
    private var power: Int? {
        guard let w = Int(watts), (0...1800).contains(w) else { return nil }
        return w
    }
    private var filtered: [Route] {
        routes.filter { query.isEmpty || "\($0.title) \($0.region) \($0.country)".localizedStandardContains(query) }
    }
    private func display(_ list: [Route], _ snapshot: LiveSnapshot?) {
        live = snapshot
        routes = list
        if !list.contains(where: { $0.id == selected }) { selected = list[0].id }
        unavailable = [:]
        if !project.isEmpty {
            let runner = runtime
            for route in list { unavailable[route.id] = runner.unavailable(route.id, live: snapshot) }
        }
    }
    private func refresh() {
        guard !busy && !syncing else { return }
        message = ""
        if engine.isEmpty { engine = RideRuntime.findEngine()?.path ?? "" }
        guard let local = try? Catalog.load() else {
            message = "Kan ikke lese rutekatalogen. Bygg launcheren på nytt."
            return
        }
        display(local, nil)
        syncText = "Lokale ruter"
        guard cloud else { return }
        let source: URL? = project.isEmpty ? nil : runtime.project
        syncing = true
        syncText = "Sjekker GitHub og henter rutedata …"
        DispatchQueue.global(qos: .userInitiated).async {
            do {
                let updated = try LiveStore(ids: Set(local.map(\.id))).sync(project: source)
                DispatchQueue.main.async {
                    display(updated.manifest.routes, updated)
                    let state = updated.offline ? "Siste lagrede" : "Oppdatert"
                    syncText = "\(state) · \(updated.manifest.source.prefix(7))"
                    syncing = false
                }
            } catch {
                let reason = error.localizedDescription
                DispatchQueue.main.async {
                    syncText = "Lokale ruter · " + reason
                    syncing = false
                }
            }
        }
    }
    private func choose(_ isEngine: Bool) {
        let panel = NSOpenPanel()
        panel.canChooseDirectories = true
        panel.canChooseFiles = false
        panel.allowsMultipleSelection = false
        panel.prompt = "Velg mappe"
        panel.message = isEngine ? "Velg UE_5.9-mappen som inneholder Engine." :
            "Velg DRIV-Mac med DrivOslo.uproject. Velg bare prosjekter du stoler på. Start bygger og kjører prosjektet."
        guard panel.runModal() == .OK, let url = panel.url else { return }
        if isEngine { engine = url.path } else { project = url.path }
        refresh()
    }
    private func problem(_ r: Route) -> String? {
        if project.isEmpty { return "Velg DRIV-Mac-mappen din før første tur." }
        if let text = unavailable[r.id] { return text }
        if engine.isEmpty { return "Velg mappen med Unreal Engine 5.9." }
        if power == nil { return "Velg et heltall fra 0 til 1800 watt." }
        return nil
    }
    private func launch(_ r: Route) {
        guard !busy, problem(r) == nil, let w = power else { return }
        let runner = runtime
        let snapshot = live
        busy = true
        message = "Klargjør \(r.title) …"
        DispatchQueue.global(qos: .userInitiated).async {
            do {
                let report: (String) -> Void = { text in DispatchQueue.main.async { message = text } }
                if let snapshot = snapshot {
                    report("Klargjør en separat spillkopi …")
                    try snapshot.withProject(runner.project) { copy in
                        try RideRuntime(project: copy, engine: runner.engine).launch(r.id, watts: w, status: report)
                    }
                } else {
                    try runner.launch(r.id, watts: w, status: report)
                }
            } catch {
                let detail = error.localizedDescription
                DispatchQueue.main.async {
                    message = snapshot == nil ? detail : detail + " Slå av GitHub-synk for å prøve lokale filer."
                }
            }
            DispatchQueue.main.async { busy = false }
        }
    }

    private var sidebar: some View {
        VStack(alignment: .leading, spacing: 12) {
            Text("DRIV").font(.system(size: 30, weight: .black, design: .rounded).italic()).tracking(2)
                .foregroundStyle(accent)
            TextField("Søk etter rute eller sted", text: $query)
                .textFieldStyle(.roundedBorder)
            if !project.isEmpty {
                Text("\(routes.count - unavailable.count) av \(routes.count) tilgjengelige ruter").font(.caption).foregroundStyle(.secondary)
            }
            ScrollView {
                LazyVStack(spacing: 4) {
                    ForEach(filtered) { r in
                        Button {
                            selected = r.id
                            photo = 1
                            message = ""
                        } label: {
                            HStack {
                                VStack(alignment: .leading, spacing: 4) {
                                    Text(r.title).font(.headline).lineLimit(2)
                                    Text("\(r.region)  ·  \(r.distance)  ·  \(r.ascent_m) hm")
                                        .font(.caption).foregroundStyle(.secondary)
                                }
                                Spacer()
                                if unavailable[r.id] != nil {
                                    Image(systemName: "externaldrive.badge.xmark").foregroundColor(.orange)
                                        .help("Mangler i dette prosjektet")
                                }
                            }
                            .padding(10).contentShape(Rectangle())
                            .background(selected == r.id ? accent.opacity(0.16) : Color.clear,
                                        in: RoundedRectangle(cornerRadius: 8))
                        }.buttonStyle(.plain)
                    }
                    if filtered.isEmpty { Text("Ingen treff").foregroundStyle(.secondary).padding() }
                }
            }
            Divider()
            Toggle("Hent ruter fra GitHub", isOn: $cloud)
                .toggleStyle(.switch).controlSize(.small).disabled(syncing)
                .onChange(of: cloud) { _ in refresh() }
            HStack {
                if syncing { ProgressView().controlSize(.small) }
                Text(syncText).font(.caption).foregroundStyle(.secondary).lineLimit(3).help(syncText)
            }
            HStack {
                Button(project.isEmpty ? "Velg DRIV-Mac" : "Prosjekt …") { choose(false) }.help(project)
                Button("UE 5.9 …") { choose(true) }.help(engine)
                Spacer()
                Button { refresh() } label: { Image(systemName: "arrow.clockwise") }.help("Sjekk filene igjen")
            }.disabled(syncing)
        }
        .padding(18).frame(width: 284).background(Color.white.opacity(0.045))
    }

    private func content(_ r: Route) -> some View {
        VStack(alignment: .leading, spacing: 14) {
            HStack {
                Text("\(r.country)   /   \(r.region)".uppercased()).tracking(1.7).foregroundStyle(accent)
                Spacer()
                Text("MAC   ·   MANUELL WATT").foregroundStyle(.secondary)
            }.font(.caption.bold())
            if let image = r.photo(photo, live) {
                Button { photo = photo == 1 ? 2 : 1 } label: {
                    Image(nsImage: image).resizable().scaledToFill().frame(maxWidth: .infinity)
                        .frame(height: 210).clipped().overlay(alignment: .bottomTrailing) {
                            Text("\(photo) / 2").font(.caption.bold()).padding(8)
                                .background(.black.opacity(0.7), in: Capsule()).padding(10)
                        }.clipShape(RoundedRectangle(cornerRadius: 14))
                }.buttonStyle(.plain).help("Bytt bilde")
            }
            HStack {
                Text(r.title).font(.system(size: 26, weight: .bold)).lineLimit(1).minimumScaleFactor(0.65)
                Spacer()
                Text("\(r.distance)   ·   \(r.ascent_m) hm").font(.headline).monospacedDigit()
            }
            Text(r.description).lineLimit(3).foregroundStyle(.secondary).frame(maxWidth: .infinity, alignment: .leading)
            if let image = r.diagram(live) {
                Image(nsImage: image).resizable().scaledToFit().frame(maxHeight: 178)
                    .accessibilityLabel("Trasé og høydeprofil")
            }
            Spacer(minLength: 0)
            HStack(spacing: 10) {
                if busy { ProgressView().controlSize(.small) }
                Text(message.isEmpty ? (problem(r) ?? "Klar for en gjestetur i Unreal.") : message)
                    .font(.callout).foregroundStyle(.secondary).lineLimit(3).textSelection(.enabled)
            }
            HStack(spacing: 8) {
                TextField("Watt", text: $watts).frame(width: 66).multilineTextAlignment(.trailing)
                    .font(.title2.monospacedDigit()).textFieldStyle(.roundedBorder)
                Text("W").bold()
                Stepper("Juster watt", onIncrement: { watts = String(min((power ?? 0) + 5, 1800)) },
                        onDecrement: { watts = String(max((power ?? 0) - 5, 0)) }).labelsHidden()
                Spacer()
                Button {
                    if project.isEmpty { choose(false) }
                    else if engine.isEmpty { choose(true) }
                    else { launch(r) }
                } label: {
                    Text(project.isEmpty ? "Velg DRIV-Mac" : engine.isEmpty ? "Velg Unreal" : busy ? "Tur aktiv" : "Start tur")
                        .font(.headline).foregroundColor(.black).padding(.horizontal, 32).padding(.vertical, 12)
                        .background(accent, in: Capsule())
                }
                .buttonStyle(.plain).keyboardShortcut(.defaultAction)
                .disabled(syncing || (!project.isEmpty && !engine.isEmpty && problem(r) != nil))
                .opacity(!project.isEmpty && !engine.isEmpty && problem(r) != nil ? 0.45 : 1)
            }
        }.padding(24).frame(maxWidth: .infinity, maxHeight: .infinity, alignment: .topLeading)
    }

    var body: some View {
        HStack(spacing: 0) {
            sidebar
            if let route = routes.first(where: { $0.id == selected }) {
                content(route)
            } else {
                Text(message).padding().frame(maxWidth: .infinity)
            }
        }
        .disabled(busy).frame(minWidth: 930, idealWidth: 980, minHeight: 710, idealHeight: 750)
        .background(Color(red: 0.05, green: 0.09, blue: 0.14))
        .preferredColorScheme(.dark).onAppear { refresh() }
    }
}

private struct DRIVApp: App {
    var body: some Scene {
        Window("DRIV", id: "launcher") { Launcher() }
            .windowResizability(.contentMinSize)
    }
}

@main
enum Entry {
    @MainActor static func main() throws {
        if CommandLine.arguments.contains("--check-bundle") {
            let routes = try Catalog.load()
            for r in routes {
                guard r.photo(1) != nil, r.photo(2) != nil, r.diagram() != nil else {
                    print("Mangler bilde eller profil for \(r.id)")
                    throw CocoaError(.fileReadCorruptFile)
                }
            }
            print("OK · \(routes.count) ruter i DRIV for Mac")
            return
        }
        if CommandLine.arguments.contains("--check-live") {
            let ids = Set(try Catalog.load().map(\.id))
            let tmp = FileManager.default.temporaryDirectory.appendingPathComponent("DRIV-smoke-" + UUID().uuidString)
            defer { try? FileManager.default.removeItem(at: tmp) }
            let result = try LiveStore(ids: ids, root: tmp).sync(project: nil, smoke: true)
            for r in result.manifest.routes {
                guard r.photo(1, result) != nil, r.photo(2, result) != nil, r.diagram(result) != nil else {
                    throw CocoaError(.fileReadCorruptFile)
                }
            }
            print("PASS live · \(result.manifest.sequence) · \(result.assets.count) filer")
            return
        }
        DRIVApp.main()
    }
}
