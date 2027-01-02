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

#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
    private static var loginClient: RideIdentity.Client? {
#if BROSTEIN_WEBSITE_PASSWORD && BROSTEIN_ACCOUNT_PREVIEW
#error("Choose only one account environment")
#elseif BROSTEIN_WEBSITE_PASSWORD
        guard let client = RideIdentity.client, client.url == RideIdentity.origin else { return nil }
        return client
#else
        return RideIdentity.beta
#endif
    }
    private let store: LoginStore?
    var passwordEnabled: Bool { store != nil && Self.loginClient != nil }
    @Published private(set) var hasSavedLogin = false
    private var remembered = false

    init(store: LoginStore? = nil) {
        let storage = store ?? Self.loginClient.map { LoginKeychain(origin: $0.url) }
        self.store = storage
        hasSavedLogin = storage?.hasLogin == true
    }

    private var english: Bool { UserDefaults.standard.bool(forKey: "brostein.english") }

    @MainActor func resumeLogin() async {
        guard passwordEnabled, !busy, !isLoggedIn else { return }
        do {
            guard let saved = try store?.read(), !saved.refresh.isEmpty else {
                hasSavedLogin = false
                problem = english ? "No saved session. Sign in again." : "Ingen lagret økt. Logg inn på nytt."
                return
            }
            await login(email: "", code: "", rememberMe: true, owner: saved.owner, refresh: saved.refresh)
        } catch {
            problem = english ? "Unable to open Keychain. Sign in again." : "Kunne ikke åpne nøkkelringen. Logg inn på nytt."
        }
    }

    fileprivate func forgetLogin() {
        do {
            try store?.write(nil)
            remembered = false
            hasSavedLogin = false
            problem = ""
        } catch {
            problem = english ? "Unable to remove the session from Keychain. Try again." : "Kunne ikke fjerne økten fra nøkkelringen. Prøv igjen."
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
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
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
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
        guard passwordEnabled || (password == nil && !rememberMe) else { return }
        guard password == nil || (sentTo.isEmpty && password?.isEmpty == false) else { return }
#else
        guard password == nil, !rememberMe else { return }
#endif
        await login(email: email, code: code, password: password, rememberMe: rememberMe)
    }

    @MainActor private func login(email: String, code: String, password: String? = nil,
                                  rememberMe: Bool = false, owner: UUID? = nil, refresh: String? = nil) async {
        let english = UserDefaults.standard.bool(forKey:"brostein.english")
        guard !busy, !isLoggedIn else { return }
        let usesCode = password == nil && refresh == nil
        let sending = sentTo.isEmpty && usesCode
        let address = sentTo.isEmpty ? email.trimmingCharacters(in: .whitespacesAndNewlines) : sentTo
        let digits = code.filter { !$0.isWhitespace }
        guard refresh != nil || (address.count <= 254 && address.range(of: #"^[^@\s]+@[^@\s]+\.[^@\s]+$"#, options: .regularExpression) != nil)
        else { problem = (english ? "Enter a valid email address." : "Skriv inn en gyldig e-postadresse."); return }
        guard sending || !usesCode || digits.range(of: #"^[0-9]{6,10}$"#, options: .regularExpression) != nil
        else { problem = (english ? "The code must contain 6 to 10 digits." : "Koden må bestå av 6 til 10 sifre."); return }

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
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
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
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
                if passwordEnabled {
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
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
            if refresh != nil, let failure = error as? RideIdentity.Failure,
               failure == .invalid || failure == .denied {
                problem = english ? "Session expired. Sign in again." : "Økten er utløpt. Logg inn på nytt."
                do {
                    try store?.write(nil)
                    hasSavedLogin = false
                } catch {
                    problem = english ? "Unable to remove the session from Keychain." : "Kunne ikke fjerne økten fra nøkkelringen."
                }
                return
            }
            if error is LoginKeychain.Failure {
                problem = english ? "Keychain is unavailable. Unlock it and try again." : "Nøkkelringen er utilgjengelig. Lås den opp og prøv igjen."
                return
            }
            if password != nil, let failure = error as? RideIdentity.Failure,
               failure == .invalid || failure == .denied {
                problem = english ? "Check your email and password or use a one-time code." : "Kunne ikke logge inn. Sjekk e-post og passord eller bruk engangskode."
                return
            }
#endif
            switch error {
            case RideIdentity.Failure.limited: problem = (english ? "Too many attempts. Wait and try again." : "For mange forsøk. Vent litt og prøv igjen.")
            case RideIdentity.Failure.denied: problem = (english ? "This account does not have access to Brostein." : "Kontoen har ikke tilgang til Brostein.")
            case RideIdentity.Failure.invalid:
                problem = sending ? (english ? "Unable to send code. Check your account on the website." : "Kunne ikke sende kode. Sjekk kontoen på nettsiden.") : (english ? "The code is invalid or has expired. Request another code." : "Koden er feil eller utløpt. Be om en ny kode.")
            default: problem = (english ? "Unable to reach Brostein. Check your connection and try again." : "Fikk ikke kontakt med Brostein. Sjekk nettet og prøv igjen.")
            }
        }
    }
}

// The same sRGB palette as the Windows Slate lobby in DrivHub.cpp.
enum RideStyle {
    static let ink = Color(white:23/255)
    static let card = Color(white:32/255)
    static let paper = Color(red:240/255,green:239/255,blue:236/255)
    static let mint = Color(red:188/255,green:245/255,blue:119/255)
}

struct RideBackground:View {
    var body:some View {
        GeometryReader { proxy in
            ZStack {
                RideStyle.ink
                if let url = Bundle.main.url(forResource:"Welcome",withExtension:"jpg"),
                   let image = NSImage(contentsOf:url) {
                    Image(nsImage:image).resizable().scaledToFill()
                        .frame(width:proxy.size.width,height:proxy.size.height).clipped()
                }
                LinearGradient(colors:[RideStyle.ink,RideStyle.ink.opacity(0.88),RideStyle.ink.opacity(0.05)],
                               startPoint:.leading,endPoint:.trailing)
                LinearGradient(colors:[.black.opacity(0.45),.clear,.black.opacity(0.45)],
                               startPoint:.top,endPoint:.bottom)
            }
        }.ignoresSafeArea()
    }
}

// Atelier du Brostein / ADB Colors. Keep these roles local to login.
private enum LoginPalette {
    static let surface = Color(.sRGB, white: 16 / 255, opacity: 1) // #101010
    static let primary = Color(.sRGB, red: 238 / 255, green: 237 / 255, blue: 231 / 255)
    static let secondary = Color(.sRGB, red: 179 / 255, green: 178 / 255, blue: 170 / 255)
    static let raised = Color(.sRGB, red: 27 / 255, green: 27 / 255, blue: 24 / 255)
    static let control = Color(.sRGB, red: 119 / 255, green: 120 / 255, blue: 109 / 255)
    static let border = Color(.sRGB, red: 69 / 255, green: 69 / 255, blue: 63 / 255)
}

private struct LoginButtonStyle: ButtonStyle {
    @Environment(\.isEnabled) private var enabled

    func makeBody(configuration: Configuration) -> some View {
        configuration.label
            .padding(.vertical, 8)
            .foregroundStyle(enabled ? LoginPalette.surface : LoginPalette.secondary)
            .background(enabled ? LoginPalette.primary : LoginPalette.border, in: Capsule())
            .opacity(configuration.isPressed ? 0.8 : 1)
    }
}

struct LoginView: View {
    @ObservedObject var account: RideAccount
    @State private var email = ""
    @State private var code = ""
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
    @State private var usePassword = false
    @State private var password = ""
    @State private var rememberMe = false
#endif
    @AppStorage("brostein.english") private var english = false
    private enum Field { case email, code, password }
    @FocusState private var focused: Field?
    private var sending: Bool { account.sentTo.isEmpty }
    private func tr(_ no:String,_ en:String) -> String { english ? en : no }

    private var needsPassword: Bool {
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
        account.passwordEnabled && sending && usePassword
#else
        false
#endif
    }

    private var incomplete: Bool {
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
        if needsPassword { return email.isEmpty || password.isEmpty }
#endif
        return sending ? email.isEmpty : code.isEmpty
    }

    private func input(_ field: Field, _ title: String, _ value: Binding<String>) -> some View {
        VStack(alignment: .leading, spacing: 7) {
            Text(title).fontWeight(.semibold).accessibilityHidden(true)
            Group {
                if field == .email {
                    TextField(title, text: value, prompt: Text(""))
                } else {
                    SecureField(title, text: value, prompt: Text(""))
                }
            }
            .accessibilityLabel(title)
            .focused($focused, equals: field)
            .textFieldStyle(.plain)
            .font(.system(size: 15))
            .padding(.horizontal, 12)
            .frame(height: 44)
            .background(LoginPalette.raised, in: RoundedRectangle(cornerRadius: 4))
            .overlay {
                RoundedRectangle(cornerRadius: 4)
                    .strokeBorder(focused != field ? LoginPalette.control : LoginPalette.primary,
                                  lineWidth: focused != field ? 1 : 2)
                    .allowsHitTesting(false)
            }
            .contentShape(Rectangle())
            .onTapGesture { focused = field }
            .disabled(account.busy)
        }
    }

    private var signIn: some View {
        VStack(alignment:.leading,spacing:12) {
            Text(tr("VELKOMMEN TIL BROSTEIN","WELCOME TO BROSTEIN"))
                .font(.caption.bold()).tracking(1.3).foregroundStyle(RideStyle.mint)
            Text(tr("KLAR FOR TUR?","READY TO RIDE?")).font(.system(size:39,weight:.heavy)).italic()
#if BROSTEIN_PACKAGED
            if RideIdentity.beta != nil { Text(tr("Privat testkonto","Private test account")).font(.caption).foregroundStyle(.orange) }
#endif
            if RideIdentity.client == nil {
                Text(tr("Gjesteturer er tilgjengelige. Innlogging er ikke konfigurert i denne pakken.",
                        "Guest rides are available. Sign-in is not configured for this build."))
                    .fixedSize(horizontal:false,vertical:true)
            } else {
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
                if account.passwordEnabled && sending {
                    Picker(tr("Logg inn med","Sign in with"), selection: $usePassword) {
                        Text(tr("Engangskode","One-time code")).tag(false)
                        Text(tr("Passord","Password")).tag(true)
                    }.pickerStyle(.segmented).disabled(account.busy)
                        .onChange(of: usePassword) { _, selected in
                            password = ""
                            code = ""
                            account.problem = ""
                            focused = selected && !email.isEmpty ? .password : .email
                        }
                }
#endif
                if sending {
                    Text(tr("Bruk e-postadressen til Brostein-kontoen din.","Use your Brostein account email."))
                        .fixedSize(horizontal:false,vertical:true)
                    input(.email, tr("E-postadresse","Email address"), $email)
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
                    if needsPassword {
                        input(.password, tr("Passord","Password"), $password)
#if BROSTEIN_WEBSITE_PASSWORD
                        Link(tr("Opprett eller endre passord på nett", "Set or change password online"),
                             destination: URL(string: "https://brostein.lovable.app/konto")!)
#endif
                    }
#endif
                } else {
                    Text(tr("Engangskode sendt til ","One-time code sent to ") + account.sentTo)
                        .fixedSize(horizontal:false,vertical:true)
                    input(.code, tr("Engangskode","One-time code"), $code)
                }
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
                if account.passwordEnabled {
                    Toggle(tr("Husk meg på denne Mac-en","Remember me on this Mac"), isOn: $rememberMe)
                        .disabled(account.busy)
                    if sending && account.hasSavedLogin {
                        HStack {
                            Button(tr("Fortsett med lagret økt","Resume saved session")) {
                                password = ""
                                Task { await account.resumeLogin() }
                            }
                            Button(tr("Glem økt","Forget session")) { account.forgetLogin() }
                        }.buttonStyle(.link).disabled(account.busy)
                    }
                }
#endif
                if !account.problem.isEmpty {
                    Text(account.problem).foregroundColor(.orange).fixedSize(horizontal:false,vertical:true)
                }
                Button {
                    Task {
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
                        let secret = needsPassword ? password : nil
                        let digits = code
                        password = ""
                        code = ""
                        await account.submit(email: email, code: digits, password: secret, rememberMe: rememberMe)
#else
                        await account.submit(email:email,code:code)
                        code = ""
#endif
                    }
                } label: {
                    Text(account.busy ? tr("Venter …","Waiting …") : sending && !needsPassword ? tr("Send engangskode","Send code") : tr("Logg inn","Sign in"))
                        .fontWeight(.semibold).frame(maxWidth: .infinity)
                }.buttonStyle(LoginButtonStyle())
                    .keyboardShortcut(.defaultAction).disabled(RideIdentity.client == nil || account.busy || incomplete)
                if !sending {
                    Button(tr("Endre e-post eller be om ny kode","Change email or request a new code")) {
                        code = ""
                        account.sentTo = ""
                        account.problem = ""
                    }.buttonStyle(.link).disabled(account.busy)
                }
            }
            Button { account.startGuest() } label: {
                Text(tr("Fortsett som gjest","Continue as guest")).fontWeight(.semibold)
                    .frame(maxWidth:.infinity,minHeight:42)
                    .foregroundStyle(RideIdentity.client == nil ? RideStyle.ink : RideStyle.paper)
                    .background(RideIdentity.client == nil ? RideStyle.paper : .white.opacity(0.14),in:Capsule())
            }.buttonStyle(.plain).disabled(account.busy)
            Text(tr("Gjesteturer lagres ikke. Logg inn på nett for å lagre rulleøkter lokalt på denne Mac-en.",
                    "Guest rides are temporary. Sign in online to save trainer rides on this Mac."))
                .font(.callout).foregroundStyle(.secondary).fixedSize(horizontal:false,vertical:true)
        }.frame(maxWidth:400,alignment:.leading)
    }

    var body: some View {
        VStack(alignment:.leading) {
            HStack(spacing:8) {
                Image(nsImage:NSApp.applicationIconImage).resizable().frame(width:36,height:36).accessibilityHidden(true)
                Text("Brostein").font(.title.bold())
                Spacer()
                Button(english ? "Norsk" : "English") { english.toggle() }.disabled(account.busy)
            }
            Spacer()
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
            ViewThatFits(in: .vertical) {
                signIn.fixedSize(horizontal: false, vertical: true)
                ScrollView { signIn.frame(maxWidth: .infinity, alignment: .leading) }
            }
#else
            signIn
#endif
            Spacer()
        }
        .onChange(of: sending) { _, isEmail in focused = isEmail ? .email : .code }
        .padding(.horizontal,48).padding(.vertical,28)
            .frame(maxWidth:.infinity,maxHeight:.infinity,alignment:.leading)
            .foregroundStyle(LoginPalette.primary).background(RideBackground()).environment(\.colorScheme,.dark)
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
        ["p_version":"0.5.2.0","p_platform":"macos","p_route":route,"p_trainer":trainer]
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
    @MainActor func renewWebsiteSession() async throws -> String {
        guard siteEnabled, let owner = UUID(uuidString: profileID), let refreshToken else {
            throw RideIdentity.Failure.unavailable
        }
        let attempt = generation
        let bytes = try await RideIdentity.request("/auth/v1/token?grant_type=refresh_token",
                                                   body:["refresh_token":refreshToken])
        let fresh = try JSONDecoder().decode(RideIdentity.Session.self, from: bytes)
        guard generation == attempt, !fresh.access_token.isEmpty else { throw RideIdentity.Failure.invalid }
        _ = try await RideIdentity.identity(email: nil, token: fresh.access_token, owner: owner)
        guard generation == attempt else { throw RideIdentity.Failure.denied }
#if BROSTEIN_WEBSITE_PASSWORD
        if remembered {
            guard let next = fresh.refresh_token, !next.isEmpty,
                  let store, try store.read() == RememberedLogin(owner: owner, refresh: refreshToken)
            else { throw RideIdentity.Failure.denied }
            try store.write(RememberedLogin(owner: owner, refresh: next))
        }
#endif
        token = fresh.access_token
        remember(fresh)
        return fresh.access_token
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
            if Date() >= refreshAt, refreshToken != nil {
                bearer = try await renewWebsiteSession()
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
