using System;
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
    internal static volatile bool CanPower,CanSim;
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
        int held,edges,revision;
        RideBars.Snapshot(out held,out edges,out revision);
        var percent=GradePercent;
        if((!gradeUnavailable && (percent==50 || percent==100)) || RideBars.Paired){
            var ride=new GradeRide(Guid.NewGuid().ToString("N"),percent,kg,bike,gravel);
            start.Arguments+=" -DrivControl="+ride.Key;
            if(percent==0 || gradeUnavailable)ride.Disabled=true;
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
        internal readonly int Gear,Watts,Rpm,Measured;
        internal readonly bool Smooth;
        // A stopped crank must shed load even if the flywheel still spins.
        // -1 = no cadence sensor. -2 = a previously supplied value expired.
        internal bool Slow(bool recovering){
            return Rpm==-1 ? Measured<10 : Rpm<(recovering?50:40);
        }
        readonly int road;
        readonly double speed,kg,drag;
        internal readonly byte Crr;
        // FTMS wind coefficient resolution is 0.01 kg/m.
        internal byte Wind {get{return (byte)Math.Round(drag*100);}}
        internal GradeDemand(int road,int gear,double speed,double kg,byte rolling,double drag,int watts=0,bool smooth=false,int rpm=-1,int measured=0){
            Watts=watts;Smooth=smooth;Rpm=rpm;Measured=measured;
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
        int target,shown,watts,rpm=-1,measured;
        bool smooth;
        long buttonAt=-10000;
        int buttonRevision=-1;
        internal volatile GradeMotor LiveMotor;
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
        internal void Power(long when,double velocity=8.5,int cadence=-1,int actual=0){
            lock(this){
                // After a radio gap only a NEW game heartbeat can re-arm
                // resistance. A late sample must never restore the old ERG load.
                if(when<wattsAt || when-wattsAt>=3000)stopped=true;
                wattsAt=when;speed=velocity;rpm=cadence;measured=actual;
            }
        }
        internal void Inhibit(){lock(this){stopped=true;}}
        // Resolve the change in wheel force of a virtual transmission into
        // an equivalent FTMS grade. At cog 12 the original grade is untouched.
        // Gravity scales with ratio, aerodynamic power with ratio cubed.
        internal static int Geared(int road,int gear,double speed,double kg,byte rolling=40,double dragCoefficient=.32){
            if(gear==12)return road;
            // Keep the established centre (11..20, reference 12). Space
            // the outer cogs progressively wider so first gear is about
            // 0.22x and the last about 1.92x. The FTMS ramp and both
            // physical limits remain independent of the selected ratio.
            double ratio=Math.Pow(gear<12?1.095:1.046,gear-12);
            int low=Math.Max(0,11-gear),high=Math.Max(0,gear-20);
            if(low>0)ratio*=Math.Pow(.995,low*low);
            if(high>0)ratio*=Math.Pow(1.007,high*high);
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
                if(Disabled || when<wattsAt || when-wattsAt>=3000){
                    stopped=true;
                    return false;
                }
                if(v=="UP" || v=="DN"){
                    RideBars.Shift(v=="UP"?1:-1);
                    return true; // never count a keyboard event as an active grade
                }
                // E<watts>,<smooth>. Always require a fresh signed-in ride
                // heartbeat and a separate recent measurement in Demand().
                if(v.Length>=4 && v.Length<=7 && v[0]=='E' && v[1]!='0' && v[v.Length-2]==',' &&
                        (v[v.Length-1]=='0' || v[v.Length-1]=='1')){
                    int w=0;
                    for(int i=1;i<v.Length-2;i++){
                        if(v[i]<'0' || v[i]>'9')return false;
                        w=w*10+v[i]-'0';
                    }
                    if(w<1 || w>1800)return false;
                    watts=w;smooth=v[v.Length-1]=='1';stopped=false;gradeAt=when;
                    return true;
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
                watts=0;
                target=(negative?-n:n)*scale/10; // tenths to hundredths of a percent
                rolling=gravel?gravelCrr:baseCrr;
                gradeAt=when;stopped=false;return true;
            }
        }
        internal GradeDemand? Demand(long now) {
            lock(this){
                if(Disabled || stopped || now-wattsAt>=3000 || now-gradeAt>=1500 ||
                   now<wattsAt || now<gradeAt)return null;
                return new GradeDemand(target,RideBars.Gear,speed,kg,rolling,drag,watts,smooth,rpm,measured);
            }
        }
        // Separate from power packets. An active handlebar can never keep a
        // stale trainer session alive. Edges survive a quick tap between polls.
        internal void Buttons(UdpClient udp,IPEndPoint game,long now){
            // Forward a fresh press or release on the next local poll.
            // The periodic status heartbeat is unchanged. No extra GATT
            // commands are sent here. GradeMotor still waits for each ACK.
            if(now-buttonAt<50 && buttonRevision==RideBars.ButtonRevision)return;
            var m=LiveMotor;
            int applied=Disabled || m==null?0:m.Applied;
            int flags=(CanPower&&!Disabled?1:0)|(m!=null&&m.Relief&&!Disabled?2:0)|
                (CanSim&&!Disabled?4:0)|(RideBars.Paired?8:0);
            int held,edges,id;
            RideBars.Snapshot(out held,out edges,out id);
            buttonRevision=id;
            string body=string.Format(System.Globalization.CultureInfo.InvariantCulture,
                "U{0:X5}{1:X5}{2:X4}{3:X1}{4:X4}",held,edges,applied,flags,(int)now&65535);
            var bytes=Encoding.ASCII.GetBytes(prefix+body);
            udp.Send(bytes,bytes.Length,game);buttonAt=now;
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
        int rpm,w;data.Spin(now,out rpm,out w);
        ride.Power(data.LastPower,data.RollerSpeed(now),rpm,w);
        if(gradeUnavailable)ride.Disabled=true;
        var from=new IPEndPoint(IPAddress.Loopback,0);
        try{
            for(int i=0;i<32 && udp.Available>0;i++){
                byte[] packet=udp.Receive(ref from);
                ride.Input(packet,from,now);
            }
#if BROSTEIN_SERVICE
            if(ExternalPower && CyclingSensor.Power.Watts<0)ride.Inhibit();
#endif
            ride.Report(udp,game,now);
            ride.Buttons(udp,game,now);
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
                // An independent power meter can have a slower reporting cadence.
                // Distinguish a quiet outgoing stream from stale FTMS measurements.
                if(line!=null || data.LastPower>last)last=now;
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

    sealed class GradeWorker {
        internal volatile bool End;
        GradeRide bound;
        GradeDemand? Desired(){
            if(End || !Running || !Forward || bound==null || gradeRide!=bound)return null;
#if BROSTEIN_SERVICE
            if(ExternalPower && CyclingSensor.Power.Watts<0){bound.Inhibit();return null;}
#endif
            return bound.Demand(Clock.ElapsedMilliseconds);
        }
        internal async Task RunAsync(BluetoothLEDevice device,GattDeviceService service){
            CanPower=CanSim=false;
            using(var link=new FitnessLink(device,service)){
                var motor=new GradeMotor(link.Port,Desired,()=>Clock.ElapsedMilliseconds);
                string warning=null;
                try{
                    ShowGrade("Sjekker om rulla støtter automatisk motstand …");
                    if(!await link.Discover()){
                        gradeUnavailable=true;
                        ShowGrade("Kun målinger. Fant ikke FTMS-styring.");
                        return;
                    }
                    motor.CanSim=CanSim=link.Sim;motor.Grid=link.Grid;CanPower=link.Grid!=null;
                    ShowGrade(CanPower?(CanSim?"Rulla støtter SIM og ERG.":"Kun ERG. SIM gir målinger uten motstand."):
                        "SIM støttes. ERG krever bekreftet wattområde.");
                    while(!End && Running){
                        var next=gradeRide;
                        if(bound!=next){
                            await motor.Release();
                            bound=next;
                            if(bound!=null)bound.LiveMotor=motor;
                        }
                        if(link.Port.Lost)throw new InvalidOperationException("Styring mistet. Koble til rulla på nytt.");
                        var want=Desired();
                        if(want.HasValue && (want.Value.Watts>0?CanPower:CanSim) && !link.Enabled)await link.Enable();
                        await motor.Step();
                        await Task.Delay(bound!=null?ControlPollMs:65);
                    }
                }catch(Exception e){
                    warning=e is InvalidOperationException && e.Message.StartsWith("FTMS ")
                        ? e.Message : "Sjekk rulla og koble til på nytt.";
                    CanPower=CanSim=false;
                    if(bound!=null)bound.Disabled=true;
                    gradeUnavailable=true;
                }
                try{await motor.Release();}
                catch(Exception){warning="Nullstilling ubekreftet. Sjekk rulla.";gradeUnavailable=true;}
                if(warning!=null)ShowGrade("Kun målinger. "+warning);
            }
        }
    }
}
