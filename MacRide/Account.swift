import SwiftUI
import Foundation

// Same public browser client and permission check as driv-allan/src/lib/driv-account.ts.
// Never follow a redirect while carrying a login code or a bearer token.
private final class RideNoRedirect: NSObject, URLSessionTaskDelegate, @unchecked Sendable {
    func urlSession(_ session: URLSession, task: URLSessionTask,
                    willPerformHTTPRedirection response: HTTPURLResponse, newRequest request: URLRequest,
                    completionHandler: @escaping (URLRequest?) -> Void) {
        completionHandler(nil)
    }
}

private enum RideIdentity {
    static let origin = "https://c--5d40c6e8-b9ff-41b7-95a2-09486a0908f9-prod.lovable.cloud"
    static let publicClient = "sb_publishable_edEquebGogBVrfQQwxVn4A_oS-mmg69"
    struct Session: Decodable { let access_token: String }
    struct User: Decodable { let id: UUID; let email: String }
    struct Profile: Decodable { let nickname: String? }
    enum Failure: Error { case denied, invalid, limited, unavailable }

    static func request(_ path: String, body: [String: Any]? = nil, bearer: String? = nil) async throws -> Data {
        let config = URLSessionConfiguration.ephemeral
        config.urlCache = nil
        config.httpShouldSetCookies = false
        config.timeoutIntervalForResource = 25
        let client = URLSession(configuration: config, delegate: RideNoRedirect(), delegateQueue: nil)
        defer { client.invalidateAndCancel() }
        var req = URLRequest(url: URL(string: origin + path)!)
        req.setValue(publicClient, forHTTPHeaderField: "apikey")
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
    }

    static func revoke(_ token: String) async {
        _ = try? await request("/auth/v1/logout?scope=local", body: [:], bearer: token)
    }

    static func identity(email: String, token: String) async throws -> (String, String) {
        let decoder = JSONDecoder()
        let userData = try await request("/auth/v1/user", bearer: token)
        let user = try decoder.decode(User.self, from: userData)
        guard user.email.caseInsensitiveCompare(email) == .orderedSame else { throw Failure.denied }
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
    @Published fileprivate var problem = ""
    @Published fileprivate var sentTo = ""
    var isGuest: Bool { profileID == "guest" }
    private var token: String?
    private var generation = UUID()

    func signOut() {
        let previous = token
        generation = UUID()
        token = nil
        isLoggedIn = false
        displayName = ""
        profileID = ""
        sentTo = ""
        problem = ""
        busy = false
        if let previous = previous { Task { await RideIdentity.revoke(previous) } }
    }

    func startGuest() {
        signOut()
        displayName = "Gjest"
        profileID = "guest"
        isLoggedIn = true
    }

    @MainActor fileprivate func submit(email: String, code: String) async {
        guard !busy, !isLoggedIn else { return }
        let sending = sentTo.isEmpty
        let address = sending ? email.trimmingCharacters(in: .whitespacesAndNewlines) : sentTo
        let digits = code.filter { !$0.isWhitespace }
        guard address.count <= 254, address.range(of: #"^[^@\s]+@[^@\s]+\.[^@\s]+$"#, options: .regularExpression) != nil
        else { problem = "Skriv inn en gyldig e-postadresse."; return }
        guard sending || digits.range(of: #"^[0-9]{6,10}$"#, options: .regularExpression) != nil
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
            let data = try await RideIdentity.request("/auth/v1/verify",
                body: ["email": address, "token": digits, "type": "email"])
            let session = try JSONDecoder().decode(RideIdentity.Session.self, from: data)
            let access = session.access_token
            guard !access.isEmpty else { throw RideIdentity.Failure.invalid }
            do {
                let identity = try await RideIdentity.identity(email: address, token: access)
                guard generation == attempt else { await RideIdentity.revoke(access); return }
                token = access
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
    private var sending: Bool { account.sentTo.isEmpty }

    var body: some View {
        ZStack {
            LinearGradient(colors: [Color(red: 0.03, green: 0.08, blue: 0.13),
                                    Color(red: 0.05, green: 0.16, blue: 0.21)],
                           startPoint: .topLeading, endPoint: .bottomTrailing).ignoresSafeArea()
            VStack(alignment: .leading, spacing: 17) {
                Text(Bundle.main.object(forInfoDictionaryKey:"CFBundleDisplayName") as? String ?? "DRIV").font(.system(size: 44, weight: .black, design: .rounded).italic()).tracking(4)
                    .foregroundColor(.cyan)
                Text(sending ? "Logg inn" : "Sjekk e-posten din").font(.title.bold())
                Text(sending ? "Bruk e-postadressen til Brostein-kontoen din. Vi sender deg en engangskode."
                             : "Skriv inn koden vi sendte til \(account.sentTo).")
                    .foregroundColor(.secondary).fixedSize(horizontal: false, vertical: true)
                Group {
                    if sending {
                        TextField("E-postadresse", text: $email)
                    } else {
                        SecureField("Engangskode", text: $code)
                    }
                }.textFieldStyle(.roundedBorder).controlSize(.large).disabled(account.busy)
                if !account.problem.isEmpty {
                    Text(account.problem).foregroundColor(.orange).fixedSize(horizontal: false, vertical: true)
                }
                Button {
                    Task {
                        await account.submit(email: email, code: code)
                        code = ""
                    }
                } label: {
                    Text(account.busy ? "Venter …" : sending ? "Send engangskode" : "Logg inn")
                        .fontWeight(.semibold).frame(maxWidth: .infinity)
                }.buttonStyle(.borderedProminent).tint(.cyan).controlSize(.large)
                    .keyboardShortcut(.defaultAction).disabled(account.busy || (sending ? email.isEmpty : code.isEmpty))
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
