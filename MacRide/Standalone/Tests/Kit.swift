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
                          (.evade, -104), (.training, -107), (.mechanism, -108),
                          (.unoMobility, -102), (.unoNorway, -105), (.unoDenmark, -106)] {
            var setup = MacRideSetup()
            setup["Jersey"] = 7
            setup["Bike"] = 2
            let args = setup.arguments(for:kit)
            precondition(args.filter { $0.hasPrefix("-KitJersey=") || $0.hasPrefix("-KitBibs=") } == kit.arguments)
            precondition(args.contains("-KitBike=2") && setup.arguments.contains("-KitJersey=7"))
            kit.save(a, to: defaults)
            let restored = RideKit.load(a.lowercased(), from: UserDefaults(suiteName: suite)!)
            precondition(restored == kit && restored.arguments == ["-KitJersey=\(id)", "-KitBibs=\(id)"])
            precondition(RideKit.load(b, from: defaults) == .original)
        }
        defaults.set("unknown", forKey: "rideKit.v1." + a)
        precondition(RideKit.load(a, from: defaults) == .original)
        print("PASS nine outfits, profile isolation, guest, reload and unknown value")
    }
}
