import SwiftUI
import Sparkle

@MainActor
final class BrosteinUpdates: NSObject, ObservableObject, SPUUpdaterDelegate {
    static let shared = BrosteinUpdates()
    @Published var riding = false
    @Published private(set) var ready = false
    @Published private(set) var automatic = false
    @Published private(set) var installing = false
    private var controller: SPUStandardUpdaterController?
    private var pending: (() -> Void)?

    func start() {
        guard controller == nil,
              let key = Bundle.main.object(forInfoDictionaryKey: "SUPublicEDKey") as? String,
              Data(base64Encoded: key)?.count == 32 else { return }
        let control = SPUStandardUpdaterController(startingUpdater: false, updaterDelegate: self, userDriverDelegate: nil)
        controller = control
        control.startUpdater()
        let updater = control.updater
        automatic = updater.automaticallyChecksForUpdates && updater.automaticallyDownloadsUpdates
        if updater.automaticallyChecksForUpdates && updater.canCheckForUpdates {
            updater.checkForUpdatesInBackground()
        }
    }

    func setAutomatic(_ value: Bool) {
        guard let updater = controller?.updater else { return }
        updater.automaticallyChecksForUpdates = value
        updater.automaticallyDownloadsUpdates = value
        automatic = updater.automaticallyChecksForUpdates && updater.automaticallyDownloadsUpdates
    }

    func check() {
        guard !riding, !installing else { return }
        if let action = pending {
            installing = true
            pending = nil
            ready = false
            action()
        } else if let controller, controller.updater.canCheckForUpdates {
            controller.checkForUpdates(nil)
        }
    }

    func updater(_ updater: SPUUpdater, willInstallUpdateOnQuit item: SUAppcastItem,
                 immediateInstallationBlock install: @escaping () -> Void) -> Bool {
        pending = install
        ready = true
        return true
    }

    func updater(_ updater: SPUUpdater, shouldPostponeRelaunchForUpdate item: SUAppcastItem,
                 untilInvokingBlock install: @escaping () -> Void) -> Bool {
        guard riding else { return false }
        pending = install
        ready = true
        return true
    }

    func updater(_ updater: SPUUpdater, didAbortWithError error: Error) {
        installing = false
        ready = false
        pending = nil
    }
}

struct UpdateCommands: Commands {
    @ObservedObject var updates: BrosteinUpdates
    @AppStorage("brostein.english") private var english = false
    var body: some Commands {
        CommandGroup(after: .appInfo) {
            Button(updates.ready
                ? (english ? "Restart and update" : "Start på nytt og oppdater")
                : (english ? "Check for updates…" : "Se etter oppdateringer …")) {
                updates.check()
            }.disabled(updates.riding || updates.installing)
            Toggle(english ? "Download updates automatically" : "Last ned oppdateringer automatisk",
                   isOn: Binding(get: { updates.automatic }, set: updates.setAutomatic))
        }
    }
}
