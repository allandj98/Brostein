import Foundation
import Darwin

// Only the two storage locations are substituted. Both processes use the
// private directory containing this temporary test executable.
enum Installation {
    static let home = URL(fileURLWithPath: CommandLine.arguments[0]).deletingLastPathComponent()
    static let cache = home.appendingPathComponent("test-cache")
}

@main enum SensorRecovery {
    static let fm = FileManager.default

    static func sample(_ session: SensorSession, second: Int, paused: Bool = false,
                       connected: Bool = true) throws {
        let watts = connected ? 250 : 0
        let row = "\(second),\(second * 5),\(watts),85,140,\(paused ? 1 : 0),0,1000,5000," +
            "\(1800000000000 + second * 1000),\(connected ? 1 : 0),0,98000,\(250000 * second)"
        try Data(row.utf8).write(to: session.directory.appendingPathComponent("stats.csv"), options: .atomic)
        try session.sample(watts, 85, 140, connected)
    }

    static func interrupt(_ diary: RideDiary) throws {
        let task = Process()
        task.executableURL = URL(fileURLWithPath: CommandLine.arguments[0])
        task.arguments = ["writer", diary.folder.lastPathComponent]
        let ready = Pipe(), control = Pipe()
        task.standardOutput = ready
        task.standardInput = control
        try task.run()
        defer { if task.isRunning { task.terminate() } }
        let signal = try ready.fileHandleForReading.read(upToCount: 1)
        precondition(signal == Data([1]))
        // A read while the other process holds the journal lock must not finish it.
        let current = diary.read()
        precondition(current.count == 1 && current[0].seconds == 1 && !current[0].saved)
        let id = current[0].id
        let pending = diary.url(id, "pending"), fit = diary.url(id, "fit")
        precondition(fm.fileExists(atPath: pending.path) && !fm.fileExists(atPath: fit.path))
        try control.fileHandleForWriting.close()
        task.waitUntilExit()
        precondition(task.terminationStatus == 23)
        let recovered = diary.read()
        precondition(recovered.count == 1 && recovered[0].id == id && !recovered[0].saved)
        precondition(recovered[0].seconds == 3 && recovered[0].metres == 15 && recovered[0].average == 250)
        precondition(!fm.fileExists(atPath: pending.path))
        let original = try Data(contentsOf: fit)
        precondition(!original.isEmpty && diary.read().map(\.id) == [id])
        let replay = try Data(contentsOf: fit)
        precondition(original == replay)
        print("PASS active journal lock, abrupt process exit, single recovery and stable FIT")
    }

    static func main() throws {
        if CommandLine.arguments.count == 3 {
            let diary = RideDiary(CommandLine.arguments[2])!
            let session = try SensorSession(name: "Tryvann", diary: diary)
            try sample(session, second: 1)
            try sample(session, second: 2)
            try sample(session, second: 3)
            withExtendedLifetime(session) {
                FileHandle.standardOutput.write(Data([1]))
                _ = FileHandle.standardInput.readDataToEndOfFile()
                _exit(23) // No session.end, close or normal app shutdown.
            }
        }
        try fm.createDirectory(at: Installation.cache, withIntermediateDirectories: false)
        let guest = try SensorSession(name: "Tryvann", diary: RideDiary("guest"))
        guest.onComplete = { _, _ in preconditionFailure("Guest entered the upload path") }
        try sample(guest, second: 1)
        try guest.end(normal: true)
        precondition(!fm.fileExists(atPath: guest.directory.path))
        precondition(!fm.fileExists(atPath: Installation.home.appendingPathComponent("Diary").path))
        print("PASS guest cleanup without diary, FIT or completion callback")

        let other = RideDiary(UUID().uuidString)!
        let session = try SensorSession(name: "Tryvann", diary: other)
        var completions = 0
        session.onComplete = { _, log in
            precondition(log.saved && log.seconds == 2)
            completions += 1
        }
        try sample(session, second: 1)
        try sample(session, second: 1, paused: true, connected: false)
        try sample(session, second: 1, paused: true)
        precondition(session.result.seconds == 1 && session.result.metres == 5)
        try sample(session, second: 2)
        try session.end(normal: true)
        try session.end(normal: true)
        precondition(completions == 1 && !fm.fileExists(atPath: session.directory.path))
        let files = [other.url(session.result.id, "json"), other.url(session.result.id, "fit")]
        let before = try files.map { try Data(contentsOf: $0) }
        try interrupt(RideDiary(UUID().uuidString)!)
        let after = try files.map { try Data(contentsOf: $0) }
        precondition(before == after && other.read().map(\.id) == [session.result.id])
        print("PASS pause, reconnect, one completion and independent profile history")
    }
}
