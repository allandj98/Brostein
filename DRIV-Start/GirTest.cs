using System;
using System.Diagnostics;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading.Tasks;

partial class DrivSensor {
    static int? ExpectedGrade(GradeRide ride,long when){
        GradeDemand? value=ride.Demand(when);
        return value.HasValue?value.Value.Grade:(int?)null;
    }
    static void CheckRidePaddles(){
        byte[] neutral={35,8,255,255,255,255,15};
        // SF2 samples with upper, middle and lower switches, including analog data.
        byte[][] buttons={
            new byte[]{35,8,255,253,255,255,15,18,6,10,4,8,0,16,0},
            new byte[]{35,8,255,251,255,255,15},
            new byte[]{35,8,255,247,255,255,15},
            new byte[]{35,8,255,223,255,255,15},
            new byte[]{35,8,255,191,255,255,15},
            new byte[]{35,8,255,255,254,255,15}
        };
        int step;
        var pad=new RideBars.Keypad();
        for(int i=0;i<buttons.Length;i++){
            int expected=i<3?-1:1;
            Check(pad.Read(buttons[i],out step) && step==expected,"side button "+i);
            Check(pad.Read(buttons[i],out step) && step==0,"held "+i);
            Check(pad.Read(neutral,out step) && step==0,"release "+i);
        }
        pad=new RideBars.Keypad();
        Check(pad.Read(buttons[4],out step) && step==1 && pad.UpSeen && !pad.DownSeen,"right only");
        Check(!pad.Guidance(false,true).StartsWith("Begge") && pad.Guidance(true,true).Contains("venstre"),"missing left");
        pad.Read(neutral,out step);
        Check(pad.Read(buttons[0],out step) && step==-1 && pad.DownSeen && pad.UpSeen,"upper left after right");
        pad.Read(neutral,out step);
        foreach(var other in new[]{
            new byte[]{35,8,255,254,255,255,15}, // Z
            new byte[]{35,8,255,239,255,255,15}, // power, left
            new byte[]{35,8,255,255,253,255,15}, // power, right
            new byte[]{35,8,255,221,255,255,15}, // both directions
            new byte[]{35,8,255,255,255,255,15,18,6,10,4,8,0,16,22} // brake
        }){
            Check(pad.Read(other,out step) && step==0,"non-shift or conflict");
            pad.Read(neutral,out step);
        }
        pad.BeginLearn();
        pad.Read(buttons[0],out step);pad.Read(neutral,out step);
        pad.Read(buttons[3],out step);pad.Read(neutral,out step);
        Check(pad.Custom && !pad.DownSeen && !pad.UpSeen,"retest custom controls");
        Check(pad.Read(buttons[0],out step) && step==-1 && pad.DownSeen && !pad.UpSeen,"custom left");
    }
    static int CheckSimulation(){
        try{
            Task.Run(new Func<Task>(TestMotor)).GetAwaiter().GetResult();
            TestGears();TestBikeProfiles();return 0;
        }catch(Exception e){Console.Error.WriteLine(e);return 1;}
    }
    static void TestBikeProfiles(){
        // A 90 kg rider at 13 m/s in gear 20. Independent reference values
        // for the six combinations catch missing mass, tyre or aero changes.
        int[,] highGear={{679,718},{681,689},{549,607}};
        byte[,] resistance={{40,130},{55,75},{45,180}};
        var endpoint=new IPEndPoint(IPAddress.Loopback,47639);
        var control=new ProcessStartInfo();
        GradePercent=0;
        BeginForward(control,true,90,RideBike.All[2],true);
        Check(Forward&&gradeRide==null&&control.Arguments=="","passive trainer cannot receive a bike load");
        GradePercent=100;
        RideBars.ResetGear();
        const string neutral="11-00-00-00-00-28-20";
        for(int bike=0;bike<3;bike++)for(int surface=0;surface<2;surface++){
            BeginForward(new ProcessStartInfo(),true,90,RideBike.All[bike],surface==1);
            var ride=gradeRide;
            var header="DRIV,"+ride.Key+",";
            var f=new MotorFixture();
            var motor=new GradeMotor(f.Port,()=>ride.Demand(f.Time),()=>f.Time);
            Action<string> input=road=>{
                ride.Power(f.Time,13);
                Check(ride.Input(Encoding.ASCII.GetBytes(header+road),endpoint,f.Time),"profile input");
                motor.Step().GetAwaiter().GetResult();
            };
            input("0.0");f.Expect("00 07 "+neutral);
            var load=ride.Demand(0).Value;
            byte crr=resistance[bike,surface],cw=(byte)(bike==2?26:32);
            Check(load.Grade==0&&load.Crr==crr&&load.Wind==cw&&load.AtGear(20)==highGear[bike,surface],"bike and surface");
            Check(ride.Input(Encoding.ASCII.GetBytes(header+"0.0,100"),endpoint,0)&&ride.Demand(0).Value.Crr==resistance[bike,1],"gravel segment");
            Check(ride.Input(Encoding.ASCII.GetBytes(header+"0.0"),endpoint,0)&&ride.Demand(0).Value.Crr==crr,"return to selected surface");
            f.Time=499;input("0.0");f.Expect("");
            for(int r=40;r<crr;){
                r=Math.Min(r+50,crr);f.Time+=f.Time==499?1:500;
                input("0.0");f.Expect("11-00-00-00-00-"+r.ToString("X2")+"-"+cw.ToString("X2"));
            }
            if(surface==1){
                // Uphill ramp preserves the new coefficients. Gear 12 stays
                // at exactly 5% even on the highest-resistance surface.
                f.Time+=500;input("5.0");
                f.Expect("11-00-00-32-00-"+crr.ToString("X2")+"-"+cw.ToString("X2"));
                Check(ride.Demand(f.Time).Value.Grade==500,"reference gear");
            }
            input("STOP");
            f.Expect((crr!=40?neutral+" ":"")+"08-01 01");
            EndForward();
        }
    }
    static void CheckGearRange(){
        // Reference: 90 kg rider, 8 kg road bike and dry tarmac. Values
        // below are FTMS grades in hundredths of a percentage point.
        Check(GradeRide.Geared(1600,1,4.5,98)==286,"steep climb in first gear");
        Check(GradeRide.Geared(1000,1,4.5,98)==152,"ten percent climb in first gear");
        Check(GradeRide.Geared(-200,24,4.5,98)==84,"slow descent in high gear");
        Check(GradeRide.Geared(-200,24,8.5,98)==718,"descent in high gear");
        Check(GradeRide.Geared(-200,24,13.5,98)==1600,"high gear still capped");
        foreach(double speed in new[]{0.0,4.5,8.5,13.5,20.0})
        foreach(double mass in new[]{43.0,98.0,208.0})
        foreach(int road in new[]{-200,-25,0,600,1200,1600}){
            int previous=-201;
            for(int gear=1;gear<=24;gear++){
                int load=GradeRide.Geared(road,gear,speed,mass);
                Check(load>=previous && load>=-200 && load<=1600,"bounded gear range");
                Check(gear!=12 || load==road,"neutral gear preserves road grade");
                previous=load;
            }
        }
    }
    static void CheckButtonPriority(){
        var target=new GradeRide(Guid.NewGuid().ToString("N"),100);
        RideBars.ClearKeys();
        try{
            using(var sink=new UdpClient(new IPEndPoint(IPAddress.Loopback,0)))
            using(var tx=new UdpClient(new IPEndPoint(IPAddress.Loopback,0))){
                var dest=(IPEndPoint)sink.Client.LocalEndPoint;
                var from=new IPEndPoint(IPAddress.Loopback,0);
                sink.Client.ReceiveTimeout=1000;
                Action<int,string> expect=(t,payload)=>{
                    target.Buttons(tx,dest,t);
                    var packet=Encoding.ASCII.GetString(sink.Receive(ref from));
                    Check(packet.Length==58 && packet.Substring(39,10)==payload &&
                          packet.Substring(54,4)==t.ToString("X4"),"priority controller edge "+t);
                };
                expect(100,"0000000000");
                target.Buttons(tx,dest,105); // unchanged state must not emit a packet
                RideBars.PublishKeys(1<<8);
                expect(115,"0010000100");
                RideBars.PublishKeys(0);
                expect(130,"0000000000");
                RideBars.PublishKeys(1<<8);
                expect(145,"0010000100");
                RideBars.PublishKeys(1<<8);
                target.Buttons(tx,dest,160); // same hold, no duplicate edge
                expect(195,"0010000000");
                RideBars.PublishKeys(0);
                RideBars.PublishKeys(1<<12);
                RideBars.PublishKeys(0);
                expect(210,"0000001000"); // short tap between local polls
            }
        }finally{RideBars.ClearKeys();}
    }
    static void TestGears(){
        CheckRidePaddles();CheckGearRange();CheckButtonPriority();
        var endpoint=new IPEndPoint(IPAddress.Loopback,47639);
        var manual=new ProcessStartInfo();
        GradePercent=100;BeginForward(manual,false);
        Check(!Forward && gradeRide==null && manual.Arguments=="","manual");
        GradePercent=0;BeginForward(manual,true);
        Check(Forward && gradeRide==null && manual.Arguments=="","measurements only");
        GradePercent=50;BeginForward(manual,true);
        var ride=gradeRide;var header="DRIV,"+ride.Key+",";
        Check(ride.Key.Length==32 && manual.Arguments==" -DrivControl="+ride.Key,"session id");
        Func<string,long,bool> input=(value,now)=>ride.Input(Encoding.ASCII.GetBytes(header+value),endpoint,now);
        foreach(string bad in new[]{"",".","NaN","3,3","17.0","3e1","0.00","0.0 ","+1.0","1","-2.1","00.0","G22","UPP",
                                   ",100","3.0,255","3.0,","3.0,10","STOP,100","DN,100","17.0,100","-2.1,100","000.0"}){
            Check(!input(bad,0),"malformed grade "+bad);
        }
        Check(!ride.Input(Encoding.ASCII.GetBytes(header+"6.0"),new IPEndPoint(IPAddress.Loopback,47638),1) &&
              !ride.Input(Encoding.ASCII.GetBytes(header+"6.0"),new IPEndPoint(IPAddress.Parse("192.0.2.7"),47639),1) &&
              !ride.Input(Encoding.ASCII.GetBytes("DRIV,"+Guid.NewGuid().ToString("N")+",6.0"),endpoint,1),"peer isolation");
        Check(!input("6.0",1) && !ExpectedGrade(ride,1).HasValue,"no power");
        RideBars.ResetGear();ride.Power(1);
        Check(!ExpectedGrade(ride,1).HasValue,"no stale SIM after first power");
        Check(input("6.0",1) && ExpectedGrade(ride,1)==300 && !ExpectedGrade(ride,1501).HasValue,"half and grade timeout");
        Check(input("6.0",2999) && !ExpectedGrade(ride,3001).HasValue,"watts timeout");
        ride.Power(3002);
        Check(!ExpectedGrade(ride,3002).HasValue,"new power must not reactivate a pre-gap SIM request");
        Check(input("STOP",3002) && !ExpectedGrade(ride,3002).HasValue,"pause");
        Check(input("UP",3003) && RideBars.Gear==13 && !ExpectedGrade(ride,3003).HasValue,"preselect");
        Check(input("DN",3004) && RideBars.Gear==12,"shift down");
        Check(input("-2.0",3005) && ExpectedGrade(ride,3005)==-100,"descending");
        Check(input("16.0",3006) && ExpectedGrade(ride,3006)==800,"ceiling");
        Check(input("16.0,100",3006) && ExpectedGrade(ride,3006)==800 && ride.Demand(3006).Value.Crr==130,
              "difficulty scales grade independently of gravel");
        Check(input("-2.0,100",3006) && ExpectedGrade(ride,3006)==-100 && ride.Demand(3006).Value.Crr==130,
              "descending on gravel");
        Check(input("-2.0",3006) && ride.Demand(3006).Value.Crr==40,"asphalt on return");
        ride.Disabled=true;
        Check(!input("UP",3007) && !ExpectedGrade(ride,3007).HasValue,"control disabled");
        EndForward();
        Check(gradeRide==null && !Forward,"game exit");
        GradePercent=100;BeginForward(new ProcessStartInfo(),true);
        Check(gradeRide.Key!=ride.Key && !gradeRide.Input(Encoding.ASCII.GetBytes(header+"6.0"),endpoint,3008),"replay");
        ride=gradeRide;header="DRIV,"+ride.Key+",";
        var keypad=new RideBars.Keypad();
        byte[] right={35,8,255,191,255,255,15},left={35,8,255,251,255,255,15},released={35,8,255,255,255,255,15};
        int step;
        Check(!keypad.Read(new byte[]{35,8,255},out step) &&
              !keypad.Read(new byte[]{35,8,255,191,255,255,15,18,8,0},out step) &&
              !keypad.Read(new byte[]{25,8,0},out step),"invalid bars");
        ride.Power(1);Check(input("7.2",1) && ExpectedGrade(ride,1)==720,"normal gear");
        Check(keypad.Read(right,out step) && step==1,"right");
        RideBars.Shift(step);
        Check(ExpectedGrade(ride,1)>720 && keypad.Read(right,out step) && step==0,"heavier and suppress duplicate");
        Check(keypad.Read(released,out step) && step==0 && keypad.Read(left,out step) && step==-1,"release and left");
        RideBars.Shift(step);RideBars.Shift(-1);
        var mapping=new RideBars.Keypad();
        byte[] buttonA={35,8,239,255,255,255,15},buttonB={35,8,223,255,255,255,15};
        mapping.BeginLearn();
        Check(mapping.Read(buttonA,out step) && step==0 && mapping.Learning==2,"learn down");
        mapping.Read(released,out step);
        Check(mapping.Read(buttonB,out step) && step==0 && mapping.Custom,"learn up");
        mapping.Read(released,out step);
        Check(mapping.Read(buttonA,out step) && step==-1 && mapping.Read(buttonB,out step) && step==1,"custom keys");
        Check(ExpectedGrade(ride,1)<720 && ExpectedGrade(ride,1)>0,"easier");
        for(int i=0;i<40;i++)RideBars.Shift(-1);
        Check(RideBars.Gear==1,"lowest");
        for(int i=0;i<40;i++)RideBars.Shift(1);
        Check(RideBars.Gear==24,"highest");
        foreach(var bike in RideBike.All)foreach(bool gravel in new[]{false,true})foreach(int road in new[]{-200,0,600,1600}){
            int before=-201;
            for(int g=1;g<=24;g++){
                int next=GradeRide.Geared(road,g,9,90+bike.Kg,bike.Rolling(gravel),bike.TrainerDrag);
                Check(next>=before && next>=-200 && next<=1600 && (g!=12 || next==road),"gear series");
                before=next;
            }
        }
        using(var sink=new UdpClient(new IPEndPoint(IPAddress.Loopback,0)))
        using(var tx=new UdpClient(new IPEndPoint(IPAddress.Loopback,0))){
            var dest=(IPEndPoint)sink.Client.LocalEndPoint;
            var from=new IPEndPoint(IPAddress.Loopback,0);sink.Client.ReceiveTimeout=1000;
            ride.Report(tx,dest,10);
            Check(Encoding.ASCII.GetString(sink.Receive(ref from))==header+"G24","HUD");
            ride.Disabled=true;ride.Report(tx,dest,20);
            Check(Encoding.ASCII.GetString(sink.Receive(ref from))==header+"OFF","HUD failure");
        }
        RideBars.ResetGear();
        var fixture=new MotorFixture();
        var live=new GradeRide(ride.Key,100);live.Power(10);
        live.Input(Encoding.ASCII.GetBytes(header+"5.0"),endpoint,10);
        var motor=new GradeMotor(fixture.Port,()=>live.Demand(fixture.Time),()=>fixture.Time);
        fixture.Time=10;motor.Step().GetAwaiter().GetResult();fixture.Expect("00 07 11-00-00-00-00-28-20");
        for(int j=1;j<=10;j++){
            fixture.Time+=500;live.Power(fixture.Time);live.Input(Encoding.ASCII.GetBytes(header+"5.0"),endpoint,fixture.Time);
            motor.Step().GetAwaiter().GetResult();fixture.Expect(BitConverter.ToString(GradeMotor.Simulation(j*50)));
        }
        var upper=new RideBars.Keypad();
        Check(upper.Read(new byte[]{35,8,255,253,255,255,15},out step) && step==-1,"upper left through trainer");
        RideBars.Shift(step);
        Check(RideBars.Gear==11 && ExpectedGrade(live,fixture.Time)<500,"left reduces grade");
        fixture.Time+=99;
        motor.Step().GetAwaiter().GetResult();fixture.Expect("");
        fixture.Time++;
        motor.Step().GetAwaiter().GetResult();fixture.Expect("11-00-00-C2-01-28-20");
        // A keyboard/mouse reversal while the previous shift is still
        // ramping must go back to neutral gearing without a stale step.
        Check(live.Input(Encoding.ASCII.GetBytes(header+"UP"),endpoint,fixture.Time),"reverse");
        fixture.Time+=100;
        motor.Step().GetAwaiter().GetResult();fixture.Expect("11-00-00-F4-01-28-20");
        // A burst that ends at the same gear must produce no trainer write.
        Check(live.Input(Encoding.ASCII.GetBytes(header+"UP"),endpoint,fixture.Time) &&
              live.Input(Encoding.ASCII.GetBytes(header+"DN"),endpoint,fixture.Time),"burst");
        fixture.Time+=100;
        motor.Step().GetAwaiter().GetResult();fixture.Expect("");
        Check(live.Input(Encoding.ASCII.GetBytes(header+"DN"),endpoint,fixture.Time),"down");
        motor.Step().GetAwaiter().GetResult();fixture.Expect("11-00-00-C2-01-28-20");
        live.Input(Encoding.ASCII.GetBytes(header+"STOP"),endpoint,fixture.Time);
        motor.Step().GetAwaiter().GetResult();fixture.Expect("11-00-00-00-00-28-20 08-01 01");
        RideBars.ResetGear();EndForward();
        Console.WriteLine("DRIV PASS / Controller packets, gear 1-24, HUD, grade, dropout, release and generation isolation.");
    }
}
