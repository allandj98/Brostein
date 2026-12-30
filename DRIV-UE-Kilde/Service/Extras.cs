using System;
using System.Collections.Generic;
using System.Linq;

partial class Driv {
    void ResetExtras(){
        ClearDiarySelection();
        if(rider!=null && !AvatarAllowed(rider.Persona))rider.Persona=0;
    }

    static object PairValue(string name,string value){return new{name,value};}
    static string ClockText(double seconds){
        var span=TimeSpan.FromSeconds(Math.Round(seconds,2));
        return ((int)span.TotalHours>0?((int)span.TotalHours)+":":"")+
            span.Minutes.ToString("00")+":"+span.Seconds.ToString("00")+","+(span.Milliseconds/10).ToString("00");
    }
    void ExtraState(Dictionary<string,object> state){
        state["level"]=career.Level.ToString(dinv);
        state["xp"]=career.NeedXP==0?"Maksnivå":career.LevelXP+" / "+career.NeedXP+" XP";
        state["career"]=new[]{
            PairValue("Erfaringspoeng",career.XP.ToString("N0",nb)+" XP"),
            PairValue("Distanse",Jval(career.Metres/1000,"km",2)),
            PairValue("Høydemeter",Jval(career.Climb,"m")),
            PairValue("Ulike ruter fullført",career.DistinctRoutes.ToString(dinv)),
            PairValue("Anslått energi",Jval(career.Kcal,"kcal"))
        };
        var records=new List<object>();
        foreach(var course in routes.Where(r=>!r.IsFree)){
            foreach(var trainer in new[]{true,false}){
                var best=career.Board(course.Id,trainer).FirstOrDefault();
                if(best==null)continue;
                records.Add(new{name=course.Title,meta=ClockText(best.Seconds),
                    detail=(trainer?"Rulle":"Manuell")+" · "+best.Utc.ToLocalTime().ToString("dd.MM.yy",nb)});
            }
        }
        state["records"]=records;
        EquipmentState(state);
        StatsState(state);
    }
    bool ExtraAction(string action,string value){
        switch(action){
            case "equip": EquipItem(value);return true;
            case "profile": EditProfile(value);return true;
            case "color": EditColor(value);return true;
            case "stats": SelectStats(value);return true;
            case "diaryftp": SetDiaryFtp(value);return true;
            case "fit": ExportActivity(value);return true;
            case "note": SetRideNote(value);return true;
            default:return false;
        }
    }
}
