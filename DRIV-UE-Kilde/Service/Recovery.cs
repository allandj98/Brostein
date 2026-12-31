using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;

partial class Driv {
    sealed class Recovery {
        internal Course Course;
        internal string Base,Receipt;
        internal bool Trainer,Gravel;
        internal int Watts;
        internal long Bytes;
        internal double Metres;
    }
    Recovery resumeLaunch;
    ulong trainerAddress;
    string trainerKey;
    bool retry,cyclingGravel;
    DateTime nextRetryCheck,nextAutoRetry;
    int autoRetries;
    void RetryTrainer(){
        if(!sensor || !playing || trainerAddress==0)return;
        if(DateTime.UtcNow<nextRetryCheck)return;
        nextRetryCheck=DateTime.UtcNow.AddMilliseconds(400);
        string request=session+".reconnect";
        if(DrivSensor.Live)autoRetries=0;
        if(File.Exists(request)){
            File.Delete(request);
            DrivSensor.Disconnect();
            retry=true;autoRetries=0;
        }
        // Never attach a trainer other than the one selected for this ride.
        // A live FTMS connection with revoked control is left read-only.
        if(!DrivSensor.Busy && !DrivSensor.Paired && autoRetries<3 && DateTime.UtcNow>=nextAutoRetry)
            retry=true;
        if(retry && !DrivSensor.Busy){
            nextAutoRetry=DateTime.UtcNow.AddSeconds(15+5*autoRetries++);
            retry=false;
            DrivSensor.RetryRide(trainerAddress,trainerKey,rider.Kg,rider.Bike,cyclingGravel);
        }
    }
    // Validate before truncating a stream or offering a resume. Never let a
    // corrupt newer snapshot hide an older valid ride in this profile.
    static bool ValidSnapshot(string[] totals,string[] values,string file){
        if(totals[7]=="1" && File.Exists(file+".manual"))return false;
        double[] data=new double[values.Length],ride=new double[totals.Length];
        for(int i=1;i<values.Length;i++){
            if(!double.TryParse(values[i],NumberStyles.AllowDecimalPoint|NumberStyles.AllowLeadingSign,
                CultureInfo.InvariantCulture,out data[i]) || !(Math.Abs(data[i])<=1e11))return false;
        }
        for(int i=1;i<totals.Length;i++){
            if(!double.TryParse(totals[i],NumberStyles.AllowDecimalPoint,CultureInfo.InvariantCulture,out ride[i]) ||
                !(ride[i]>=0 && ride[i]<=1e9))return false;
        }
        return data[3]>=0 && data[3]<=data[5] && data[21]>=35 && data[21]<=200 &&
            ride[6]>0 && ride[6]<=604800 && ride[2]<=ride[6]*35+1 && ride[3]<=ride[2] &&
            ride[4]<=ride[6]*4+.01 && ride[5]<=ride[6]+.01;
    }
    Recovery Interrupted(){
        if(Riding || !loggedIn || string.IsNullOrEmpty(dir))return null;
        foreach(var path in Directory.EnumerateFiles(dir,"*.resume").OrderByDescending(File.GetLastWriteTimeUtc)){
            try{
                var key=Path.GetFileNameWithoutExtension(path);
                var course=routes.Find(c=>key.StartsWith(c.Id+"_",StringComparison.Ordinal));
                Guid guid;
                if(course==null || !Guid.TryParseExact(key.Substring(course.Id.Length+1),"N",out guid) || guid==Guid.Empty)continue;
                var file=Path.Combine(dir,key);
                if(File.Exists(file+".ride") || File.Exists(file+".assisted") || File.Exists(Path.Combine(DiaryHome,key+".tour")) ||
                   !File.Exists(file+".stream") || Course.ReadText(file+".ready")!="ready")continue;
                if(new FileInfo(path).Length>128000000)continue;
                string[] lines;
                using(var input=new StreamReader(path,dutf)){
                    // The seven required rows include a potentially long ghost trace.
                    // Only parse the two bounded headers during menu refresh.
                    lines=new[]{input.ReadLine(),input.ReadLine()};
                    if(lines.Any(x=>x==null||x.Length>4096) || input.Peek()<0)continue;
                }
                var totals=lines[0].Split('|');
                var values=lines[1].Split('|');
                int watts;
                double metres;
                long bytes;
                if(totals.Length!=8 || totals[0]!="DRIV1" || (totals[7]!="0" && totals[7]!="1") ||
                    values.Length!=33 || values[0]!="DRIV2" || !ValidSnapshot(totals,values,file) ||
                    !long.TryParse(values[1],out bytes) || bytes<1 || bytes>new FileInfo(file+".stream").Length ||
                    !int.TryParse(values[2],out watts) || watts<0 || watts>1800 ||
                    !double.TryParse(totals[2],NumberStyles.AllowDecimalPoint,CultureInfo.InvariantCulture,out metres) ||
                    !(metres>0 && metres<20000000))continue;
                return new Recovery{Course=course,Base=file,Receipt=lines[0],Trainer=totals[7]=="1",Gravel=File.Exists(file+".gravel"),
                    Watts=watts,Bytes=bytes,Metres=metres};
            }catch(IOException){continue;}catch(UnauthorizedAccessException){continue;}
        }
        return null;
    }
    void RecoveryState(Dictionary<string,object> d){
        var saved=Interrupted();
        if(saved==null)return;
        d["resumeRoute"]=saved.Course.Id;
        d["resumeManual"]=!saved.Trainer;
        d["resumeWatts"]=saved.Watts;
        d["resumeMeters"]=saved.Metres;
        d["resumeGravel"]=saved.Gravel;
    }
    void ContinueSaved(bool archive){
        var saved=Interrupted();
        if(saved==null)throw new InvalidOperationException("Fant ingen avbrutt økt i denne profilen.");
        if(!archive && saved.Trainer && (!chosen || !sensor || !PowerReady))
            throw new InvalidOperationException("Koble til rulla før du fortsetter.");
        if(!archive && !saved.Trainer)SensorAction("manual",saved.Watts.ToString(CultureInfo.InvariantCulture));
        // Samples newer than the snapshot would duplicate active time after
        // restart. Keep a backup of the uncommitted tail before truncation.
        var stream=saved.Base+".stream";
        using(var f=new FileStream(stream,FileMode.Open,FileAccess.ReadWrite,FileShare.None)){
            if(f.Length<saved.Bytes)throw new InvalidDataException("Mangler målinger fra økta.");
            if(f.Length>saved.Bytes){
                f.Position=saved.Bytes;
                using(var tail=File.Create(stream+"."+Guid.NewGuid().ToString("N")+".tail")){
                    f.CopyTo(tail);tail.Flush(true);
                }
                f.SetLength(saved.Bytes);
            }
        }
        File.Delete(saved.Base+".error");
        File.Delete(saved.Base+".reconnect");
        if(archive){
            WriteDiaryFile(saved.Base+".ride",saved.Receipt);
            File.SetLastWriteTimeUtc(saved.Base+".ride",File.GetLastWriteTimeUtc(saved.Base+".resume"));
            selected=saved.Course;
            ImportRide(saved.Course,saved.Base,saved.Trainer);
            var key=Path.GetFileName(saved.Base);
            if(!File.Exists(Path.Combine(DiaryHome,key+".tour")))throw new IOException("Kunne ikke lagre turen i dagboka.");
            File.Delete(saved.Base+".resume");
            finished=key;ExtraAction("stats",key);
            Notify("Økta er lagret fram til siste kontrollpunkt.");
            return;
        }
        resumeLaunch=saved;
        try{
            var id=saved.Course.Id+(saved.Gravel?"|gravel":"");
#if STANDALONE
            StartGame(id,false,false);
#else
            StartGame(id,false,null,false);
#endif
        }finally{resumeLaunch=null;}
    }
}