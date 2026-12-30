using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Net;

static class LiveTests {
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
        var item=manifest.files.Single(x=>x.path=="Norge/DrivData/tryvann-lots.csv");
        var partId=item.id;
        var original=item.sha256;
        var before=File.ReadAllBytes(Path.Combine(slot,"../../DRIV-Rutepakker",original));
        var changed=before.Concat(new byte[]{10}).ToArray();
        item.sha256=SharedFeed.Hash(changed);item.size=changed.Length;
        manifest.sequence++; manifest.source=new String('b',40);
        var second=new Store(slot,home);
        second.ApplyLatest(()=>Json(manifest),(hash,n)=>{throw new IOException("interrupted");});
        Assert(second.current.packages.Single(x=>x.id==partId).sha256==original,"interrupted transfer keeps last good version");
        var third=new Store(slot,home);
        int gets=0;
        third.ApplyLatest(()=>Json(manifest),(hash,n)=>{gets++;return changed;});
        Assert(gets==1 && third.LiveStatus.Contains("bbbbbbb"),"restart downloads only the changed object");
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
        Assert(corrupt.current.packages.Single(x=>x.id==partId).sha256==SharedFeed.Hash(changed),"bad object hash cannot promote");
        item.path="../Launcher.exe";
        Reject(()=>SharedFeed.Parse(Json(manifest)),"no path traversal");
        return 0;
    }
}
