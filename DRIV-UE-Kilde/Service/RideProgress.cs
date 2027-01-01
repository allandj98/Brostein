using System;
using System.IO;
using System.Linq;
using System.Globalization;

// Keep the v1 XML reader and writer, including all previously owned items,
// balances and pending rewards. Only ride progress is mutable in this edition.
sealed partial class Karriere {
    internal void Enforce(Rider rider){
        rider.StandardBike();
        if(rider.Kit[0]<0||rider.Kit[0]>=RideBike.All.Length)rider.Kit[0]=0;
        if(!Ryttervalg.Unlocked(this,rider.Persona))rider.Persona=0;
    }
    internal double BikeKg(Rider rider){return rider.Bike.Kg;}
    internal double Aero(Rider rider){
        int jersey=rider.Kit[3],socks=rider.Kit[6];
        double clothes=(jersey==9?2.0:jersey*.20)+(socks==9?1.0:socks*.10);
        // Keep the relative TT advantage at 20% for the same clothing.
        return Math.Round(clothes+(100.0-clothes)*rider.Bike.AeroPct/100.0,3);
    }
    internal bool HasReceipt(Guid id){return current.Claims.Contains(id);}
    internal bool RecordRide(Guid id,string route,bool trainer,double metres,double climb,double kcal,double seconds,int laps){
        if(id==Guid.Empty||!ValidRoute(route)||metres<=0||metres>20000000||kcal>1000000||laps<0||laps>100)return false;
        return Change(s=>{
            if(!s.Claims.Add(id))return false;
            LiveFinishes previous;
            if(s.Live.TryGetValue(id,out previous)&&previous.Route!=route)return false;
            s.Live.Remove(id);
            // Preserve the receipt to prevent replay. A test can be reviewed in
            // its own diary but must never change career totals or route ranks.
            if(!trainer)return true;
            if(laps>0)s.Finished.Add(route);
            s.Metres+=(decimal)metres;s.Climb+=(decimal)climb;s.Kcal+=(decimal)kcal;
            if(seconds>0){
                s.Times.Add(new Time{Route=route,Sensor=trainer,Seconds=seconds,Utc=DateTime.UtcNow});
                foreach(var t in Ranked(s,route,trainer).Skip(10).ToList())s.Times.Remove(t);
            }
            return true;
        });
    }
}

partial class Driv {
    void SaveRideProgress(Course course,string id,Guid uuid,bool trainer,double meters,double climb,
                          double kcal,double split,int laps,bool notify){
        string archive=Path.Combine(DiaryHome,Path.GetFileName(id));
        var t=ReadTour(archive+".tour");
        if(t==null || t.Sensor!=trainer || Math.Abs(t.Meters-meters)>.001 ||
           Math.Abs(t.Climb-climb)>.001 || Math.Abs(t.Kcal-kcal)>.001)
            throw new InvalidDataException("Økta stemmer ikke med kvitteringen i dagboka.");
        bool together=t.Together || File.Exists(id+".together");
        // Build one canonical FIT per session. Personal exports to Downloads
        // are still explicit, separate copies and never overwrite user files.
        if(File.Exists(archive+".stream")){
            if(!File.Exists(archive+".fit")){
                var readings=RideStats.Read(archive+".stream",t.Seconds,t.Kg);
                if(readings.HasData)SaveFit(archive+".fit",t,readings);
            }
            // A guest's diary is ephemeral. Preserve synthetic evidence only
            // in an explicitly marked, isolated automation directory.
            if(testing && !trainer && File.Exists(Path.Combine(ipc,"keep-evidence.qa"))){
                var target=Path.Combine(profileHome,"Evidence");
                Directory.CreateDirectory(target);
                foreach(string ext in new[]{".stream",".tour",".fit",".together"}){
                    var dest=Path.Combine(target,t.Id+ext);
                    if(ext==".together" && together)WriteDiaryFile(dest,"1");
                    else if(File.Exists(archive+ext) && !File.Exists(dest))File.Copy(archive+ext,dest);
                }
            }
        }
        // Cloud career merges only have the physical source flag. Keep
        // assisted UUIDs in the immutable diary and out of career claims.
        if(together)trainer=false;
        int oldXP=career.XP,level=career.Level;
        var locked=Enumerable.Range(2,Ryttervalg.Names.Length-2)
            .Where(i=>Ryttervalg.Valid(i)&&!Ryttervalg.Unlocked(career,i)).ToArray();
        bool credited=!together && career.RecordRide(uuid,course.Id,trainer,meters,climb,kcal,split,laps);
        if(!together && !credited && !career.HasReceipt(uuid))return;
        lastRideGain=together?"Assistert distanse":trainer?"+"+(career.XP-oldXP)+" XP":"Manuell test";
        var unlocked=locked.Where(i=>Ryttervalg.Unlocked(career,i)).Select(i=>Ryttervalg.Names[i]).ToArray();
        if(unlocked.Length>0)lastRideGain+="   ·   Låst opp   "+string.Join(", ",unlocked);
        if(notify && (credited||together))Notify((level==career.Level?course.Title:"Nivå "+career.Level)+"   ·   "+lastRideGain);
        try{
            File.Delete(id+".ride");File.Delete(id+".checkpoint");File.Delete(id+".gravel");
            if(laps==0||!trainer)File.Delete(id+".ready");
            if(!trainer){File.Delete(id+".done");File.Delete(id+".manual");File.Delete(id+".together");}
        }catch(IOException){}
    }
}
