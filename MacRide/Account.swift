import SwiftUI
import Foundation

// Same public browser client and permission check as driv-allan/src/lib/driv-account.ts.
// Never follow a redirect while carrying a login code or a bearer token.
final class RideNoRedirect: NSObject, URLSessionTaskDelegate, @unchecked Sendable {
    func urlSession(_ session: URLSession, task: URLSessionTask,
                    willPerformHTTPRedirection response: HTTPURLResponse, newRequest request: URLRequest,
                    completionHandler: @escaping (URLRequest?) -> Void) {
        completionHandler(nil)
    }
}

enum RideIdentity {
    static let origin = "https://c--5d40c6e8-b9ff-41b7-95a2-09486a0908f9-prod.lovable.cloud"
    struct Client:Decodable {
        let url:String, publishable:String
    }
    // The release engineer provides one public client identifier at signing.
    // Never fall back from an invalid test build to the live login endpoint.
    static let client:Client? = {
        let test = Bundle.main.url(forResource:"TestBackend",withExtension:"json")
        let site = Bundle.main.url(forResource:"WebsiteClient",withExtension:"json")
        guard (test == nil) != (site == nil), let url = test ?? site,
              let bytes = try? Data(contentsOf:url), bytes.count <= 4096,
              let config = try? JSONDecoder().decode(Client.self,from:bytes),
              config.url.range(of:#"\Ahttps://[a-z0-9.-]+\z"#,options:.regularExpression) != nil,
              (test == nil ? config.url == origin : config.url != origin && !config.url.contains("-prod.")),
              config.publishable.range(of:#"\Asb_publishable_[A-Za-z0-9_-]{12,256}\z"#,options:.regularExpression) != nil
        else { return nil }
        return config
    }()
#if BROSTEIN_PACKAGED
    static var beta:Client? { client?.url != origin ? client : nil }
#endif
    struct Session: Decodable { let access_token:String; let refresh_token:String?; let expires_in:Double? }
    struct User: Decodable { let id: UUID; let email: String }
    struct Profile: Decodable { let nickname: String? }
    enum Failure: Error { case denied, invalid, limited, unavailable }

    static func request(_ path: String, body: [String: Any]? = nil, bearer: String? = nil) async throws -> Data {
#if BROSTEIN_ACCOUNT_TESTS
        return try await LoginFixture.reply(path, body, bearer)
#else
        let config = URLSessionConfiguration.ephemeral
        config.urlCache = nil
        config.httpShouldSetCookies = false
        config.timeoutIntervalForResource = 25
        let client = URLSession(configuration: config, delegate: RideNoRedirect(), delegateQueue: nil)
        defer { client.invalidateAndCancel() }
        guard let identity = Self.client, let url = URL(string:identity.url + path) else { throw Failure.unavailable }
        var req = URLRequest(url:url)
        req.setValue(identity.publishable,forHTTPHeaderField:"apikey")
        req.setValue("application/json", forHTTPHeaderField: "Accept")
        if let token = bearer {
            req.setValue("Bearer " + token, forHTTPHeaderField: "Authorization")
        }
        if let fields = body {
            req.httpMethod = "POST"
            req.setValue("application/json", forHTTPHeaderField: "Content-Type")
            req.httpBody = try JSONSerialization.data(withJSONObject: fields)
        }
        let (data, raw) = try await client.data(for: req)
        guard let response = raw as? HTTPURLResponse, data.count <= 512_000 else { throw Failure.unavailable }
        switch response.statusCode {
        case 200..<300: return data
        case 429: throw Failure.limited
        case 400, 401, 403, 422: throw Failure.invalid
        default: throw Failure.unavailable
        }
#endif
    }

    static func revoke(_ token: String) async {
        _ = try? await request("/auth/v1/logout?scope=local", body: [:], bearer: token)
    }

    static func identity(email: String?, token: String, owner: UUID? = nil) async throws -> (String, String) {
        let decoder = JSONDecoder()
        let userData = try await request("/auth/v1/user", bearer: token)
        let user = try decoder.decode(User.self, from: userData)
        if let owner {
            guard user.id == owner else { throw Failure.denied }
        } else {
            guard let email, user.email.caseInsensitiveCompare(email) == .orderedSame else { throw Failure.denied }
        }
        let access = try await request("/rest/v1/rpc/driv_access", body: [:], bearer: token)
        guard try decoder.decode(Bool.self, from: access) else { throw Failure.denied }
        let id = user.id.uuidString.lowercased()
        let rows = try await request("/rest/v1/driv_profiles?select=nickname&user_id=eq." + id, bearer: token)
        let profiles = try decoder.decode([Profile].self, from: rows)
        guard profiles.count <= 1 else { throw Failure.denied }
        let name = profiles.first?.nickname?.trimmingCharacters(in: .whitespacesAndNewlines) ?? ""
        return (id, name.isEmpty ? "Brostein-syklist" : String(name.prefix(20)))
    }
}

final class RideAccount: ObservableObject {
    @Published private(set) var isLoggedIn = false
    @Published private(set) var displayName = ""
    @Published private(set) var profileID = ""
    @Published fileprivate var busy = false
    @Published fileprivate(set) var problem = ""
    @Published fileprivate var sentTo = ""
    var isGuest: Bool { profileID == "guest" }
    private var token: String?
    private var generation = UUID()
#if BROSTEIN_PACKAGED
    @Published private(set) var syncing = false
    @Published private(set) var syncStatus = ""
    private var refreshToken:String?
    private var refreshAt = Date.distantPast
    private var sharingPresence = false
#endif

#if BROSTEIN_ACCOUNT_PREVIEW
    // This code is only compiled for isolated testing. A website build must never opt in.
    private let store: LoginStore?
    var preview: Bool { store != nil && RideIdentity.beta != nil }
    @Published private(set) var hasSavedLogin = false
    private var remembered = false

    init(store: LoginStore? = nil) {
        let storage = store ?? RideIdentity.beta.map { LoginKeychain(origin: $0.url) }
        self.store = storage
        hasSavedLogin = storage?.hasLogin == true
    }

    @MainActor func resumeLogin() async {
        guard preview, !busy, !isLoggedIn else { return }
        do {
            guard let saved = try store?.read(), !saved.refresh.isEmpty else {
                hasSavedLogin = false
                problem = "Ingen lagret økt. Logg inn på nytt."
                return
            }
            await login(email: "", code: "", rememberMe: true, owner: saved.owner, refresh: saved.refresh)
        } catch {
            problem = "Kunne ikke åpne nøkkelringen. Logg inn på nytt."
        }
    }

    fileprivate func forgetLogin() {
        do {
            try store?.write(nil)
            remembered = false
            hasSavedLogin = false
            problem = ""
        } catch {
            problem = "Kunne ikke fjerne økten fra nøkkelringen. Prøv igjen."
        }
    }
#endif

    func signOut() {
        let previous = token
        generation = UUID()
        token = nil
        isLoggedIn = false
        displayName = ""
        profileID = ""
        sentTo = ""
        problem = ""
#if BROSTEIN_ACCOUNT_PREVIEW
        if remembered { forgetLogin() }
#endif
        busy = false
#if BROSTEIN_PACKAGED
        refreshToken = nil
        syncStatus = ""
        syncing = false
        let clear = sharingPresence && RideIdentity.beta != nil
        sharingPresence = false
#endif
        if let previous {
            Task {
#if BROSTEIN_PACKAGED
                if clear {
                    _ = try? await RideIdentity.request("/rest/v1/rpc/driv4_social",
                                                        body:["p_action":"presence","p_value":""],bearer:previous)
                }
#endif
                await RideIdentity.revoke(previous)
            }
        }
    }

    func startGuest() {
        signOut()
        displayName = "Gjest"
        profileID = "guest"
        isLoggedIn = true
    }

    @MainActor func submit(email: String, code: String, password: String? = nil, rememberMe: Bool = false) async {
#if BROSTEIN_ACCOUNT_PREVIEW
        guard preview || (password == nil && !rememberMe) else { return }
        guard password == nil || (sentTo.isEmpty && password?.isEmpty == false) else { return }
#else
        guard password == nil, !rememberMe else { return }
#endif
        await login(email: email, code: code, password: password, rememberMe: rememberMe)
    }

    @MainActor private func login(email: String, code: String, password: String? = nil,
                                  rememberMe: Bool = false, owner: UUID? = nil, refresh: String? = nil) async {
        guard !busy, !isLoggedIn else { return }
        let usesCode = password == nil && refresh == nil
        let sending = sentTo.isEmpty && usesCode
        let address = sentTo.isEmpty ? email.trimmingCharacters(in: .whitespacesAndNewlines) : sentTo
        let digits = code.filter { !$0.isWhitespace }
        guard refresh != nil || (address.count <= 254 && address.range(of: #"^[^@\s]+@[^@\s]+\.[^@\s]+$"#, options: .regularExpression) != nil)
        else { problem = "Skriv inn en gyldig e-postadresse."; return }
        guard sending || !usesCode || digits.range(of: #"^[0-9]{6,10}$"#, options: .regularExpression) != nil
        else { problem = "Koden må bestå av 6 til 10 sifre."; return }

        let attempt = generation
        busy = true
        problem = ""
        defer { if generation == attempt { busy = false } }
        do {
            if sending {
                _ = try await RideIdentity.request("/auth/v1/otp", body: ["email": address, "create_user": false])
                if generation == attempt { sentTo = address }
                return
            }
            var path = "/auth/v1/verify"
            var fields = ["email": address, "token": digits, "type": "email"]
#if BROSTEIN_ACCOUNT_PREVIEW
            if let refresh {
                path = "/auth/v1/token?grant_type=refresh_token"
                fields = ["refresh_token": refresh]
            } else if let password {
                path = "/auth/v1/token?grant_type=password"
                fields = ["email": address, "password": password]
            }
#endif
            let data = try await RideIdentity.request(path, body: fields)
            let session = try JSONDecoder().decode(RideIdentity.Session.self, from: data)
            let access = session.access_token
            guard !access.isEmpty else { throw RideIdentity.Failure.invalid }
            do {
                let identity = try await RideIdentity.identity(email: address, token: access, owner: owner)
                guard generation == attempt else { await RideIdentity.revoke(access); return }
#if BROSTEIN_ACCOUNT_PREVIEW
                if preview {
                    if rememberMe {
                        guard let next = session.refresh_token, !next.isEmpty, let id = UUID(uuidString: identity.0)
                        else { throw RideIdentity.Failure.denied }
                        try store?.write(RememberedLogin(owner: id, refresh: next))
                    } else {
                        try store?.write(nil)
                    }
                    hasSavedLogin = rememberMe
                    remembered = rememberMe
                }
#endif
                token = access
#if BROSTEIN_PACKAGED
                remember(session)
#endif
                sentTo = ""
                profileID = identity.0
                displayName = identity.1
                isLoggedIn = true
            } catch {
                Task { await RideIdentity.revoke(access) }
                throw error
            }
        } catch {
            guard generation == attempt else { return }
#if BROSTEIN_ACCOUNT_PREVIEW
            if refresh != nil, let failure = error as? RideIdentity.Failure,
               failure == .invalid || failure == .denied {
                problem = "Økten er utløpt. Logg inn på nytt."
                do {
                    try store?.write(nil)
                    hasSavedLogin = false
                } catch {
                    problem = "Kunne ikke fjerne økten fra nøkkelringen."
                }
                return
            }
            if error is LoginKeychain.Failure {
                problem = "Nøkkelringen er utilgjengelig. Lås den opp og prøv igjen."
                return
            }
            if password != nil, let failure = error as? RideIdentity.Failure,
               failure == .invalid || failure == .denied {
                problem = "Kunne ikke logge inn. Sjekk e-post og passord eller bruk engangskode."
                return
            }
#endif
            switch error {
            case RideIdentity.Failure.limited: problem = "For mange forsøk. Vent litt og prøv igjen."
            case RideIdentity.Failure.denied: problem = "Kontoen har ikke tilgang til Brostein."
            case RideIdentity.Failure.invalid:
                problem = sending ? "Kunne ikke sende kode. Sjekk kontoen på nettsiden." : "Koden er feil eller utløpt. Be om en ny kode."
            default: problem = "Fikk ikke kontakt med Brostein. Sjekk nettet og prøv igjen."
            }
        }
    }
}

struct LoginView: View {
    @ObservedObject var account: RideAccount
    @State private var email = ""
    @State private var code = ""
    @State private var usePassword = false
    @State private var password = ""
    @State private var rememberMe = false
    private var sending: Bool { account.sentTo.isEmpty }

    var body: some View {
        ZStack {
            LinearGradient(colors: [Color(red: 0.03, green: 0.08, blue: 0.13),
                                    Color(red: 0.05, green: 0.16, blue: 0.21)],
                           startPoint: .topLeading, endPoint: .bottomTrailing).ignoresSafeArea()
            VStack(alignment: .leading, spacing: 17) {
                Text(Bundle.main.object(forInfoDictionaryKey:"CFBundleDisplayName") as? String ?? "DRIV").font(.system(size: 44, weight: .black, design: .rounded).italic()).tracking(4)
                    .foregroundColor(.cyan)
#if BROSTEIN_PACKAGED
                if RideIdentity.beta != nil { Text("Privat testkonto").font(.caption).foregroundStyle(.orange) }
#endif
                if RideIdentity.client == nil {
                    Text("Denne utgaven er klargjort for gjesteturer. Innlogging er ikke konfigurert.").foregroundStyle(.orange)
                }
                Text(sending ? "Logg inn" : "Sjekk e-posten din").font(.title.bold())
#if BROSTEIN_ACCOUNT_PREVIEW
                if account.preview && sending {
                    Picker("Logg inn med", selection: $usePassword) {
                        Text("Engangskode").tag(false)
                        Text("Passord").tag(true)
                    }.pickerStyle(.segmented).disabled(account.busy)
                        .onChange(of: usePassword) { _, _ in
                            password = ""
                            code = ""
                            account.problem = ""
                        }
                }
#endif
                Text(usePassword ? "Bruk passordet til Brostein-kontoen din." : sending ? "Bruk e-postadressen til Brostein-kontoen din. Vi sender deg en engangskode."
                             : "Skriv inn koden vi sendte til \(account.sentTo).")
                    .foregroundColor(.secondary).fixedSize(horizontal: false, vertical: true)
                Group {
                    if sending {
                        TextField("E-postadresse", text: $email)
                        if usePassword {
                            SecureField("Passord", text: $password)
                        }
                    } else {
                        SecureField("Engangskode", text: $code)
                    }
                }.textFieldStyle(.roundedBorder).controlSize(.large).disabled(account.busy)
#if BROSTEIN_ACCOUNT_PREVIEW
                if account.preview {
                    Toggle("Husk meg på denne Mac-en", isOn: $rememberMe).disabled(account.busy)
                    if sending && account.hasSavedLogin {
                        HStack {
                            Button("Fortsett med lagret økt") { Task { await account.resumeLogin() } }
                            Button("Glem økt") { account.forgetLogin() }
                        }.buttonStyle(.link).disabled(account.busy)
                    }
                }
#endif
                if !account.problem.isEmpty {
                    Text(account.problem).foregroundColor(.orange).fixedSize(horizontal: false, vertical: true)
                }
                Button {
                    Task {
                        let secret = usePassword ? password : nil
                        let digits = code
                        password = ""
                        code = ""
                        await account.submit(email: email, code: digits, password: secret, rememberMe: rememberMe)
                    }
                } label: {
                    Text(account.busy ? "Venter …" : sending && !usePassword ? "Send engangskode" : "Logg inn")
                        .fontWeight(.semibold).frame(maxWidth: .infinity)
                }.buttonStyle(.borderedProminent).tint(.cyan).controlSize(.large)
                    .keyboardShortcut(.defaultAction).disabled(RideIdentity.client == nil || account.busy || (sending ? email.isEmpty || (usePassword && password.isEmpty) : code.isEmpty))
                if !sending {
                    Button("Endre e-post eller be om ny kode") {
                        code = ""
                        account.sentTo = ""
                        account.problem = ""
                    }.buttonStyle(.link).disabled(account.busy)
                }
                Divider()
                Button("Fortsett som gjest") { account.startGuest() }
                    .buttonStyle(.bordered).controlSize(.large).disabled(account.busy)
                Text("Treningsdagboken lagres lokalt på denne Mac-en. Gjesteturer lagres ikke. Innlogging krever nett.")
                    .font(.callout).foregroundColor(.secondary).fixedSize(horizontal: false, vertical: true)
            }.padding(32).frame(maxWidth: 460)
        }.environment(\.colorScheme, .dark)
    }
}

#if BROSTEIN_PACKAGED
extension RideAccount {
    var sandboxEnabled:Bool {
        RideIdentity.beta != nil && token != nil && isLoggedIn && UUID(uuidString:profileID) != nil
    }
    var privateDiary:RideDiary? {
        guard let beta = RideIdentity.beta else { return RideDiary(profileID) }
        let root = Installation.home.appendingPathComponent("Test-" + liveDigest(Data(beta.url.utf8)),isDirectory:true)
        return RideDiary(profileID,storage:root)
    }
    @MainActor private func call(_ operation:String, _ fields:[String:Any], owner:String) async throws -> Data {
        guard ["put","social","issue"].contains(operation), sandboxEnabled, let token, profileID == owner
            else { throw RideIdentity.Failure.denied }
        let before = generation
        let result = try await RideIdentity.request("/rest/v1/rpc/driv4_" + operation,body:fields,bearer:token)
        guard generation == before, profileID == owner else { throw RideIdentity.Failure.denied }
        return result
    }

    @MainActor func report(_ preview:IssuePreview, owner:String) async throws {
        let result = try await call("issue",preview.request,owner:owner)
        guard try JSONDecoder().decode(Bool.self,from:result) else { throw RideIdentity.Failure.invalid }
    }
    @MainActor func friends(_ action:String, _ value:String, owner:String) async throws -> RideFriends {
        if action == "presence", sandboxEnabled, profileID == owner { sharingPresence = !value.isEmpty }
        let result = try await call("social",["p_action":action,"p_value":value],owner:owner)
        var social = try JSONDecoder().decode(RideFriends.self,from:result)
        if action != "join" { social.code = nil }
        return social
    }
    @MainActor func upload(owner:String) async throws -> Int {
        guard sandboxEnabled, profileID == owner, let diary = privateDiary else { throw RideIdentity.Failure.denied }
        let queue = RideOutbox(diary:diary)
        let keys = try queue.pending()
        for key in keys {
            // Only send completed pairs, in commit order. A lost reply can be
            // retried under the same UUID. No overwrite of a different digest.
            let items = try queue.load(key)
            for item in items {
                try Task.checkCancellation()
                let fields = await Task.detached(priority:.utility) { item.request }.value
                let result = try await call("put",fields,owner:owner)
                guard try JSONDecoder().decode(Bool.self,from:result) else { throw RideIdentity.Failure.invalid }
            }
            try queue.acknowledge(key)
        }
        return keys.count
    }
}

struct IssuePreview {
    let route:String
    let trainer:String
    init(route:String, trainer:String, catalog:RoomCatalog?) {
        self.route = catalog?.courses[route] != nil ? route : "unknown"
        self.trainer = ["kickr","core","core2","ftms","read","manual"].contains(trainer) ? trainer : "unknown"
    }
    var request:[String:String] {
        ["p_version":"0.5.1.0","p_platform":"macos","p_route":route,"p_trainer":trainer]
    }
}

struct RideFriends:Decodable {
    struct Friend:Decodable,Identifiable {
        let tag:String, name:String
        let online:Bool?, route:String?, join:Bool?, training:Bool?
        var id:String { tag }
    }
    struct Best:Decodable,Identifiable {
        let tag:String, name:String, route:String, period:String, ms:Int, official:Bool
        var id:String { tag + "-" + route + "-" + period }
    }
    let tag:String
    let friends:[Friend], incoming:[Friend], boards:[Best]
    let status:Bool, routeVisible:Bool, training:Bool, allowJoin:Bool
    var code:String?
    var settings:String { [status,routeVisible,training,allowJoin].map { $0 ? "1" : "0" }.joined() }
    func presence(route:String, invitation:String) -> String {
        guard status else { return "" }
        let visible = routeVisible ? route : ""
        let allowed = !visible.isEmpty && allowJoin && RoomCourse.validCode(invitation)
        return visible + "|" + (allowed ? invitation : "")
    }
}
#endif

#if BROSTEIN_PACKAGED
// This endpoint keys each receipt by (authenticated user, ride UUID).
// Both true (new row) and false (already registered) acknowledge that UUID.
struct WebsiteRide {
    let id:UUID
    let metres:Int
    let seconds:Int
    init?(_ log:ResultLog) {
        guard log.saved, (1...172800).contains(log.seconds), (0.5...1000000).contains(log.metres) else { return nil }
        id = log.id
        metres = Int(log.metres.rounded())
        seconds = Int(log.seconds.rounded())
    }
    var fields:[String:Any] { ["ride_id":id.uuidString.lowercased(),"distance_m":metres,"duration_s":seconds] }
    func acknowledged(in diary:RideDiary) -> Bool {
        FileManager.default.fileExists(atPath:diary.url(id,"website").path)
    }
    func confirm(_ reply:Data,in diary:RideDiary) throws {
        _ = try JSONDecoder().decode(Bool.self,from:reply)
        try Data("1".utf8).write(to:diary.url(id,"website"),options:.atomic)
    }
}

extension RideAccount {
    var siteEnabled:Bool {
        RideIdentity.client?.url == RideIdentity.origin && token != nil && isLoggedIn && UUID(uuidString:profileID) != nil
    }
    @MainActor func syncWebsite(includeEarlier:Bool = false) async {
        guard siteEnabled, !syncing, let diary = privateDiary, let access = token else { return }
        let attempt = generation
        let pending = diary.read().filter { includeEarlier || $0.syncWebsite == true }
            .compactMap(WebsiteRide.init).filter { !$0.acknowledged(in:diary) }.reversed()
        guard !pending.isEmpty else {
            if includeEarlier { syncStatus = "Ingen nye fullførte turer å synkronisere." }
            return
        }
        syncing = true
        syncStatus = "Synkroniserer med Brostein …"
        defer { if generation == attempt { syncing = false } }
        var bearer = access
        var count = 0
        do {
            // The login can expire during a long ride. Keep refresh credentials in memory only.
            if Date() >= refreshAt, let refreshToken {
                let bytes = try await RideIdentity.request("/auth/v1/token?grant_type=refresh_token",
                                                          body:["refresh_token":refreshToken])
                let fresh = try JSONDecoder().decode(RideIdentity.Session.self,from:bytes)
                guard generation == attempt, !fresh.access_token.isEmpty else { return }
                let identity = try await RideIdentity.request("/auth/v1/user",bearer:fresh.access_token)
                let user = try JSONDecoder().decode(RideIdentity.User.self,from:identity)
                guard generation == attempt, user.id.uuidString.lowercased() == profileID else { throw RideIdentity.Failure.denied }
                bearer = fresh.access_token
                token = bearer
                remember(fresh)
            }
            for ride in pending {
                guard generation == attempt, !Task.isCancelled else { return }
                let reply = try await RideIdentity.request("/rest/v1/rpc/driv_record_browser_ride",
                                                           body:ride.fields,bearer:bearer)
                guard generation == attempt else { return }
                try ride.confirm(reply,in:diary)
                count += 1
            }
            syncStatus = count == 1 ? "Én tur synkronisert med Brostein." : "\(count) turer synkronisert med Brostein."
        } catch {
            guard generation == attempt else { return }
            syncStatus = "Synk stoppet etter \(count) av \(pending.count). Turene er på Mac-en. Prøv igjen i dagboken eller logg inn på nytt."
        }
    }

    private func remember(_ session:RideIdentity.Session) {
        refreshToken = session.refresh_token
        refreshAt = Date().addingTimeInterval(max(0,(session.expires_in ?? 3600) - 90))
    }
}
#endif
