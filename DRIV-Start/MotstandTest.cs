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
    internal static async Task TestMotor() {
        const string flat="11-00-00-00-00-28-20";
        const string start="00 07 "+flat;
        var erg=new MotorFixture{Target=900};
        await erg.Motor.Step();erg.Expect(start);
        var power=erg.Motor.Power;
        power.Configure(50,600,1);
        activePower=power;
        int originalGear=RideBars.Gear;
        try{
            power.Toggle();
            RideBars.Shift(1);
            erg.Time=100;await erg.Motor.Step();erg.Expect("05-9B-00");
            erg.Time=600;await erg.Motor.Step();erg.Expect("");
            RideBars.Shift(-1);
            await erg.Motor.Step();erg.Expect("05-96-00");
            Check(RideBars.Gear==originalGear,"ERG preserves gear");
            power.Toggle();
            erg.Time=700;await erg.Motor.Step();erg.Expect(flat);
            power.Toggle();
            erg.Time=800;await erg.Motor.Step();erg.Expect("05-96-00");
            erg.Target=null;await erg.Motor.Step();
            Check(power.Target==0 && power.Sent==0,"ERG released on pause");
        }finally{activePower=null;}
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
