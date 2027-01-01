using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading;
using System.Xml;
using System.Xml.Linq;

// Offline profile. Money is always counted in slices (6 per pizza) and beers.
// A receipt, its rewards, and the deduplication key are committed together.
sealed partial class Karriere {
    internal sealed class Item {
        internal int Slot, Index, Slices, Beers, Team, Frame;
        internal double Kg, Aero; // kg and percentage points of total CdA
        internal string Name, Key, Club;
    }
    internal sealed class Chest {
        internal string Route, Bike;
        internal bool First, Beer;
    }
    internal sealed class Time {
        internal string Route;
        internal bool Sensor;
        internal DateTime Utc;
        internal double Seconds;
    }
    // Completion counts are cumulative. Laps 1..Paid have already been opened.
    // First preserves the original first-lap odds when resuming the same rolls.
    sealed class LiveFinishes {
        internal string Route;
        internal int Paid;
        internal bool First;
    }
    sealed class State {
        // Accumulate fractions across rides. Spendable rewards are separate
        // from lifetime totals, so purchases don't affect the next threshold.
        internal decimal Metres, Climb, Kcal;
        internal int Slices, Beers;
        internal readonly HashSet<string> Owned=new HashSet<string>();
        internal readonly HashSet<string> Finished=new HashSet<string>();
        internal readonly HashSet<Guid> Claims=new HashSet<Guid>();
        internal readonly Dictionary<Guid,LiveFinishes> Live=new Dictionary<Guid,LiveFinishes>();
        internal readonly List<Chest> Pending=new List<Chest>();
        internal readonly List<Time> Times=new List<Time>();
    }

    readonly string path;
    State current=new State();
    internal string Problem {get;private set;}
    internal readonly List<Item> Items=new List<Item>();
    internal List<Chest> Chests {get{return current.Pending;}}
    internal double Metres {get{return (double)current.Metres;}}
    internal double Climb {get{return (double)current.Climb;}}
    internal double Kcal {get{return (double)current.Kcal;}}
    internal int Slices {get{return current.Slices;}}
    internal int Beers {get{return current.Beers;}}
    internal int XP {get{return (int)(current.Metres/100m+current.Climb/10m);}}
    // Level 1 starts at 0. Costs are 80, 100, 120 ... 2040 XP.
    static int FloorXP(int level){return (level-1)*(80+10*(level-2));}
    internal int Level {
        get {
            int x=XP,n=1;
            while(n<100 && x>=FloorXP(n+1))n++;
            return n;
        }
    }
    internal int LevelXP {get{return Level==100?0:XP-FloorXP(Level);}}
    internal int NeedXP {get{return Level==100?0:80+20*(Level-1);}}

    // Include older course badges in the rider goal only. Leave first-chest
    // accounting to Record, even for routes completed before careers existed.
    readonly HashSet<string> badges=new HashSet<string>();
    internal int DistinctRoutes {get{return current.Finished.Union(badges).Count(ValidRoute);}}
    internal Karriere(string dir,string home,IEnumerable<Course> routes=null) {
        path=Path.Combine(dir,"karriere-v1.xml");
        if(routes!=null)foreach(var route in routes)if(route.Done)badges.Add(route.Id);
        LoadCatalog(home);
        Problem="";
        try {
            Directory.CreateDirectory(dir);
            using(Lock())current=Read();
        }catch(Exception ex){
            if(!(ex is IOException || ex is UnauthorizedAccessException ||
                 ex is InvalidDataException || ex is FormatException || ex is XmlException ||
                 ex is OverflowException || ex is ArgumentException))throw;
            Problem="Kunne ikke lese karrieren. Lagring er stanset for å beskytte profilen.";
        }
    }

    // Editable balance table. The values apply in DRIV only. Brand names are
    // drawn from the same inventory as the bike viewer, in the same order.
    static void Stats(Item i,double kg,double aero,int pizzas,int beers){
        i.Kg=kg;i.Aero=aero;i.Slices=pizzas*6;i.Beers=beers;
    }
    static void FrameStats(Item i){
        switch(i.Index){
            case 0: Stats(i,10,   0,  0,0);break; // Fjord, starter
            case 1: Stats(i,8.9, .15, 0,4);break;
            case 2: Stats(i,9.5, .80, 1,0);break;
            case 3: Stats(i,9.0,1.25, 2,0);break;
            case 4: Stats(i,8.2, .40, 0,7);break;
            case 5: Stats(i,9.7, .20, 0,1);break;
            case 6: Stats(i,8.35,1.8, 3,0);break;
            case 7: Stats(i,9.4, .30, 0,2);break;
            case 8: Stats(i,8.4,1.25, 1,3);break;
            case 9: Stats(i,8.0,2.10, 2,5);break;
            default: throw new InvalidDataException("Ukjent sykkel.");
        }
    }
    static void ProStats(Item i,string kind){
        if(i.Name=="Colnago Y1Rs" || kind=="Spesialutgave" || kind=="TT-prototype")
            Stats(i,6.8,3.5,10,24);
        else switch(i.Frame){
            case 1: case 4: Stats(i,6.8,2.0,5,18);break;   // climbing
            case 2: case 6: Stats(i,7.25,3.0,7,10);break;  // aero
            case 3: case 9: Stats(i,7.65,3.4,8,9);break;   // time trial
            default: Stats(i,7.0,2.6,6,14);break;
        }
    }
    void LoadCatalog(string home){
        foreach(string line in File.ReadLines(Path.Combine(home,"Utstyr.csv"),Encoding.UTF8).Skip(1)){
            var v=line.Split(';');
            int slot=v[0]=="bike"?0:v[0]=="jersey"?3:v[0]=="socks"?6:-1;
            if(slot<0)continue;
            int n=int.Parse(v[1],CultureInfo.InvariantCulture);
            var item=new Item{Slot=slot,Index=n,Frame=n,Name=v[2],Key=v[0]+"/"+v[1]};
            if(slot==0)FrameStats(item);
            else if(slot==3)Stats(item,0,n==9?2.0:n*.20,(n+1)/2,n==9?10:2*(n/2));
            else Stats(item,0,n==9?1.0:n*.10,n==9?2:0,n==9?7:n);
            Items.Add(item);
        }
        string pro=Path.Combine(home,"Proff","sykler.tsv");
        int index=0;
        if(File.Exists(pro))foreach(string line in File.ReadLines(pro,Encoding.UTF8)){
            var v=line.Split('\t');if(v.Length!=10)continue;
            var item=new Item{Slot=10,Index=index++,Name=v[3],Club=v[1],
                Team=int.Parse(v[0],CultureInfo.InvariantCulture),Frame=int.Parse(v[4],CultureInfo.InvariantCulture),
                Key="pro/"+v[0]+"/"+v[2]+"/"+v[3]};
            ProStats(item,v[2]);
            Items.Add(item);
        }
        if(Items.Select(x=>x.Key).Distinct().Count()!=Items.Count)
            throw new InvalidDataException("Duplisert vare i butikken.");
    }
    internal Item Find(int slot,int index){return Items.Find(i=>i.Slot==slot && i.Index==index);}
    internal bool Owns(int slot,int index){
        if(slot==1)return index>=0 && index<=18;
        if(slot!=0 && slot!=3 && slot!=6 && slot!=10)return slot>0 && slot<8 && index>=0 && index<10;
        var i=Find(slot,index);
        return i!=null && ((slot!=10 && index==0) || current.Owned.Contains(i.Key));
    }
    internal void Enforce(Rider rider){
        if(!Ryttervalg.Unlocked(this,rider.Persona))rider.Persona=0;
        if(rider.Paint!=0){
            Item pro=Find(10,rider.ProIndex);
            if(pro!=null && pro.Team==rider.Paint && Owns(10,pro.Index))
                rider.Kit[0]=pro.Frame; // purchased pro bike can use a locked base shape
            else {rider.StandardBike();rider.Kit[0]=0;}
        }else if(!Owns(0,rider.Kit[0])){rider.StandardBike();rider.Kit[0]=0;}
        if(!Owns(3,rider.Kit[3]))rider.Kit[3]=0;
        if(!Owns(6,rider.Kit[6]))rider.Kit[6]=0;
        foreach(int part in new[]{3,4})if(!Owns(3,rider.Edition[part]))rider.Edition[part]=0;
    }
    Item EquippedBike(Rider rider){
        if(rider.Paint>0){
            Item p=Find(10,rider.ProIndex);
            return p!=null && p.Team==rider.Paint && Owns(10,p.Index)?p:Find(0,0);
        }
        return Find(0,Owns(0,rider.Kit[0])?rider.Kit[0]:0);
    }
    internal double BikeKg(Rider rider){return EquippedBike(rider).Kg;}
    internal double Aero(Rider rider){
        double reduction=EquippedBike(rider).Aero;
        foreach(int slot in new[]{3,6})
            if(Owns(slot,rider.Kit[slot]))reduction+=Find(slot,rider.Kit[slot]).Aero;
        return Math.Round(reduction,2);
    }
    internal bool Buy(Item item){
        if(item==null || !Items.Contains(item) || item.Slices+item.Beers==0)return false;
        return Change(s=>{
            if(s.Slices<item.Slices || s.Beers<item.Beers || !s.Owned.Add(item.Key))return false;
            s.Slices-=item.Slices;s.Beers-=item.Beers;
            return true;
        });
    }

    internal List<Time> Board(string route,bool sensor){return Ranked(current,route,sensor).Take(10).ToList();}
    static IEnumerable<Time> Ranked(State s,string route,bool sensor){
        return s.Times.Where(t=>t.Route==route && t.Sensor==sensor).OrderBy(t=>t.Seconds).ThenBy(t=>t.Utc);
    }
    static bool ValidRoute(string route){
        return Course.IsNorwayAddition(route) || route=="tryvann" || route=="kongsveien" || route=="s10" || Rutepakker.IsExtraRoute(route) || Course.IslandId(route) ||
            (route!=null && route.Length==2 && route[0]=='s' && route[1]>='1' && route[1]<='9');
    }
    internal bool Record(string session,string route,bool sensor,double meters,double climbed,
                         double kcal,double segmentSeconds,bool complete){
        return Record(session,route,sensor,meters,climbed,kcal,segmentSeconds,complete?1:0);
    }
    internal bool Record(string session,string route,bool sensor,double meters,double climbed,
                         double kcal,double segmentSeconds,int completions){
        return FinalizeRide(session,route,sensor,meters,climbed,kcal,segmentSeconds,completions,false,null);
    }
    internal void GrantFinishes(string session,string route,int completions,Action<int,bool,string> onReward){
        if(completions>0)ApplyFinishes(session,route,completions,null,true,onReward);
    }
    internal bool RecordAndOpen(string session,string route,bool sensor,double meters,double climbed,
                                double kcal,double segmentSeconds,int completions,Action<int,bool,string> onReward){
        return FinalizeRide(session,route,sensor,meters,climbed,kcal,segmentSeconds,completions,true,onReward);
    }
    bool FinalizeRide(string session,string route,bool sensor,double meters,double climbed,
                      double kcal,double segmentSeconds,int completions,bool autoOpen,Action<int,bool,string> onReward){
        if(!(meters>0 && meters<=20000000 && climbed>=0 && climbed<=meters && kcal>=0 && kcal<=1000000 &&
             segmentSeconds>=0 && segmentSeconds<=604800))return false;
        return ApplyFinishes(session,route,completions,s=>{
            int beforeSlices=(int)(s.Kcal/100m),beforeBeers=(int)(s.Climb/150m);
            s.Metres+=(decimal)meters;s.Climb+=(decimal)climbed;s.Kcal+=(decimal)kcal;
            s.Slices+=((int)(s.Kcal/100m)-beforeSlices);
            s.Beers+=((int)(s.Climb/150m)-beforeBeers);
            if(segmentSeconds>0){
                s.Times.Add(new Time{Route=route,Sensor=sensor,Seconds=segmentSeconds,Utc=DateTime.UtcNow});
                foreach(var t in Ranked(s,route,sensor).Skip(10).ToList())s.Times.Remove(t);
            }
        },autoOpen,onReward);
    }
    bool ApplyFinishes(string session,string route,int completions,Action<State> finalize,
                       bool autoOpen,Action<int,bool,string> onReward){
        if(!ValidRoute(route) || completions<0 || completions>100 || string.IsNullOrWhiteSpace(session) ||
           session.IndexOfAny(Path.GetInvalidPathChars())>=0)return false;
        string basename=Path.GetFileName(session);
        Guid id;
        if(basename.Length!=route.Length+33 || !basename.StartsWith(route+"_",StringComparison.Ordinal) ||
           !Guid.TryParseExact(basename.Substring(route.Length+1),"N",out id) || id==Guid.Empty)return false;
        var notifications=new List<Action>();
        bool committed=Change(s=>{
            if(s.Claims.Contains(id))return false;
            LiveFinishes live;
            if(s.Live.TryGetValue(id,out live) && live.Route!=route)return false;
            int paid=live==null?0:live.Paid;
            if(completions>paid){
                bool premium=live==null?s.Finished.Add(route):live.First;
                // Reproduce the old single-session sequence, including all random
                // draws for earlier laps, without awarding any of them again.
                var rng=new Random(id.GetHashCode());
                var pool=Items.Where(i=>i.Slot==10).ToList();
                if(pool.Count==0)pool=Items.Where(i=>i.Slot==0 && i.Index!=0).ToList();
                for(int j=1;j<=completions;j++){
                    bool first=premium && j==1;
                    var chest=new Chest{Route=route,First=first,Beer=rng.Next(2)==1,Bike=""};
                    if(rng.Next(100)<(first?50:5) && pool.Count>0)chest.Bike=pool[rng.Next(pool.Count)].Key;
                    if(j<=paid)continue;
                    if(!autoOpen){s.Pending.Add(chest);continue;}
                    int lap=j;string receipt=Award(s,chest);
                    if(onReward!=null)notifications.Add(()=>onReward(lap,first,receipt));
                }
                if(finalize==null)s.Live[id]=new LiveFinishes{Route=route,Paid=completions,First=premium};
            }else if(finalize==null)return false;
            if(finalize!=null){
                finalize(s);
                s.Live.Remove(id);
                s.Claims.Add(id);
            }
            return true;
        });
        // Delivery happens only after the atomic save, with no profile lock held.
        if(committed)foreach(var notify in notifications)notify();
        return committed;
    }
    string Award(State s,Chest chest){
        int bonus=chest.First?3:1;
        s.Slices+=bonus;
        string receipt=bonus==1?"+1 pizzastykke":"+3 pizzastykker";
        if(chest.Bike!=""){
            var item=Items.Find(i=>i.Key==chest.Bike);
            if(item!=null && s.Owned.Add(chest.Bike))
                receipt+="  ·  Ny sykkel! "+item.Name+(item.Team==0?"":" ("+item.Club+")");
            else{
                receipt+=item==null?"  ·  Erstatning":"  ·  Du har "+item.Name+" fra før";
                if(chest.Beer){s.Beers+=2;receipt+="  ·  +2 øl";}
                else{s.Slices+=3;receipt+="  ·  +3 pizzastykker";}
            }
        }
        return receipt;
    }
    internal string Open(){
        string receipt="Ingen kister å åpne.";
        Change(s=>{
            if(s.Pending.Count==0)return false;
            var chest=s.Pending[0];
            s.Pending.RemoveAt(0);
            receipt=Award(s,chest);
            return true;
        });
        return receipt;
    }

    // Read the newest snapshot while holding an exclusive lock. A second
    // launcher can neither charge twice nor overwrite another ride's totals.
    FileStream Lock(){
        for(int attempt=0;;attempt++){
            try{return File.Open(path+".lock",FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None);}
            catch(IOException){if(attempt>=20)throw;Thread.Sleep(20);}
        }
    }
    bool Change(Func<State,bool> apply){
        if(Problem!="")throw new IOException(Problem);
        using(Lock()){
            var next=Read();
            bool changed=apply(next);
            if(changed)Save(next);
            current=next;
            return changed;
        }
    }
    void Save(State s){
        var doc=new XElement("career",new XAttribute("version",1),
            new XAttribute("metres",s.Metres),new XAttribute("climb",s.Climb),new XAttribute("kcal",s.Kcal),
            new XAttribute("slices",s.Slices),new XAttribute("beers",s.Beers),
            s.Claims.Select(id=>new XElement("ride",id.ToString("N"))),
            s.Live.Select(entry=>new XElement("live",new XAttribute("id",entry.Key.ToString("N")),
                new XAttribute("route",entry.Value.Route),new XAttribute("paid",entry.Value.Paid),
                new XAttribute("first",entry.Value.First))),
            s.Finished.Select(route=>new XElement("finished",route)),
            s.Owned.Select(key=>new XElement("own",key)),
            s.Pending.Select(c=>new XElement("chest",new XAttribute("route",c.Route),
                new XAttribute("first",c.First),new XAttribute("bike",c.Bike),new XAttribute("beer",c.Beer))),
            s.Times.Select(t=>new XElement("time",new XAttribute("route",t.Route),
                new XAttribute("sensor",t.Sensor),new XAttribute("utc",t.Utc),new XAttribute("seconds",t.Seconds))));
        string temp=path+".new";
        using(var f=File.Create(temp)){doc.Save(f);f.Flush(true);}
        // Keep the profile lock. Retry only a transient sharing violation
        // during atomic rename; never run the receipt mutation a second time.
        for(int attempt=0;;attempt++){
            try{
                if(File.Exists(path))File.Replace(temp,path,path+".bak");
                else File.Move(temp,path);
                return;
            }catch(IOException e){
                int code=e.HResult&65535;
                if((code!=32 && code!=33) || attempt>=8 || !File.Exists(temp))throw;
                Thread.Sleep(15*(attempt+1));
            }
        }
    }
    State Read(){
        var s=new State();
        if(!File.Exists(path)){
            if(File.Exists(path+".bak"))throw new InvalidDataException("Mangler karrierefil.");
            return s;
        }
        XElement doc;
        var settings=new XmlReaderSettings{DtdProcessing=DtdProcessing.Prohibit,XmlResolver=null,MaxCharactersInDocument=32000000};
        using(var input=File.OpenRead(path))
        using(var reader=XmlReader.Create(input,settings))doc=XElement.Load(reader);
        if(doc.Name!="career" || (string)doc.Attribute("version")!="1")
            throw new InvalidDataException("Ukjent karriereversjon.");
        s.Metres=(decimal)doc.Attribute("metres");s.Climb=(decimal)doc.Attribute("climb");
        s.Kcal=(decimal)doc.Attribute("kcal");s.Slices=(int)doc.Attribute("slices");s.Beers=(int)doc.Attribute("beers");
        if(s.Metres<0 || s.Climb<0 || s.Climb>s.Metres || s.Kcal<0 || s.Slices<0 || s.Beers<0)
            throw new InvalidDataException("Ugyldig karrieresaldo.");
        foreach(var v in doc.Elements("ride"))s.Claims.Add(Guid.ParseExact(v.Value,"N"));
        foreach(var v in doc.Elements("own"))s.Owned.Add(v.Value);
        foreach(var v in doc.Elements("finished"))s.Finished.Add(v.Value);
        foreach(var v in doc.Elements("live")){
            Guid id;
            string route=(string)v.Attribute("route");
            int paid=(int?)v.Attribute("paid")??0;
            bool? first=(bool?)v.Attribute("first");
            if(!Guid.TryParseExact((string)v.Attribute("id"),"N",out id) || id==Guid.Empty ||
               !ValidRoute(route) || !s.Finished.Contains(route) || paid<1 || paid>100 || !first.HasValue ||
               s.Claims.Contains(id) || s.Live.ContainsKey(id))throw new InvalidDataException("Ugyldig rundebelønning.");
            s.Live.Add(id,new LiveFinishes{Route=route,Paid=paid,First=first.Value});
        }
        foreach(var v in doc.Elements("chest")){
            var c=new Chest{Route=(string)v.Attribute("route"),First=(bool)v.Attribute("first"),
                Bike=(string)v.Attribute("bike"),Beer=(bool)v.Attribute("beer")};
            if(!ValidRoute(c.Route) || c.Bike==null)throw new InvalidDataException("Ugyldig kiste.");
            s.Pending.Add(c);
        }
        foreach(var v in doc.Elements("time")){
            var t=new Time{Route=(string)v.Attribute("route"),Sensor=(bool)v.Attribute("sensor"),
                Utc=(DateTime)v.Attribute("utc"),Seconds=(double)v.Attribute("seconds")};
            if(!ValidRoute(t.Route) || !(t.Seconds>0 && t.Seconds<=604800))throw new InvalidDataException("Ugyldig tid.");
            s.Times.Add(t);
        }
        return s;
    }
}
