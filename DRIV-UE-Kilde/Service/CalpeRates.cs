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
        if(!trainer || !Regex.IsMatch(key,@"\Acalperates_[a-f0-9]{32}\z"))return 0;
        string[] f=note.Trim().Split('|');int ms;
        if(f.Length!=8 || f[0]!=Revision || f[1]!=key || f[2]!=Start.ToString(Inv) || f[3]!=Finish.ToString(Inv) ||
            !int.TryParse(f[5],NumberStyles.None,Inv,out ms) || !Valid(ms))return 0;
        double entry=Value(f[4]),end=Value(f[6]),road=Value(f[7]);
        if(Math.Abs(end-entry-ms*.001)>.000502 || road<(Finish-Start)*.95 || road>(Finish-Start)*1.05)return 0;
        if(entry<=0 || end>total+.001 || !File.Exists(trace) || new FileInfo(trace).Length>192*1024*1024)return 0;
        double first=-1,pauses=0,prev=0,lastDist=0,work=0;
        foreach(string line in File.ReadLines(trace)){
            var r=line.Split('|');if(r.Length<16)return 0;
            double at=Value(r[0]);
            if(at<entry-.00001)continue;
            double m=Value(r[1]);
            if(first<0){
                if(Math.Abs(at-entry)>.00001)return 0;
                first=lastDist=m;prev=at;pauses=Value(r[14]);continue;
            }
            double w=Value(r[4]),dt=at-prev;
            if(dt<=0 || dt>1.00001 || m<lastDist || m-lastDist>35*dt+.005 || w>3500 || Value(r[14])!=pauses)return 0;
            work+=w*dt;
            if(at>=end-.000001){
                double distance=m-first;
                if(Math.Abs(at-end)>.000002 || Math.Abs(distance-road)>.001 || work<=0)return 0;
                return ms;
            }
            prev=at;lastDist=m;
        }
        return 0;
    }
}

#if STANDALONE
partial class Driv {
    string RatesPath { get{return Path.Combine(profileHome,"Coll-de-Rates-v1.dat");} }
    bool ratesAuthorized;
    string RatesArguments(bool eligible){
        ratesAuthorized=eligible && selected.Id=="calperates" && !guest && !testing && loggedIn && sensor &&
            String.IsNullOrEmpty(Environment.GetEnvironmentVariable("DRIV_QA_HOME")) &&
            DrivSensor.Paired && DrivSensor.Live && resumeLaunch==null;
        if(selected.Id!="calperates" || testing)return "";
        string args=ratesAuthorized?" -DrivRatesLive":"";
        try{
            string board=RatesResults.PublicRows(RatesResults.Load(RatesPath),guest?"":Path.GetFileName(dir));
            if(board.Length>0)args+=" -DrivRatesBoard="+board;
        }catch(Exception){args+=" -DrivRatesUnavailable";}
        return args;
    }
    void SaveRatesResult(bool clean){
        if(!ratesAuthorized || selected.Id!="calperates" || !clean || !sensor || guest || testing)return;
        ratesAuthorized=false;
        string receipt=session+".rates";
        try{
            if(!File.Exists(receipt))return;
            NoLink(receipt);
            if(new FileInfo(receipt).Length>256 || File.Exists(session+".assisted"))return;
            string key=Path.GetFileName(session),path=Path.Combine(DiaryHome,key);
            var ride=ReadTour(path+".tour");
            if(ride==null || ride.Id!=key || !ride.Sensor || ride.Route.Id!="calperates")return;
            int ms=RatesResults.Validate(File.ReadAllText(receipt,dutf),key,path+".stream",ride.Seconds,ride.Sensor);
            if(ms>0){
                var rows=RatesResults.Load(RatesPath);
                var update=RatesResults.Update(rows,Path.GetFileName(dir),ms);
                if(update!=null)WriteDiaryFile(RatesPath,update);
            }
            File.Delete(receipt);
        }catch(Exception){Notify("Turen er lagret. Kunne ikke oppdatere listen for Coll de Rates.");}
    }
}
#endif
