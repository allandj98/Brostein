using System;
using System.Globalization;
using System.IO;
using System.Linq;

partial class Driv {
    string lastRideGain="",lastChestText="";
    int liveSlices,liveBeers,paidLap;
    DateTime lastCheckpointUtc;
    void ResetFinishWatch(){
        liveSlices=liveBeers=paidLap=0;
        lastChestText="";lastCheckpointUtc=DateTime.MinValue;
    }
    // Unreal writes each checkpoint by atomic rename. Only read it after a
    // verified whole-route finish, and leave the ride and diary open.
    void WatchFinish(){
        if(preview||string.IsNullOrEmpty(session)||!File.Exists(session+".done"))return;
        try{
            string file=session+".checkpoint";if(!File.Exists(file))return;
            var stamp=File.GetLastWriteTimeUtc(file);if(stamp==lastCheckpointUtc)return;
            if(ImportRide(selected,session,sensor,true))lastCheckpointUtc=stamp;
        }catch(Exception){if(testing)throw;} // Final import can recover missing rewards.
    }
    void SendReward(int lap,bool first,string message){
        lastChestText=message;
        paidLap=Math.Max(paidLap,lap);
        string file=session+".reward-"+lap;
        try{
            File.WriteAllText(file+".tmp",(first?"premium":"normal")+"\n"+message,new System.Text.UTF8Encoding(false));
            File.Move(file+".tmp",file);
        }catch(IOException){}catch(UnauthorizedAccessException){} // Already committed in the profile.
    }
    string GearArgs(){
        return string.Format(CultureInfo.InvariantCulture,
            " -DrivBikeKg={0:0.###} -DrivAero={1:0.###}",career.BikeKg(rider),career.Aero(rider));
    }
    // The UE process writes its own private session receipt. Both a .ready and
    // a .done for this exact launch must exist before we can award a chest.
    // Partial rides still count towards XP and the two currency meters.
    bool ImportRide(Course course,string id,bool? mode,bool checkpoint=false){
        // Also applies to crash recovery and any checkpoint from before fast-forward.
        if(File.Exists(id+".assisted"))return false;
        string src=id+(checkpoint?".checkpoint":".ride");
        // Only profile recovery passes a null mode. Never replace a final receipt.
        bool recoverCheckpoint=!mode.HasValue&&!checkpoint&&!File.Exists(src);
        // Keep resumable intervals available to the rider until explicitly archived.
        if(recoverCheckpoint && File.Exists(id+".resume"))return false;
        if(recoverCheckpoint)src=id+".checkpoint";
        if(!File.Exists(src)||new FileInfo(src).Length>512||File.Exists(id+".error")||
           Course.ReadText(id+".ready")!="ready")return false;
        string key=Path.GetFileName(id);
        Guid uuid;
        if(!key.StartsWith(course.Id+"_",StringComparison.Ordinal)||
            !Guid.TryParseExact(key.Substring(course.Id.Length+1),"N",out uuid))return false;
        // Let recovery distinguish a locked receipt from invalid data.
        string[] fields=(mode.HasValue?Course.ReadText(src):File.ReadAllText(src).Trim()).Split('|');
        if(fields.Length!=8||fields[0]!="DRIV1"||(fields[7]!="0"&&fields[7]!="1"))return false;
        bool trainer=fields[7]=="1";
        if(mode.HasValue&&mode.Value!=trainer)return false;
        if(trainer && File.Exists(id+".manual"))return false;
        int laps;
        if(!int.TryParse(fields[1],NumberStyles.None,CultureInfo.InvariantCulture,out laps)||laps<0||laps>(course.IsTrack?65534:100))return false;
        double[] n=new double[5];
        for(int i=0;i<n.Length;i++)
            if(!double.TryParse(fields[i+2],NumberStyles.AllowDecimalPoint,CultureInfo.InvariantCulture,out n[i])||
               double.IsInfinity(n[i])||double.IsNaN(n[i])||n[i]<0)return false;
        double meters=n[0],climb=n[1],kcal=n[2],split=n[3],seconds=n[4];
        // Late joins may finish a lap without covering the entire course.
        // Keep the athlete's own measured distance and time, never lap credit.
        bool together=File.Exists(id+".together");
        if(together){laps=0;split=0;fields[1]=fields[5]="0";}
        if(course.IsFree&&(laps!=0||split!=0||checkpoint))return false;
        if(seconds<=0||seconds>604800||meters>seconds*35+1||climb>meters||kcal>seconds*4+.01||
            split>seconds+.01||meters+1<course.Length*.69*laps)return false;
        if(laps>0&&Course.ReadText(id+".done")!="done")return false;
        double segment=course.Id=="tryvann"?5540:course.Id=="kongsveien"?1936:course.Length;
        if(split>0&&split*35+1<segment)return false;
        if(meters<=0||uuid==Guid.Empty)return false;
        // The diary stores each track lap. Career credit is once per visit.
        if(course.IsTrack){
            if(meters+.001<course.Length*laps)return false;
            laps=Math.Min(laps,1);
        }
#if BROSTEIN_SERVICE
        // A session UUID is the primary key across all routes in this
        // profile. A renamed replay cannot add another workout to the diary.
        if(Directory.Exists(DiaryHome) && Directory.EnumerateFiles(DiaryHome,"*_"+uuid.ToString("N")+".tour")
            .Any(p=>!String.Equals(Path.GetFileNameWithoutExtension(p),key,StringComparison.OrdinalIgnoreCase)))return false;
#if STANDALONE
        if(course.Id=="tryvann"){
            // The raw route split is not a verified Gressbanen result.
            split=trainer && !together && mode.HasValue && id==session ? segmentMs*.001:0;
            fields[5]=split.ToString("0.000",CultureInfo.InvariantCulture);
        }
#endif
#endif
        if(recoverCheckpoint){
            // Promote only after validation. A failed archive can retry the .ride.
            File.Move(src,id+".ride");
            src=id+".ride";
        }
        if(checkpoint){
            if(laps<=paidLap)return true;
            int startedWith=career.Slices,beer=career.Beers;
            career.GrantFinishes(key,course.Id,laps,SendReward);
            liveSlices+=career.Slices-startedWith;liveBeers+=career.Beers-beer;
            return true;
        }
        ArchiveTour(id,fields);
        int previous=career.Level;
        int oldXP=career.XP, oldSlices=career.Slices, oldBeers=career.Beers;
        if(id==session){oldSlices-=liveSlices;oldBeers-=liveBeers;}
        var locked=Enumerable.Range(2,Ryttervalg.Names.Length-2).Where(i=>!Ryttervalg.Unlocked(career,i)).ToArray();
        bool saved=career.RecordAndOpen(key,course.Id,trainer,meters,climb,kcal,split,laps,
            (lap,first,text)=>{if(mode.HasValue)lastChestText=text;});
        if(saved){
            int slices=career.Slices-oldSlices;
            lastRideGain="+"+(career.XP-oldXP)+" XP   ·   +"+slices+(slices==1?" pizzastykke":" pizzastykker")+
                "   ·   +"+(career.Beers-oldBeers)+" øl";
            if(laps>0)lastRideGain+=laps==1?"   ·   Kiste åpnet":"   ·   "+laps+" kister åpnet";
            var gained=locked.Where(i=>Ryttervalg.Unlocked(career,i)).Select(i=>Ryttervalg.Names[i]).ToArray();
            if(gained.Length!=0)lastRideGain+="    ·    Låst opp    "+string.Join(", ",gained);
            if(mode.HasValue)Notify((previous!=career.Level?"Nivå "+career.Level:course.Title)+"    ·    "+lastRideGain);
            try{
                File.Delete(src);
                File.Delete(id+".checkpoint");
                for(int lap=1;lap<=laps;lap++){
                    File.Delete(id+".reward-"+lap);File.Delete(id+".reward-"+lap+".tmp");
                }
                if(laps==0)File.Delete(id+".ready");
            }catch(IOException){} // Record also rejects replay, including after a restart.
        }
        return saved&&laps>0;
    }
    void RecoverRides(){
        bool pending=false;
        try{
            // Snapshot once before importing. A session can have both files.
            var receipts=new DirectoryInfo(dir).GetFiles()
                .Where(f=>f.Extension==".ride"||f.Extension==".checkpoint")
                .GroupBy(f=>Path.GetFileNameWithoutExtension(f.Name))
                .Select(g=>g.FirstOrDefault(f=>f.Extension==".ride")??g.First())
                .OrderBy(f=>f.LastWriteTimeUtc);
            foreach(var file in receipts){
                try{
                    string key=Path.GetFileNameWithoutExtension(file.Name);
                    Course route=routes.Find(r=>key.StartsWith(r.Id+"_",StringComparison.Ordinal));
                    if(route!=null)ImportRide(route,Path.Combine(dir,key),null);
                }catch(Exception){pending=true;}
            }
        }catch(IOException){pending=true;}
        catch(UnauthorizedAccessException){pending=true;}
        if(pending)Notify("En tidligere tur venter på lagring. Kontroller skrivemappen.");
    }
    static void TestLiveChest(string target){
        var t=new Driv(true,Path.Combine(target,Guid.NewGuid().ToString("N")),"tryvann");
        t.EnterManual();t.ConfirmManual();
        t.session=t.selected.NewSession(t.dir);string id=t.session;
        t.ResetFinishWatch();t.handed=true;t.ready=false; // Escape skips the loading film before Ready.
        string line="DRIV1|1|5590.2|380.0|301.1|1035.6|1042.0|0";
        File.WriteAllText(id+".ready","ready");
        File.WriteAllText(id+".checkpoint",line);
        t.WatchFinish();
        Assert(t.career.Slices==0,"No prize before a finish");
        File.WriteAllText(id+".done","done");
        File.WriteAllText(id+".checkpoint",line.Replace("5590.2","500"));
        t.WatchFinish();Assert(t.career.Slices==0,"Invalid checkpoint");
        File.WriteAllText(id+".checkpoint",line);
        File.Delete(id+".ready");t.WatchFinish();Assert(t.career.Slices==0,"Missing ready marker");
        File.WriteAllText(id+".ready","ready");
        t.WatchFinish();t.WatchFinish();
        Assert(t.career.Slices==3&&t.career.XP==0&&t.career.Chests.Count==0&&t.paidLap==1&&
            Course.ReadText(id+".reward-1").StartsWith("premium\n+3 ")&&!File.Exists(id+".ride"),"Incorrect live reward");
        File.WriteAllText(id+".checkpoint","DRIV1|2|16771.4|760.0|801.1|1035.6|2742.0|0");
        t.ready=true;t.lastCheckpointUtc=DateTime.MinValue;t.WatchFinish();t.WatchFinish();
        Assert(t.paidLap==2&&t.career.Slices>=4&&Course.ReadText(id+".reward-2").StartsWith("normal\n+1 "),"No second lap");
        int slices=t.career.Slices,beers=t.career.Beers;
        File.WriteAllText(id+".ride","DRIV1|2|17110.7|767.0|815.3|1035.6|2792.0|0");
        t.FinishSession(0);
        Assert(t.career.Slices==slices+8&&t.career.Beers==beers+5&&t.career.Chests.Count==0&&
            Math.Abs(t.career.Metres-17110.7)<.01&&t.page==8&&t.lastRideGain.Contains("2 kister åpnet")&&
            !File.Exists(id+".reward-1")&&!File.Exists(id+".reward-2"),"Final totals must count the ride past the finish");
    }
    void TestReceipt(string target){
        var t=new Driv(true,Path.Combine(target,Guid.NewGuid().ToString("N")));
        var route=t.routes.Find(r=>r.Id=="tryvann");
        string key=route.NewSession(t.dir);
        Assert(t.GearArgs()==" -DrivBikeKg=10 -DrivAero=0","Wrong default gear");
        string line="DRIV1|1|5590.2|380.0|301.1|1035.6|1042.0|1";
        File.WriteAllText(key+".ride",line);
        Assert(!t.ImportRide(route,key,true),"Unready ride");
        File.WriteAllText(key+".ready","ready");
        Assert(!t.ImportRide(route,key,true),"Missing finish");
        File.WriteAllText(key+".done","done");
        Assert(!t.ImportRide(route,key,false),"Wrong data source");
        File.WriteAllText(key+".ride",line.Replace("1035.6","0.1"));
        Assert(!t.ImportRide(route,key,true),"Impossible segment");
        File.WriteAllText(key+".ride",line);
        Assert(t.ImportRide(route,key,true)&&t.career.Chests.Count==0&&t.career.Slices==6&&t.lastChestText.StartsWith("+3 "), "Auto-open at save");
        File.WriteAllText(key+".ride",line);
        Assert(!t.ImportRide(route,key,true)&&t.career.Chests.Count==0&&t.career.Slices==6,"Replayed receipt");
        string next=route.NewSession(t.dir);
        File.WriteAllText(next+".ready","ready");
        File.WriteAllText(next+".ride","DRIV1|0|1100|70|99.2|0|350|0");
        t.RecoverRides();
        Assert(t.career.Chests.Count==0&&t.career.Slices==7&&t.career.Beers==3,"Partial progress");
    }
}
