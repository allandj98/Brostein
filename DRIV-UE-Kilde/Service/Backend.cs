using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;
using System.Text;
using System.Web.Script.Serialization;
using System.Windows.Threading;
using System.Reflection;

[assembly: AssemblyProduct("Brostein Unreal")]
#if STANDALONE
[assembly: AssemblyDescription("Brostein · Profil, Bluetooth og treningsdata")]
[assembly: AssemblyVersion("0.5.1.2")]
#else
[assembly: AssemblyDescription("Brostein lokal test – konto, Bluetooth og treningsdata")]
[assembly: AssemblyVersion("0.2.0.0")]
#endif

partial class Driv {
    static readonly string Home=AppDomain.CurrentDomain.BaseDirectory, Root=Home;
    static readonly CultureInfo nb=CultureInfo.GetCultureInfo("nb-NO");
#if !STANDALONE
    const string Address="test@driv.invalid";
    static string apiOrigin;
    internal static string LocalAuthOrigin {get;private set;}
    internal static string ProductionOrigin(){return apiOrigin;}
#endif
    sealed class Command {public string action {get;set;} public string value {get;set;}}
    readonly JavaScriptSerializer json=new JavaScriptSerializer{MaxJsonLength=8*1024*1024,RecursionLimit=30};
    readonly string ipc,profileHome,stateFile,cmdFile;
    readonly bool testing;
    string dir,errorText="",messageText="",finished="";
    string session;
    bool closeRequested,loggedIn,remember,working,dirty=true,initialized;
    Process parent;
    FileStream profileLease;
#if !STANDALONE
    Process server;
    string organizer;
    DateTime nextRefresh;
    Konto konto;
    Nett net {get{return konto.Api;}}
#endif
    Karriere career;
    Rider rider;
    List<Course> routes;
    Course selected;
    Outfit[,] kit;
    readonly DispatcherTimer timer=new DispatcherTimer();
    DateTime changedAt;
    Dictionary<string,object> cache;
    int version;

    Driv(string path){
        ipc=path;cmdFile=Path.Combine(ipc,"command.json");stateFile=Path.Combine(ipc,"state.json");
        testing=File.Exists(Path.Combine(ipc,"qa.local"));
#if STANDALONE
        profileHome=testing ? Path.Combine(ipc,"StandaloneQA") :
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"DRIV-Unreal");
#else
        profileHome=testing ? Path.Combine(ipc,"QAData") :
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"DRIV-Unreal-Test");
#endif
    }
    [STAThread] public static int Main(string[] args){
        Driv service=null;
        try{
            if(args.Length==1 && args[0]=="--sensor-test")return DrivSensor.CheckReader();
            if(args.Length!=1)return 2;
            string path=Path.GetFullPath(args[0]);
            if(!Directory.Exists(path)||path.StartsWith(@"\\")||(File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)return 3;
            service=new Driv(path);
            service.Boot();
            Dispatcher.Run();
            return 0;
        }catch(Exception ex){
            if(service!=null)service.Fatal(ex);
            return 1;
        }finally{if(service!=null)service.Shutdown();}
    }
    void Boot(){
        string file=Path.Combine(ipc,"parent.pid");
        if(File.Exists(file)){
            int pid;
            if(!int.TryParse(File.ReadAllText(file).Trim(),out pid)||pid<=0)throw new InvalidDataException("Mangler spillprosessen.");
            parent=Process.GetProcessById(pid);
        }
        DrivSensor.Changed=delegate{dirty=true;};
#if STANDALONE
        LoadPasswordProfile();
        RestoreLocalProfile();
#else
        StartServer();
        konto=new Konto(ProductionOrigin(),profileHome);
        konto.Configure().GetAwaiter().GetResult();
        if(konto.Saved)try{
            ClaimProfile();
            konto.Restore().GetAwaiter().GetResult();
            remember=true;
            Activate();
        }catch(Exception ex){Error(ex.Message);}
#endif
        initialized=true;
        Publish(true);
        timer.Interval=TimeSpan.FromMilliseconds(55);
        timer.Tick+=Poll;
        timer.Start();
    }
    // Two simultaneous starts must never write the same login or ride data.
    // A second window can retry login after the other one finishes closing.
    void ClaimProfile(){
        if(profileLease!=null)return;
        Directory.CreateDirectory(profileHome);
        string path=Path.Combine(profileHome,"driv-session.lock");
        for(int i=0;;++i){
            try{
                profileLease=File.Open(path,FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None);
                return;
            }catch(IOException e){
                if((e.HResult&65535)!=32)throw;
                if(i>=15)throw new IOException("Profilen er åpen i et annet Brostein-vindu. Lukk det og trykk Logg inn igjen.");
                Thread.Sleep(100);
            }
        }
    }
#if !STANDALONE
    void StartServer(){
        string executable=new[]{Path.Combine(Home,"node.exe"),RuntimeNode,
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),"nodejs","node.exe")}
            .FirstOrDefault(path=>File.Exists(path) && FileVersionInfo.GetVersionInfo(path).ProductMajorPart==26);
        if(executable==null)throw new FileNotFoundException("Testserveren mangler Node.js 26.");
        var start=new ProcessStartInfo(executable,"\""+Path.Combine(Home,@"Preview\local-server.mjs")+"\""){
            WorkingDirectory=Home,UseShellExecute=false,CreateNoWindow=true,WindowStyle=ProcessWindowStyle.Hidden,
            RedirectStandardInput=true,RedirectStandardOutput=true,RedirectStandardError=true
        };
        foreach(string name in new[]{"NODE_OPTIONS","NODE_PATH","DRIV_ADMIN_TOKEN","DRIV_PACK_PASSPHRASE",
            "DRIV_SUPABASE_URL","DRIV_SUPABASE_ANON_KEY","DRIV_ONLINE_URL","DRIV_WEB_ORIGIN","DRIV_PUBLIC"})
            start.EnvironmentVariables.Remove(name);
        server=Process.Start(start);
        string reason=null;
        server.ErrorDataReceived+=delegate(object sender,DataReceivedEventArgs e){
            const string prefix="DRIV preview failed: ";
            if(e.Data!=null&&e.Data.StartsWith(prefix,StringComparison.Ordinal))reason=e.Data.Substring(prefix.Length);
        };
        server.BeginErrorReadLine();
        var pending=server.StandardOutput.ReadLineAsync();
        if(!pending.Wait(15000))throw new IOException("Testserveren svarte ikke innen 15 sekunder. Start Brostein på nytt.");
        // The child owns both listening sockets already. Never probe for a
        // free port and release it, or connect to another process on failure.
        string[] fields=(pending.Result??"").Split(' ');
        ushort gamePort,authPort;
        if(server.HasExited || fields.Length!=4 || fields[0]!="READY" ||
           !ushort.TryParse(fields[1],NumberStyles.None,CultureInfo.InvariantCulture,out gamePort) || gamePort<1024 ||
           !ushort.TryParse(fields[2],NumberStyles.None,CultureInfo.InvariantCulture,out authPort) || authPort<1024 || authPort==gamePort ||
           fields[3].Length!=64 || !fields[3].All(Uri.IsHexDigit)){
            if(server.WaitForExit(500))server.WaitForExit();
            if(reason=="EADDRINUSE"||reason=="EACCES")throw new IOException("Windows kunne ikke tildele en lokal port til Brostein ("+reason+").");
            throw new IOException("Testserveren svarte ikke som forventet. Kontroller at spillmappen er komplett.");
        }
        apiOrigin="http://127.0.0.1:"+fields[1];
        LocalAuthOrigin="http://127.0.0.1:"+fields[2];
        organizer=fields[3];
        if(testing)File.WriteAllText(Path.Combine(ipc,"ports.txt"),fields[1]+" "+fields[2],dutf);
    }
#endif
    void Activate(){
#if !STANDALONE
        dir=konto.Profile;
#endif
        Directory.CreateDirectory(dir);
        kit=Outfit.Catalog(Path.Combine(Home,"Utstyr.csv"));
        rider=Rider.Read(dir);
        routes=Course.Load(Root,dir).Where(c=>c.Region=="Norge"||c.Region=="Spania"||c.Region=="Belgia"||c.road!=null).ToList();
        selected=routes.Find(c=>c.Id==rider.Last)??routes.First();
        career=new Karriere(dir,Home,routes);
        ResetExtras();
        career.Enforce(rider);
        if(career.Problem!="")Error(career.Problem);
        else RecoverRides();
        LoadPairings();
        loggedIn=true;cache=null;
#if !STANDALONE
        nextRefresh=DateTime.UtcNow.AddMinutes(1);
#endif
    }
    void Save(){
        if(rider==null||!loggedIn)return;
        rider.Last=selected.Id;
        for(int retry=0;;retry++){
            try{rider.Save(dir);return;}
            catch(IOException e){
                int code=e.HResult&65535;
                if(retry>=8||(code!=32&&code!=33))throw;
                Thread.Sleep(20*(retry+1));
            }
        }
    }
    void Notify(string msg){messageText=msg??"";dirty=true;}
    void Error(string msg){errorText=msg??"";dirty=true;}
    void Fatal(Exception e){
        try{
            if(testing)File.WriteAllText(Path.Combine(ipc,"service-error.txt"),e.ToString());
            File.WriteAllText(stateFile,json.Serialize(new{ready=true,login=false,busy=false,riding=false,error=e.Message}),dutf);
        }catch(Exception){}
    }
    void Shutdown(){
        timer.Stop();
        try{if(loggedIn)Save();}catch(Exception){}
        try{EndForwarding();}catch(Exception){}
        try{DisconnectAll();DrivSensor.AwaitRelease();}catch(Exception){}
#if STANDALONE
        try { ClearCommand(); } catch(Exception){}
        ReleaseLocalProfile();
#else
        if(profileLease!=null)profileLease.Dispose();
        if(server!=null){
            try{server.StandardInput.WriteLine("STOP");server.StandardInput.Close();}catch(Exception){}
            try{if(!server.WaitForExit(3200))server.Kill();}catch(Exception){}
            server.Dispose();
        }
#endif
        if(parent!=null)parent.Dispose();
        // Keep account, diary and FIT data in their selected folders only.
        // Remove the ephemeral UI copy on clean shutdown, never a supplied test directory.
        if(!testing && initialized && parent!=null &&
            String.Equals(Path.GetFileName(Path.GetDirectoryName(ipc)),"DrivHub",StringComparison.OrdinalIgnoreCase)){
            Guid id;
            if(Guid.TryParseExact(Path.GetFileName(ipc),"N",out id)){
                try{
                    foreach(string file in new[]{"state.json","pending.txt","command.json","parent.pid"})
                        File.Delete(Path.Combine(ipc,file));
                    Directory.Delete(ipc,false);
                }catch(IOException){}catch(UnauthorizedAccessException){}
            }
        }
    }
    async void Poll(object sender,EventArgs args){
        if(working)return;
        working=true;
        try{
            if(parent!=null&&parent.HasExited)closeRequested=true;
            if(closeRequested&&InProcess)FinishRide(playing?0:1);
            if(closeRequested&&!Riding){timer.Stop();Dispatcher.CurrentDispatcher.InvokeShutdown();return;}
            if(Riding)TickRide();
            if(File.Exists(cmdFile)){
#if STANDALONE
                await ProcessLocalCommand();
#else
                string body;
                try{body=new FileInfo(cmdFile).Length>64000?"":File.ReadAllText(cmdFile,dutf);}
                catch(IOException){return;}
                errorText=messageText="";
                var cmd=json.Deserialize<Command>(body);
                if(cmd==null||string.IsNullOrEmpty(cmd.action))throw new InvalidDataException("Ugyldig handling.");
                if(!Riding){finished="";lastSwitch=false;}
                try{
                    await Execute(cmd.action,cmd.value??"");
                }catch(Exception ex){Error(ex.Message);if(testing)File.AppendAllText(Path.Combine(ipc,"actions.log"),ex.ToString()+"\n");}
                Publish(true);
                File.Delete(cmdFile);
            }else if(loggedIn&&DateTime.UtcNow>=nextRefresh){
                nextRefresh=DateTime.UtcNow.AddMinutes(1);
                if(konto.Due)try{await konto.Renew();}catch(Exception){Error("Kunne ikke fornye innloggingen. Logg inn på nytt.");}
#endif
            }else if(!Riding&&(dirty || (sensor&&(DrivSensor.ExpiryChanged()||MeterChanged())))&&
                     (DateTime.UtcNow-changedAt).TotalMilliseconds>=200)Publish(false);
        }catch(Exception ex){
            Error(ex.Message);
            try{Publish(false);if(File.Exists(cmdFile))File.Delete(cmdFile);}catch(Exception){}
        }finally{working=false;}
    }
    async Task Execute(string action,string value){
        if(action=="close"){closeRequested=true;return;}
        if(InProcess&&action=="entered"){
            if(!preview&&Course.ReadText(session+".ready")!="ready")
                throw new InvalidOperationException("Turen er ikke klar.");
            playing=true;
            return;
        }
        if(InProcess&&action=="returned"){
            FinishRide(value=="error"?1:0);
            return;
        }
        if(Riding)throw new InvalidOperationException("Avslutt turen før du endrer innstillingene.");
#if STANDALONE
        if(!loggedIn){await StartLocalProfile(action,value);return;}
        if(action=="logout"){LogoutLocal();return;}
#else
        if(!loggedIn){
            if(action=="remember"){remember=value=="1"||value=="true";return;}
            if(action!="login")throw new InvalidOperationException("Logg inn for å fortsette.");
            string[] parts=value.Split('|');
            if(parts.Length==2)remember=parts[1]=="1"||parts[1]=="true";
            ClaimProfile();
            try{
                await konto.Send(Address);
                await konto.Login(Address,parts[0].Trim().Length==0?"123456":parts[0].Trim(),remember);
                Activate();
            }finally{
                if(!loggedIn){profileLease.Dispose();profileLease=null;}
            }
            return;
        }
        if(action=="logout"){
            Save();DisconnectAll();await konto.Logout();
            profileLease.Dispose();profileLease=null;
            loggedIn=remember=chosen=sensor=false;
            groups=new Nett.Event[0];cache=null;
            konto=new Konto(ProductionOrigin(),profileHome);
            await konto.Configure();
            return;
        }
#endif
        if(action=="resume" || action=="saveInterrupted"){ContinueSaved(action=="saveInterrupted");return;}
        if(SensorAction(action,value))return;
        if(action=="quick"||action=="ride"||action=="preview"||action=="probe"){
            if(action=="probe"&&!testing)throw new InvalidOperationException();
#if STANDALONE
            StartGame(value=="" ? selected.Id : value,action=="preview",action=="probe");return;
#else
            StartGame(value=="" ? selected.Id : value,action=="preview",null,action=="probe");return;
#endif
        }
#if !STANDALONE
        if(await GroupAction(action,value))return;
#endif
        if(action=="kg"||action=="height"||action=="cm"||action=="body"){
            value=(action=="height"?"cm":action)+":"+value;
            action="profile";
        }
        if(ExtraAction(action,value))return;
        throw new InvalidOperationException("Ukjent handling.");
    }
    void Publish(bool full){
        if(full||cache==null){
            cache=new Dictionary<string,object>();
            if(loggedIn){
                cache["routes"]=routes.Select(RouteDto).ToArray();
                RecoveryState(cache);
#if STANDALONE
                cache["groups"]=new object[0];
                cache["segmentBests"]=SegmentBests();
#else
                cache["groups"]=GroupState();
#endif
                try{ExtraState(cache);}catch(Exception ex){
                    Error("Kunne ikke hente alle treningsdata. "+ex.Message);
                    if(testing)File.AppendAllText(Path.Combine(ipc,"actions.log"),ex.ToString()+"\n");
                }
            }
        }
        var d=new Dictionary<string,object>(cache);
        d["ready"]=initialized; d["busy"]=false; d["login"]=loggedIn; d["remember"]=remember;
        d["error"]=errorText; d["message"]=messageText;
#if STANDALONE
        d["standalone"]=true; d["guest"]=loggedIn&&guest; d["name"]=loggedIn?localName:"";
        if(!loggedIn && passwordProfile!=null){
            d["localAvailable"]=true;
            d["localUser"]=passwordProfile.username;
        }
#else
        d["name"]=loggedIn?konto.Name:"";
#endif
        d["route"]=loggedIn?selected.Id:""; d["riding"]=Riding; d["playing"]=playing;
        d["appearance"]=loggedIn?rider.Args():"";
        d["finished"]=finished; d["switched"]=lastSwitch; d["version"]=++version;
        d["gamePid"]=InProcess?parent.Id:game!=null?game.Id:0;
        d["rideArgs"]=rideArgs??"";
        d["routePrefs"]=loggedIn?Path.Combine(dir,"routes-v1.json"):"";
        d["world"]=Riding?WorldName(selected):"";
        d["preview"]=Riding&&preview;
        if(loggedIn)SensorState(d);
        var data=json.Serialize(d);
        for(int attempt=0;;attempt++)try{WriteDiaryFile(stateFile,data);break;}
        catch(IOException){if(attempt>=7)throw;Thread.Sleep(10);}
        dirty=false;changedAt=DateTime.UtcNow;
    }
}
partial class DrivSensor {
    internal static int CheckReader(){return SelfTest()|Puls.SelfTest()|CheckSimulation()|CyclingSensor.SelfTest()|Driv.CheckPairings();}
}
