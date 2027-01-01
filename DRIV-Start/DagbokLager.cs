using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;

partial class Driv {
    sealed class Tour {
        public string Id,Location,Bike;
        public Course Route;
        public DateTime Day;
        public int Laps;
        public double Meters,Climb,Kcal,Best,Seconds,Kg;
        public bool Sensor,Together;
    }
    // The existing cloud contract carries the 11-field receipt and stream.
    // Keep the source flag and encode assistance in human-readable equipment
    // text as well, so a second PC needs neither a schema change nor a sidecar.
    const string TogetherTag=" · Assistert distanse";
    string DiaryHome { get { return Path.Combine(dir,"Treningsdagbok"); } }
    static readonly CultureInfo dinv=CultureInfo.InvariantCulture;
    static readonly Encoding dutf=new UTF8Encoding(false);
    static void WriteDiaryFile(string path,string body) {
        string tmp=path+"."+Guid.NewGuid().ToString("N")+".tmp";
        try {
            using(var f=new FileStream(tmp,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
                var data=dutf.GetBytes(body);f.Write(data,0,data.Length);f.Flush(true);
            }
            if(File.Exists(path))File.Replace(tmp,path,null);else File.Move(tmp,path);
        }finally{try{File.Delete(tmp);}catch(IOException){}}
    }
    // Only called for a validated game receipt, before career accounting removes it.
    // Archive the stream first. A header is the commit marker, also on retry after a crash.
    void ArchiveTour(string id,string[] fields) {
        string key=Path.GetFileName(id);
        Directory.CreateDirectory(DiaryHome);
        string dst=Path.Combine(DiaryHome,key);
        if(File.Exists(id+".stream")&&!File.Exists(dst+".stream"))
            File.Move(id+".stream",dst+".stream");
        if(File.Exists(dst+".tour"))return;
        bool together=File.Exists(id+".together");
        var date=File.GetLastWriteTimeUtc(id+".ride");
        string bike=rider.Bike.Name+(File.Exists(id+".gravel")?" · Grus":"")+(together?TogetherTag:"");
        var meta=string.Join("|",fields)+"|"+date.Ticks.ToString(dinv)+"|"+rider.Kg.ToString("R",dinv)+"|"+bike.Replace('|',' ');
        WriteDiaryFile(dst+".tour",meta);
    }
    Tour ReadTour(string file) {
        if(new FileInfo(file).Length>2048)return null;
        string key=Path.GetFileNameWithoutExtension(file);
        int split=key.LastIndexOf('_');Guid uid;
        if(split<1||!Guid.TryParseExact(key.Substring(split+1),"N",out uid)||uid==Guid.Empty)return null;
        string routeId=key.Substring(0,split);
        var route=routes.Find(c=>c.Id==routeId);
        // An unavailable or retired course must never hide earlier rides.
        if(route==null && Rutepakker.IsExtraRoute(routeId))
            route=new Course{Id=routeId,Photo=routeId,Title=routeId.Substring(2).Replace('-',' '),Region="Arkiv"};
        if(route==null && Course.IslandId(routeId))
            route=new Course{Id=routeId,Photo=routeId,Title=routeId==Course.FreeId?"Free Ride":"Solerna "+routeId.Substring(8),Region=Course.Island};
        if(route==null)return null;
        string[] f=File.ReadAllText(file,dutf).Trim().Split('|');
        if(f.Length!=11||f[0]!="DRIV1"||(f[7]!="1"&&f[7]!="0"))return null;
        int laps;long stamp;
        if(!int.TryParse(f[1],out laps)||laps<0||laps>(route.IsTrack?65534:100)||!long.TryParse(f[8],out stamp)||
            stamp<=0||stamp>DateTime.MaxValue.Ticks)return null;
        double[] n=new double[6];
        for(int i=0;i<6;i++)
            if(!double.TryParse(f[i==5?9:i+2],NumberStyles.AllowDecimalPoint,dinv,out n[i])
                ||double.IsNaN(n[i])||double.IsInfinity(n[i])||n[i]<0)return null;
        if(n[4]<=0||n[4]>604800||n[0]<=0||n[0]>n[4]*35+1||n[1]>n[0]||n[2]>4*n[4]+.01||
           n[3]>n[4]+.01||n[5]<35||n[5]>200)return null;
        return new Tour{Id=key,Location=Path.Combine(DiaryHome,key),Route=route,Sensor=f[7]=="1",Together=f[10].EndsWith(TogetherTag,StringComparison.Ordinal),
            Day=new DateTime(stamp,DateTimeKind.Utc).ToLocalTime(),Laps=laps,Meters=n[0],Climb=n[1],
            Kcal=n[2],Best=n[3],Seconds=n[4],Kg=n[5],Bike=f[10].EndsWith(TogetherTag,StringComparison.Ordinal)?f[10].Substring(0,f[10].Length-TogetherTag.Length):f[10]};
    }
    List<Tour> DiaryIndex(out int skipped) {
        var list=new List<Tour>();skipped=0;
        try{
            if(Directory.Exists(DiaryHome))foreach(var file in Directory.EnumerateFiles(DiaryHome,"*.tour")) {
                try{var item=ReadTour(file);if(item!=null)list.Add(item);else skipped++;}
                catch(IOException){skipped++;}catch(UnauthorizedAccessException){skipped++;}
            }
        }catch(IOException){skipped++;}catch(UnauthorizedAccessException){skipped++;}
        return list.OrderByDescending(t=>t.Day).ThenBy(t=>t.Id).ToList();
    }
}
