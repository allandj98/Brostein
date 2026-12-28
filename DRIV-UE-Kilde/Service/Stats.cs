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
    void ClearDiarySelection(){
        activeTour=null;activeStats=null;tours=null;indexedAt=DateTime.MinValue;
        rideNote=fitPath="";exertion=unreadable=0;points=null;
    }
    void RefreshDiary(bool force){
        DateTime stamp=Directory.Exists(DiaryHome)?Directory.GetLastWriteTimeUtc(DiaryHome):DateTime.MinValue;
        if(force||tours==null||stamp!=indexedAt){
            tours=DiaryIndex(out unreadable);
            indexedAt=stamp;
        }
    }
    static string TourCaption(Tour t){
        return t.Day.ToString("dd.MM.yyyy · HH:mm",nb)+" · "+(t.Sensor?"Rulle":"Manuell test");
    }
    void SelectStats(string id){
        RefreshDiary(true);
        var t=id==""?tours.FirstOrDefault():tours.Find(item=>item.Id==id);
        if(t==null)throw new InvalidDataException("Fant ikke turen i treningsdagboka.");
        var a=RideStats.Read(t.Location+".stream",t.Seconds,t.Kg);
        activeTour=t;activeStats=a;points=GraphSamples(a,t.Seconds);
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
    void StatsState(Dictionary<string,object> state){
        RefreshDiary(false);
        state["diary"]=tours.Select(tour=>new{id=tour.Id,name=tour.Route.Title,
            detail=TourCaption(tour),meta=Jval(tour.Meters/1000,"km",2)+" · "+Jtime(tour.Seconds)+" · "+Jval(tour.Climb,"hm"),
            trainer=tour.Sensor}).ToArray();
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
        state["stats"]=new[]{
            PairValue("Aktiv tid",Jtime(t.Seconds)),
            PairValue("Distanse",Jval(t.Meters/1000,"km",2)),
            PairValue("Høydemeter",Jval(t.Climb,"m")),
            PairValue("Snitteffekt",Jval(a.AvgWatts,"W")),
            PairValue("Snittpuls",Jval(a.AvgHR,"bpm")),
            PairValue("Anslått energi",Jval(t.Kcal,"kcal")),
            PairValue("Makseffekt",Jval(a.MaxWatts,"W")),
            PairValue("Normalisert effekt",Jval(a.NP,"W")),
            PairValue("Effekt per kg",Jval(a.Wkg,"W/kg",2)),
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
            PairValue(t.Route.IsTrack?"Beste rundetid":Course.IsNorwayAddition(t.Route.Id)?"Beste rutetid":"Beste segment",t.Best>0?ClockText(t.Best):"—"),
            PairValue("Ryttervekt",Jval(double.IsNaN(a.BodyKg)?t.Kg:a.BodyKg,"kg",1)),
            PairValue("Sykkel",t.Bike),
            PairValue("Effekt registrert",Jtime(a.PowerSeconds)),
            PairValue("Puls registrert",Jtime(a.HRSeconds)),
            PairValue("Kadens registrert",Jtime(a.CadenceSeconds))
        };
        state["laps"]=a.Laps.Select((lap,i)=>new{
            name=t.Route.IsTrack?((i<t.Laps?"Runde "+(i+1):"Påbegynt runde")+" · "+ClockText(lap.Seconds)+" · "+Jval(lap.Meters,"m")):"Runde "+(i+1)+" · "+Jtime(lap.Seconds)+" · "+Jval(lap.Meters/1000,"km",2),
            detail=Jval(lap.AvgWatts,"W")+" · "+Jval(lap.AvgHR,"bpm")+" · "+Jval(lap.AvgCadence,"rpm"),
            meta=Jval(lap.AvgSpeed,"km/t",1)+" · "+Jval(lap.Climb,"hm")+" · "+Jval(lap.Kcal,"kcal")+" · Maks "+Jval(lap.MaxWatts,"W")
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
        string name="DRIV-"+activeTour.Day.ToString("yyyyMMdd-HHmmss",dinv)+"-"+activeTour.Route.Id+
            (activeTour.Sensor?"-rulle":"-manuell-test");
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
