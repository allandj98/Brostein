import Foundation

#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
final class MemoryLogin: LoginStore {
    var saved: RememberedLogin?
    var hasLogin: Bool { saved != nil }
    var locked = false
    func read() throws -> RememberedLogin? {
        if locked { throw LoginKeychain.Failure.inaccessible }
        return saved
    }
    func write(_ value: RememberedLogin?) throws {
        if locked { throw LoginKeychain.Failure.inaccessible }
        saved = value
    }
}

#endif

// No URLSession or real Keychain entries in these tests.
enum LoginFixture {
    static let alice = UUID()
    static let email = "alice@example.invalid"
    static var user = alice
    static var allowed = true
    static var expired = false
    static func reply(_ path: String, _ body: [String: Any]?, _ bearer: String?) async throws -> Data {
        switch path {
        case "/auth/v1/otp":
            precondition(body?["create_user"] as? Bool == false)
            return Data()
        case "/auth/v1/verify":
            precondition(body?["token"] as? String == "123456")
        case "/auth/v1/token?grant_type=password":
            guard body?["password"] as? String == " synthetic " else { throw RideIdentity.Failure.invalid }
            precondition(body?["token"] == nil)
        case "/auth/v1/token?grant_type=refresh_token":
            precondition(body?["refresh_token"] as? String == "first")
            if expired { throw RideIdentity.Failure.invalid }
            return Data(#"{"access_token":"test","refresh_token":"rotated"}"#.utf8)
        case "/auth/v1/user":
            precondition(bearer == "test")
            return try JSONSerialization.data(withJSONObject: ["id": user.uuidString, "email": email])
        case "/rest/v1/rpc/driv_access": return Data((allowed ? "true" : "false").utf8)
        case "/auth/v1/logout?scope=local": return Data()
        default:
            precondition(path.hasPrefix("/rest/v1/driv_profiles?"))
            return Data(#"[{"nickname":"Test"}]"#.utf8)
        }
        return Data(#"{"access_token":"test","refresh_token":"first"}"#.utf8)
    }
}

@main enum CheckLogin {
    @MainActor static func main() async throws {
#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
        let store = MemoryLogin()
        let a = RideAccount(store: store)
        let email = LoginFixture.email
        if CommandLine.arguments.contains("--guest") {
            precondition(!a.passwordEnabled)
            await a.submit(email: email, code: "", password: " synthetic ", rememberMe: true)
            precondition(!a.isLoggedIn && store.saved == nil)
            a.startGuest()
            precondition(a.isGuest)
            print("PASS guest build excludes password login")
            return
        }
        precondition(a.passwordEnabled)
        await a.submit(email: email, code: "", password: "wrong")
        precondition(!a.isLoggedIn && !a.problem.isEmpty && store.saved == nil)
        await a.submit(email: email, code: "", password: " synthetic ")
        let id = a.profileID
        precondition(id == LoginFixture.alice.uuidString.lowercased() && store.saved == nil)
        a.signOut()
        await a.submit(email: email, code: "")
        await a.submit(email: email, code: "123456")
        precondition(a.profileID == id && store.saved == nil)
        a.signOut()
        await a.submit(email: email, code: "")
        await a.submit(email: email, code: "123456", rememberMe: true)
        precondition(a.profileID == id && store.saved?.refresh == "first")
        let saved = store.saved!
        let keys = try JSONSerialization.jsonObject(with: JSONEncoder().encode(saved)) as! [String:Any]
        precondition(Set(keys.keys) == ["owner","refresh"])
#if BROSTEIN_WEBSITE_PASSWORD
        precondition(a.siteEnabled && !a.sandboxEnabled)
        LoginFixture.user = UUID()
        do {
            _ = try await a.renewWebsiteSession()
            preconditionFailure("Unexpected account switch")
        } catch RideIdentity.Failure.denied {}
        LoginFixture.user = LoginFixture.alice
        precondition(store.saved == saved)
        _ = try await a.renewWebsiteSession()
        precondition(store.saved?.refresh == "rotated")
        a.signOut()
        precondition(store.saved == nil)
        store.saved = saved
        print("PASS website account, long ride refresh, Keychain rotation and logout")
#endif
        let b = RideAccount(store: store)
        precondition(b.hasSavedLogin)
        await b.resumeLogin()
        precondition(b.profileID == id && store.saved?.refresh == "rotated")
        b.signOut()
        precondition(!b.hasSavedLogin && store.saved == nil && !b.isLoggedIn && b.profileID.isEmpty)
        print("PASS password, OTP, same UUID, opt-in, token rotation and logout")
        store.saved = saved
        LoginFixture.user = UUID()
        await b.resumeLogin()
        precondition(!b.isLoggedIn && store.saved == nil)
        LoginFixture.user = LoginFixture.alice
        LoginFixture.allowed = false
        await b.submit(email: email, code: "", password: " synthetic ", rememberMe: true)
        precondition(!b.isLoggedIn && store.saved == nil)
        LoginFixture.allowed = true
        store.saved = saved
        LoginFixture.expired = true
        await b.resumeLogin()
        precondition(!b.isLoggedIn && store.saved == nil)
        store.locked = true
        await b.submit(email: email, code: "", password: " synthetic ", rememberMe: true)
        precondition(!b.isLoggedIn && !b.problem.isEmpty)
        store.locked = false
        await b.submit(email: email, code: "", password: " synthetic ", rememberMe: true)
        precondition(b.profileID == id && store.saved == saved)
        b.startGuest()
        precondition(b.isGuest && store.saved == nil)
        print("PASS account mismatch, denied access, expiry, locked store and guest")
#else
        let a = RideAccount()
        let email = LoginFixture.email
        await a.submit(email: email, code: "", password: " synthetic ")
        precondition(!a.isLoggedIn)
        await a.submit(email: "invalid", code: "")
        precondition(!a.problem.isEmpty)
        await a.submit(email: email, code: "")
        precondition(a.problem.isEmpty && !a.isLoggedIn)
        await a.submit(email: email, code: "12345")
        precondition(!a.problem.isEmpty && !a.isLoggedIn)
        await a.submit(email: email, code: "123 456")
        precondition(a.profileID == LoginFixture.alice.uuidString.lowercased())
        a.signOut()
        a.startGuest()
        precondition(a.isGuest)
        print("PASS standard build rejects password, validates OTP, signs out and starts guest")
#endif
    }
}
