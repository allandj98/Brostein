using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Sockets;

partial class Driv {
    bool preview,playing,lastSwitch,probeRun;
    // Only standalone QA has a child process. Shipping rides use the existing
    // Unreal viewport, including previews and group rides.
    Process game;
    string rideArgs;
    bool InProcess {get{return rideArgs!=null;}}
    bool Riding {get{return InProcess||game!=null;}}

    static string WorldName(Course c){
        return c.Id=="kongsveien"?"DRIV-Kongsveien":"DRIV-Beta";
    }
    static string HubFolder(){
        return Path.GetFullPath(Path.Combine(Home,"..","Worlds","DRIV-Beta"));
    }
    static bool InstalledInHub(Course c){
        var active=Environment.GetEnvironmentVariable("DRIV_ACTIVE_ROUTES");
        if(!String.IsNullOrEmpty(active) && !active.Split(',').Contains(c.Id))return false;
        string root=Path.Combine(HubFolder(),"DrivOslo");
        if((c.Id=="tryvann"||c.Id=="sorkedalen") &&
            (c.Length!=(c.Id=="tryvann"?6012:28848) ||
             !File.Exists(Path.Combine(root,@"Content\Rides\Norge\DrivData\tryvann-tarn.csv"))))return false;
        if(c.road!=null && !File.Exists(Path.Combine(root,@"Content\Rides\Norge\DrivData",c.Id+".bin")))return false;
        if(Course.IsFlanders(c.Id) &&
            !File.Exists(Path.Combine(root,@"Content\Rides\Norge\DrivData",c.Id+".be")))return false;
        if(Course.IsScenicRoad(c.Id)){
            var scenes=Path.Combine(root,@"Content\Rides\Norge\DrivData");
            if(!File.Exists(Path.Combine(scenes,c.Id+".bin")) &&
                !(c.Id.StartsWith("hamar-",StringComparison.Ordinal) && File.Exists(Path.Combine(scenes,c.Id+".base"))))return false;
            bool calpe=c.Id.StartsWith("calpe",StringComparison.Ordinal);
            if(calpe || c.Id.StartsWith("torrox-",StringComparison.Ordinal)){
                foreach(string model in new[]{calpe?"calpe-relief":"torrox-relief",c.Id+"-places",c.Id+"-green"})
                    if(!File.Exists(Path.Combine(scenes,model+".bin")) && !File.Exists(Path.Combine(scenes,model+".base")))return false;
            }
            if(c.Id=="hamar-gasbu" && !File.Exists(Path.Combine(scenes,"gasbu-arena.bin")))return false;
            if(c.Id.StartsWith("hamar-",StringComparison.Ordinal)){
                foreach(string model in new[]{"arena","flora","extra0","extra1","extra2","extra3","extra4","extra5"})
                    if(!File.Exists(Path.Combine(scenes,"hamar-"+model+".bin")))return false;
            }
        }
        if(c.Id=="oslo-free"){
            foreach(string suffix in new[]{"-nodes","-edges","-scene"})
                if(!File.Exists(Path.Combine(root,@"Content\Rides\Norge\DrivData","oslo-free"+suffix+".csv")))return false;
        }
        if(c.Id=="oslo-3-kings"||c.Id=="oslo-spesial"){
            var roads=Path.Combine(root,@"Content\Rides\Norge\DrivData");
            foreach(string part in new[]{"sorkedalen","sorkedalen-scene","tryvann-tarn","ring3","ring3-scene","grefsen","grefsen-scene",c.Id+"-retur"})
                if(!File.Exists(Path.Combine(roads,part+".csv")))return false;
            if(c.Id=="oslo-spesial" && (!File.Exists(Path.Combine(roads,"ekeberg.csv"))||!File.Exists(Path.Combine(roads,"ekeberg-scene.csv"))))return false;
        }
        if((c.Id=="sorkedalen"||c.Id=="enebakk"||c.Id=="dawn-patrol"||c.Id=="maridalen"||c.Id=="ring3") &&
            !File.Exists(Path.Combine(root,@"Content\Rides\Norge\DrivData",c.Id+"-scene.csv")))return false;
        return File.Exists(Path.Combine(root,@"Binaries\Win64\DrivOslo-Win64-Shipping.exe")) &&
            (WorldName(c)=="DRIV-Beta"?
                (c.Id=="tryvann"||c.IsTrack||File.Exists(Path.Combine(root,@"Content\Rides\Norge\DrivData",Path.GetFileName(c.Data)))):
                Directory.Exists(Path.Combine(root,@"Content\Rides",WorldName(c),"DrivData")));
    }
    object RouteDto(Course c){
        var curve=c.Curve();
        int count=Math.Min(c.road!=null||Course.IsFlanders(c.Id)?480:96,curve.Length);
        int mapCount=Math.Min(c.road!=null||Course.IsFlanders(c.Id)?620:240,curve.Length);
        var routeMap=Enumerable.Range(0,mapCount).Select(i=>{
            int j=(int)Math.Round(i*(curve.Length-1d)/Math.Max(1,mapCount-1));
            return new[]{(int)Math.Round(c.East[j]),(int)Math.Round(c.North[j])};
        }).ToArray();
        return new{
            routeMap=routeMap,country=c.Region,area=c.road==null?"":c.road.area,
            parent=c.road==null?"":c.road.parent,aliases=c.road==null?"":c.road.aliases,
            peaks=c.road==null?new double[0]:c.road.peaks,concrete=c.road==null?0:c.road.concrete,cobbles=c.road==null?0:c.road.cobbles,gravel=c.road==null?0:c.road.gravel,
            warmup=c.road==null?0:c.road.warmup,longest=c.road==null?0:c.road.longest,
            seconds220=c.road==null?0:c.road.seconds220,seconds280=c.road==null?0:c.road.seconds280,seconds300=c.road==null?0:c.road.seconds300,
            id=c.Id,title=c.Title,region=c.Region,type=c.Type,description=c.Description,km=c.Km,
            length=c.Length,ascent=c.Ascent,done=c.Done,free=c.IsFree,network=c.Id=="oslo-free"?c.Length:c.IsFree?c.Atlas.networkMetres:0,
            installed=InstalledInHub(c),comingSoon=c.Id=="oslo-free",
            profile=Enumerable.Range(0,count).Select(i=>Math.Round(curve[(int)Math.Round(i*(curve.Length-1d)/Math.Max(1,count-1))],1)).ToArray()
        };
    }
    void CheckMode(){
        if(!chosen)throw new InvalidOperationException("Velg Bluetooth eller manuelt wattnivå først.");
        if(sensor&&!PowerReady)throw new InvalidOperationException("Vent på watt fra rulla, eller velg manuelt.");
    }
    void StartGame(string id,bool tour,Nett.Event ev,bool probe){
        const string gravelSuffix="|gravel";
        bool gravel=id.EndsWith(gravelSuffix,StringComparison.Ordinal);
        if(gravel)id=id.Substring(0,id.Length-gravelSuffix.Length);
        var route=routes.FirstOrDefault(c=>c.Id==id);
        if(route==null)throw new InvalidDataException("Ukjent rute.");
        if(route.Id=="oslo-free")throw new InvalidOperationException("Oslo Free Ride kommer snart.");
        // Keep each fixed or mixed surface independent of the previous gravel selection.
        if(route.road!=null||Course.IsFlanders(route.Id)||Course.IsScenicRoad(route.Id)||route.Id=="kopparen"||route.Id=="sorkedalen"||route.Id=="enebakk"||route.Id=="dawn-patrol"||route.Id=="oslo-free"||route.Id=="maridalen"||route.Id=="ring3"||route.Id=="oslo-3-kings"||route.Id=="oslo-spesial")gravel=false;
        if(gravel&&route.IsTrack)throw new InvalidDataException("Velodromen har fast dekke.");
        if(!tour)CheckMode();
        if(probe&&sensor)throw new InvalidOperationException("Testen krever manuell modus.");
        bool integrated=parent!=null&&!probe;
        if(!integrated&&!testing)throw new InvalidOperationException("Start turen fra Brostein.");
        if(!InstalledInHub(route))throw new InvalidDataException("Ruten mangler spillfiler.");
        selected=route;preview=tour;playing=false;probeRun=probe;
        try{
            career.Enforce(rider);
            Save();
            if(sensor&&!tour){
                try{using(var check=new UdpClient(new IPEndPoint(IPAddress.Loopback,47639))){}}
                catch(SocketException){throw new IOException("Rulla er opptatt. Lukk andre Brostein-turer før ny start.");}
            }
            session=resumeLaunch==null?selected.NewSession(dir):resumeLaunch.Base;lastRideGain="";
            var start=selected.Launch(rider,session,sensor,tour,manualWatts,HubFolder());
            if(ev!=null){
                bridge=new Feltbro(net,ev,konto.Name);
                start.Arguments+=" -DrivGroupPort="+bridge.Port;
            }
            start.Arguments+=GearArgs();
#if STANDALONE
            if(!tour)start.Arguments+=RatesArguments(integrated && !probe);
            else ratesAuthorized=false;
#endif
            if(gravel){
                start.Arguments+=" -DrivGravel";
                // Preserve the surface on a recovered receipt after a restart.
                if(!tour)File.WriteAllText(session+".gravel","1",dutf);
            }
            // Keep the source independent of the Unreal receipt, including across a crash.
            if(!tour && !sensor)WriteDiaryFile(session+".manual","1");
            if(testing)File.WriteAllText(Path.Combine(ipc,"last-session.txt"),session,dutf);
            StartTelemetry(start,sensor&&!tour,gravel);
            trainerAddress=sensor&&!tour&&meterOnly==null?DrivSensor.SelectedAddress:0;
            nextAutoRetry=DateTime.MinValue;autoRetries=0;
            trainerKey=DrivSensor.ForwardKey;cyclingGravel=gravel;retry=false;
            if(integrated){
                // BeginForward may have added this ride's trainer control ID.
                rideArgs=start.Arguments+(tour?"":resumeLaunch!=null?" -DrivResume":" -DrivAutoStart");
                return;
            }
            start.EnvironmentVariables.Remove("DRIV_ADMIN_TOKEN");
            start.EnvironmentVariables.Remove("DRIV_PACK_PASSPHRASE");
            string world=WorldName(route);
            if(world!="DRIV-Beta"){
                const string map="/Engine/Maps/Entry";
                const string mode="KongDrivGameMode";
                start.Arguments=start.Arguments.Replace(map,map+"?game=/Script/DrivOslo."+mode);
            }
            string settings=Path.Combine(profileHome,"Spill",world);
            Directory.CreateDirectory(settings);
            start.Arguments+=" -UserDir=\""+settings+"\"";
            if(probe){
                start.Arguments+=" -nullrhi -nosound -unattended -NoCrashDialog -DrivSessionCheck";
                start.WindowStyle=ProcessWindowStyle.Hidden;
            }
            game=Process.Start(start);
            if(game==null)throw new IOException("Spillet startet ikke.");
        }catch{
            if(game==null){
                EndForwarding();
                if(resumeLaunch==null&&gravel&&session!=null&&!File.Exists(session+".ride"))File.Delete(session+".gravel");
            }
            throw;
        }
    }
    void EndForwarding(){
        retry=false;trainerAddress=0;trainerKey=null;DrivSensor.CancelRetry();
        if(bridge!=null){bridge.Dispose();bridge=null;}
        StopTelemetry();RideBars.ResetGear();Veistemme.Stop();
        if(session!=null)try{File.Delete(session+".speak");}catch(IOException){}
    }
    void TickRide(){
        if(InProcess||!game.HasExited){
            if(!preview&&!probeRun){
                PumpMeter();RetryTrainer();
#if STANDALONE
                if(playing && ratesAuthorized && (!sensor || !PowerReady))ratesAuthorized=false;
#endif
                if(!testing)Veistemme.Tick(session);
            }
            if(!InProcess&&!playing&&(preview||Course.ReadText(session+".ready")=="ready")){
                playing=true;
                Publish(false);
            }
            return;
        }
        int code=game.ExitCode;
        game.Dispose();game=null;
        FinishRide(code);
        Publish(true);
    }
    void FinishRide(int code){
        playing=false;
        rideArgs=null;
        try{
            EndForwarding();
            selected.Check(dir);
            string error=Course.ReadText(session+".error");
            bool ready=Course.ReadText(session+".ready")=="ready";
            bool complete=code==0&&error==""&&(preview||ready);
            if(!complete)Error(error.Length>0?error:"Spillet stoppet før turen var ferdig. Feilkode "+code+".");
            if(!preview && !File.Exists(session+".ride") && File.Exists(session+".resume") && !File.Exists(session+".assisted")){
                // Parent loss, including a killed Unreal process. Keep the
                // checkpoint intact for the next launch of this profile.
                return;
            }
            if(!preview&&error.Length==0&&(!probeRun||(testing&&File.Exists(session+".ride")))){
                string request=session+".switch";
                lastSwitch=complete&&Course.ReadText(request)=="routes";
                if(File.Exists(request))File.Delete(request);
                if(File.Exists(session+".assisted")){
                    // Discard only this launch, even if an earlier lap reached the finish.
                    // Remove the marker last so an interrupted cleanup cannot grant credit.
                    finished=lastRideGain="";
                    ResetExtras();
                    try{
                        foreach(string suffix in new[]{".ready",".done",".ride",".checkpoint",".stream",".gravel",".resume",".reconnect",".manual",".rates",".tryvann",".together",".assisted"})
                            File.Delete(session+suffix);
                    }catch(IOException){}catch(UnauthorizedAccessException){}
                    if(complete)Notify("Hurtigspoling brukt. Turen gir ingen XP eller rekorder og lagres ikke.");
                    return;
                }
#if STANDALONE
                bool submitted=complete && !probeRun && File.Exists(session+".ride");
                segmentMs=CheckSegment(submitted);
#endif
                if(!File.Exists(session+".ride")&&File.Exists(session+".checkpoint"))
                    File.Move(session+".checkpoint",session+".ride");
                ImportRide(selected,session,sensor);
                selected.Check(dir);
                string key=Path.GetFileName(session);
                if(File.Exists(Path.Combine(DiaryHome,key+".tour"))){
#if STANDALONE
                    SaveRatesResult(submitted);
#endif
                    File.Delete(session+".resume");File.Delete(session+".reconnect");
                    if(!lastSwitch){finished=key;ExtraAction("stats",finished);}
                }else if(complete)Notify("Ingen tur lagret. Du hadde ikke begynt å sykle.");
            }
            if(!File.Exists(session+".ride")){
                File.Delete(session+".gravel");
                if(!File.Exists(session+".checkpoint")&&!File.Exists(session+".resume"))File.Delete(session+".manual");
                if((probeRun||!File.Exists(session+".done"))&&ready)File.Delete(session+".ready");
            }
            if(testing&&probeRun&&complete)Notify("UE Ready");
        }catch(Exception ex){
            Error("Turen kunne ikke ferdigbehandles. "+ex.Message);
            if(testing)File.AppendAllText(Path.Combine(ipc,"actions.log"),ex.ToString()+"\n");
        }
    }
}
