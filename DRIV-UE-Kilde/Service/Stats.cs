using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;

partial class Driv {
    Tour activeTour;
    RideStats activeStats;
    List<Tour> tours;
    DateTime indexedAt;
    int unreadable;
    string rideNote="",fitPath="";
    int exertion;
    object[] points;
    int diaryFtp;
    string DiaryFtpFile {get{return Path.Combine(dir,"diary-ftp.txt");}}
    readonly Dictionary<string,double[]> curveCache=new Dictionary<string,double[]>();
    object[] comparison=new object[0],powerCurve=new object[0];
    void ClearDiarySelection(){
        activeTour=null;activeStats=null;tours=null;indexedAt=DateTime.MinValue;
        rideNote=fitPath="";exertion=unreadable=0;points=null;
        curveCache.Clear();comparison=powerCurve=new object[0];diaryFtp=0;
    }
    static int ValidFtp(string value){
        int n;
        return int.TryParse(value,NumberStyles.None,dinv,out n)&&n>=50&&n<=700?n:0;
    }
    void SetDiaryFtp(string value){
        int n=ValidFtp(value);
        if(n==0)throw new InvalidDataException("Velg en FTP mellom 50 og 700 W.");
        WriteDiaryFile(DiaryFtpFile,n.ToString(dinv));
        diaryFtp=n;
    }
    void RefreshDiary(bool force){
        DateTime stamp=Directory.Exists(DiaryHome)?Directory.GetLastWriteTimeUtc(DiaryHome):DateTime.MinValue;
        if(force||tours==null||stamp!=indexedAt){
            tours=DiaryIndex(out unreadable);
            indexedAt=stamp;
        }
    }
    static string TourCaption(Tour t){
        return t.Day.ToString("dd.MM.yyyy · HH:mm",nb)+" · "+(t.Sensor?"Rulle":"Manuell test")+(t.Together?" · Assistert distanse":"");
    }
    void SelectStats(string id){
        RefreshDiary(true);
        var t=id==""?tours.FirstOrDefault():tours.Find(item=>item.Id==id);
        if(t==null)throw new InvalidDataException("Fant ikke turen i treningsdagboka.");
        var a=RideStats.Read(t.Location+".stream",t.Seconds,t.Kg);
        activeTour=t;activeStats=a;points=GraphSamples(a,t.Seconds);
        if(diaryFtp==0){
            diaryFtp=ValidFtp(Course.ReadText(DiaryFtpFile));
            if(diaryFtp==0)diaryFtp=350;
        }
        if(a.Ftp>=50)diaryFtp=(int)a.Ftp;
        CompareRides(t,a);
        rideNote=fitPath="";exertion=0;
        string file=t.Location+".note";
        if(File.Exists(file)&&new FileInfo(file).Length<17000){
            string[] parts=File.ReadAllText(file,dutf).Split(new[]{'\n'},2);
            if(parts.Length==2){
                rideNote=parts[1];
                int n;
                if(int.TryParse(parts[0],out n)&&n>=0&&n<=10)exertion=n;
            }
        }
    }
    void SetRideNote(string value){
        if(activeTour==null)throw new InvalidOperationException("Velg en tur først.");
        string[] parts=value.Split(new[]{'|'},2);
        int rating;
        if(parts.Length==2&&parts[0]==activeTour.Id)rating=exertion;
        else if(parts.Length!=2||!int.TryParse(parts[0],out rating)||rating<0||rating>10)
            throw new InvalidDataException("Velg 1–10 for opplevd anstrengelse eller 0 for ingen vurdering.");
        if(parts[1].Length>4000)throw new InvalidDataException("Bruk maks 4 000 tegn i notatet.");
        WriteDiaryFile(activeTour.Location+".note",rating.ToString(dinv)+"\n"+parts[1]);
        exertion=rating;rideNote=parts[1];Notify("Notat lagret");
    }

    // Bound IPC size irrespective of ride duration. Treat gaps separately
    // for each channel, so missing HR or cadence never becomes a zero.
    struct Average {
        double integral,duration;
        internal void Add(double v,double dt){
            if(!double.IsNaN(v)&&!double.IsInfinity(v)){integral+=v*dt;duration+=dt;}
        }
        internal double? Value {get{return duration>0?(double?)Math.Round(integral/duration,2):null;}}
    }
    static object[] GraphSamples(RideStats a,double seconds){
        if(!a.HasData)return new object[0];
        int count=Math.Min(300,Math.Max(1,(int)Math.Ceiling(seconds)));
        var samples=new object[count];
        int first=0;
        for(int k=0;k<count;k++){
            double from=k*seconds/count,to=(k+1)*seconds/count;
            var watts=new Average();var pulse=new Average();var cad=new Average();
            var speed=new Average();var alt=new Average();var grade=new Average();
            while(first<a.Points.Length&&a.Points[first].Seconds<=from)first++;
            for(int i=first;i<a.Points.Length;i++){
                var p=a.Points[i];
                if(p.Seconds-p.Duration>=to)break;
                double dt=Math.Min(p.Seconds,to)-Math.Max(p.Seconds-p.Duration,from);
                if(dt<=0)continue;
                watts.Add(p.Watts,dt);pulse.Add(p.HR,dt);cad.Add(p.Cadence,dt);
                speed.Add(p.Speed,dt);alt.Add(p.Altitude,dt);grade.Add(p.Grade,dt);
            }
            samples[k]=new{t=Math.Round(to,3),w=watts.Value,hr=pulse.Value,rpm=cad.Value,
                speed=speed.Value,alt=alt.Value,grade=grade.Value};
        }
        return samples;
    }
    // Entries 0..N-1 are maximal continuous efforts. The final value is
    // the fastest completed interval, independent of warm-up and returns.
    // Keep only these few doubles in memory. A small, expendable per-tour
    // index avoids re-reading every stream on each launch.
    double[] TourPeaks(Tour t,RideStats current){
        double[] data;
        if(current==null&&curveCache.TryGetValue(t.Id,out data))return data;
        int n=RideStats.Durations.Length;
        string path=t.Location+".stream",index=t.Location+".curve1";
        string stamp=null;
        try{
            var file=new FileInfo(path);
            if(file.Exists){
                stamp=file.LastWriteTimeUtc.Ticks.ToString(dinv)+":"+file.Length.ToString(dinv)+":";
                if(current==null&&File.Exists(index)&&new FileInfo(index).Length<1024){
                    string text=File.ReadAllText(index,dutf);
                    if(text.StartsWith(stamp,StringComparison.Ordinal)){
                        string[] parts=text.Substring(stamp.Length).Split('|');
                        data=new double[n+1];
                        int k=0;
                        if(parts.Length==data.Length)for(;k<data.Length;k++)
                            if(!double.TryParse(parts[k],NumberStyles.Float,dinv,out data[k])||
                               !(data[k]>=-1&&data[k]<=(k==n?t.Seconds:5000)))break;
                        if(k==data.Length)return curveCache[t.Id]=data;
                    }
                }
            }
        }catch(IOException){}catch(UnauthorizedAccessException){}
        var a=current??RideStats.Read(path,t.Seconds,t.Kg);
        data=new double[n+1];
        for(int i=0;i<n;i++)data[i]=double.IsNaN(a.Peaks[i])?-1:a.Peaks[i];
        data[n]=a.Laps.Where(l=>l.Kind<0&&l.Interval>0&&l.Finished).Select(l=>l.Seconds).DefaultIfEmpty(0).Min();
        if(t.Sensor&&stamp!=null&&a.HasData&&!curveCache.ContainsKey(t.Id)){
            try{WriteDiaryFile(index,stamp+string.Join("|",data.Select(x=>x.ToString("R",dinv))));}
            catch(IOException){}catch(UnauthorizedAccessException){}
        }
        return curveCache[t.Id]=data;
    }
    static string Diff(double seconds){
        if(Math.Abs(seconds)<.005)return "Lik tid";
        return (seconds<0?"−":"+")+ClockText(Math.Abs(seconds));
    }
    static string DurationName(int seconds){
        return seconds<60?seconds+" s":seconds==3600?"1 t":seconds/60+" min";
    }
    void CompareRides(Tour t,RideStats a){
        int count=RideStats.Durations.Length;
        double[] current=TourPeaks(t,a),best=(double[])current.Clone();
        double previous=0,record=0;
        string previousDate="",recordDate="";
        bool timed=a.Laps.Any(l=>l.Kind<0&&l.Interval>0);
        double now=timed?current[count]:t.Best;
        // Source and profile are strict boundaries. An old full course
        // record must never stand in for a measured Gåsbu climb.
        foreach(var old in tours){
            if(!t.Sensor || t.Together)break;
            if(old.Id==t.Id||!old.Sensor||old.Together)continue;
            var data=TourPeaks(old,null);
            for(int i=0;i<count;i++)best[i]=Math.Max(best[i],data[i]);
            if(t.Route.IsFree || old.Route.Id!=t.Route.Id || old.Day>=t.Day)continue;
            double result=timed?data[count]:old.Best;
            if(!(result>0))continue;
            if(previous<=0){previous=result;previousDate=old.Day.ToString("dd.MM.yy",nb);}
            if(record<=0||result<record){record=result;recordDate=old.Day.ToString("dd.MM.yy",nb);}
        }
        powerCurve=RideStats.Durations.Select((sec,i)=>new {
            name=DurationName(sec),seconds=sec,watts=current[i],best=t.Sensor&&!t.Together?best[i]:-1,
            value=current[i]<0?"–":Jval(current[i]),record=!t.Sensor||t.Together||best[i]<0?"–":Jval(best[i]),
            pb=t.Sensor&&!t.Together&&current[i]>=0&&current[i]>=best[i]-.0001
        }).ToArray();
        var rows=new List<object>();
        rows.Add(new{name=timed?"Beste drag i økta":"Denne turen",time=now>0?ClockText(now):"–",delta=""});
        if(previous>0)rows.Add(new{name="Forrige · "+previousDate,time=ClockText(previous),delta=now>0?Diff(now-previous):""});
        if(record>0)rows.Add(new{name="Tidligere pers · "+recordDate,time=ClockText(record),delta=now>0?Diff(now-record):""});
        comparison=rows.ToArray();
    }
    static object[] DiaryRows(IEnumerable<Tour> entries){
        return entries.Select(tour=>new{id=tour.Id,route=tour.Route.Id,name=tour.Route.Title,
            detail=TourCaption(tour),meta=Jval(tour.Meters/1000,"km",2)+"  ·  "+Jtime(tour.Seconds)+"  ·  "+Jval(tour.Climb,"hm"),
            trainer=tour.Sensor,assisted=tour.Together}).ToArray();
    }
    static string DiaryTotal(IEnumerable<Tour> entries){
        return Jval(entries.Sum(t=>t.Meters)/1000,"km",1)+"  ·  "+Jtime(entries.Sum(t=>t.Seconds));
    }
    static string SignedWatts(double delta){
        return double.IsNaN(delta)?"–":delta.ToString("+0;-0;0",nb)+" W";
    }
    static object[] TrainingLaps(RideStats a){
        var output=new List<object>();
        double previous=double.NaN;
        foreach(var lap in a.Laps){
            if(lap.Kind<0)continue;
            string delta=lap.Kind==1&&!double.IsNaN(previous)?"Forrige "+SignedWatts(lap.AvgWatts-previous):"";
            if(lap.Kind==1)previous=lap.AvgWatts;
            string goal=lap.Target>0?"  ·  "+Jval(lap.Target,"W"):"";
            output.Add(new{
                name=lap.Interval+"  "+lap.Phase+"  "+Jtime(lap.Seconds)+goal,
                delta=delta,finished=lap.Finished,seconds=lap.Seconds,
                detail=Jval(lap.AvgWatts,"W")+" / "+Jval(lap.MaxWatts,"W")+" maks   ·   "+
                    Jval(lap.Wkg,"W/kg",2)+(lap.Target>0?"   ·   Avvik "+SignedWatts(lap.AvgWatts-lap.Target):""),
                meta=Jval(lap.AvgHR,"bpm")+" / "+Jval(lap.MaxHR,"bpm")+" maks   ·   "+Jval(lap.AvgCadence,"rpm"),
                target=lap.Target>0?(double?)lap.Target:null,kind=lap.Kind
            });
        }
        return output.ToArray();
    }
    void StatsState(Dictionary<string,object> state){
        RefreshDiary(false);
        state["diary"]=DiaryRows(tours);
        state["diaryTrainer"]=DiaryRows(tours.Where(tour=>tour.Sensor));
        state["diaryManual"]=DiaryRows(tours.Where(tour=>!tour.Sensor));
        state["trainerTotal"]=DiaryTotal(tours.Where(tour=>tour.Sensor));
        state["manualTotal"]=DiaryTotal(tours.Where(tour=>!tour.Sensor));
        state["diarySkipped"]=unreadable;
        var t=activeTour;var a=activeStats;
        state["statsId"]=t==null?"":t.Id;
        state["statsTitle"]=t==null?"":t.Route.Title;
        state["statsSummary"]=t==null?"":TourCaption(t)+" · "+t.Route.World+" · "+
            (t.Route.IsFree?"Fri sykling":t.Route.IsTrack?t.Laps+(t.Laps==1?" runde":" runder"):t.Laps==0?"Del av rute":t.Laps==1?"Fullført":t.Laps+" fullføringer");
        state["graph"]=points??new object[0];
        state["note"]=rideNote;state["rpe"]=exertion.ToString(dinv);state["fitPath"]=fitPath;
        state["stats"]=new object[0];state["laps"]=new object[0];
        if(t==null||a==null)return;
        state["statsTrainer"]=t.Sensor;
        state["powerCurve"]=powerCurve;state["comparison"]=comparison;
        state["diaryFtp"]=diaryFtp;
        var limits=a.PowerLimits!=null&&diaryFtp==a.Ftp?a.PowerLimits:RideStats.ZoneLimits.Select(v=>diaryFtp*v/100).ToArray();
        if(a.HeartLimits!=null){
            state["hrZones"]=a.ProfileZones(a.HeartLimits,true).Select((duration,i)=>{
                int low=i==0?1:a.HeartLimits[i-1]+1;
                string range=i==a.HeartLimits.Length?low+"+ bpm":low+"-"+a.HeartLimits[i]+" bpm";
                double share=a.HRSeconds>0?duration/a.HRSeconds:0;
                return new{name="I-"+(i+1),range=range,time=a.HRSeconds>0?Jtime(duration):"–",seconds=duration,ratio=share,percent=a.HRSeconds>0?Jval(100*share,"%",1):"–"};
            }).ToArray();
        }
        state["zones"]=a.ProfileZones(limits,false).Select((duration,i)=>{
            int low=i==0?0:limits[i-1]+1;
            string range=i==limits.Length?low+"+ W":low+"-"+limits[i]+" W";
            double share=a.PowerSeconds>0?duration/a.PowerSeconds:0;
            return new{name="S"+(i+1),range=range,time=Jtime(duration),seconds=duration,ratio=share,percent=Jval(100*share,"%",1)};
        }).ToArray();
        state["stats"]=new[]{
            PairValue("Aktiv tid",Jtime(t.Seconds)),
            PairValue(t.Together?"Assistert distanse":"Distanse",Jval(t.Meters/1000,"km",2)),
            PairValue("Høydemeter",Jval(t.Climb,"m")),
            PairValue("Snitteffekt",Jval(a.AvgWatts,"W")),
            PairValue("Snittpuls",Jval(a.AvgHR,"bpm")),
            PairValue("Anslått energi",Jval(t.Kcal,"kcal")),
            PairValue("Makseffekt",Jval(a.MaxWatts,"W")),
            PairValue("Normalisert effekt",Jval(a.NP,"W")),
            PairValue("Effekt per kg",Jval(a.Wkg,"W/kg",2)),
            PairValue("Intensitetsfaktor",Jval(a.Intensity,"",2)),
            PairValue("Belastning",Jval(a.Stress,"TSS",1)),
            PairValue("FTP ved start",Jval(a.Ftp,"W")),
            PairValue("Makspuls",Jval(a.MaxHR,"bpm")),
            PairValue("Snittkadens",Jval(a.AvgCadence,"rpm")),
            PairValue("Snittfart",Jval(t.Meters*3.6/t.Seconds,"km/t",1)),
            PairValue("Arbeid",Jval(a.WorkKJ,"kJ",1)),
            PairValue("Makskadens",Jval(a.MaxCadence,"rpm")),
            PairValue("Maksfart",Jval(a.MaxSpeed,"km/t",1)),
            PairValue("Beste 5 sek",Jval(a.Peak5,"W")),
            PairValue("Beste 1 min",Jval(a.Peak60,"W")),
            PairValue("Beste 5 min",Jval(a.Peak300,"W")),
            PairValue("Beste 20 min",Jval(a.Peak1200,"W")),
            PairValue("Laveste punkt",Jval(a.MinAltitude,"m")),
            PairValue("Høyeste punkt",Jval(a.MaxAltitude,"m")),
            PairValue("Snittstigning",Jval(a.AvgGrade,"%",1)),
            PairValue("Bratteste motbakke",Jval(a.MaxGrade,"%",1)),
            PairValue("Bratteste utfor",Jval(a.MinGrade,"%",1)),
            PairValue(t.Route.IsTrack?"Beste rundetid":Course.IsNorwayAddition(t.Route.Id)?"Beste rutetid":"Beste segment",t.Sensor&&t.Best>0?ClockText(t.Best):"—"),
            PairValue("Ryttervekt",Jval(double.IsNaN(a.BodyKg)?t.Kg:a.BodyKg,"kg",1)),
            PairValue("Sykkel",t.Bike),
            PairValue("Effekt registrert",Jtime(a.PowerSeconds)),
            PairValue("Puls registrert",Jtime(a.HRSeconds)),
            PairValue("Kadens registrert",Jtime(a.CadenceSeconds)),
            PairValue("Pauser registrert",Jtime(a.Paused)),
            PairValue("Tid med pauser",Jtime(t.Seconds+a.Paused))
        };
        if(a.Structured){
            state["structured"]=true;
            state["progress"]=Jval(a.Progress,"%",1);
            state["statsSummary"]+="   ·   "+state["progress"]+" av treningsplanen";
            state["timedSplits"]=true;
            state["laps"]=TrainingLaps(a);
            return;
        }
        var efforts=a.Laps.Where(lap=>lap.Interval>0).ToArray();
        bool timed=efforts.Length!=0;
        if(!timed)efforts=a.Laps;
        state["timedSplits"]=timed;
        state["laps"]=efforts.Select((lap,i)=>{
            string name=(timed&&!t.Route.IsTrack?"Drag ":"Runde ")+(timed?lap.Interval:i+1);
            bool done=timed?lap.Finished:i<t.Laps;
            string delta=!done?"Påbegynt":i==0?"":Diff(lap.Seconds-efforts[0].Seconds)+" fra første";
            string distance=lap.Meters>=1000?Jval(lap.Meters/1000,"km",2):Jval(lap.Meters,"m");
            return new{
                name=name+"   ·   "+ClockText(lap.Seconds),delta=delta,finished=done,seconds=lap.Seconds,
                detail=distance+"   ·   "+Jval(lap.AvgWatts,"W")+"   ·   "+Jval(lap.AvgHR,"bpm")+"   ·   "+Jval(lap.AvgCadence,"rpm"),
                meta=Jval(lap.AvgSpeed,"km/t",1)+"  ·  "+Jval(lap.Climb,"hm")+"  ·  "+Jval(lap.Kcal,"kcal")+"  ·  Maks "+Jval(lap.MaxWatts,"W")
            };
        }).ToArray();
    }

    [DllImport("shell32.dll",ExactSpelling=true)]
    static extern int SHGetKnownFolderPath(ref Guid folder,uint flags,IntPtr token,out IntPtr result);
    string DownloadDirectory(){
        if(testing)return ipc;
        var folder=new Guid("374DE290-123F-4565-9164-39C4925E467B");
        IntPtr address=IntPtr.Zero;
        try{
            if(SHGetKnownFolderPath(ref folder,0,IntPtr.Zero,out address)==0&&address!=IntPtr.Zero){
                string path=Marshal.PtrToStringUni(address);
                if(Directory.Exists(path))return path;
            }
        }finally{if(address!=IntPtr.Zero)Marshal.FreeCoTaskMem(address);}
        throw new IOException("Finner ikke Nedlastinger i Windows.");
    }
    static void VerifyFitFile(string path){
        using(var file=File.OpenRead(path)){
            var header=new byte[14];
            if(file.Read(header,0,14)!=14||header[0]!=14||Encoding.ASCII.GetString(header,8,4)!=".FIT"||
                BitConverter.ToUInt32(header,4)+16L!=file.Length||file.Length<=16)
                throw new InvalidDataException("Ugyldig FIT-fil.");
            file.Position=0;
            byte[] block=new byte[65536];
            int crc=0,read;
            while((read=file.Read(block,0,block.Length))>0){
                for(int j=0;j<read;j++){
                    crc^=block[j];
                    for(int b=0;b<8;b++)crc=(crc>>1)^((crc&1)==0?0:0xA001);
                    if(file.Position==read&&j==13&&crc!=0)throw new InvalidDataException("Ugyldig FIT-hode.");
                }
            }
            if(crc!=0)throw new InvalidDataException("Kontroll av FIT-filen mislyktes.");
        }
    }
    void ExportActivity(string id){
        fitPath="";
        if(id!=""&&(activeTour==null||activeTour.Id!=id))SelectStats(id);
        if(activeTour==null)throw new InvalidOperationException("Velg en tur først.");
        string folder=DownloadDirectory();
        string name="Brostein-"+activeTour.Day.ToString("yyyyMMdd-HHmmss",dinv)+"-"+activeTour.Route.Id+
            (activeTour.Sensor?"-rulle":"-manuell-test")+(activeTour.Together?"-assistert":"");
        string temp=Path.Combine(folder,".driv-"+Guid.NewGuid().ToString("N")+".tmp");
        try{
            SaveFit(temp,activeTour,activeStats);
            VerifyFitFile(temp);
            // Atomic no-overwrite move, including simultaneous exports.
            for(int i=1;i<=10000;i++){
                string target=Path.Combine(folder,name+(i==1?"":" ("+i+")")+".fit");
                if(File.Exists(target))continue;
                try{File.Move(temp,target);}
                catch(IOException){if(File.Exists(target))continue;throw;}
                fitPath=target;
                Notify("FIT lagret i "+target+(activeStats.HasData?"":" · Kun totaltall"));
                return;
            }
            throw new IOException("Fant ikke et ledig filnavn i Nedlastinger.");
        }finally{
            try{if(File.Exists(temp))File.Delete(temp);}catch(IOException){}
        }
    }
}
