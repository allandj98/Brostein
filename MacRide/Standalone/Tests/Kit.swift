import Foundation

@main enum KitCheck {
    static func main() {
        let suite = "test.rideKit." + UUID().uuidString
        let defaults = UserDefaults(suiteName: suite)!
        defer { defaults.removePersistentDomain(forName: suite) }
        let a = UUID().uuidString, b = UUID().uuidString
        precondition(RideKit.load(a, from: defaults) == .original)
        precondition(RideKit.original.arguments.isEmpty)
        for profile in ["", "guest", "invalid"] {
            RideKit.brostein.save(profile, to: defaults)
            precondition(RideKit.load(profile, from: defaults) == .original)
        }
        precondition(defaults.persistentDomain(forName: suite)?.isEmpty != false)
        for (kit, id) in [(RideKit.brostein, 1), (.primapelle, -101), (.aeroRace, -103),
                          (.evade, -104), (.training, -107), (.mechanism, -108)] {
            kit.save(a, to: defaults)
            let restored = RideKit.load(a.lowercased(), from: UserDefaults(suiteName: suite)!)
            precondition(restored == kit && restored.arguments == ["-KitJersey=\(id)", "-KitBibs=\(id)"])
            precondition(RideKit.load(b, from: defaults) == .original)
        }
        defaults.set("unknown", forKey: "rideKit.v1." + a)
        precondition(RideKit.load(a, from: defaults) == .original)
        print("PASS six outfits, profile isolation, guest, reload and unknown value")
    }
}
