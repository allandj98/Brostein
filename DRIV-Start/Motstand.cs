using System;
using Forms=System.Windows.Forms;
using System.Diagnostics;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using Windows.Devices.Bluetooth;
using Windows.Devices.Bluetooth.GenericAttributeProfile;

partial class DrivSensor {
    // This setting scales only the physical gradient, never game physics or watts.
    internal static volatile int GradePercent=100;
    internal static volatile string GradeStatus="";
    static volatile GradeRide gradeRide;
    static volatile bool gradeUnavailable;
    static volatile Task gradeWorker;
    // Sample controller/UDP changes once per frame during a controlled ride.
    // This is not the write frequency. GradeMotor gates each acknowledged write.
    const int ControlPollMs=15;
    static void ShowGrade(string message) {
        GradeStatus=message;
        var dispatcher=ui;
        if(dispatcher!=null && !dispatcher.HasShutdownStarted)
            dispatcher.BeginInvoke(new Action(delegate{if(Changed!=null)Changed();}));
    }
    internal static void BeginForward(ProcessStartInfo start,bool trainer,double kg=90,RideBike bike=null,bool gravel=false) {
        EndForward();RideBars.CancelLearn();
        if(!trainer)return;
        var percent=GradePercent;
        if(!gradeUnavailable && (percent==50 || percent==100)){
            var ride=new GradeRide(Guid.NewGuid().ToString("N"),percent,kg,bike,gravel);
            start.Arguments+=" -DrivControl="+ride.Key;
            gradeRide=ride;
        }
        Forward=true;
    }
    internal static void EndForward(){Forward=false;gradeRide=null;}
    internal static void AwaitRelease(){
        // Worker runs on the pool. It does not wait for the WPF dispatcher.
        var job=gradeWorker;
        if(job!=null)try{job.Wait(6500);}catch(AggregateException){}
    }

    // Compare gears using exactly the same terrain and flywheel speed. A
    // simultaneous change in either must never be treated as a quick shift.
    struct GradeDemand {
        internal readonly int Gear;
        readonly int road;
        readonly double speed,kg,drag;
        internal readonly byte Crr;
        // FTMS wind coefficient resolution is 0.01 kg/m.
        internal byte Wind {get{return (byte)Math.Round(drag*100);}}
        internal GradeDemand(int road,int gear,double speed,double kg,byte rolling,double drag){
            this.road=road;Gear=gear;this.speed=speed;this.kg=kg;Crr=rolling;this.drag=drag;
        }
        internal int AtGear(int gear){return GradeRide.Geared(road,gear,speed,kg,Crr,drag);}
        internal int Grade {get{return AtGear(Gear);}}
    }

    // Only a heartbeat from the current local game is a valid target. A
    // deliberate STOP invalidates the previous demand, including during BLE I/O.
    sealed class GradeRide {
        internal readonly string Key;
        readonly string prefix;
        readonly int scale;
        long wattsAt=-10000,gradeAt=-10000,reportAt=-10000;
        int target,shown;
        readonly double kg,drag;
        readonly byte baseCrr,gravelCrr;
        byte rolling;
        double speed=8.5;
        bool stopped=true;
        internal volatile bool Disabled;
        internal GradeRide(string key,int percent,double riderKg=90,RideBike bike=null,bool gravel=false) {
            if(bike==null)bike=RideBike.All[0];
            Key=key;prefix="DRIV,"+key+",";scale=percent;kg=riderKg+bike.Kg;
            rolling=baseCrr=bike.Rolling(gravel);gravelCrr=bike.Rolling(true);drag=bike.TrainerDrag;
        }
        internal void Power(long when,double velocity=8.5){lock(this){wattsAt=when;speed=velocity;}}
        // Resolve the change in wheel force of a virtual transmission into
        // an equivalent FTMS grade. At cog 12 the original grade is untouched.
        // Gravity scales with ratio, aerodynamic power with ratio cubed.
        internal static int Geared(int road,int gear,double speed,double kg,byte rolling=40,double dragCoefficient=.32){
            if(gear==12)return road;
            double ratio=Math.Pow(gear<12?1.095:1.046,gear-12);
            double v=Math.Max(4.5,Math.Min(13.5,speed));
            double drag=.5*1.21*dragCoefficient*v*v/(Math.Max(43,kg)*9.80665)*10000;
            double delta=(ratio-1)*(Math.Max(0,road)+rolling)+(ratio*ratio*ratio-1)*drag;
            return (int)Math.Round(Math.Max(-200,Math.Min(1600,road+delta)));
        }
        internal bool Input(byte[] packet,IPEndPoint from,long when) {
            if(from.Port!=47639 || !IPAddress.Loopback.Equals(from.Address) ||
               packet.Length<=prefix.Length || packet.Length>prefix.Length+8)return false;
            string text=Encoding.ASCII.GetString(packet);
            if(!text.StartsWith(prefix,StringComparison.Ordinal))return false;
            string v=text.Substring(prefix.Length);
            lock(this){
                if(v=="STOP"){stopped=true;gradeAt=when;return true;}
                if(v=="UP" || v=="DN"){
                    if(Disabled || when-wattsAt>=3000)return false;
                    RideBars.Shift(v=="UP"?1:-1);
                    return true; // never count a keyboard event as an active grade
                }
                // Mixed routes use the original ",100" marker for gravel.
                // Treat it as a surface flag, never a raw trainer instruction.
                bool gravel=v.EndsWith(",100",StringComparison.Ordinal);
                if(gravel)v=v.Substring(0,v.Length-4);
                if(v.Length<3 || v.Length>4)return false;
                bool negative=v[0]=='-';
                int pos=negative?1:0,point=v.Length-2;
                if(point<=pos || v[point]!='.' || (point-pos==2 && v[pos]=='0'))return false;
                int n=0;
                for(int i=pos;i<v.Length;i++){
                    if(i==point)continue;
                    if(v[i]<'0'||v[i]>'9')return false;
                    n=n*10+v[i]-'0';
                }
                if(n>(negative?20:160))return false;
                target=(negative?-n:n)*scale/10; // tenths to hundredths of a percent
                rolling=gravel?gravelCrr:baseCrr;
                gradeAt=when;stopped=false;return true;
            }
        }
        internal GradeDemand? Demand(long now) {
            lock(this){
                if(Disabled || stopped || now-wattsAt>=3000 || now-gradeAt>=1500 ||
                   now<wattsAt || now<gradeAt)return null;
                return new GradeDemand(target,RideBars.Gear,speed,kg,rolling,drag);
            }
        }
        internal void Report(UdpClient udp,IPEndPoint game,long now) {
            int g=Disabled?-1:RideBars.Gear;
            if(shown==g && now-reportAt<600)return;
            var msg=Encoding.ASCII.GetBytes(prefix+(g<0?"OFF":"G"+g.ToString("00",System.Globalization.CultureInfo.InvariantCulture)));
            udp.Send(msg,msg.Length,game);reportAt=now;shown=g;
        }
    }

    static void Feedback(UdpClient udp,IPEndPoint game,long now,Measurements data) {
        var ride=gradeRide;
        if(!Forward || ride==null)return;
        ride.Power(data.LastPower,data.RollerSpeed(now));
        if(gradeUnavailable)ride.Disabled=true;
        var from=new IPEndPoint(IPAddress.Loopback,0);
        try{
            for(int i=0;i<32 && udp.Available>0;i++){
                byte[] packet=udp.Receive(ref from);
                ride.Input(packet,from,now);
            }
            ride.Report(udp,game,now);
        } catch(SocketException ex){
            // Windows can return ICMP port-unreachable while UE starts.
            if(ex.SocketErrorCode!=SocketError.ConnectionReset && ex.SocketErrorCode!=SocketError.WouldBlock)
                ride.Disabled=true;
        }
    }

    // The telemetry path never waits for GATT discovery or a control response.
    static async Task RideBluetooth(BluetoothLEDevice device,GattDeviceService service,Measurements data,
                                      UdpClient udp,IPEndPoint game) {
        // Do not interpret an ICMP reply from the still-loading game as a BLE failure.
        try{udp.Client.IOControl(unchecked((int)0x9800000C),new byte[4],null);}
        catch(SocketException){}
        var worker=new GradeWorker();
        var job=worker.RunAsync(device,service);
        gradeWorker=job;
        Exception failure=null;
        try{
            long last=Clock.ElapsedMilliseconds;
            while(Running){
                long now=Clock.ElapsedMilliseconds;
                string line=data.Send(Forward?udp:null,game,now);
                if(line!=null)last=now;
                else if(now-last>12000)throw new Exception("Mangler wattdata. Koble til rulla på nytt.");
                Feedback(udp,game,now,data);
                await Task.Delay(gradeRide!=null?ControlPollMs:80);
            }
        }catch(Exception e){failure=e;}
        worker.End=true;
        await job;
        gradeWorker=null;
        if(failure!=null)throw failure;
    }

    static volatile PowerLock activePower;
    internal static bool ErgShift(int delta){
        var power=activePower;
        return power!=null && power.Adjust(delta,true);
    }

    sealed class PowerLock {
        internal volatile int Target,Sent;
        internal volatile bool Ready,Closed;
        int low,high,step,selected;
        internal bool Configure(int min,int max,int increment){
            if(increment<=0 || max<min)return false;
            low=min+Math.Max(0,(50-min+increment-1)/increment)*increment;
            if(low>Math.Min(600,max))return false;
            high=low+(Math.Min(600,max)-low)/increment*increment;
            step=increment*Math.Max(1,(5+increment-1)/increment);
            selected=low+Math.Max(0,(Math.Min(150,high)-low)/increment)*increment;
            Ready=true;
            return true;
        }
        internal void Reset(){lock(this){Ready=false;Target=Sent=0;}}
        internal void Toggle(){lock(this){if(Ready)Target=Target==0?selected:0;}}
        internal bool Adjust(int direction,bool bar){
            lock(this){
                if(!Ready || (bar && Target==0))return false;
                selected=Math.Max(low,Math.Min(high,selected+direction*step));
                if(Target!=0)Target=selected;
                return true;
            }
        }
        internal void Open(){
            var thread=new Thread(new ThreadStart(Panel));
            thread.IsBackground=true;
            thread.SetApartmentState(ApartmentState.STA);
            thread.Start();
        }
        void Panel(){
            using(var form=new Forms.Form())
            using(var timer=new Forms.Timer()){
                form.Text="DRIV  /  Wattlock";
                form.TopMost=true;
                form.ControlBox=false;
                form.FormBorderStyle=Forms.FormBorderStyle.FixedToolWindow;
                form.ClientSize=new System.Drawing.Size(284,72);
                form.StartPosition=Forms.FormStartPosition.Manual;
                form.Left=16;form.Top=150;
                var label=new Forms.Label{Left=8,Top=7,Width=270,Height=22};
                var down=new Forms.Button{Left=6,Top=32,Width=65,Height=32,Text="-"+step+" W"};
                var up=new Forms.Button{Left=213,Top=32,Width=65,Height=32,Text="+"+step+" W"};
                var toggle=new Forms.Button{Left=73,Top=32,Width=138,Height=32};
                form.Controls.AddRange(new Forms.Control[]{label,down,toggle,up});
                down.Click+=delegate{Adjust(-1,false);};
                up.Click+=delegate{Adjust(1,false);};
                toggle.Click+=delegate{Toggle();};
                timer.Interval=100;
                timer.Tick+=delegate{
                    if(Closed){form.Close();return;}
                    lock(this){
                        form.Visible=Ready;
                        label.Text=(Sent!=Target?"Venter på rulla":Sent==0?"Bakker":"ERG aktiv")+"   |   Mål "+selected+" W";
                        toggle.Text=Target==0?"Lås ERG":"Tilbake til bakker";
                    }
                };
                timer.Start();
                Forms.Application.Run(form);
            }
        }
    }

    sealed class GradeWorker {
        internal volatile bool End;
        GradeRide bound;
        GradeDemand? Desired(){
            if(End || !Running || !Forward || bound==null || gradeRide!=bound)return null;
            return bound.Demand(Clock.ElapsedMilliseconds);
        }
        internal async Task RunAsync(BluetoothLEDevice device,GattDeviceService service){
            using(var link=new FitnessLink(device,service)){
                var motor=new GradeMotor(link.Port,Desired,()=>Clock.ElapsedMilliseconds);
                string warning=null;
                try{
                    ShowGrade("Sjekker om rulla støtter automatisk motstand …");
                    if(!await link.Discover()){
                        gradeUnavailable=true;
                        ShowGrade("Kun målinger. Fant ikke FTMS for bakkesimulering.");
                        return;
                    }
                    bool supported=motor.Power.Configure(link.MinW,link.MaxW,link.StepW);
                    motor.Power.Reset();
                    bool opened=false;
                    ShowGrade("Stigning støttes. DRIV ber om styring ved start.");
                    while(!End && Running){
                        var next=gradeRide;
                        if(bound!=next){
                            await motor.Release();
                            bound=next;
                        }
                        if(link.Port.Lost)throw new InvalidOperationException("Styring mistet. Koble til rulla på nytt.");
                        if(Desired().HasValue && !link.Enabled)await link.Enable();
                        await motor.Step();
                        if(supported && Desired().HasValue){
                            activePower=motor.Power;
                            motor.Power.Ready=true;
                            if(!opened){motor.Power.Open();opened=true;}
                        }
                        await Task.Delay(bound!=null?ControlPollMs:65);
                    }
                }catch(Exception e){
                    warning=e is InvalidOperationException && e.Message.StartsWith("FTMS ")
                        ? e.Message : "Sjekk rulla og koble til på nytt.";
                    if(bound!=null)bound.Disabled=true;
                    gradeUnavailable=true;
                }
                motor.Power.Closed=true;
                if(activePower==motor.Power)activePower=null;
                try{await motor.Release();}
                catch(Exception){warning="Nullstilling ubekreftet. Sjekk rulla.";gradeUnavailable=true;}
                if(warning!=null)ShowGrade("Kun målinger. "+warning);
            }
        }
    }
}
