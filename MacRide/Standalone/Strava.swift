import SwiftUI
import Security
import Network

// Personal Mac client. No shared API secrets, no cookies and no tokens in the diary.
private enum LinkFailure:Error { case denied, store, offline, rejected, unknown }
private struct StravaAccess:Codable {
    let client:String, secret:String
    let binding:UUID
    var tokens:Tokens
    struct Tokens:Codable {
        let access_token:String, refresh_token:String, expires_at:Double
    }
    static func query(_ owner:UUID) -> [String:Any] {
        [kSecClass as String:kSecClassGenericPassword,
         kSecAttrService as String:"no.driv.mac.brostein.strava.private.v1",
         kSecAttrAccount as String:owner.uuidString,
         kSecAttrSynchronizable as String:false]
    }
    static func load(_ owner:UUID) throws -> Self? {
        var q = query(owner)
        q[kSecReturnData as String] = true
        q[kSecMatchLimit as String] = kSecMatchLimitOne
        var value:CFTypeRef?
        let code = SecItemCopyMatching(q as CFDictionary,&value)
        if code == errSecItemNotFound { return nil }
        guard code == errSecSuccess, let bytes = value as? Data else { throw LinkFailure.store }
        return try JSONDecoder().decode(Self.self,from:bytes)
    }
    func save(_ owner:UUID) throws {
        var q = Self.query(owner)
        let data = try JSONEncoder().encode(self)
        let result = SecItemUpdate(q as CFDictionary,[kSecValueData as String:data] as CFDictionary)
        if result == errSecSuccess { return }
        guard result == errSecItemNotFound else { throw LinkFailure.store }
        q[kSecValueData as String] = data
        q[kSecAttrLabel as String] = "Brostein · Strava"
        guard SecItemAdd(q as CFDictionary,nil) == errSecSuccess else { throw LinkFailure.store }
    }
    static func remove(_ owner:UUID) throws {
        let result = SecItemDelete(query(owner) as CFDictionary)
        guard result == errSecSuccess || result == errSecItemNotFound else { throw LinkFailure.store }
    }
}

struct StravaReceipt:Codable, Equatable {
    enum State:String,Codable { case sending, processing, complete, check, rejected }
    let state:State
    var number:Int64?
    static func parse(_ bytes:Data, expected:Int64? = nil) throws -> Self {
        struct Response:Decodable { let id:Int64, activity_id:Int64?, error:String? }
        let reply = try JSONDecoder().decode(Response.self,from:bytes)
        guard reply.id > 0, expected == nil || expected == reply.id else { throw LinkFailure.unknown }
        if let error = reply.error, !error.isEmpty { return Self(state:.rejected) }
        if let id = reply.activity_id, id > 0 { return Self(state:.complete,number:id) }
        return Self(state:.processing,number:reply.id)
    }
    static func load(_ file:URL) -> Self? {
        guard FileManager.default.fileExists(atPath:file.path) else { return nil }
        return (try? JSONDecoder().decode(Self.self,from:Data(contentsOf:file))) ?? Self(state:.check)
    }
    func save(_ file:URL) throws {
        try JSONEncoder().encode(self).write(to:file,options:state == .sending ? .withoutOverwriting : .atomic)
    }
}

enum StravaWire {
    static func code(_ request:String, state:String, port:UInt16) -> String? {
        let lines = request.components(separatedBy:"\r\n")
        let parts = lines.first?.split(separator:" ") ?? []
        guard parts.count == 3, parts[0] == "GET", parts[1].hasPrefix("/strava?"),
              lines.contains(where:{$0.lowercased() == "host: 127.0.0.1:\(port)"}),
              let items = URLComponents(string:String(parts[1]))?.queryItems else { return nil }
        func one(_ name:String) -> String? {
            let found = items.filter { $0.name == name }
            return found.count == 1 ? found[0].value : nil
        }
        guard one("state") == state else { return nil }
        guard one("scope")?.split(separator:",").contains("activity:write") == true,
              !items.contains(where:{$0.name == "error"}), let code = one("code"), !code.isEmpty else { return "" }
        return code
    }

    static func eligible(_ log:ResultLog, binding:UUID) -> Bool {
        log.saved && log.seconds >= 1 && log.metres > 0 && log.stravaBinding == binding
    }
    static func upload(_ log:ResultLog, fit:Data, visibility:String) throws -> URLRequest {
        guard fit.count > 14, fit.count <= 25_000_000, fit[8..<12] == Data(".FIT".utf8),
              ["default","only_me","followers_only"].contains(visibility) else { throw LinkFailure.rejected }
        let boundary = "Brostein-" + UUID().uuidString
        var body = Data()
        func line(_ value:String) { body.append(Data((value+"\r\n").utf8)) }
        func field(_ key:String,_ value:String) {
            line("--"+boundary)
            line("Content-Disposition: form-data; name=\"\(key)\"")
            line("")
            line(value)
        }
        field("data_type","fit")
        field("trainer","1")
        field("external_id",log.id.uuidString.lowercased())
        field("name","Brostein – "+String(log.route.prefix(100)).replacingOccurrences(of:"\n",with:" ").replacingOccurrences(of:"\r",with:" "))
        if visibility != "default" { field("visibility",visibility) }
        line("--"+boundary)
        line("Content-Disposition: form-data; name=\"file\"; filename=\"\(log.id.uuidString).fit\"")
        line("Content-Type: application/octet-stream")
        line("")
        body.append(fit)
        line("")
        line("--"+boundary+"--")
        var req = URLRequest(url:URL(string:"https://www.strava.com/api/v3/uploads")!)
        req.httpMethod = "POST"
        req.httpBody = body
        req.setValue("multipart/form-data; boundary="+boundary,forHTTPHeaderField:"Content-Type")
        return req
    }

    static func send(_ request:URLRequest) async throws -> Data {
        let cfg = URLSessionConfiguration.ephemeral
        cfg.urlCache = nil
        cfg.httpShouldSetCookies = false
        cfg.timeoutIntervalForResource = 75
        let session = URLSession(configuration:cfg,delegate:RideNoRedirect(),delegateQueue:nil)
        defer { session.invalidateAndCancel() }
        let (data,raw) = try await session.data(for:request)
        guard let response = raw as? HTTPURLResponse, data.count <= 512000 else { throw LinkFailure.unknown }
        switch response.statusCode {
        case 200..<300: return data
        case 401,403: throw LinkFailure.denied
        case 429: throw LinkFailure.offline
        case 400,409,413,422: throw LinkFailure.rejected
        default: throw LinkFailure.unknown
        }
    }
    fileprivate static func exchange(client:String,secret:String,code:String? = nil,refresh:String? = nil) async throws -> StravaAccess.Tokens {
        var req = URLRequest(url:URL(string:"https://www.strava.com/api/v3/oauth/token")!)
        req.httpMethod = "POST"
        var fields = ["client_id":client,"client_secret":secret]
        if let code { fields["grant_type"]="authorization_code"; fields["code"]=code }
        else { fields["grant_type"]="refresh_token"; fields["refresh_token"]=refresh }
        req.setValue("application/x-www-form-urlencoded",forHTTPHeaderField:"Content-Type")
        req.httpBody = Data(fields.map { key,value in
            key+"="+(value.addingPercentEncoding(withAllowedCharacters:.alphanumerics) ?? "")
        }.joined(separator:"&").utf8)
        let bytes = try await send(req)
        let token = try JSONDecoder().decode(StravaAccess.Tokens.self,from:bytes)
        guard !token.access_token.isEmpty, !token.refresh_token.isEmpty,
              token.expires_at > Date().timeIntervalSince1970 else { throw LinkFailure.denied }
        return token
    }
}

// Bind to loopback only. A fresh random state and port are used for each authorization.
@MainActor final class StravaLink:ObservableObject {
    @Published private(set) var enabled = false
    @Published private(set) var busy = false
    @Published private(set) var status = ""
    @Published private(set) var visibility = "default"
    @Published private(set) var binding:UUID?
    private var owner:UUID?
    private var listener:NWListener?
    private var attempt = UUID()
    private var job:Task<Void,Never>?
    private var retry:Task<Void,Never>?
    private var rerun = false
    private var defaultsKey:String { "strava."+(owner?.uuidString ?? "") }

    func activate(_ profile:String) {
        stop()
        guard let id = UUID(uuidString:profile) else { return }
        owner = id
        visibility = UserDefaults.standard.string(forKey:defaultsKey+".visibility") ?? "default"
        do {
            binding = try StravaAccess.load(id)?.binding
            enabled = binding != nil && UserDefaults.standard.bool(forKey:defaultsKey)
            resume()
        } catch { status = "Strava · Kunne ikke åpne nøkkelringen." }
    }
    func stop() {
        listener?.cancel()
        listener = nil
        job?.cancel()
        retry?.cancel()
        attempt = UUID()
        owner = nil
        binding = nil
        busy = false
        enabled = false
        rerun = false
        status = ""
    }
    func setVisibility(_ value:String) {
        visibility = value
        UserDefaults.standard.set(value,forKey:defaultsKey+".visibility")
    }
    func setEnabled(_ value:Bool) {
        guard binding != nil, !busy else { return }
        enabled = value
        UserDefaults.standard.set(value,forKey:defaultsKey)
        if value { resume() }
        else { retry?.cancel(); status = "Strava · Automatisk opplasting er av." }
    }
    func forget() {
        guard let owner, !busy else { return }
        do {
            try StravaAccess.remove(owner)
            setEnabled(false)
            binding = nil
            status = "Strava · Tilgangen er fjernet fra denne Mac-en."
        } catch { status = "Strava · Kunne ikke fjerne tilgangen fra nøkkelringen." }
    }
    func cancelLogin() {
        guard let listener else { return }
        listener.cancel()
        self.listener = nil
        attempt = UUID()
        busy = false
        status = "Strava · Autorisasjon avbrutt."
    }
    var waiting:Bool { listener != nil }

    func connect(client:String,secret:String) {
        guard owner != nil, !busy, binding == nil, Int(client) != nil, !secret.isEmpty else {return}
        let params = NWParameters.tcp
        params.requiredLocalEndpoint = .hostPort(host:"127.0.0.1",port:.any)
        guard let server = try? NWListener(using:params) else { status = "Kunne ikke åpne lokalt svarmottak."; return }
        listener = server
        busy = true
        status = "Godkjenn opplasting i Strava i nettleseren."
        attempt = UUID()
        let state = attempt
        server.stateUpdateHandler = { [weak self] phase in
            Task { @MainActor in
                guard let self, self.attempt == state, let server = self.listener else {return}
                switch phase {
                case .ready:
                    guard let port = server.port?.rawValue else { self.cancelLogin(); return }
                    var page = URLComponents(string:"https://www.strava.com/oauth/authorize")!
                    page.queryItems = [
                        .init(name:"client_id",value:client),.init(name:"response_type",value:"code"),
                        .init(name:"redirect_uri",value:"http://127.0.0.1:\(port)/strava"),
                        .init(name:"scope",value:"activity:write"),.init(name:"approval_prompt",value:"force"),
                        .init(name:"state",value:state.uuidString)]
                    if let url = page.url, NSWorkspace.shared.open(url) { return }
                    self.cancelLogin()
                case .failed: self.cancelLogin()
                default: break
                }
            }
        }
        server.newConnectionHandler = { [weak self] connection in
            Task { @MainActor in
                guard let self, self.attempt == state, self.listener != nil else {connection.cancel();return}
                connection.start(queue:.main)
                DispatchQueue.main.asyncAfter(deadline:.now()+6) {connection.cancel()}
                self.receive(connection,Data(),state,client,secret)
            }
        }
        server.start(queue:.main)
        DispatchQueue.main.asyncAfter(deadline:.now()+180) { [weak self] in
            if self?.attempt == state { self?.cancelLogin() }
        }
    }
    private func receive(_ socket:NWConnection,_ previous:Data,_ state:UUID,_ client:String,_ secret:String) {
        socket.receive(minimumIncompleteLength:1,maximumLength:8192) { [weak self] part,_,ended,error in
            Task { @MainActor in
                guard let self, self.attempt == state, let owner = self.owner,
                      let port = self.listener?.port?.rawValue, let part, error == nil,
                      previous.count + part.count <= 16384 else {socket.cancel();return}
                let bytes = previous + part
                guard let request = String(data:bytes,encoding:.utf8), request.contains("\r\n\r\n") else {
                    if !ended {self.receive(socket,bytes,state,client,secret)} else {socket.cancel()}
                    return
                }
                guard let code = StravaWire.code(request,state:state.uuidString,port:port) else {socket.cancel();return}
                self.listener?.cancel()
                self.listener = nil
                let message = "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\nCache-Control: no-store\r\nReferrer-Policy: no-referrer\r\nConnection: close\r\n\r\nGå tilbake til Brostein for å se tilkoblingsstatus. Du kan lukke fanen."
                socket.send(content:Data(message.utf8),completion:.contentProcessed { _ in socket.cancel() })
                NSApp.activate(ignoringOtherApps:true)
                defer { if self.attempt == state { self.busy = false } }
                guard !code.isEmpty else {self.status = "Strava · Mangler tillatelse til å laste opp.";return}
                do {
                    let tokens = try await StravaWire.exchange(client:client,secret:secret,code:code)
                    guard self.attempt == state else { return }
                    let id = UUID()
                    try StravaAccess(client:client,secret:secret,binding:id,tokens:tokens).save(owner)
                    self.binding = id
                    self.enabled = true
                    UserDefaults.standard.set(true,forKey:self.defaultsKey)
                    self.status = "Strava er koblet til. Nye turer lastes opp automatisk."
                } catch {
                    if self.attempt == state { self.status = "Kunne ikke koble til. Sjekk klient-ID, hemmelighet og nøkkelring." }
                }
            }
        }
    }

    func resume() {
        guard enabled, let owner, let binding, let diary = RideDiary(owner.uuidString) else {return}
        if busy { rerun = true;return }
        let pending = diary.read().filter { log in
            guard StravaWire.eligible(log,binding:binding) else { return false }
            let receipt = StravaReceipt.load(diary.url(log.id,"strava"))
            return receipt == nil || receipt?.state == .processing
        }
        guard !pending.isEmpty else { return }
        busy = true
        retry?.cancel()
        status = "Strava · Kontrollerer opplastingskø …"
        let state = attempt
        job = Task {
            defer {
                if state == attempt {
                    busy = false
                    if rerun {rerun = false;resume()}
                }
            }
            do {
                guard var access = try StravaAccess.load(owner), access.binding == binding else {throw LinkFailure.store}
                for log in pending.reversed() {
                    try Task.checkCancellation()
                    if access.tokens.expires_at <= Date().timeIntervalSince1970+120 {
                        access.tokens = try await StravaWire.exchange(client:access.client,secret:access.secret,
                                                                      refresh:access.tokens.refresh_token)
                        guard state == attempt else { return }
                        try access.save(owner)
                    }
                    try await transfer(log,diary:diary,bearer:access.tokens.access_token,state:state)
                }
            } catch {
                guard state == attempt else { return }
                switch error {
                case LinkFailure.denied, LinkFailure.store:
                    status = "Strava · Kontroller tilgangen. FIT er lagret lokalt."
                case LinkFailure.unknown:
                    status = "Strava · Uklart om turen kom frem. Sjekk Strava før manuell opplasting."
                case LinkFailure.rejected:
                    status = "Strava avviste opplastingen. Se etter en eksisterende tur."
                default:
                    status = "Strava · Venter på nytt forsøk. FIT er lagret lokalt."
                    scheduleRetry(state)
                }
            }
        }
    }

    private func scheduleRetry(_ state:UUID) {
        retry = Task { [weak self] in
            try? await Task.sleep(for:.seconds(120))
            if !Task.isCancelled, self?.attempt == state { self?.resume() }
        }
    }

    private func transfer(_ log:ResultLog,diary:RideDiary,bearer:String,state:UUID) async throws {
        let file = diary.url(log.id,"strava")
        var receipt = StravaReceipt.load(file)
        if receipt == nil {
            let fit = try Data(contentsOf:diary.url(log.id,"fit"))
            var req = try StravaWire.upload(log,fit:fit,visibility:log.stravaVisibility ?? "only_me")
            req.setValue("Bearer "+bearer,forHTTPHeaderField:"Authorization")
            status = "Sender FIT til Strava …"
            try StravaReceipt(state:.sending).save(file)
            do {
                receipt = try StravaReceipt.parse(await StravaWire.send(req))
                try receipt?.save(file)
            } catch {
                // Only retry a POST when we know the server never accepted it.
                switch error {
                case LinkFailure.offline, LinkFailure.denied,
                     URLError.notConnectedToInternet, URLError.cannotFindHost, URLError.cannotConnectToHost:
                    try FileManager.default.removeItem(at:file)
                    throw error
                case LinkFailure.rejected:
                    try StravaReceipt(state:.rejected).save(file)
                    throw error
                default:
                    try StravaReceipt(state:.check).save(file)
                    throw LinkFailure.unknown
                }
            }
        }
        for poll in 0...12 {
            guard state == attempt else {return}
            guard let current = receipt else {throw LinkFailure.unknown}
            if current.state == .complete { status = "Turen er lastet opp til Strava.";return }
            if current.state == .rejected {throw LinkFailure.rejected}
            guard current.state == .processing,let id = current.number,id>0 else {throw LinkFailure.unknown}
            if poll == 12 { break }
            status = "Strava behandler turen …"
            try await Task.sleep(for:.seconds(3))
            var req = URLRequest(url:URL(string:"https://www.strava.com/api/v3/uploads/\(id)")!)
            req.setValue("Bearer "+bearer,forHTTPHeaderField:"Authorization")
            receipt = try StravaReceipt.parse(await StravaWire.send(req),expected:id)
            try receipt?.save(file)
        }
        throw LinkFailure.offline
    }
}

struct StravaSettings:View {
    @ObservedObject var link:StravaLink
    @Environment(\.dismiss) private var dismiss
    @State private var client = ""
    @State private var secret = ""
    var body:some View {
        VStack(alignment:.leading,spacing:16) {
            HStack {
                Text("Strava").font(.title.bold())
                Spacer()
                Button("Lukk") { dismiss() }.keyboardShortcut(.cancelAction)
            }
            Text("Nye, fullførte Bluetooth-turer kan sendes automatisk som FIT med rutenavn og registrerte målinger. Bilder og tidligere turer sendes ikke.")
            if link.binding == nil {
                Link("Åpne min API-applikasjon på Strava ↗",destination:URL(string:"https://www.strava.com/settings/api")!)
                Text("Bruk din egen API-app på denne private Mac-en. Lim inn verdiene her og godkjenn i nettleseren. Tilgangen lagres i macOS-nøkkelringen.")
                    .foregroundStyle(.secondary)
                TextField("Klient-ID",text:$client).disabled(link.busy)
                SecureField("Klienthemmelighet (Client Secret)",text:$secret).disabled(link.busy)
            } else {
                Toggle("Last opp nye turer automatisk",isOn:Binding(get:{link.enabled},set:link.setEnabled))
                    .disabled(link.busy)
            }
            Picker("Synlighet for nye turer",selection:Binding(get:{link.visibility},set:link.setVisibility)) {
                Text("Bruk Strava-innstillingene mine").tag("default")
                Text("Kun følgere eller mer privat").tag("followers_only")
                Text("Bare meg").tag("only_me")
            }.disabled(link.busy)
            if !link.status.isEmpty { Text(link.status).foregroundStyle(.secondary) }
            if link.binding == nil {
                if link.waiting {
                    Button("Avbryt tilkobling") { link.cancelLogin() }
                } else {
                    Button("Koble til og aktiver automatisk opplasting") {
                        link.connect(client:client.trimmingCharacters(in:.whitespacesAndNewlines),
                                     secret:secret.trimmingCharacters(in:.whitespacesAndNewlines))
                        secret = ""
                    }.buttonStyle(.borderedProminent)
                     .disabled(link.busy || Int(client.trimmingCharacters(in:.whitespacesAndNewlines)) == nil ||
                               secret.trimmingCharacters(in:.whitespacesAndNewlines).isEmpty)
                }
            } else {
                HStack {
                    Button("Sjekk kø") { link.resume() }.disabled(link.busy || !link.enabled)
                    Spacer()
                    Button("Fjern fra Mac",role:.destructive) { link.forget() }.disabled(link.busy)
                }
                Link("Administrer appens tilgang hos Strava ↗",destination:URL(string:"https://www.strava.com/settings/apps")!)
            }
        }.frame(width:460).padding(24)
    }
}
