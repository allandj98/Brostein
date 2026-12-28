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
            TestGears();return 0;
        }catch(Exception e){Console.Error.WriteLine(e);return 1;}
    }
    static void TestGears(){
        CheckRidePaddles();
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
        foreach(string bad in new[]{"",".","NaN","3,3","17.0","3e1","0.00","0.0 ","+1.0","1","-2.1","00.0","G22","UPP"}){
            Check(!input(bad,0),"malformed grade "+bad);
        }
        Check(!ride.Input(Encoding.ASCII.GetBytes(header+"6.0"),new IPEndPoint(IPAddress.Loopback,47638),1) &&
              !ride.Input(Encoding.ASCII.GetBytes(header+"6.0"),new IPEndPoint(IPAddress.Parse("192.0.2.7"),47639),1) &&
              !ride.Input(Encoding.ASCII.GetBytes("DRIV,"+Guid.NewGuid().ToString("N")+",6.0"),endpoint,1),"peer isolation");
        Check(input("6.0",1) && !ExpectedGrade(ride,1).HasValue,"no power");
        RideBars.ResetGear();ride.Power(1);
        Check(ExpectedGrade(ride,1)==300 && !ExpectedGrade(ride,1501).HasValue,"half and grade timeout");
        Check(input("6.0",2999) && !ExpectedGrade(ride,3001).HasValue,"watts timeout");
        ride.Power(3002);
        Check(input("STOP",3002) && !ExpectedGrade(ride,3002).HasValue,"pause");
        Check(input("UP",3003) && RideBars.Gear==13 && !ExpectedGrade(ride,3003).HasValue,"preselect");
        Check(input("DN",3004) && RideBars.Gear==12,"shift down");
        Check(input("-2.0",3005) && ExpectedGrade(ride,3005)==-100,"descending");
        Check(input("16.0",3006) && ExpectedGrade(ride,3006)==800,"ceiling");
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
        foreach(int road in new[]{-200,0,600,1600}){
            int before=-201;
            for(int g=1;g<=24;g++){
                int next=GradeRide.Geared(road,g,9,99);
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
