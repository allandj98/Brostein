#if BROSTEIN_ACCOUNT_PREVIEW || BROSTEIN_WEBSITE_PASSWORD
import Foundation
import Security

// One remembered account per environment. Never persist the password,
// OTP, access token or email. A refresh is not proof of identity on its own.
struct RememberedLogin: Codable, Equatable {
    let owner: UUID
    let refresh: String
}

protocol LoginStore {
    var hasLogin: Bool { get }
    func read() throws -> RememberedLogin?
    func write(_ value: RememberedLogin?) throws
}

struct LoginKeychain: LoginStore {
    let origin: String
#if BROSTEIN_WEBSITE_PASSWORD
    private let service = "no.driv.mac.brostein.login.website.v1"
    private let label = "Brostein"
#else
    private let service = "no.driv.mac.brostein.login.preview.v1"
    private let label = "Brostein · Testinnlogging"
#endif
    private var query: [String: Any] {
        [kSecClass as String: kSecClassGenericPassword,
         kSecAttrService as String: service,
         kSecAttrAccount as String: origin,
         kSecAttrSynchronizable as String: false]
    }

    enum Failure: Error { case inaccessible }

    var hasLogin: Bool {
        // Ask for existence only. Read the secret only after the user chooses to resume.
        var request = query
        request[kSecMatchLimit as String] = kSecMatchLimitOne
        return SecItemCopyMatching(request as CFDictionary, nil) == errSecSuccess
    }

    func read() throws -> RememberedLogin? {
        var request = query
        request[kSecReturnData as String] = true
        request[kSecMatchLimit as String] = kSecMatchLimitOne
        var result: CFTypeRef?
        let status = SecItemCopyMatching(request as CFDictionary, &result)
        if status == errSecItemNotFound { return nil }
        guard status == errSecSuccess, let data = result as? Data else { throw Failure.inaccessible }
        return try JSONDecoder().decode(RememberedLogin.self, from: data)
    }

    func write(_ value: RememberedLogin?) throws {
        guard let value else {
            let status = SecItemDelete(query as CFDictionary)
            guard status == errSecSuccess || status == errSecItemNotFound else { throw Failure.inaccessible }
            return
        }
        let data = try JSONEncoder().encode(value)
        let status = SecItemUpdate(query as CFDictionary, [kSecValueData as String: data] as CFDictionary)
        if status == errSecSuccess { return }
        guard status == errSecItemNotFound else { throw Failure.inaccessible }
        var item = query
        item[kSecAttrLabel as String] = label
        item[kSecValueData as String] = data
        guard SecItemAdd(item as CFDictionary, nil) == errSecSuccess else { throw Failure.inaccessible }
    }
}
#endif
