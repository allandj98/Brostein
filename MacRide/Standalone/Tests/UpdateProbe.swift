import AppKit
import Sparkle
import CryptoKit

@main @MainActor final class UpdateTest: NSObject, SPUUpdaterDelegate {
    static func main() throws {
        if CommandLine.arguments.count == 2 {
            let data = try Data(contentsOf: URL(fileURLWithPath: CommandLine.arguments[1]))
            let key = try Curve25519.Signing.PrivateKey(rawRepresentation: Data(base64Encoded: data)!)
            print(key.publicKey.rawRepresentation.base64EncodedString())
            return
        }
        _ = NSApplication.shared
        let test = UpdateTest()
        let controller = SPUStandardUpdaterController(startingUpdater: false, updaterDelegate: test, userDriverDelegate: nil)
        let updater = controller.updater
        let gate = BrosteinUpdates.shared
        let item = SUAppcastItem.empty()
        var restarts = 0
        gate.riding = true
        precondition(gate.updater(updater, willInstallUpdateOnQuit: item) { restarts += 1 })
        gate.check()
        precondition(gate.ready && restarts == 0)
        gate.riding = false
        gate.check()
        gate.check()
        precondition(restarts == 1)
        gate.updater(updater, didAbortWithError: NSError(domain: "Test", code: 1))
        gate.riding = true
        precondition(gate.updater(updater, shouldPostponeRelaunchForUpdate: item) { restarts += 1 })
        gate.check()
        precondition(restarts == 1)
        gate.riding = false
        gate.check()
        precondition(restarts == 2)
        print("PASS no restart during ride, one explicit restart afterwards")
        try updater.start()
        updater.checkForUpdateInformation()
        withExtendedLifetime((controller, test)) {
            RunLoop.main.run(until: Date().addingTimeInterval(16))
        }
        exit(2)
    }
    func updater(_ updater: SPUUpdater, didFindValidUpdate item: SUAppcastItem) {
        print("FOUND", item.versionString)
        exit(item.versionString == "502.0" ? 0 : 3)
    }
    func updater(_ updater: SPUUpdater, didAbortWithError error: Error) {
        print("ABORT", error.localizedDescription, (error as NSError).code)
        exit(4)
    }
}
