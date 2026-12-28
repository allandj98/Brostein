using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Threading;

// Reuse the FTMS measurement decoder. No data is sent to the game port
// before the user starts a trainer session. UI state lives on the dispatcher.
partial class DrivSensor {
    internal static volatile bool Forward;
    static Dispatcher ui;
    static TaskCompletionSource<int> chosen;
    internal static Action Changed;
    internal static bool Busy,Paired;
    internal static string Name="", Problem="";
    internal static int Watts,Rpm;
    static int trainerPulse,lastShownPulse;
    static long wattAt=-10000,rpmAt=-10000,pulseAt=-10000;
    static bool lastCadence,lastBelt;
    internal static string[] Devices=new string[0];
    internal static bool Live {get{return Paired && Clock.ElapsedMilliseconds-wattAt<3000;}}
    internal static bool HasCadence {get{return Live && Clock.ElapsedMilliseconds-rpmAt<2400;}}
    internal static int TrainerPulse {get{return Live && Clock.ElapsedMilliseconds-pulseAt<3000?trainerPulse:0;}}
    internal static int Bpm {get{int n=Puls.Bpm;return n>0?n:TrainerPulse;}}
    internal static bool ExpiryChanged(){
        int rate=Bpm;bool cadence=HasCadence,belt=Puls.Live;
        bool redraw=lastCadence!=cadence || lastShownPulse!=rate || lastBelt!=belt;
        lastCadence=cadence;lastShownPulse=rate;lastBelt=belt;
        return redraw;
    }
    internal static void Select(int n) {
        if(chosen==null||n<1||n>Devices.Length)return;
        Name=Devices[n-1];Devices=new string[0];chosen.TrySetResult(n);Changed();
    }
    static Task<int> Pick(List<Candidate> found) {
        var request=new TaskCompletionSource<int>(TaskCreationOptions.RunContinuationsAsynchronously);
        ui.BeginInvoke(new Action(delegate{
            if(Stop){request.TrySetResult(0);return;}
            chosen=request; Devices=found.Select(x=>(x.Name.Length>0?x.Name:"FTMS-rulle")+"  ·  "+(x.Address&65535UL).ToString("X4")).ToArray();Changed();
        }));
        return request.Task;
    }
    static void Connected(){ui.BeginInvoke(new Action(delegate{if(!Stop){Paired=true;Changed();}}));}
    // Called exclusively after Measurements.Packet consumes new FTMS power.
    // Preserve per-field timestamps for the UI so zero RPM remains visible.
    static string RidePacket(int w,int r,int h,long tw,long tr,long th,long now){
        if(ui!=null && !ui.HasShutdownStarted)ui.BeginInvoke(new Action(delegate{
            if(Stop||tw<wattAt)return;
            bool redraw=!Live||Watts!=w||Rpm!=r||trainerPulse!=h;
            Watts=w;Rpm=r;trainerPulse=h;wattAt=tw;rpmAt=tr;pulseAt=th;
            if(redraw)Changed();
        }));
        int bpm=Puls.Bpm;
        return string.Format(CultureInfo.InvariantCulture,"DRIV,{0},{1},{2}",
            w,now-tr<2400?r:-1,bpm>0?bpm:(now-th<3000?h:0));
    }
    internal static void Disconnect(){
        Stop=true;EndForward();Paired=false;wattAt=rpmAt=pulseAt=-10000;Name="";Devices=new string[0];if(chosen!=null)chosen.TrySetResult(0);
    }
    internal static async void Scan(){
        if(Busy)return;
        ui=Dispatcher.CurrentDispatcher; Stop=false;Busy=true;Problem="";GradeStatus="";gradeUnavailable=false;Changed();
        try{await Task.Run(new Func<Task>(Run));}
        catch(Exception e){if(!Stop)Problem=e.Message;}
        finally{Disconnect();chosen=null;Busy=false;Changed();}
    }
    internal static void CheckPulseMerge(int expected){
        var input=new Measurements();
        Check(input.Send(null,null,100)==null,"belt only, no power");
        input.Read(new byte[]{5,0,0,0},120);
        Check(input.Send(null,null,120)==null,"no power after cadence");
        input.Read(new byte[]{65,2,44,1,126},180);
        Check(input.Send(null,null,180)=="DRIV,300,0,"+expected,"belt precedence");
        Check(input.Send(null,null,181)==null,"no retransmission");
        var noRpm=new Measurements();
        noRpm.Read(new byte[]{65,2,44,1,126},200);
        Check(noRpm.Send(null,null,200)=="DRIV,300,-1,"+expected,"unavailable cadence");
    }
    internal static void CheckFreshness(){
        if(ui!=null || Busy || Paired)throw new InvalidOperationException("Expected offline test");
        try{
            Paired=true;Rpm=0;wattAt=Clock.ElapsedMilliseconds;
            Check(!HasCadence,"missing cadence");
            rpmAt=wattAt;
            Check(HasCadence && Rpm==0,"zero cadence");
            rpmAt=wattAt-2400;trainerPulse=130;pulseAt=wattAt-3000;
            Check(!HasCadence && TrainerPulse==0,"independent expiry");
        }finally{Paired=false;trainerPulse=0;wattAt=rpmAt=pulseAt=-10000;}
    }
}
sealed class Outfit {
    internal static readonly string[] Slots={"bike","helmet","glasses","jersey","bibs","gloves","socks","shoes"};
    internal static readonly string[] Labels={"Sykkel","Hjelm","Briller","Trøye","Sykkelbukse","Hansker","Sokker","Sko"};
    internal string Label,A,B,C,Detail;
    internal static Outfit[,] Catalog(string path){
        var o=new Outfit[8,10];
        foreach(string line in File.ReadAllLines(path,Encoding.UTF8).Skip(1)){
            string[] v=line.Split(';');int slot=Array.IndexOf(Slots,v[0]),id=int.Parse(v[1]);
            if(o[slot,id]!=null)throw new Exception("Duplisert utstyr.");
            o[slot,id]=new Outfit{Label=v[2],A=v[3],B=v[4],C=v[5],Detail=v[6]};
        }
        if(o.Cast<Outfit>().Any(i=>i==null))throw new Exception("Ufullstendig utstyrsliste.");
        return o;
    }
}
sealed partial class Rider {
    internal int Paint,Rim,RearRim,ProIndex,WheelIndex;
    internal int Persona;
    internal int[] StudioKit(){return StudioKit(Persona);}
    internal int[] StudioKit(int persona){
        int[] preview=Appearance(persona);
        preview[0]+=10*Paint+1000*Rim+100000*RearRim;
        // Keep the ten-int Studio ABI. The units digit is still the body build.
        if(Ryttervalg.Valid(persona))preview[9]+=10*persona;
        return preview;
    }
    internal void StandardBike(){Paint=Rim=RearRim=ProIndex=WheelIndex=0;}
    internal double Kg=90;
    internal int[] Kit={0,0,0,0,0,0,0,0,185,1};
    internal string Last="tryvann";
    internal int World, Sort;
    internal bool Desc;
    internal string Args(){
        var s=new StringBuilder(" -RiderWeight="+Kg.ToString("0.0",CultureInfo.InvariantCulture)+" -RiderHeight="+Kit[8]+" -RiderBuild="+Kit[9]);
        var worn=Appearance(Persona);
        for(int i=0;i<8;i++){string n=Outfit.Slots[i];s.Append(" -Kit"+char.ToUpperInvariant(n[0])+n.Substring(1)+"="+worn[i]);}
        if(Paint>0)s.Append(" -DrivPaint="+Paint);
        if(Rim>0)s.Append(" -DrivRim="+Rim);
        if(RearRim>0)s.Append(" -DrivRearRim="+RearRim);
        s.Append(" -DrivPersona="+(Ryttervalg.Valid(Persona)?Persona:0));
        return s.ToString();
    }
    internal void Save(string dir){
        string p=Path.Combine(dir,"rytter.txt"),tmp=p+".new";
        File.WriteAllLines(tmp,new[]{Kg.ToString("0.0",CultureInfo.InvariantCulture),string.Join(",",Kit),Last,World.ToString(),Sort.ToString(),Desc?"1":"0",Paint.ToString(),Rim.ToString(),ProIndex.ToString(),WheelIndex.ToString(),RearRim.ToString(),Persona.ToString(),Colours()},Encoding.UTF8);
        if(File.Exists(p))File.Replace(tmp,p,null);else File.Move(tmp,p);
    }
    internal static Rider Read(string dir) {
        var r=new Rider();string p=Path.Combine(dir,"rytter.txt");if(!File.Exists(p))return r;
        var text=File.ReadAllLines(p);if(text.Length<6)return r;
        double kg;if(double.TryParse(text[0],NumberStyles.Float,CultureInfo.InvariantCulture,out kg)&&kg>=35&&kg<=200)r.Kg=kg;
        var items=text[1].Split(',');
        for(int i=0;i<10&&i<items.Length;i++){
            int n;if(int.TryParse(items[i],out n)&&n>=(i==8?135:0)&&n<=(i==8?225:i==9?2:i==1?18:9))r.Kit[i]=n;
        }
        int v;r.Last=text[2];
        if(int.TryParse(text[3],out v)&&v>=0&&v<=3)r.World=v;
        if(int.TryParse(text[4],out v)&&v>=0&&v<=2)r.Sort=v;
        r.Desc=text[5]=="1";
        if(text.Length>=10){
            if(int.TryParse(text[6],out v)&&v>=1&&v<=23)r.Paint=v;
            if(int.TryParse(text[7],out v)&&v>=25&&v<=88)r.Rim=v;
            if(int.TryParse(text[8],out v)&&v>=0&&v<4096)r.ProIndex=v;
            if(int.TryParse(text[9],out v)&&v>=0&&v<4096)r.WheelIndex=v;
            if(text.Length>=11&&int.TryParse(text[10],out v)&&v>=25&&v<=88)r.RearRim=v;
            if(text.Length>=12&&int.TryParse(text[11],out v)&&Ryttervalg.Valid(v))r.Persona=v;
            if(text.Length>=13)r.ReadColours(text[12]);
        }
        return r;
    }
}
sealed partial class Course {
    internal string Id,Title,Region,Type,Project,Data,Photo,Params,Description;
    internal int Length,Ascent;
    internal bool Done,FromCatalog;
    internal string World {get{return Region;}}
    internal bool HasProfile {get{return IsTrack||Length>0&&(FromCatalog||IsIsland?curve!=null:File.Exists(Data));}}
    internal static bool Installed(string folder){
        var bin=Path.Combine(folder,"Binaries","Win64");
        return File.Exists(Path.Combine(folder,"DrivOslo.uproject"))&&File.Exists(Path.Combine(bin,"UnrealEditor-DrivOslo.dll"))&&File.Exists(Path.Combine(bin,"UnrealEditor.modules"));
    }
    internal bool NeedsPack {get{return !IsIsland&&(FromCatalog||!Installed(Project));}}
    static readonly string[] Published = ReadText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Pakkeliste.txt")).Split(',');
    internal bool Ready {get{return IsIsland?IslandInstalled:HasProfile&&(FromCatalog||!NeedsPack||
        (File.Exists(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Online.txt"))&&Published.Contains(World=="Norge"?Id:"solara")));}}
    internal string Km {get{return (Length/1000d).ToString(IsTrack?"0.00":"0.0",CultureInfo.GetCultureInfo("nb-NO"));}}
    internal string NewSession(string dir){return Path.Combine(dir,Id+"_"+Guid.NewGuid().ToString("N"));}
    internal void Check(string dir){
        Done=!IsFree&&Directory.EnumerateFiles(dir,Id+"_*.done").Any(path=>ReadText(path)=="done"&&ReadText(Path.ChangeExtension(path,".ready"))=="ready");
    }
    internal static string ReadText(string p){try{return File.ReadAllText(p,Encoding.UTF8).Trim();}catch(IOException){return "";}}
    internal static List<Course> Load(string root,string dir){
        var list=new List<Course>();
        var oslo=Path.Combine(root,"DRIV-Beta");
        list.Add(new Course{Id="tryvann",Title="Tryvann",Project=oslo,Region="Norge",Type="Klatring",Length=5590,Ascent=380,
            Data=Path.Combine(oslo,"Content","DrivData","tryvann.csv"),Photo="tryvann",Params="",
            Description="Fra Gressbanen forbi Holmenkollbakken til toppen. Automatisk retur."});
        var kong=Path.Combine(root,"DRIV-Kongsveien");
        string stable=Path.Combine(root,"DRIV-Start","Kongsveien");
        if(!Installed(kong)&&Installed(stable))kong=stable;
        if(Directory.Exists(kong)){
            var k=new Course{Id="kongsveien",Title="Kongsveien",Region="Norge",Type="Rundløype",Project=kong,Params="",Photo="kongsveien",
                Data=Path.Combine(kong,"Content","DrivData","kongsveien.csv"),Description="Fra Operaen opp Kongsveien, over Ekeberg og tilbake til Bjørvika."};
            if(File.Exists(k.Data)){
                var samples=File.ReadLines(k.Data).Select(x=>double.Parse(x.Split(',')[2],CultureInfo.InvariantCulture)).ToArray();
                if(samples.Length>3000 && Math.Abs(samples.Last()-samples[0])<10){
                    k.Length=(samples.Length-1)*2;
                    k.Ascent=(int)Math.Round(samples.Zip(samples.Skip(1),(a,b)=>Math.Max(0,b-a)).Sum());
                }
            }
            list.Add(k);
        }
        AddNorway(list,oslo);
        string sol=Path.Combine(root,"Solara"),road=Path.Combine(sol,"Content","DrivData","Solara");
        if(File.Exists(Path.Combine(road,"index.csv"))){
            foreach(var line in File.ReadLines(Path.Combine(road,"index.csv")).Concat(new[]{"10,FTP Hill,1,30738,419"})){
                string[] a=line.Split(',');int n=int.Parse(a[0]);
                list.Add(new Course{Id="s"+n,Title=a[1].Replace("Aguila","Águila"),Region="Solara",Type=n==10?"FTP-test":n<=3?"Kyst":n<=6?"Kupert":"Fjell",
                    Project=sol,Photo="s"+n,Data=Path.Combine(road,n+".csv"),Params=" -Solara="+n+" -RideNow",Length=int.Parse(a[3]),Ascent=int.Parse(a[4]),
                    Description=n==10?"20 minutter med 6 % stigning etter oppvarming og en kort bakke.":n<=3?"Langtur langs kysten med slake høydeforskjeller.":n<=6?"Bølgende terreng med korte bakker og raske utforkjøringer.":"Lang klatring med mål på toppen av fjellet."});
            }
        }
        if(!File.Exists(Path.Combine(root,"Online.txt")))list.AddRange(IslandRoutes(sol));
        foreach(var r in list)r.Check(dir);
        if(File.Exists(Path.Combine(root,"Online.txt"))){
            var catalog=Rutepakker.CachedCatalog();
            if(catalog!=null)list.AddRange(ExtraRoutes(catalog,dir));
        }
        return list;
    }
    internal const string TrackId="ghettodromen";
    internal bool IsTrack {get{return Id==TrackId;}}
    internal static bool IsNorwayAddition(string id){
        return id==TrackId || id=="lysebotn-sirdal" || id=="sirdal-lysebotn" || id=="lysebotn-opp";
    }
    // All three profiles use the same two-metre centreline as the game.
    // Reverse before computing ascent so the descent has its own statistics.
    static double[][] ReadNorwayProfile(string path){
        // A damaged optional profile should never block login or the other worlds.
        try{
            var rows=File.ReadLines(path).Take(35002).Select(row=>row.Split(',').Select(v=>double.Parse(v,CultureInfo.InvariantCulture)).ToArray()).ToArray();
            if(rows.Length<8000||rows.Length>35001||rows.Any(p=>p.Length!=3||p.Any(v=>double.IsNaN(v)||Math.Abs(v)>50000)||Math.Abs(p[2])>1200))return null;
            return rows;
        }catch(IOException){return null;}
         catch(FormatException){return null;}
         catch(OverflowException){return null;}
    }
    static void AddNorway(List<Course> list,string project){
        string path=Path.Combine(project,"Content","DrivData","lysebotn.csv");
        const int climbMetres=7500;
        var points=File.Exists(path)?ReadNorwayProfile(path):null;
        if(points!=null){
            foreach(string id in new[]{"lysebotn-sirdal","sirdal-lysebotn","lysebotn-opp"}){
                bool up=id=="lysebotn-opp",reverse=id=="sirdal-lysebotn";
                var p=up?points.Take(1+climbMetres/2).ToArray():reverse?points.Reverse().ToArray():points;
                var preview=Enumerable.Range(0,620).Select(i=>p[(int)Math.Round(i*(p.Length-1d)/619)]).ToArray();
                list.Add(new Course{Id=id,Title=up?"Lysebotn Opp":reverse?"Sirdal – Lysebotn":"Lysebotn – Sirdal",
                    Region="Norge",Type=up?"Klatring":reverse?"Fjell og utforkjøring":"Fjellovergang",Project=project,
                    Data=path,Photo=id,Params=" -DrivNorge="+id+(up?" -DrivOppMetres="+climbMetres:""),
                    Length=(p.Length-1)*2,Ascent=(int)Math.Round(p.Zip(p.Skip(1),(a,b)=>Math.Max(0,b[2]-a[2])).Sum()),
                    East=preview.Select(a=>a[0]).ToArray(),North=preview.Select(a=>a[1]).ToArray(),curve=preview.Select(a=>a[2]).ToArray(),
                    Description=up?"Fra fjorden gjennom tunnelen og hårnålssvingene til Øygardstøl.":
                        reverse?"Over fjellet fra Sirdal og ned hårnålssvingene til Lysefjorden.":"Fra Lysefjorden via Øygardstøl og over høyfjellet til Sirdal."});
            }
        }
        var track=new Course{Id=TrackId,Title="Ghettodromen",Region="Norge",Type="Velodrom · Valle Hovin",Project=project,
            Photo=TrackId,Params=" -DrivNorge="+TrackId,Length=250,Ascent=0,
            Description="Sykle så mange runder du vil. Klokka tar tiden ved hver passering.",
            East=new double[101],North=new double[101],curve=Enumerable.Repeat(90d,101).ToArray()};
        for(int i=0;i<=100;i++){
            double s=i*2.5, sign=s>=125?-1:1,t=s%125,a=Math.Max(0,Math.Min(Math.PI,(t-26.5)*Math.PI/72));
            track.East[i]=sign*(t<26.5?t:t>98.5?125-t:26.5+72/Math.PI*Math.Sin(a));
            track.North[i]=sign*72/Math.PI*Math.Cos(a);
        }
        list.Add(track);
    }
    internal static List<Course> ExtraRoutes(Rutepakker.Catalog catalog,string dir){
        var courses=new List<Course>();
        foreach(var r in catalog.routes){
            var course=new Course{
                FromCatalog=true,Id=r.id,Project=r.id,Photo=r.id,Title=r.title,Type=r.type,
                Region=r.world=="Oslo"?"Norge":r.world,Description=r.description,Length=r.length,Ascent=r.ascent,
                Params=r.solara==0?"":" -Solara="+r.solara.ToString(CultureInfo.InvariantCulture)+" -RideNow",
                East=r.xyz.Select(p=>p[0]).ToArray(),North=r.xyz.Select(p=>p[1]).ToArray(),
                curve=r.xyz.Select(p=>p[2]).ToArray()
            };
            course.Check(dir);courses.Add(course);
        }
        return courses;
    }
    double[] curve;
    internal double[] East,North;
    internal double[] Curve(){
        if(curve!=null)return curve;
        var xyz=File.ReadAllLines(Data); int count=Math.Min(620,xyz.Length);
        East=new double[count];North=new double[count];
        var y=new double[count];for(int i=0;i<count;i++){
            var v=xyz[(int)Math.Round(i*(xyz.Length-1d)/(count-1))].Split(',');
            East[i]=double.Parse(v[0],CultureInfo.InvariantCulture);
            North[i]=double.Parse(v[1],CultureInfo.InvariantCulture);
            y[i]=double.Parse(v[2],CultureInfo.InvariantCulture);
        }
        return curve=y;
    }
    internal static string Engine(){
        foreach(string root in new[]{Environment.GetEnvironmentVariable("UE_ROOT"),Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile),"Epic Games","UE_5.9"),Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),"Epic Games","UE_5.9")}){
            if(string.IsNullOrEmpty(root))continue;
            string exe=Path.Combine(root,"Engine","Binaries","Win64","UnrealEditor.exe");if(File.Exists(exe))return exe;
        }
        return "";
    }
    internal ProcessStartInfo Launch(Rider rider,string session,bool sensor,bool preview,int watts=250,string folder=null){
        if(IsIsland&&(folder!=null||!IslandInstalled))throw new InvalidDataException("Solerna Island mangler lokale spillfiler.");
        if(!sensor&&!preview&&(watts<0||watts>1800))throw new ArgumentOutOfRangeException("watts");
        string exe;
        if(folder==null){
            exe=Engine();if(exe.Length==0)throw new Exception("Finner ikke Unreal Engine 5.9. Kontroller installasjonen.");
        }else{
            // Wait on the renderer itself. The bootstrap process can exit before the actual ride.
            string bin=Path.Combine(folder,"DrivOslo","Binaries","Win64");
            exe=Path.Combine(bin,"DrivOslo-Win64-Shipping.exe");
            if(!File.Exists(exe))exe=Path.Combine(bin,"DrivOslo.exe");
            if(!File.Exists(exe))throw new InvalidDataException("Ruten mangler Windows-spillet.");
        }
        string cache=@"C:\workspace\DrivFjell\check\UEClipDDC";
        string cmd=folder==null?"\""+Path.Combine(Project,"DrivOslo.uproject")+"\" /Engine/Maps/Entry -game":"/Engine/Maps/Entry -SaveToUserDir";
        cmd+=" -preferNvidia -windowed -ResX=1440 -ResY=810 -NoLiveCoding -NoP4 -NoAnalytics -NoScreenMessages -NoSplash -NoAssetRegistryCacheRead"+Params+rider.Args();
        if(folder==null&&Directory.Exists(cache))cmd+=" -DDC=(InstalledEnginePak,Local) -NoZenAutoLaunch -LocalDataCachePath="+cache;
        if(preview)cmd+=" -DrivPreview";
        else cmd+=" -DrivSession=\""+session+"\""+(sensor?" -DrivSensorOnly":" -DrivManualWatts="+watts);
        return new ProcessStartInfo(exe,cmd){UseShellExecute=false,WorkingDirectory=folder==null?Project:Path.GetDirectoryName(exe)};
    }
}

