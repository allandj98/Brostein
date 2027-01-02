using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Threading;
using System.Windows.Forms;
using System.Reflection;
[assembly: AssemblyVersion("0.5.2.0")]
[assembly: AssemblyProduct("Brostein")]
[assembly: AssemblyTitle("Brostein")]
static class Program {
    internal static string[] args;
    internal static string Arg(string name){return args.FirstOrDefault(x=>x.StartsWith(name,StringComparison.OrdinalIgnoreCase))??"";}
    internal static string Value(string name){string val=Arg(name+"=");return val==""?"":val.Substring(name.Length+1);}
    internal static bool qa;
    internal static string Route(Store s){
        string route=Environment.GetEnvironmentVariable("DRIV_5A_ROUTE")??Value("--route");
        string[] keys={"Sorkedalen","Enebakk","Maridalen","DawnPatrol","Ring3","Oslo3Kings","OsloSpesial","HamarGasbu","HamarTangen","TorroxFrigiliana","TorroxCompeta","TorroxGranVuelta","RvvBlue","RvvYellow","RvvRed","CalpeCosta","CalpeVall","CalpeRates"};
        string[] ids={"sorkedalen","enebakk","maridalen","dawn-patrol","ring3","oslo-3-kings","oslo-spesial","hamar-gasbu","hamar-tangen","torrox-frigiliana","torrox-competa","torrox-gran-vuelta","rvvblue","rvvyellow","rvvred","calpecosta","calpevall","calperates"};
        for(int i=0;i<keys.Length;i++)if(Arg("-Driv"+keys[i])!="")route=ids[i];
        return s.current.Find(route)!=null?route:s.current.Find(s.prefs.last)!=null?s.prefs.last:s.current.routes.First().id;
    }
    internal static bool StreamForLaunch(Store store,string route){
        return Arg("--offline")=="" && Arg("--full")=="" &&
            (Arg("--stream")!="" || (!qa && store.DefaultStream(route)));
    }
    internal static void Ready(){
        var file=Environment.GetEnvironmentVariable("DRIV_READY_FILE");
        if(!String.IsNullOrEmpty(file))File.WriteAllText(file,"ready");
    }
    internal static bool Preview {get{return qa && Arg("-RenderOffscreen")!="" && Arg("--gate-test")!="";}}
    internal static int Play(Store s,string id,bool stream,bool pin,bool quick,Action<int> started,string ticket=null,string mode=null,bool fromList=false,int groupPort=0,string groupCourse=null){
        var cat=s.Prepare(id,stream,pin);
        if(groupPort!=0 && !Window.SameStations(s.bundled,cat,id,groupCourse))
            throw new InvalidDataException(s.prefs.english?"Map changed. Update Brostein before joining this ride.":"Kartet er endret. Oppdater Brostein før du blir med.");
        string exe=Path.Combine(s.slot,@"Worlds\DRIV-Beta\DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe");
        string flags="/Engine/Maps/Entry -DrivHub -SaveToUserDir -d3d11 -preferAMD -gpupreference=1 -windowed -NoScreenMessages -NoSplash -NoAnalytics -NoP4 -NoAssetRegistryCacheRead";
        bool test=Arg("-RenderOffscreen")!="";
        // Prefer the discrete GPU for riding. Keep a deliberate DX11 / low-power fallback.
        if(Arg("--integrated")=="" && Environment.GetEnvironmentVariable("BROSTEIN_COMPAT")!="1")
            flags=flags.Replace("-preferAMD -gpupreference=1","-preferNvidia -gpupreference=2");
        if(qa && test && Arg("--probe12")!="")flags=flags.Replace("-d3d11","-d3d12 -sm6");
        if(groupPort!=0 || fromList || (test ? Value("--select")!="" : (Value("--route")!="" || Arg("-Driv")!="" || quick || Environment.GetEnvironmentVariable("DRIV_5A_ROUTE")!=null)))flags+=" -DrivSelect="+(groupCourse??id);
        if(quick)flags+=" -DrivQuick";
        if(test){
            if(!qa || String.IsNullOrWhiteSpace(Value("-DrivHubTest")) || String.IsNullOrWhiteSpace(Value("-UserDir")))
                throw new InvalidOperationException("Test krever egen profil og mappe.");
            flags+=" -nosound -unattended -NoCrashDialog -RenderOffscreen -DrivHubTest=\""+Value("-DrivHubTest")+"\" -UserDir=\""+Value("-UserDir")+"\"";
        }
        foreach(string axis in new[]{"ResX","ResY"}){
            var choice=Array.Find(args,f=>System.Text.RegularExpressions.Regex.IsMatch(f,"^-"+axis+"=[0-9]{3,4}$"));
            flags+=" "+(choice??(axis=="ResX"?"-ResX=1600":"-ResY=900"));
        }
        var info=new ProcessStartInfo(exe,flags){UseShellExecute=false,WorkingDirectory=Path.GetDirectoryName(exe)};
        info.EnvironmentVariables.Remove("DRIV_LAUNCH_MODE");
        info.EnvironmentVariables.Remove("DRIV_MENU_TICKET");
        if(ticket!=null && (mode=="profile" || mode=="guest")){
            info.EnvironmentVariables["DRIV_MENU_TICKET"]=ticket;
            info.EnvironmentVariables["DRIV_LAUNCH_MODE"]=mode;
        }
        if(groupPort!=0){
            info.EnvironmentVariables["DRIV_5A_UDP"]=groupPort.ToString(System.Globalization.CultureInfo.InvariantCulture);
            info.EnvironmentVariables["DRIV_5A_ROUTE"]=groupCourse;
        }
        info.EnvironmentVariables["DRIV_ROUTE_ORDER"]=s.prefs.routeOrder;
        info.EnvironmentVariables["DRIV_ACTIVE_ROUTES"]=s.MountRide(cat,id,stream);
        info.EnvironmentVariables["DRIV_STREAM_SIGNAL"]=stream?s.signal:"";
        info.EnvironmentVariables.Remove("DRIV_READY_FILE");
        try{
            s.stage="Åpner Brostein";
            var startedAt=Stopwatch.StartNew();
            using(var game=Process.Start(info)){
                try{
                s.Trace("game\t"+game.Id);
                s.prefs.last=id;s.Save();
                if(started!=null)started(game.Id);
                s.Ride(game,cat,id,stream);
                if(game.ExitCode!=0 && startedAt.Elapsed.TotalSeconds<18)FailedStart();
                return game.ExitCode;
                }finally{if(!game.HasExited)game.WaitForExit();}
            }
        }catch(System.ComponentModel.Win32Exception){FailedStart();throw;}
        finally{s.Unmount();s.Evict(id);}
    }
    static void FailedStart(){
        var flag=Environment.GetEnvironmentVariable("DRIV_BAD_GAME_FILE");
        if(!string.IsNullOrEmpty(flag))File.WriteAllText(flag,"failed");
    }

    // Named mutexes are scoped to a logon session. A second session must
    // never unmount the files underneath the first rider on this install.
    static FileStream AcquireRideLock(){
        string path=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,@"..\ride-u4.lock");
        try{return File.Open(path,FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None);}
        catch(IOException e){
            int code=e.HResult&65535;
            if(code==32 || code==33)return null;
            throw;
        }
    }
    [STAThread]
    static int Main(string[] options){
        args=options;
        string home=Environment.GetEnvironmentVariable("DRIV_QA_HOME");
        qa=!String.IsNullOrWhiteSpace(home);
        if(!qa)home=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"DRIV-Unreal");
        home=Path.Combine(home,"Launcher");
        try{
            bool owner;
            using(var gate=new Mutex(true,@"Local\DRIV.Windows.Launcher.4",out owner))
            using(var installLock=owner?AcquireRideLock():null){
                if(!owner||installLock==null||Process.GetProcessesByName("DrivOslo-Win64-Shipping").Length>0){
                    // Busy is a launcher status, not a failed game. Verify this slot's signed
                    // catalogue before reporting it, without touching the other ride or its cache.
                    var slot=AppDomain.CurrentDomain.BaseDirectory;
                    string catalogPath=Path.Combine(slot,"catalog.json");
                    Catalog.Read(File.ReadAllBytes(catalogPath),File.ReadAllText(catalogPath+".sig"),
                        File.ReadAllText(Path.Combine(slot,@"..\..\DRIV-Release.pub")));
                    Ready();
                    if(!qa && Arg("--silent")=="" && Arg("--check")=="")
                        System.Windows.Forms.MessageBox.Show("Brostein er allerede åpent. Vent til spillet er lukket og prøv igjen.","Brostein");
                    return 16;
                }
                var store=new Store(AppDomain.CurrentDomain.BaseDirectory,home);
                string route=Route(store);
                if(Arg("--check")!=""){Ready();return 0;}
                DrivCloud.EndTemporaryLogin();
                store.Unmount();
                bool auto=Environment.GetEnvironmentVariable("DRIV_5A_ROUTE")!=null || Arg("-RenderOffscreen")!="" || Arg("--play")!="" || Arg("--pin-only")!="" || Arg("--fetch-only")!="";
                if(auto && !Preview){
                    Ready();
                    try{store.RefreshForLaunch();}catch(Exception err){store.Trace("catalog\t"+err.Message);}
                    if(Arg("--all")!="")foreach(var card in store.current.routes)store.Prepare(card.id,false,true);
                    store.Reset();
                    if(Arg("--pin-only")!=""||Arg("--fetch-only")!=""){
                        store.Prepare(route,false,Arg("--pin-only")!="",Arg("--repair-route")!="");return 0;
                    }
                    if(!qa)DrivCloud.Sync();
                    int code=Play(store,route,StreamForLaunch(store,route),Arg("--offline")!="",Arg("--quick")!=""||store.prefs.direct,null);
                    if(!qa)DrivCloud.Sync();
                    return code;
                }
                Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
                // A new player must be able to start immediately, even without a network.
                if(String.IsNullOrEmpty(store.prefs.last) && Value("--route")=="" && Arg("-Driv")=="" && !Preview)
                    route=store.current.routes.FirstOrDefault(c=>c.id=="ghettodromen"&&store.Included(c))!=null
                        ?"ghettodromen":store.current.routes.First().id;
                try{Application.Run(new Window(store,route));}
                finally{DrivCloud.EndTemporaryLogin();}
                return 0;
            }
        }catch(Exception ex){
            if(qa){Directory.CreateDirectory(home);File.WriteAllText(Path.Combine(home,"error.txt"),ex.ToString());}
            else MessageBox.Show(ex.Message,"Brostein",MessageBoxButtons.OK,MessageBoxIcon.Error);
            return 1;
        }
    }
}
