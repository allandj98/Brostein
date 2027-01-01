using System;
using System.Collections.Generic;
using System.Threading.Tasks;

partial class DrivSensor {
    // No radio, scanner, UI, game or user profile. The fake trainer returns
    // the FTMS indication independently of the ATT write result.
    sealed class MotorFixture {
        internal readonly FitnessPort Port;
        internal readonly GradeMotor Motor;
        internal long Time;
        internal int? Target;
        internal int Gear=12;
        internal byte Crr=40;
        internal Func<byte[],byte> Result;
        readonly List<string> writes = new List<string>();

        internal MotorFixture() {
            Port = new FitnessPort(Write);
            Motor = new GradeMotor(Port, () => Target.HasValue?
                new GradeDemand(Target.Value,Gear,8.5,99,Crr,.32):(GradeDemand?)null, () => Time);
        }
        Task<bool> Write(byte[] b) {
            writes.Add(BitConverter.ToString(b));
            byte result = Result == null ? (byte)1 : Result(b);
            Port.Indication(new byte[]{0x80,b[0],result});
            return Task.FromResult(true);
        }
        internal void Clear(){writes.Clear();}
        internal void Expect(string expected) {
            string actual = string.Join(" ",writes);
            Check(expected == actual,"motor: expected ["+expected+"], got ["+actual+"]");
            writes.Clear();
        }
    }
    static async Task MotorRefused(Func<Task> operation,string note) {
        try { await operation(); }
        catch(InvalidOperationException) { return; }
        Check(false,note);
    }
    static async Task MotorTimeout(FitnessPort port,string note) {
        bool expired=false;
        try { await port.Command(GradeMotor.Simulation(50)); }
        catch(TimeoutException) { expired=true; }
        Check(expired && port.Uncertain,note);
        port.Indication(new byte[]{0x80,0x11,1});
        await MotorRefused(()=>port.Command(0),"late result reopened port");
    }
    static async Task TestPower(){
        var grid=PowerGrid.Decode(new byte[]{20,0,220,5,5,0});
        Check(grid!=null && grid.Limit(1)==20 && grid.Limit(257)==255 && grid.Limit(1800)==1500,"FTMS watt range");
        Check(PowerGrid.Decode(null)==null && PowerGrid.Decode(new byte[]{20,0,5,0,1,0})==null &&
            PowerGrid.Decode(new byte[]{0,0,200,0,0,0})==null &&
            PowerGrid.Decode(new byte[]{100,0,200,0,1,0})==null,"reject malformed and unsafe ranges");
        Check(!FitnessLink.SupportsPower(null) && !FitnessLink.SupportsPower(new byte[]{0,0,0,0,8}) &&
            !FitnessLink.SupportsPower(new byte[]{0,0,0,0,4,32,0,0}) &&
            FitnessLink.SupportsPower(new byte[]{0,0,0,0,8,0,0,0}),"power target feature");
        var target=new GradeRide("offline",100);
        var origin=new System.Net.IPEndPoint(System.Net.IPAddress.Loopback,47639);
        var f=new MotorFixture();
        var motor=new GradeMotor(f.Port,()=>target.Demand(f.Time),()=>f.Time);
        Func<string,bool> send=x=>target.Input(System.Text.Encoding.ASCII.GetBytes("DRIV,offline,"+x),origin,f.Time);
        foreach(string reject in new[]{"E,0","E-1,0","E0,1","E500,2","E1801,1","E999,1x","E050,0","E3e2,1"})
            Check(!send(reject),"reject "+reject);
        target.Power(0,8.5,84,200);Check(send("E420,0"),"ERG heartbeat");
        await motor.Step();f.Expect(""); // never write against an unverified trainer
        motor.Grid=grid;
        await motor.Step();f.Expect("00 07 05-46-00");
        f.Time=200;await motor.Step();f.Expect("05-5A-00"); // 90 W
        for(int i=0;i<20;i++){
            f.Time+=200;target.Power(f.Time,8.5,84,300);send("E420,0");await motor.Step();
            Check(motor.Applied<=420,"overshoot");
        }
        Check(motor.Applied==420,"ERG target");
        f.Clear();
        f.Time+=200;send("E200,1");await motor.Step();f.Expect("05-8B-01"); // 395 W (25 W maximum after a stable hold)
        f.Time+=10;target.Power(f.Time,8.5,36,340);await motor.Step();f.Expect("05-2D-00");
        Check(motor.Relief,"cadence relief");
        f.Time+=250;target.Power(f.Time,8.5,46,150);await motor.Step();f.Expect("");
        f.Time+=250;target.Power(f.Time,8.5,57,150);await motor.Step();f.Expect("05-46-00");
        Check(!motor.Relief,"cadence recovery");
        send("6.0");await motor.Step();f.Expect("11-00-00-00-00-28-20");
        Check(motor.Applied==0,"back to SIM");
        send("E150,0");await motor.Step();f.Expect("05-46-00");
        send("STOP");await motor.Step();f.Expect("11-00-00-00-00-28-20 08-01 01");
        Check(motor.Applied==0,"no active target on pause");
        send("E800,0");await motor.Step();f.Expect("00 07 05-46-00");
        f.Time+=1500;await motor.Step();f.Expect("11-00-00-00-00-28-20 08-01 01");
        f.Time+=1600;Check(!send("E300,0"),"no ERG command with stale watts");await motor.Step();f.Expect("");
        target.Power(f.Time,8.5,-1,0);motor.CanSim=false;
        await motor.Step();f.Expect(""); // restored telemetry alone must stay passive
        Check(send("E300,0"),"fresh command after dropout");
        target.Inhibit();await motor.Step();f.Expect(""); // selected external meter disappeared
        target.Power(f.Time,8.5,-1,0);await motor.Step();f.Expect("");
        Check(send("E300,0"),"fresh command after meter resumes");
        await motor.Step();f.Expect("00 07 05-2D-00");
        send("4.0");await motor.Step();f.Expect("05-14-00 08-01 01");
        target.Power(f.Time,8.5,-2,200);send("E300,0");
        f.Result=b=>(byte)(b[0]==5?3:1);
        await MotorRefused(motor.Step,"rejected watt target");
        Check(motor.Applied==0,"rejected target not confirmed");
        int held,edges,serial;
        RideBars.ClearKeys();RideBars.PublishKeys(4096);RideBars.PublishKeys(4096);
        RideBars.Snapshot(out held,out edges,out serial);
        Check(held==4096 && edges==4096,"right paddle press");
        RideBars.Snapshot(out held,out edges,out serial);
        Check(held==4096 && edges==0,"held vs rising edge");
        RideBars.PublishKeys(0);RideBars.PublishKeys(16);RideBars.PublishKeys(0);
        RideBars.Snapshot(out held,out edges,out serial);
        Check(held==0 && edges==16,"short tap");
        Console.WriteLine("U2 PASS / ERG, range, SIM, soft start, cadence guard, pause, dropout, buttons.");
    }
    internal static async Task TestMotor() {
        await TestPower();
        const string flat="11-00-00-00-00-28-20";
        const string start="00 07 "+flat;
        Check(!FitnessLink.SupportsSimulation(null) &&
              !FitnessLink.SupportsSimulation(new byte[]{0,0,0,0,0,32,0}) &&
              !FitnessLink.SupportsSimulation(new byte[]{255,255,255,255,255,223,255,255}) &&
               FitnessLink.SupportsSimulation(new byte[]{0,0,0,0,0,32,0,0}),"simulation feature bit");
        Check(BitConverter.ToString(GradeMotor.Simulation(500))=="11-00-00-F4-01-28-20" &&
              BitConverter.ToString(GradeMotor.Simulation(-125))=="11-00-00-83-FF-28-20" &&
              BitConverter.ToString(GradeMotor.Simulation(int.MinValue))=="11-00-00-38-FF-28-20" &&
              BitConverter.ToString(GradeMotor.Simulation(int.MaxValue))=="11-00-00-40-06-28-20",
              "signed little-endian simulation and limits");

        var f=new MotorFixture();
        await f.Motor.Step(); f.Expect("");
        f.Target=700; await f.Motor.Step(); f.Expect(start);
        f.Time=499; await f.Motor.Step(); f.Expect("");
        f.Time=500; await f.Motor.Step(); f.Expect("11-00-00-32-00-28-20");
        f.Time=7000; await f.Motor.Step(); f.Expect("11-00-00-64-00-28-20");
        f.Target=-25;
        f.Time=7500; await f.Motor.Step(); f.Expect("11-00-00-32-00-28-20");
        f.Time=8000; await f.Motor.Step(); f.Expect(flat);
        f.Time=8500; await f.Motor.Step(); f.Expect("11-00-00-E7-FF-28-20");
        f.Time=9000; await f.Motor.Step(); f.Expect("");
        f.Target=null;
        await f.Motor.Step(); f.Expect(flat+" 08-01 01");
        await f.Motor.Release(); f.Expect("");
        f.Target=400; await f.Motor.Step(); f.Expect(start);
        await f.Motor.Release(); f.Expect("08-01 01");

        // A 0.9% rise and the road bike's 40 -> 130 Crr transition
        // must share the normal terrain ramp, even when changing together.
        var surface=new MotorFixture{Target=90,Crr=130};
        await surface.Motor.Step();surface.Expect(start);
        surface.Time=500;await surface.Motor.Step();surface.Expect("11-00-00-00-00-5A-20");
        surface.Time=1000;await surface.Motor.Step();surface.Expect("11-00-00-0A-00-82-20");
        surface.Time=1500;await surface.Motor.Step();surface.Expect("11-00-00-3C-00-82-20");
        surface.Time=2000;await surface.Motor.Step();surface.Expect("11-00-00-5A-00-82-20");
        surface.Crr=40;
        surface.Time=2500;await surface.Motor.Step();surface.Expect("11-00-00-5A-00-50-20");
        surface.Time=3000;await surface.Motor.Step();surface.Expect("11-00-00-5A-00-28-20");
        await surface.Motor.Release();surface.Expect(flat+" 08-01 01");

        // A gear selected before starting is part of the gentle startup.
        var preset=new MotorFixture{Gear=22,Target=1200};
        await preset.Motor.Step(); preset.Expect(start);
        preset.Time=499; await preset.Motor.Step(); preset.Expect("");
        preset.Time=500; await preset.Motor.Step(); preset.Expect("11-00-00-32-00-28-20");
        preset.Time=999; await preset.Motor.Step(); preset.Expect("");
        await preset.Motor.Release();preset.Expect(flat+" 08-01 01");

        // Changing gear and terrain together cannot use the faster rate to
        // cover the entire hill. Only the ratio change is accelerated.
        var mixed=new MotorFixture{Gear=12,Target=0};
        await mixed.Motor.Step(); mixed.Expect(start);
        mixed.Target=1200;mixed.Gear=13;
        mixed.Time=100;await mixed.Motor.Step();mixed.Expect("11-00-00-32-00-28-20");
        int diff=GradeRide.Geared(1200,13,8.5,99)-1200;
        Check(diff>50 && diff<100,"grade fixture");
        mixed.Time=200;await mixed.Motor.Step();mixed.Expect(BitConverter.ToString(GradeMotor.Simulation(diff)));
        mixed.Time=699;await mixed.Motor.Step();mixed.Expect("");
        mixed.Time=700;await mixed.Motor.Step();mixed.Expect(BitConverter.ToString(GradeMotor.Simulation(diff+50)));
        mixed.Target=null;mixed.Gear=19;mixed.Time=701;
        await mixed.Motor.Step();mixed.Expect(flat+" 08-01 01");

        // A changing road can supersede the remainder of a shift.
        var crest=new MotorFixture{Target=0};
        await crest.Motor.Step();crest.Expect(start);
        crest.Time=100;crest.Gear=16;await crest.Motor.Step();
        crest.Expect("11-00-00-32-00-28-20");
        crest.Target=-200;crest.Time=200;await crest.Motor.Step();crest.Expect("");
        crest.Time=600;await crest.Motor.Step();crest.Expect(flat);
        await crest.Motor.Release();crest.Expect("08-01 01");

        // A STOP during acquisition must prevent subsequent Start and load.
        var stop=new MotorFixture{Target=800};
        stop.Result=b=>{if(b[0]==0)stop.Target=null;return 1;};
        await stop.Motor.Step(); stop.Expect("00 "+flat+" 01");
        var denied=new MotorFixture{Target=800};
        denied.Result=b=>5;
        await MotorRefused(denied.Motor.Step,"denied control");
        await denied.Motor.Release(); denied.Expect("00");
        Check(denied.Port.Lost,"control rejection not latched");
        var busy=new MotorFixture{Target=800};
        busy.Result=b=>(byte)(b[0]==7 ? 4 : 1);
        await busy.Motor.Step(); busy.Expect(start);
        busy.Time=500;
        busy.Result=b=>(byte)(b[0]==0x11 ? 3 : 1);
        await MotorRefused(busy.Motor.Step,"grade rejected");
        busy.Expect("11-00-00-32-00-28-20");
        await busy.Motor.Release(); busy.Expect("01");

        // Only one in-flight operation. Neither a wrong opcode, a truncated
        // packet nor a successful ATT write alone acknowledges the operation.
        var port=new FitnessPort(b=>Task.FromResult(true));
        var pending=port.Command(0);
        port.Indication(new byte[]{0x80,7,1});
        port.Indication(new byte[]{0x80,0});
        port.Indication(new byte[]{0x81,0,1});
        await MotorRefused(()=>port.Command(7),"overlapping control writes");
        Check(!pending.IsCompleted,"malformed or unrelated indication accepted");
        port.Indication(new byte[]{0x80,0,1});
        Check(await pending==1,"control acknowledgement");
        pending=port.Command(7);
        port.Status(new byte[]{0xff});
        Check(await pending==5 && port.Lost,"revocation during command");
        await MotorRefused(()=>port.Command(0),"control after revocation");
        port=new FitnessPort(b=>Task.FromResult(true));
        port.Releasing=true;
        port.Status(new byte[]{1});
        port.Status(new byte[]{255});
        Check(!port.Lost,"expected reset status during release");
        port.Status(new byte[]{3});
        Check(port.Lost,"safety stop during release");
        await MotorTimeout(new FitnessPort(b=>Task.FromResult(true),25),"missing indication");
        var stalled=new TaskCompletionSource<bool>();
        var stuck=new FitnessPort(b=>stalled.Task,25);
        await MotorTimeout(stuck,"stalled ATT write");
        stalled.TrySetResult(true);
        Console.WriteLine("FTMS PASS / Offline trainer control, ramp, release, refusal and timeout.");
    }
}
