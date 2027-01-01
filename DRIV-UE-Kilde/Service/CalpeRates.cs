using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.RegularExpressions;

// A separate encrypted list for this Windows account. No reading of other
// riders' profiles, no guest records and no names or hardware identifiers.
internal static class RatesResults {
    internal const int Start=29726, Finish=36226, MaxMs=604800000;
    internal const string Revision="calperates-1";
    internal static bool Valid(int ms){return ms>=(Finish-Start)*1000/35 && ms<=MaxMs;}
    static readonly byte[] Purpose=System.Text.Encoding.UTF8.GetBytes("DRIV/"+Revision);
    static readonly CultureInfo Inv=CultureInfo.InvariantCulture;
    static readonly Regex Profile=new Regex(@"\A[a-f0-9]{64}\z");
    internal sealed class Record {
        internal string ProfileId;
        internal int Slot,Ms;
    }
    internal static List<Record> Load(string path){
        var rows=new List<Record>();
        if(!File.Exists(path))return rows;
        var info=new FileInfo(path);
        if(info.Length>1024*1024 || (info.Attributes&FileAttributes.ReparsePoint)!=0)throw new InvalidDataException();
        var data=ProtectedData.Unprotect(Convert.FromBase64String(File.ReadAllText(path)),Purpose,DataProtectionScope.CurrentUser);
        var ids=new HashSet<string>();
        foreach(string row in System.Text.Encoding.UTF8.GetString(data).Split('\n')){
            string[] f=row.Split('|');int ms;
            if(f.Length!=2 || !Profile.IsMatch(f[0]) || !ids.Add(f[0]) || rows.Count>=4096 ||
               !int.TryParse(f[1],NumberStyles.None,Inv,out ms) || !Valid(ms))throw new InvalidDataException();
            rows.Add(new Record{ProfileId=f[0],Slot=rows.Count+1,Ms=ms});
        }
        return rows;
    }
    internal static string Update(List<Record> rows,string id,int ms){
        if(!Profile.IsMatch(id) || !Valid(ms))throw new InvalidDataException();
        var item=rows.SingleOrDefault(r=>r.ProfileId==id);
        if(item!=null && item.Ms<=ms)return null;
        if(item==null){
            if(rows.Count>=4096)throw new InvalidDataException();
            item=new Record{ProfileId=id,Slot=rows.Count+1};rows.Add(item);
        }
        item.Ms=ms;
        var body=string.Join("\n",rows.Select(r=>r.ProfileId+"|"+r.Ms.ToString(Inv)));
        var encoded=ProtectedData.Protect(System.Text.Encoding.UTF8.GetBytes(body),Purpose,DataProtectionScope.CurrentUser);
        return Convert.ToBase64String(encoded);
    }
    internal static string PublicRows(List<Record> data,string id){
        // No names, local directory, machine identifier or session ID in the game.
        return string.Join("~",data.OrderBy(r=>r.Ms).ThenBy(r=>r.Slot).Take(4)
            .Select(r=>r.Slot.ToString(Inv)+"|"+r.Ms.ToString(Inv)+"|"+(r.ProfileId==id?"1":"0")));
    }
    static double Value(string s){
        double x;
        if(!double.TryParse(s,NumberStyles.AllowDecimalPoint,Inv,out x) || double.IsInfinity(x) || double.IsNaN(x) || x<0)
            throw new InvalidDataException();
        return x;
    }
    // Cross-check both gates against the accepted, archived ride. The native
    // stream is split at exact gate crossings even during interval workouts.
    internal static int Validate(string note,string key,string trace,double total,bool trainer){
        return ValidateSegment("calperates",note,key,trace,total,trainer);
    }
    internal static int ValidateSegment(string route,string note,string key,string trace,double total,bool trainer){
        if(!trainer || (route!="tryvann" && route!="calperates") ||
           !(total>0 && total<=604800) || String.IsNullOrEmpty(note) || note.Length>256 ||
           !Regex.IsMatch(key??"", @"\A"+route+@"_[a-f0-9]{32}\z"))return 0;
        int start=route=="tryvann"?18:Start,finish=route=="tryvann"?5558:Finish;
        string[] f=note.Trim().Split('|');int ms;
        if(f.Length!=8 || f[0]!=route+"-1" || f[1]!=key || f[2]!=start.ToString(Inv) || f[3]!=finish.ToString(Inv) ||
            !int.TryParse(f[5],NumberStyles.None,Inv,out ms) || ms<(finish-start)*1000/35 || ms>MaxMs)return 0;
        try{
            double entry=Value(f[4]),end=Value(f[6]),road=Value(f[7]);
            if(Math.Abs(end-entry-ms*.001)>.000502 || road<(finish-start)*.95 || road>(finish-start)*1.05)return 0;
            if(entry<=0 || end>total+.001 || !File.Exists(trace) || new FileInfo(trace).Length>96*1024*1024 ||
               (File.GetAttributes(trace)&FileAttributes.ReparsePoint)!=0)return 0;
            double first=-1,pauses=0,prev=0,lastDist=0,work=0;
            foreach(string line in File.ReadLines(trace)){
                if(line.Length>1024)return 0;
                var r=line.Split('|');if(r.Length<16)return 0;
                double at=Value(r[0]),m=Value(r[1]),dt=at-prev;
                if(dt<=0 || m<lastDist || m-lastDist>35*dt+.005 || at>total+.001 || m>20000000)return 0;
                if(at<entry-.00001){
                    if(first>=0)return 0;
                    prev=at;lastDist=m;continue;
                }
                double w=Value(r[4]);
                if(w>3500)return 0;
                if(first<0){
                    if(Math.Abs(at-entry)>.00001 || m<start*.7 || (prev>0 && dt>1.00001))return 0;
                    first=lastDist=m;prev=at;pauses=Value(r[14]);continue;
                }
                if(dt>1.00001 || Value(r[14])!=pauses)return 0;
                work+=w*dt;
                if(at>=end-.000001){
                    if(Math.Abs(at-end)>.000002 || Math.Abs(m-first-road)>.001 || work<=0)return 0;
                    return ms;
                }
                prev=at;lastDist=m;
            }
        }catch(InvalidDataException){return 0;}
        return 0;
    }
}

// Small, account-specific daily minima. Keep the local calendar date of
// each ride. The week starts on Monday even across year boundaries.
internal sealed class SegmentCalendar {
    static readonly CultureInfo Inv=CultureInfo.InvariantCulture;
    readonly SortedDictionary<string,int> values=new SortedDictionary<string,int>();
    static bool Known(string route){return route=="tryvann" || route=="calperates";}
    static string Key(string route,DateTime day){return route+"|"+day.ToString("yyyyMMdd",Inv);}
    internal bool Add(string route,DateTime day,int ms){
        int min=(route=="tryvann"?5540:6500)*1000/35;
        if(!Known(route) || ms<min || ms>RatesResults.MaxMs)throw new InvalidDataException();
        string key=Key(route,day);
        int previous;
        if(values.TryGetValue(key,out previous) && previous<=ms)return false;
        values[key]=ms;return true;
    }
    internal int Best(string route,DateTime today,int days=0){
        var day=today.Date;
        if(days==0)return values.Where(x=>x.Key.StartsWith(route+"|",StringComparison.Ordinal))
            .Select(x=>x.Value).DefaultIfEmpty(0).Min();
        int best=0;
        for(int i=0;i<days;i++){
            int ms;
            if(values.TryGetValue(Key(route,day.AddDays(-i)),out ms) && (best==0 || ms<best))best=ms;
        }
        return best;
    }
    internal object Summary(string route,DateTime today){
        int days=((int)today.DayOfWeek+6)%7+1;
        return new{route=route,name=route=="tryvann"?"Gressbanen–Tryvann":"Coll de Rates",
            dayMs=Best(route,today,1),weekMs=Best(route,today,days),allMs=Best(route,today)};
    }
    static byte[] Scope(string profile){
        if(!Regex.IsMatch(profile??"",@"\A[a-f0-9]{64}\z"))throw new InvalidDataException();
        return System.Text.Encoding.UTF8.GetBytes("Brostein/segment-v1/"+profile);
    }
    internal string Encode(string profile){
        string text=String.Join("\n",values.Select(x=>x.Key+"|"+x.Value.ToString(Inv)));
        byte[] data=System.Text.Encoding.UTF8.GetBytes(text);
        return Convert.ToBase64String(ProtectedData.Protect(data,Scope(profile),DataProtectionScope.CurrentUser));
    }
    internal static SegmentCalendar Read(string path,string profile){
        var records=new SegmentCalendar();
        if(!File.Exists(path))return records;
        var info=new FileInfo(path);
        if(info.Length>1024*1024 || (info.Attributes&FileAttributes.ReparsePoint)!=0)throw new InvalidDataException();
        byte[] data=ProtectedData.Unprotect(Convert.FromBase64String(File.ReadAllText(path)),Scope(profile),DataProtectionScope.CurrentUser);
        foreach(string line in System.Text.Encoding.UTF8.GetString(data).Split('\n')){
            string[] f=line.Split('|');int ms;DateTime day;
            if(f.Length!=3 || !DateTime.TryParseExact(f[1],"yyyyMMdd",Inv,DateTimeStyles.None,out day) ||
               !int.TryParse(f[2],NumberStyles.None,Inv,out ms) || !records.Add(f[0],day,ms))throw new InvalidDataException();
        }
        return records;
    }
}

#if STANDALONE
partial class Driv {
    string SegmentPath {get{return Path.Combine(dir,"segments-v1.dat");}}
    bool ratesAuthorized;
    int segmentMs;
    SegmentCalendar PersonalSegments(){return SegmentCalendar.Read(SegmentPath,Path.GetFileName(dir));}
    object[] SegmentBests(){
        if(guest || !loggedIn)return new object[0];
        try{
            var stats=PersonalSegments();
            var today=DateTime.Today;
            return new[]{stats.Summary("tryvann",today),stats.Summary("calperates",today)};
        }catch(Exception){return new object[0];}
    }
    string RatesArguments(bool eligible){
        ratesAuthorized=false;segmentMs=0;
        if((selected.Id!="calperates" && selected.Id!="tryvann") || guest || !loggedIn || testing ||
           !String.IsNullOrEmpty(Environment.GetEnvironmentVariable("DRIV_QA_HOME")))return "";
        ratesAuthorized=eligible && sensor && PowerReady && (Meter.Selected!=0 || DrivSensor.Paired) && resumeLaunch==null;
        string prefix=selected.Id=="tryvann"?" -DrivTryvann":" -DrivRates";
        string args=ratesAuthorized?prefix+"Live":"";
        try{
            int ms=PersonalSegments().Best(selected.Id,DateTime.Today);
            if(ms>0)args+=prefix+"BestMs="+ms.ToString(dinv);
            if(selected.Id=="calperates"){
                // Retain this rider's previous anonymous PB only. Other
                // profiles' results require a separate opt-in room session.
                var prior=RatesResults.Load(Path.Combine(profileHome,"Coll-de-Rates-v1.dat"))
                    .FirstOrDefault(r=>r.ProfileId==Path.GetFileName(dir));
                if(prior!=null && (ms==0 || prior.Ms<ms))ms=prior.Ms;
                if(ms>0)args+=" -DrivRatesBoard=1|"+ms.ToString(dinv)+"|1";
            }
        }catch(Exception){args+=prefix+"Unavailable";}
        return args;
    }
    int CheckSegment(bool clean){
        if(!clean || !ratesAuthorized || !sensor || guest || testing || !PowerReady ||
           File.Exists(session+".manual") || File.Exists(session+".assisted") || File.Exists(session+".together"))return 0;
        string note=session+(selected.Id=="tryvann"?".tryvann":".rates");
        try{
            if(!File.Exists(note))return 0;
            NoLink(note);
            if(new FileInfo(note).Length>256)return 0;
            string[] f=Course.ReadText(session+".ride").Split('|');double seconds;
            if(f.Length!=8 || f[7]!="1" || !double.TryParse(f[6],NumberStyles.AllowDecimalPoint,dinv,out seconds))return 0;
            return RatesResults.ValidateSegment(selected.Id,File.ReadAllText(note,dutf),Path.GetFileName(session),
                session+".stream",seconds,true);
        }catch(Exception){return 0;}
    }
    void SaveRatesResult(bool clean){
        if(!ratesAuthorized || !clean || segmentMs<=0 || !sensor || guest || testing)return;
        ratesAuthorized=false;
        try{
            string key=Path.GetFileName(session),path=Path.Combine(DiaryHome,key);
            var ride=ReadTour(path+".tour");
            if(ride==null || ride.Together || ride.Id!=key || !ride.Sensor || ride.Route.Id!=selected.Id)return;
            var times=PersonalSegments();
            if(times.Add(selected.Id,ride.Day,segmentMs))WriteDiaryFile(SegmentPath,times.Encode(Path.GetFileName(dir)));
            File.Delete(session+(selected.Id=="tryvann"?".tryvann":".rates"));
        }catch(Exception){Notify("Turen er lagret. Kunne ikke oppdatere segmenttider.");}
        finally{segmentMs=0;}
    }
}
#endif
