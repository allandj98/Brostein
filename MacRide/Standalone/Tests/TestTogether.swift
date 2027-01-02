import Foundation

@main enum TogetherTest {
    static func main() throws {
        let args = CommandLine.arguments
        let directory = URL(fileURLWithPath:args[1])
        endpoints()
        try equipment()
        try Trainer.check()
        force()
        try recovery(directory)
        try manualIsolation(directory)
        try privacy(directory)
        try lobby(directory,UInt16(args[2])!,args[3])
    }
    // Keep the Mac launch values in step with the Windows kit and profile.
    static func equipment() throws {
        var kit = MacRideSetup()
        precondition(kit.kg == 90 && kit.arguments.contains("-DrivAero=0.00"))
        kit["Bike"] = 2
        kit["Socks"] = 9
        kit["Jersey"] = 9
        kit.weight = 75
        let saved = try JSONEncoder().encode(kit)
        let restored = try JSONDecoder().decode(MacRideSetup.self, from:saved)
        precondition(restored == kit && restored.arguments.count == 10)
        for value in ["-KitBike=2", "-KitSocks=9", "-KitJersey=9", "-RiderWeight=75", "-DrivAero=22.40"] {
            precondition(restored.arguments.contains(value))
        }
        kit.weight = 900
        kit["Bike"] = 3
        kit["Jersey"] = -1
        kit.choices["Other"] = 42
        precondition(kit.kg == 200 && kit["Bike"] == 0 && kit["Jersey"] == 0)
        precondition(kit.arguments.contains("-DrivAero=1.00"))
        precondition(!kit.arguments.contains("-KitOther=42"))
        print("PASS rider weight, saved kit, TT aero and invalid selection fallback")
    }
    static func endpoints() {
        let suite = "BrosteinTest." + UUID().uuidString
        let defaults = UserDefaults(suiteName:suite)!
        defer { defaults.removePersistentDomain(forName:suite) }
        let bundled = RoomCatalog(host:"127.0.0.1",port:45670,courses:[:])
        let room = PrivateRide(catalog:bundled,preferences:defaults)
        precondition(room.endpoint == nil)
        let first = RoomEndpoint(" Room.Example.org ","443")!
        precondition(first.host == "room.example.org")
        for text in [#"{"port":443,"host":"room.example.org"}"#, #"{"host":"room.example.org", "port":443}"#] {
            precondition(RoomEndpoint.parse(Data(text.utf8)) == first)
        }
        for text in [#"{"host":"room.example.org","port":443,"key":"a"}"#,
                     #"{"host":"room.example.org","port":"443"}"#,
                     #"{"host":"room.example.org","port":443,"port":45670}"#,
                     #"{"host":"room.example.org","port":443.1}"#] {
            precondition(RoomEndpoint.parse(Data(text.utf8)) == nil)
        }
        for host in ["127.0.0.1","localhost","host.local","https://room.example.org","a..b","user@foo.org","host.org/path"] {
            precondition(RoomEndpoint(host,"443") == nil)
        }
        for port in ["0","80","1023","65536","-1","abc"] { precondition(RoomEndpoint(first.host,port) == nil) }
        precondition(room.configure(first))
        let reopened = PrivateRide(catalog:bundled,preferences:defaults)
        precondition(reopened.endpoint == first)
        let next = RoomEndpoint("ride.example.org","45670")!
        reopened.invitation = "ABCDEFGH"
        reopened.hold = true
        precondition(reopened.configure(next) && reopened.endpoint == next)
        precondition(reopened.invitation.isEmpty && !reopened.hold)
        precondition(reopened.configure(nil) && reopened.endpoint == nil)
        precondition(defaults.data(forKey:RoomEndpoint.key) == nil)
        print("PASS manual and imported TLS endpoints, persistence, switch and reset")
    }
    static func force() {
        let grid = WattsRange(Data([0,0,0x08,0x07,5,0]))!
        precondition(grid.limit(182) == 180 && grid.limit(2100) == 1800)
        precondition(WattsRange(Data([100,0,255,0,0,0])) == nil)
        func sample(_ mode:RideMode, _ gear:Int = 12, _ grade:Int = 923, _ rpm:Int = 86) -> RideDemand {
            RideDemand(mode:mode,gear:gear,target:300,grade:grade,difficulty:100,
                       speed:8,cadence:rpm,watts:180,mass:98)
        }
        precondition(sample(.road).road == 923)
        precondition(sample(.road,12,-145).road == -145)
        precondition(sample(.road,12,-900).road == -200)
        precondition(sample(.road,12,3000).road == 1600)
        precondition(sample(.road,1).road < 923 && sample(.road,24).road > 923)
        precondition(RideMotor.command(.road,-145) == [17,0,0,111,255,40,32])
        let controls = RideControls()
        controls.mode = .road
        for _ in 0..<40 { controls.shift(-1) }
        precondition(controls.gear == 1)
        for _ in 0..<40 { controls.shift(1) }
        precondition(controls.gear == 24)
        controls.mode = .erg
        controls.shift(1)
        precondition(controls.target == 185 && controls.gear == 24)
        controls.shift(-1)
        precondition(controls.target == 180)
        var keys = RidePaddles()
        let left = Data([0x23,8,0xff,0xfd,0x0f]), right = Data([0x23,8,0xff,0xdf,0x0f])
        precondition(keys.shift(left) == -1 && keys.shift(left) == 0)
        precondition(keys.shift(right) == 1 && keys.shift(right) == 0)
        precondition(keys.shift(Data([0x23,8,0xff])) == 0)
        var motor = RideMotor()
        var time = 0.0
        func step(_ d:RideDemand?) -> [UInt8]? {
            time += 0.25
            return motor.step(now:time,demand:d,sim:true,grid:grid)
        }
        func ack(_ op:UInt8) {
            motor.acknowledged(true)
            motor.reply(Data([128,op,1]))
        }
        precondition(step(sample(.road)) == [0])
        motor.reply(Data([128,7,1]))
        precondition(step(sample(.road)) == nil)
        motor.reply(Data([128,0,1]))
        precondition(step(sample(.road)) == nil)
        motor.acknowledged(true)
        precondition(step(sample(.road)) == [7])
        ack(7)
        precondition(step(sample(.road)) == RideMotor.command(.road,0))
        ack(17)
        precondition(step(sample(.road)) == nil) // throttle since the last confirmed write
        precondition(step(sample(.road)) == RideMotor.command(.road,50))
        ack(17)
        precondition(step(sample(.erg)) == RideMotor.command(.erg,70))
        ack(5)
        precondition(step(sample(.erg,12,923,20)) == RideMotor.command(.erg,45))
        // Lose power with a write in flight. A quick reconnect cannot replay
        // the old target. Neutral, stop and reset must all complete first.
        precondition(step(nil) == nil)
        ack(5)
        precondition(step(sample(.road)) == RideMotor.command(.road,0))
        ack(17)
        precondition(step(nil) == [8,1])
        ack(8)
        precondition(step(nil) == [1])
        ack(1)
        precondition(step(nil) == nil && motor.idle)
        precondition(step(sample(.road)) == [0])
        time += 2
        precondition(step(sample(.road)) == nil && motor.failed)
        ack(0)
        precondition(step(sample(.erg)) == nil)
        print("PASS synthetic FTMS request, dual acknowledgement, grades, ERG, shifts, power loss, release and timeout")
    }

    static func recovery(_ directory:URL) throws {
        let first = RideDiary(UUID().uuidString,storage:directory)!
        let second = RideDiary(UUID().uuidString,storage:directory)!
        precondition(RideDiary("guest",storage:directory) == nil)
        for (index,diary) in [first,second].enumerated() {
            let log = ResultLog(id:UUID(),started:Date(timeIntervalSince1970:1_800_000_000),route:"Tryvann")
            let handle = try diary.journal(log)
            let watt = index == 0 ? 300 : 180
            for t in [1,2,4] {
                let row = "\(t),\(t*5),\(watt),\(t == 2 ? 0 : 89),\(t == 2 ? 0 : 150),0,650,108000,5000,\(1800000000000+t*1000),1,\(index),98000,\(watt*t*1000)"
                let point = EngineState(row)!
                precondition(point.grade == 650 && point.speed == 5 && point.mass == 98)
                try handle.write(contentsOf:JSONEncoder().encode(point) + Data([10]))
            }
            if index == 0 { try diary.finish(handle,id:log.id,saved:true) }
            else { try handle.write(contentsOf:Data("{partial".utf8)) }
            try handle.close()
            diary.recover()
            diary.recover()
            let records = diary.read()
            precondition(records.count == 1 && records[0].id == log.id && records[0].seconds == 4)
            precondition(records[0].saved == (index == 0) && records[0].average == watt)
            precondition((records[0].assisted == true) == (index == 1))
        }
        precondition(first.read().first?.id != second.read().first?.id)
        print("PASS synthetic journal, truncated tail, two accounts, repeat recovery and one FIT per rider")
    }

    static func manualIsolation(_ directory:URL) throws {
        let owner = UUID().uuidString
        let diary = RideDiary(owner,storage:directory)!
        let other = RideDiary(UUID().uuidString,storage:directory)!
        precondition(RideDiary("guest",storage:directory) == nil)
        func sample(_ time:Int, course:String = "tryvann", group:Bool = false,
                    assisted:Bool = false, watts:UInt32 = 251) -> ManualTestRecord {
            ManualTestRecord(id:UUID(),started:Date(timeIntervalSince1970:1_800_000_000 + Double(time)),
                             course:course,title:"Tryvann",seconds:90,metres:450,watts:watts,
                             ascent:25,group:group,assisted:assisted)
        }
        let first = sample(1), latest = sample(5)
        try diary.saveManual(first)
        try diary.saveManual(sample(2,course:"another-variant"))
        try diary.saveManual(sample(3,group:true))
        try diary.saveManual(sample(4,group:true,assisted:true))
        try diary.saveManual(latest)
        do {
            try diary.saveManual(sample(6,watts:5000))
            fatalError("Invalid manual power accepted")
        } catch {}
        try Data([0]).write(to:diary.url(UUID(),"manualtest"))
        let reopened = RideDiary(owner,storage:directory)!
        let results = reopened.manualTests()
        precondition(results.count == 5 && results.first?.id == latest.id)
        precondition(results.first?.display.average == 251 && results.first?.ascent == 25)
        precondition(!latest.display.saved && reopened.previousTest(latest)?.id == first.id)
        precondition(reopened.previousTest(sample(7,group:true,assisted:true)) == nil)
        precondition(reopened.read().isEmpty && other.manualTests().isEmpty)
        let queue = try RideOutbox(diary:reopened).pending()
        let files = try FileManager.default.contentsOfDirectory(atPath:reopened.folder.path)
        precondition(queue.isEmpty && files.allSatisfy { $0.hasSuffix(".manualtest") })
        let trainer = ResultLog(id:UUID(),started:Date(),route:"Tryvann",seconds:120,metres:550,work:18000,saved:true)
        try reopened.save(trainer)
        precondition(reopened.read().map(\.id) == [trainer.id] && reopened.manualTests().count == 5)
        print("PASS isolated 251 W manual summaries, variants, profiles, trainer diary and upload queue")
    }

    static func privacy(_ directory:URL) throws {
        let fixture = #"{"tag":"AF123456AA","status":true,"routeVisible":true,"allowJoin":true,"training":false,"friends":[],"incoming":[{"tag":"AACCEE0011","name":"Test"}],"boards":[]}"#
        let social = try JSONDecoder().decode(RideFriends.self,from:Data(fixture.utf8))
        let invitation = "AABBCCDD"
        precondition(social.settings == "1101" && social.incoming[0].name == "Test")
        precondition(social.presence(route:"tryvann",invitation:invitation) == "tryvann|AABBCCDD")
        precondition(social.presence(route:"",invitation:invitation) == "|")
        let hidden = fixture.replacingOccurrences(of:"true",with:"false")
        let privateRider = try JSONDecoder().decode(RideFriends.self,from:Data(hidden.utf8))
        precondition(privateRider.presence(route:"tryvann",invitation:invitation).isEmpty)
        let report = IssuePreview(route:invitation,trainer:"Private BLE name",catalog:nil)
        precondition(report.request == ["p_version":"0.5.2.0","p_platform":"macos","p_route":"unknown","p_trainer":"unknown"])
        let diary = RideDiary(UUID().uuidString,storage:directory)!
        let outbox = RideOutbox(diary:diary)
        let log = ResultLog(id:UUID(),started:Date(),route:"Test",seconds:4,metres:20,work:1200,saved:true,assisted:true)
        let receipt = "DRIV1|0|20.000000|0.000000|1.200000|0.000000|4.000000|1\n"
        try Data(receipt.utf8).write(to:directory.appendingPathComponent("ride.ride"))
        let rows = (1...4).map { n in
            "\(n)|\(n*5)|0|\(Double(n)*0.3)|300|89|150|18|108|0|0|85.000|0|0|0|0|-1|-1|0|240\n"
        }
        let stream = directory.appendingPathComponent("ride.stream")
        try Data(rows.dropLast().joined().utf8).write(to:stream)
        do { try outbox.stage(directory,"tryvann",log); preconditionFailure("Truncated stream") }
        catch is CocoaError {}
        let before = try outbox.pending()
        precondition(before.isEmpty)
        try Data(rows.joined().utf8).write(to:stream)
        try outbox.stage(directory,"tryvann",log)
        let pending = try outbox.pending()
        precondition(pending.count == 1)
        let key = pending[0]
        let pair = try outbox.load(key)
        let retry = try outbox.load(key)
        precondition(pair.count == 2 && pair.map(\.raw) == retry.map(\.raw))
        let packets = pair.map(\.request)
        try JSONSerialization.data(withJSONObject:packets).write(to:directory.appendingPathComponent("requests.json"))
        try RideOutbox.gzip(Data(repeating:0x33,count:140000)).write(to:directory.appendingPathComponent("blocks.gz"))
        try outbox.acknowledge(key)
        let after = try outbox.pending()
        precondition(after.isEmpty)
        print("PASS private fields, presence, report preview, incomplete rejection, retry, one committed pair")
    }

    static func lobby(_ directory:URL, _ port:UInt16, _ version:String) throws {
        let file = LiveFile(path:"Norge/DrivData/tryvann.csv",sha256:liveDigest(Data("fixture".utf8)),size:7)
        let plan = CourseFiles(id:"tryvann",start:[file],groups:[],step:0)
        let manifest = LiveManifest(schema:1,sequence:8,source:"test",routes:[],files:[file])
        let snapshot = LiveSnapshot(manifest:manifest,assets:[file.path:file],objects:directory,offline:true)
        let install = Installation(remote:[],root:directory,snapshot:snapshot,plans:["tryvann":plan])
        let course = RoomCourse(version:version,end:6012,loop:false,lines:[file.path:file.sha256])
        let catalog = RoomCatalog(host:"127.0.0.1",port:port,courses:["tryvann":course])
        precondition(!RoomCourse.validName("abc|def") && !RoomCourse.validCode("ABCD1234"))
        precondition(course.measurement("D2|tryvann|7000|3|1|70|210|1",id:"tryvann",hold:false) == nil)
        precondition(course.measurement("D2|tryvann|15|3|1|70|210|0",id:"tryvann",hold:true)?["ready"] as? Bool == false)
        let point = "D2|tryvann|15|3|1|70|251|1"
        precondition(course.measurement(point,id:"tryvann",hold:false)?["ratio"] as? String == "-")
        let shared = course.measurement(point,id:"tryvann",hold:false,weight:90)!
        precondition(shared["ratio"] as? Double == 2.79 && shared["weight"] == nil && shared["kg"] == nil)
        let host = PrivateRide(catalog:catalog)
        let guest = PrivateRide(catalog:catalog)
        let observer = PrivateRide(catalog:catalog)
        precondition(!host.visible && !guest.visible && observer.rides == nil)
        precondition(!host.shareMetrics && host.weightKG.isEmpty)
        host.nickname = "Mac A"
        guest.nickname = "Mac A"
        func wait(_ test:() -> Bool) throws {
            let before = Date().addingTimeInterval(8)
            while Date() < before {
                if test() { return }
                RunLoop.current.run(until:Date().addingTimeInterval(0.05))
            }
            throw InstallIssue("Room deadline exceeded")
        }
        host.open("tryvann",installation:install) { precondition($0 == "tryvann") }
        try wait { host.joined }
        observer.browse()
        try wait { !observer.loading }
        precondition(observer.rides?.isEmpty == true)
        observer.hideRides()
        precondition(observer.rides == nil)
        guest.invitation = " " + host.code.lowercased() + "\n"
        guest.open(nil,installation:install) { precondition($0 == "tryvann") }
        try wait { !guest.loading && !guest.attached }
        precondition(!guest.joined && guest.invitation == host.code && guest.nickname == "Mac A")
        guest.nickname = "Mac B"
        guest.open(nil,installation:install) { precondition($0 == "tryvann") }
        try wait { guest.joined }
        host.hold = true
        guest.hold = true
        var a = false, b = false
        try wait {
            host.engine("D2|tryvann|5|7|1|88|300|1")
            guest.engine("D2|tryvann|2|7|1|89|180|1")
            if let frame = host.nextFrame(), frame.hasPrefix("G2|0|2|"), frame.contains("|Mac B|") { a = true }
            if let frame = guest.nextFrame(), frame.hasPrefix("G2|0|2|"), frame.contains("|Mac A|") { b = true }
            return a && b && host.assisted && guest.assisted
        }
        // A slow first game read must retain the one-time station but never
        // replay that station after the ride has started.
        let late = PrivateRide(catalog:catalog)
        late.nickname = "Mac C"
        late.invitation = host.code
        late.open(nil,installation:install) { precondition($0 == "tryvann") }
        try wait { late.joined }
        late.hold = true
        func update() {
            host.engine("D2|tryvann|5|7|1|88|300|1")
            late.engine("D2|tryvann|0|7|1|89|180|1")
        }
        try wait { update(); return late.assisted }
        let readAfter = Date().addingTimeInterval(1.1)
        try wait { update(); return Date() >= readAfter }
        func checkStation(_ expected:String) throws {
            try wait {
                update()
                guard let frame = late.nextFrame() else { return false }
                let fields = frame.components(separatedBy:"\n")[0].components(separatedBy:"|")
                precondition(fields.count == 7 && fields[1] == "0" && fields[4] == expected)
                return true
            }
        }
        try checkStation("2.000")
        try checkStation("-1")
        late.leave()
        print("PASS reserved name retry and one late placement with delayed game read")
        host.leave(close:true)
        try wait { !guest.joined }
        guest.leave()
        print("PASS two Swift clients with private Node room, code-only route resolution, gate, peer frames, mutual hold and close")

        // A directory request itself never publishes a name. Listing requires
        // both an explicitly listed room and a visible, connected host.
        host.visible = true
        host.shareMetrics = true
        host.visible = false
        precondition(!host.shareMetrics)
        host.visible = true
        host.shareMetrics = true
        host.weightKG = "19"
        host.open("tryvann",installation:install) { _ in preconditionFailure("Invalid mass accepted") }
        precondition(!host.loading && !host.attached)
        host.weightKG = "90,0"
        host.open("tryvann",installation:install) { precondition($0 == "tryvann") }
        try wait { host.joined }
        guest.browse()
        try wait { !guest.loading }
        guard let row = guest.rides?.first else { throw InstallIssue("Expected an open ride") }
        precondition(row.names == ["Mac A"] && row.online == 1 && row.route == "tryvann")
        precondition(row.version == version && row.handle.count == 24 && row.started != true)
        precondition(guest.compatible(row,installation:install))
        let wrong = OnlineRide(route:row.route,version:"old",handle:row.handle,online:1,names:row.names,started:nil)
        precondition(!guest.compatible(wrong,installation:install))
        let bad:[String:Any] = ["handle":row.handle,"route":row.route,"version":version,"online":1,"names":["Bad|name"]]
        precondition(OnlineRide.list(["rides":[bad]]) == nil)
        var badSample = bad
        badSample["names"] = ["Test"]
        badSample["started"] = true
        badSample["stats"] = [["index":1,"m":25,"w":100]]
        precondition(OnlineRide.list(["rides":[badSample]]) == nil)
        guest.open(nil,installation:install,pick:row) { precondition($0 == "tryvann") }
        try wait { guest.joined }
        precondition(guest.invitation.isEmpty && guest.rides == nil && !guest.visible)
        observer.browse()
        try wait { !observer.loading }
        precondition(observer.rides?.first?.online == 2 && observer.rides?.first?.names == ["Mac A"])
        try wait {
            host.engine(point)
            guest.engine("D2|tryvann|9|7|1|88|300|1")
            guard let frame = guest.nextFrame() else { return false }
            return frame.hasPrefix("G2|0|2|") && frame.contains("|251|-|2.79|0")
        }
        observer.browse()
        try wait { !observer.loading }
        guard let current = observer.rides?.first else { throw InstallIssue("Missing ride") }
        precondition(current.stats == [OnlineRide.Sample(index:0,m:15,w:251,ratio:2.79)])
        precondition(current.displayNames.contains("251 W") && !current.displayNames.contains("Mac B"))
        late.visible = true
        late.invitation = host.code
        late.open(nil,installation:install) { precondition($0 == "tryvann") }
        try wait { late.joined }
        observer.browse()
        try wait { !observer.loading }
        guard let stale = observer.rides?.first else { throw InstallIssue("Listed ride disappeared") }
        precondition(stale.online == 3 && stale.names == ["Mac A","Mac C"])
        host.leave(close:true)
        try wait { !guest.joined && !late.joined }
        guest.leave()
        late.leave()
        precondition(!host.visible && !late.visible)
        precondition(!host.shareMetrics && host.weightKG.isEmpty)
        observer.open(nil,installation:install,pick:stale) { _ in preconditionFailure("Closed room selected") }
        try wait { !observer.loading }
        precondition(!observer.attached && observer.rides?.isEmpty == true && !observer.status.isEmpty)
        print("PASS opt-in private list, online counts, hidden names, one-click join, stale ride and revision checks")
    }
}
