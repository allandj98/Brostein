using System;
using System.Globalization;
using System.Linq;

// The array index is the stable ID in rytter.txt, Studio and Unreal.
// Unlocks use lifetime totals. Buying equipment cannot re-lock a rider.
static class Ryttervalg {
    enum Metric { Free, Distance, Climb, Routes }
    sealed class RiderGoal {
        internal readonly string Name;
        internal readonly Metric Kind;
        internal readonly int Target;
        internal RiderGoal(string name,Metric kind=Metric.Free,int target=0){
            Name=name;Kind=kind;Target=target;
        }
        internal double Value(Karriere career){
            switch(Kind){
                case Metric.Distance: return career.Metres/1000;
                case Metric.Climb: return career.Climb;
                case Metric.Routes: return career.DistinctRoutes;
                default: return 0;
            }
        }
    }
    static readonly RiderGoal[] goals={
        new RiderGoal("Min egen"),
        new RiderGoal("Allan"),
        new RiderGoal("Frozone",Metric.Climb,250),
        new RiderGoal("Homer Simpson",Metric.Distance,10),
        new RiderGoal("Peter Griffin",Metric.Distance,25),
        new RiderGoal("Sabrina Carpenter",Metric.Distance,50),
        new RiderGoal("Volt",Metric.Distance,100),
        new RiderGoal("Lyn",Metric.Routes,3),
        new RiderGoal("Varde",Metric.Climb,1500)
    };
    internal static readonly string[] Names=goals.Select(g=>g.Name).ToArray();
    static readonly CultureInfo nb=CultureInfo.GetCultureInfo("nb-NO");
    internal static bool Valid(int id){return id>=0 && id<goals.Length;}
    internal static bool Unlocked(Karriere career,int id){
        return Valid(id) && goals[id].Value(career)>=goals[id].Target;
    }
    internal static double Fraction(Karriere career,int id){
        if(!Valid(id))return 0;
        RiderGoal g=goals[id];
        return g.Target==0?1:Math.Min(1,g.Value(career)/g.Target);
    }
    internal static string Goal(Karriere career,int id){
        if(!Valid(id))return "";
        RiderGoal g=goals[id];
        switch(g.Kind){
            case Metric.Distance: return "Sykle "+g.Target+" km";
            case Metric.Climb: return "Samle "+g.Target.ToString("N0",nb)+" høydemeter";
            case Metric.Routes: return "Fullfør "+g.Target+" ulike ruter";
            default: return "Tilgjengelig fra start";
        }
    }
    internal static string Progress(Karriere career,int id){
        if(!Valid(id))return "";
        RiderGoal g=goals[id];
        if(g.Kind==Metric.Free)return "Gratis";
        // Never display a rounded-up target while the rider is still locked.
        double n=Math.Min(g.Value(career),g.Target);
        if(g.Kind==Metric.Distance)
            return (Math.Floor(n*10)/10).ToString("0.#",nb)+" / "+g.Target+" km";
        return Math.Floor(n).ToString("N0",nb)+" / "+g.Target.ToString("N0",nb)+
            (g.Kind==Metric.Climb?" hm":" ruter");
    }
}
