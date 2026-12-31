using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Net;

// Test-only constructor: inject an in-memory base catalog into a disposable tree.
// This is not compiled into either launcher and accesses no installed profile.
public sealed partial class Store {
    internal Store(string root,Catalog fixture){
        slot=Path.Combine(root,"Game","Slot");home=Path.Combine(root,"Home");
        signal=Path.Combine(home,"progress.tsv");
        view=Path.Combine(slot,"Worlds","Rides");
        Directory.CreateDirectory(Path.Combine(view,"RoutePhotos"));
        Directory.CreateDirectory(home);
        string path=Path.Combine(home,"choices.json");
        prefs=File.Exists(path)?Json().Deserialize<Choices>(File.ReadAllText(path)):new Choices{location=home};
        Directory.CreateDirectory(Cache);
        current=fixture;catalogs[current.sequence]=current;
    }
    internal void DemandTestPart(Part part){Obtain(part);Mount(part);}
}

static class LiveTests {
    static void Demand(string root){
        if(Directory.Exists(root))throw new IOException("Fresh directory required");
        Environment.SetEnvironmentVariable("DRIV_FEED",null);
        string[] paths={"Maps/oslo.dmap","Maps/track.dmap","Norge/DrivData/hamar-gasbu.base",
            "Norge/DrivData/hamar-gasbu.000.dhd","Norge/DrivData/hamar-gasbu.001.dhd","Norge/DrivData/hamar-gasbu.002.dhd"};
        var parts=paths.Select(path=>new Part{path=path,id=path.Replace('/','.').ToLowerInvariant(),size=1,sha256=new String('0',64)}).ToArray();
        var line=Enumerable.Repeat(new double[]{1,2,3},180).ToArray();
        var cards=new[]{
            new CourseCard{id="tryvann",depends=new[]{parts[0].id}},
            new CourseCard{id="ghettodromen",depends=new[]{parts[1].id}},
            new CourseCard{id="hamar-gasbu",step=2048,depends=parts.Skip(2).Select(p=>p.id).ToArray()}
        };
        var fixture=new Catalog{sequence=1,packages=parts,routes=cards};
        var s=new Store(root,fixture);
        var files=parts.Select(p=>new SharedFeed.FileInfo{id=p.id,path=p.path,windows=true}).ToList();
        var preview=new byte[]{0x80,0x81};
        foreach(var r in cards)for(int i=1;i<=2;i++){
            var name="RoutePhotos/"+r.id+"-"+i+".jpg";
            File.WriteAllBytes(Path.Combine(s.view,name),preview);
            files.Add(new SharedFeed.FileInfo{path=name,size=preview.Length,sha256=SharedFeed.Hash(preview)});
        }
        var doc=new SharedFeed.Manifest{schema=1,source=new String('a',40),sequence=10,files=files.ToArray(),
            routes=cards.Select(c=>new SharedFeed.Route{id=c.id,title=c.id,platform="windows",line=line,
            distance_m=18000,depends=c.depends}).ToArray()};
        var data=new System.Collections.Generic.Dictionary<string,byte[]>();
        Action<int,string> update=(index,key)=>{
            var file=files[index];var bytes=Encoding.UTF8.GetBytes(key);
            file.sha256=SharedFeed.Hash(bytes);file.size=bytes.Length;data[file.sha256]=bytes;
        };
        for(int i=0;i<parts.Length;i++)update(i,"part-"+i);
        var seen=new System.Collections.Concurrent.ConcurrentBag<string>();
        Func<string,int,byte[]> transfer=(sha,n)=>{seen.Add(sha);return data[sha];};
        s.ApplyLatest(()=>Json(doc),transfer);
        Assert(seen.Count==0 && !Directory.EnumerateFiles(s.Cache).Any(),"menu fetches no map or scenery");
        Assert(s.DefaultStream("hamar-gasbu")&&!s.DefaultStream("tryvann"),"stream only supported courses");
        var c1=s.Prepare("hamar-gasbu",true,false);
        Assert(seen.Count==2 && seen.Contains(files[2].sha256) && seen.Contains(files[3].sha256),"base and first Hamar block only");
        Assert(s.MountRide(c1,"hamar-gasbu",true)=="hamar-gasbu","mount selected stream");
        try{
            s.DemandTestPart(c1.packages.Single(p=>p.Group==1));
            Assert(seen.Count==3 && seen.Contains(files[4].sha256) && !seen.Contains(files[5].sha256)
                && File.Exists(Path.Combine(s.view,files[4].path)),"verified next block only");
        }finally{s.Unmount();}
        s.Prepare("hamar-gasbu",false,true,true);
        Assert(seen.Count==4 && !s.DefaultStream("hamar-gasbu"),"explicit offline downloads only remaining block");
        s.Prepare("tryvann",false,false);
        Assert(seen.Count==5 && !seen.Contains(files[1].sha256),"other route remains untouched");
        var old=files[0].sha256;
        doc.sequence++; update(0,"oslo-new"); update(2,"hamar-new");
        var changed=new Store(root,fixture);
        changed.ApplyLatest(()=>Json(doc),transfer);
        var pinned=changed.Prepare("hamar-gasbu",false,false);
        Assert(seen.Count==5 && pinned.sequence==c1.sequence,"pinned course retains previous version");
        var offline=new Store(root,fixture);
        offline.ApplyLatest(()=>{throw new IOException();},null);
        Assert(offline.Prepare("tryvann",false,false).packages.First().sha256==old,"previous verified course survives offline restart");
        var corrupt=new Store(root,fixture);
        corrupt.ApplyLatest(()=>Json(doc),(h,n)=>new byte[n]);
        Assert(corrupt.Prepare("tryvann",false,false).packages.First().sha256==old,"invalid update retains complete old course");
        Assert(!File.Exists(Path.Combine(corrupt.Cache,files[0].sha256)),"invalid object never installed");
        var fresh=new Store(root,fixture);
        fresh.ApplyLatest(()=>Json(doc),transfer);
        fresh.Prepare("tryvann",false,false);fresh.Prepare("tryvann",false,false);
        Assert(seen.Count==6 && seen.Contains(files[0].sha256),"one changed object fetched once on demand");
        fresh.prefs.auto.Add("hamar-gasbu");
        fresh.AutoUpdate();
        Assert(seen.Count==7 && seen.Contains(files[2].sha256),"only explicitly subscribed pinned course auto-updates");
        // Old shared data cannot remove a new, signed local circuit.
        string[] additions={"rvvblue","rvvyellow","rvvred","calpecosta","calpevall","calperates","fr-champs"};
        var added=additions.SelectMany(id=>new[]{".csv",id.StartsWith("rvv")?".be":".bin"}.Select(ext=>{
            var path="Norge/DrivData/"+id+ext;
            var value=Encoding.UTF8.GetBytes(path);
            var hash=SharedFeed.Hash(value);
            var dir=Directory.CreateDirectory(Path.Combine(s.slot,"Seed"));
            File.WriteAllBytes(Path.Combine(dir.FullName,hash),value);
            return new Part{id=path.Replace('/','.').ToLowerInvariant(),path=path,sha256=hash,size=value.Length};
        })).ToArray();
        var extraCards=additions.Select(id=>new CourseCard{id=id,title=id,
            country=id=="fr-champs"?"Frankrike":id.StartsWith("rvv")?"Belgia":"Spania",region=id=="fr-champs"?"Paris et Montmartre":id.StartsWith("rvv")?"Vlaanderen":"Calpe",
            variants=id=="fr-champs"?new[]{"fr-champs-4"}:null,
            depends=added.Where(f=>f.path.Contains("/"+id+".")).Select(f=>f.id).ToArray()});
        var merged=new Catalog{sequence=2,packages=parts.Concat(added).ToArray(),routes=cards.Concat(extraCards).ToArray()};
        var combined=new Store(root,merged);
        combined.ApplyLatest(()=>Json(doc),transfer);
        Assert(combined.current.routes.Length==cards.Length+additions.Length && combined.current.sequence<0,"retain Flanders, Calpe and France alongside a previous live channel");
        var streaming=combined.Prepare("hamar-gasbu",true,false);
        try{
            var active=combined.MountRide(streaming,"hamar-gasbu",true).Split(',');
            // Tryvann is already cached. Mount it alongside all local loops, without fetching Ghettodromen.
            var expected=new[]{"hamar-gasbu","tryvann"}.Concat(additions).Concat(new[]{"fr-champs-4"}).ToArray();
            Assert(active.Length==expected.Length && expected.All(id=>active.Contains(id)) && !active.Contains("ghettodromen") &&
                   added.All(f=>File.Exists(Path.Combine(combined.view,f.path))) && seen.Count==7,"local Flanders, Calpe and France circuits mounted even from another region");
        }finally{combined.Unmount();}
        Assert(!added.Any(f=>File.Exists(Path.Combine(combined.view,f.path))),"unmount Flanders, Calpe and France profiles and scenery");
        foreach(var id in additions){
            var local=combined.Prepare(id,false,false);
            Assert(combined.Available(local,id,true) && seen.Count==7,id+" prepared offline");
        }
    }
    static void Assert(bool ok,string name){
        if(!ok)throw new Exception("Failed: "+name);
        Console.WriteLine("PASS "+name);
    }
    static void Reject(Action action,string name){
        try{action();}catch(InvalidDataException){Console.WriteLine("PASS "+name);return;}
        throw new Exception("Not rejected: "+name);
    }
    static byte[] Json(object value){return Encoding.UTF8.GetBytes(Store.Json().Serialize(value));}
    public static int Main(string[] args){
        if(args.Length==2 && args[0]=="--demand"){Demand(args[1]);return 0;}
        ServicePointManager.SecurityProtocol=SecurityProtocolType.Tls12;
        if(args.Length==1 && args[0]=="--online"){
            var published=SharedFeed.Parse(SharedFeed.Latest());
            Assert(published.routes.Length==19,"GitHub publisher, signed revision, exact manifest "+published.sequence+" / "+published.source);
            var file=published.files.Single(x=>x.path=="Maps/track.dmap");
            var bytes=SharedFeed.Asset(file.sha256,(int)file.size);
            Assert(SharedFeed.Hash(bytes)==file.sha256 && bytes.LongLength==file.size,"real release object");
            return 0;
        }
        if(args.Length!=3 || Directory.Exists(args[1]))throw new Exception("Expected disposable slot, new launcher home and test manifest");
        var slot=args[0];var home=args[1];var raw=File.ReadAllBytes(args[2]);
        var manifest=SharedFeed.Parse(raw);
        var digest=SharedFeed.Hash(raw);
        Func<string,bool,string,byte[]> header=(author,valid,sha)=>Json(new {
            sha=new String('a',40),author=new {login=author},
            commit=new {message="DRIV live "+manifest.sequence+" "+sha,verification=new {verified=valid}}
        });
        Func<byte[],byte[]> fetch=head=>SharedFeed.Latest((url,n,a)=>url.Contains("api.github.com")?head:raw);
        const string bot="github-actions[bot]";
        Assert(fetch(header(bot,true,digest)).SequenceEqual(raw),"trusted head and pinned content");
        Reject(()=>fetch(header(bot,false,digest)),"unverified commit");
        Reject(()=>fetch(header("wrong",true,digest)),"different publisher");
        Reject(()=>fetch(header(bot,true,new String('d',64))),"manifest integrity");
        var first=new Store(slot,home);
        first.ApplyLatest(()=>raw,(hash,n)=>{throw new Exception("Unexpected transfer: "+hash);});
        Assert(first.LiveStatus.Contains(manifest.source.Substring(0,7)),"reuse signed local data");
        first.Prepare("tryvann",false,false);
        var item=manifest.files.Single(x=>x.path=="Norge/DrivData/tryvann-lots.csv");
        var partId=item.id;
        var original=item.sha256;
        var before=File.ReadAllBytes(Path.Combine(slot,"../../DRIV-Rutepakker",original));
        var changed=before.Concat(new byte[]{10}).ToArray();
        item.sha256=SharedFeed.Hash(changed);item.size=changed.Length;
        manifest.sequence++; manifest.source=new String('b',40);
        var second=new Store(slot,home);
        second.ApplyLatest(()=>Json(manifest),(hash,n)=>{throw new IOException("interrupted");});
        Assert(second.Prepare("tryvann",false,false).packages.Single(x=>x.id==partId).sha256==original,"interrupted transfer keeps last good version");
        var third=new Store(slot,home);
        int gets=0;
        third.ApplyLatest(()=>Json(manifest),(hash,n)=>{gets++;return changed;});
        Assert(gets==0 && third.LiveStatus.Contains("bbbbbbb"),"restart reads metadata only");
        third.Prepare("tryvann",false,false);
        Assert(gets==1,"opening the route downloads only the changed object");
        var offline=new Store(slot,home);
        offline.ApplyLatest(()=>{throw new WebException();},null);
        var cat=offline.Prepare("tryvann",false,false);
        offline.MountRide(cat,"tryvann",false);
        try{
            var dest=Path.Combine(offline.view,item.path);
            Assert(Trust.Hash(dest)==item.sha256,"offline restart mounts the new route in Unreal's content directory");
        }finally{offline.Unmount();}
        var older=new Store(slot,home);
        older.ApplyLatest(()=>raw,null);
        Assert(older.current.packages.Single(x=>x.id==partId).sha256==item.sha256,"no downgrade on stale head");
        var corrupt=new Store(slot,home);
        manifest.sequence++;
        item.sha256=new String('c',64);
        corrupt.ApplyLatest(()=>Json(manifest),(hash,n)=>changed);
        Assert(corrupt.Prepare("tryvann",false,false).packages.Single(x=>x.id==partId).sha256==SharedFeed.Hash(changed),"bad object hash cannot promote");
        item.path="../Launcher.exe";
        Reject(()=>SharedFeed.Parse(Json(manifest)),"no path traversal");
        return 0;
    }
}
