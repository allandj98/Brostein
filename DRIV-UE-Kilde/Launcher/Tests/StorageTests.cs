using System;
using System.IO;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;
static class StorageTests {
    static void Require(bool ok,string name){if(!ok)throw new Exception(name);Console.WriteLine("PASS "+name);}
    public static int Main(string[] args){
        string slot=args[0],home=args[1],control=args[2];
        if(Directory.Exists(home))throw new Exception("Fresh profile required.");
        Action<string> mode=x=>File.WriteAllText(control,x);
        try{
            mode("on");var s=new Store(slot,home);s.Refresh();
            Require(s.current.routes.Length>=50 && s.current.routes.Sum(c=>c.variants==null?0:c.variants.Length)>=17,"complete catalog and variants");
            foreach(var loop in new[]{"rvvblue","rvvyellow","rvvred","calpecosta","calpevall","calperates"}){
                var card=s.current.Find(loop);
                Require(card!=null && card.step==0 && s.current.Parts(card).All(f=>File.Exists(Path.Combine(slot,"Seed",f.sha256))),loop+" included offline");
            }
            bool low=false;try{Store.CheckFree(4100,5500);}catch(IOException){low=true;}Require(low,"low disk");
            s.Reset();s.Prepare("ghettodromen",false,false);Require(s.local>0 && s.downloaded==0,"offline starter");
            var belgium=s.current.routes.Where(c=>c.country=="Belgia").ToArray();
            s.SaveOffline(belgium);
            Require(belgium.Length==3 && s.UniqueParts(belgium).Length<belgium.Sum(c=>c.depends.Length),"one copy of each shared asset per country");
            Require(s.CacheBytes()==0 && s.downloaded==0,"seeded country uses no additional cache or network");
            s=new Store(slot,home);
            Require(belgium.All(c=>s.prefs.pinned.Contains(c.id)&&s.Available(s.current,c.id,true)),"country choices survive restart");
            var duplicate=s.current.Parts(s.current.Find("ghettodromen")).First();
            File.Copy(Path.Combine(slot,"Seed",duplicate.sha256),s.ObjectPath(duplicate));
            string unrelated=Path.Combine(s.Cache,new string('a',64));
            File.WriteAllText(unrelated,"not a route");
            Require(s.Evict("ghettodromen",true)==0 && File.Exists(s.ObjectPath(duplicate)),"active cache copy protected");
            Require(s.Evict("",true)==duplicate.size && File.Exists(unrelated) && s.Available(s.current,"ghettodromen",true),"remove duplicate and keep original and unknown files");
            mode("bad");bool bad=false;try{s.Prepare("tryvann",false,false,true);}catch(InvalidDataException){bad=true;}
            Require(bad&&!s.Available(s.current,"tryvann"),"reject damaged download");
            mode("1500000");s.Reset();
            var run=Task.Run(()=>s.Prepare("tryvann",false,false));
            for(int i=0;i<160 && s.downloaded<300000;i++)Thread.Sleep(50);
            s.paused=true;Thread.Sleep(550);long before=s.downloaded;Thread.Sleep(320);
            Require(before>0&&s.downloaded==before,"pause");
            s.paused=false;Thread.Sleep(410);s.cancel=true;
            try{run.Wait();}catch(AggregateException){}
            Require(s.downloaded>before&&!s.Available(s.current,"tryvann"),"resume and cancel");
            long partial=Directory.GetFiles(s.Cache,"*.part").Sum(f=>new FileInfo(f).Length);
            mode("on");s=new Store(slot,home);s.Reset();s.Prepare("tryvann",false,true);
            Require(partial>0&&s.resumed==partial&&s.downloaded+partial+s.reused==s.goal,"range across restart");
            var p=s.current.Parts(s.current.Find("tryvann")).First(x=>x.path.EndsWith("dmap"));
            File.WriteAllBytes(s.ObjectPath(p),new byte[7]);s.Reset();s.Prepare("tryvann",false,true,true);
            Require(s.downloaded==p.size && s.Available(s.current,"tryvann",true),"repair only damaged file");
            mode("bad");
            s.Prepare("ghettodromen",false,false);
            Require(s.Remove("tryvann",false)==0 && s.Available(s.current,"tryvann",true),"corrupt archive cannot replace only verified copy");
            mode("on");
            foreach(var r in s.current.routes){
                s.Reset();s.Prepare(r.id,false,r.id=="sorkedalen");Require(s.Available(s.current,r.id,true),r.id+" "+s.downloaded);
            }
            var expected=s.current.routes.SelectMany(c=>new[]{c.id}.Concat(c.variants??new string[0])).ToArray();
            try{
                var loaded=s.MountRide(s.current,"tryvann",false).Split(',');
                Require(loaded.Length==expected.Length && expected.All(loaded.Contains),"mount all routes and variants");
                Require(s.current.packages.All(item=>Trust.Hash(Path.Combine(s.view,item.path))==item.sha256),"mounted checksums");
            }finally{s.Unmount();}
            long remove=s.Remove("sorkedalen",false);long actual=s.Remove("sorkedalen",true);
            Require(remove==actual&&s.Available(s.current,"tryvann",true),"shared Oslo dependencies survive");
            s.prefs.limit=1;s.Evict("hamar-gasbu");
            Require(s.Available(s.current,"tryvann",true)&&s.Available(s.current,"hamar-gasbu",true)&&!s.Available(s.current,"kongsveien"),"pin and active route survive LRU");
            mode("off");s=new Store(slot,home);s.Reset();s.Prepare("tryvann",false,false);
            Require(s.downloaded==0&&s.reused==s.goal,"offline on restart");
            return 0;
        }finally{mode("on");}
    }
}
