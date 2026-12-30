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
    DateTime nextRetryCheck;
    void RetryTrainer(){
        if(!sensor || !playing || trainerAddress==0)return;
        if(DateTime.UtcNow<nextRetryCheck)return;
        nextRetryCheck=DateTime.UtcNow.AddMilliseconds(400);
        string request=session+".reconnect";
        if(File.Exists(request)){
            File.Delete(request);
            DrivSensor.Disconnect();
            retry=true;
        }
        if(retry && !DrivSensor.Busy){
            retry=false;
            DrivSensor.RetryRide(trainerAddress,trainerKey,rider.Kg,rider.Bike,cyclingGravel);
        }
    }
    Recovery Interrupted(){
        if(Riding || !loggedIn || string.IsNullOrEmpty(dir))return null;
        foreach(var path in Directory.EnumerateFiles(dir,"*.resume").OrderByDescending(File.GetLastWriteTimeUtc)){
            var key=Path.GetFileNameWithoutExtension(path);
            var course=routes.Find(c=>key.StartsWith(c.Id+"_",StringComparison.Ordinal));
            Guid guid;
            if(course==null || !Guid.TryParseExact(key.Substring(course.Id.Length+1),"N",out guid) || guid==Guid.Empty)continue;
            var file=Path.Combine(dir,key);
            if(File.Exists(file+".ride") || File.Exists(file+".assisted") || File.Exists(Path.Combine(DiaryHome,key+".tour")) ||
               !File.Exists(file+".stream") || Course.ReadText(file+".ready")!="ready")continue;
            if(new FileInfo(path).Length>128000000)continue;
            var lines=File.ReadLines(path,dutf).Take(2).ToArray();
            if(lines.Length!=2)continue;
            var totals=lines[0].Split('|');
            var values=lines[1].Split('|');
            int watts;
            double metres;
            long bytes;
            if(totals.Length!=8 || totals[0]!="DRIV1" || (totals[7]!="0" && totals[7]!="1") ||
                values.Length!=33 || values[0]!="DRIV2" ||
                !long.TryParse(values[1],out bytes) || bytes<1 || bytes>new FileInfo(file+".stream").Length ||
                !int.TryParse(values[2],out watts) || watts<0 || watts>1800 ||
                !double.TryParse(totals[2],NumberStyles.AllowDecimalPoint,CultureInfo.InvariantCulture,out metres) ||
                !(metres>0 && metres<20000000))continue;
            return new Recovery{Course=course,Base=file,Receipt=lines[0],Trainer=totals[7]=="1",Gravel=File.Exists(file+".gravel"),
                Watts=watts,Bytes=bytes,Metres=metres};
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
        if(!archive && saved.Trainer && (!chosen || !sensor || !DrivSensor.Live))
            throw new InvalidOperationException("Koble til rulla før du fortsetter.");
        if(!archive && !saved.Trainer)SensorAction("manual",saved.Watts.ToString(CultureInfo.InvariantCulture));
        // Samples newer than the snapshot would duplicate active time after
        // restart. Keep a backup of the uncommitted tail before truncation.
        var stream=saved.Base+".stream";
        using(var f=new FileStream(stream,FileMode.Open,FileAccess.ReadWrite,FileShare.None)){
            if(f.Length<saved.Bytes)throw new InvalidDataException("Mangler målinger fra økta.");
            if(f.Length>saved.Bytes){
                f.Position=saved.Bytes;
                using(var tail=File.Create(stream+"."+Guid.NewGuid().ToString("N")+".tail"))f.CopyTo(tail);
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