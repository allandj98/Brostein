// DRIV's shared data channel. This never handles executable, engine, config or profile files.
// The independent signed Windows installer and the signed base catalog retain their own key.
using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Net;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;

internal static class SharedFeed {
    // The public fields below are populated by JavaScriptSerializer.
#pragma warning disable 0649
    internal sealed class FileInfo {
        public string id,path,sha256;
        public long size;
        public bool windows;
    }
    internal sealed class Route {
        public string id,title,region,country,description,platform;
        public int distance_m,ascent_m;
        public string[] depends;
        public double[][] line;
    }
    internal sealed class Manifest {
        public int schema;
        public long sequence;
        public string source;
        public FileInfo[] files;
        public Route[] routes;
    }
    sealed class Actor {public string login;}
    sealed class Verification {public bool verified;}
    sealed class Detail {public string message;public Verification verification;}
    sealed class Revision {public string sha;public Actor author;public Detail commit;}
#pragma warning restore 0649
    const string Repo="allandj98/Brostein";
    const string Commit="https://api.github.com/repos/"+Repo+"/commits/driv-feed?per_page=1";
    static readonly Regex Hex=new Regex(@"\A[0-9a-f]{64}\z");
    static readonly Regex Sha=new Regex(@"\A[0-9a-f]{40}\z");
    internal static string Hash(byte[] bytes){
        using(var algo=SHA256.Create())return BitConverter.ToString(algo.ComputeHash(bytes)).Replace("-","").ToLowerInvariant();
    }
    internal static void Require(bool ok,string message){
        if(!ok)throw new InvalidDataException(message);
    }
    static byte[] Get(string url,int limit,bool asset){
        var uri=new Uri(url);
        for(int step=0;step<4;step++){
            var req=(HttpWebRequest)WebRequest.Create(uri);
            req.UserAgent="Brostein-Launcher/0.5.0";
            req.Timeout=asset?15000:4800;req.ReadWriteTimeout=asset?18000:4800;
            req.AllowAutoRedirect=false;
            req.AutomaticDecompression=DecompressionMethods.GZip|DecompressionMethods.Deflate;
            using(var res=(HttpWebResponse)req.GetResponse()){
                int status=(int)res.StatusCode;
                if(asset && (status==301||status==302||status==307||status==308)){
                    var dest=new Uri(uri,res.Headers["Location"]);
                    Require(dest.Scheme=="https" && dest.IsDefaultPort && dest.UserInfo=="" &&
                        (dest.Host=="release-assets.githubusercontent.com" || dest.Host=="objects.githubusercontent.com"),
                        "Ukjent objekttjener");
                    uri=dest;continue;
                }
                Require(status==200 && res.ContentLength<=limit,"Uventet svar");
                using(var input=res.GetResponseStream())
                using(var buffer=new MemoryStream()){
                    var block=new byte[65536]; int n;
                    while((n=input.Read(block,0,block.Length))!=0){
                        Require(buffer.Length+n<=limit,"For stor fil");
                        buffer.Write(block,0,n);
                    }
                    return buffer.ToArray();
                }
            }
        }
        throw new InvalidDataException("For mange videresendinger");
    }
    // Fetch versioned map objects independently of the legacy 19-route feed.
    // Do not give a redirect the user's credentials, release keys or local paths.
    internal static HttpWebResponse OpenObject(Part part,long offset){
        Require(Hex.IsMatch(part.sha256) && offset>=0 && offset<part.size,"Ugyldig objekt");
        var uri=new Uri("https://github.com/"+Repo+"/releases/download/driv-data-1/"+part.sha256);
        for(int step=0;step<4;step++){
            var req=(HttpWebRequest)WebRequest.Create(uri);
            req.UserAgent="Brostein-Launcher/0.5.0";
            req.Timeout=10000;req.ReadWriteTimeout=15000;
            req.AllowAutoRedirect=false;
            if(offset>0)req.AddRange(offset);
            var result=(HttpWebResponse)req.GetResponse();
            int code=(int)result.StatusCode;
            if(code==200||code==206)return result;
            using(result){
                Require(code==301||code==302||code==307||code==308,"Uventet svar fra rutelageret.");
                var next=new Uri(uri,result.Headers["Location"]);
                Require(next.Scheme=="https" && next.IsDefaultPort && next.UserInfo=="" &&
                    (next.Host=="release-assets.githubusercontent.com" || next.Host=="objects.githubusercontent.com"),
                    "Ukjent objekttjener.");
                uri=next;
            }
        }
        throw new InvalidDataException("For mange videresendinger.");
    }
    internal static byte[] Asset(string hash,int size){
        Require(Hex.IsMatch(hash) && size>0 && size<=67108864,"Ugyldig objekt");
        return Get("https://github.com/"+Repo+"/releases/download/driv-data-1/"+hash,size,true);
    }
    internal static Manifest Parse(byte[] bytes){
        Require(bytes.Length<=1048576,"For stor kanal");
        var doc=Store.Json().Deserialize<Manifest>(new UTF8Encoding(false,true).GetString(bytes));
        Require(doc.schema==1 && doc.sequence>0 && Sha.IsMatch(doc.source) && doc.files.Length>0 &&
            doc.files.Length<=1024 && doc.routes.Length>0 && doc.routes.Length<=128,"Ukjent kanalformat");
        var paths=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach(var e in doc.files)
            Require(e.size>0 && e.size<=67108864 && Hex.IsMatch(e.sha256) &&
                !e.path.Contains("..") && (Store.IsFlandersScene(e.path) || Regex.IsMatch(e.path,@"\A(?:Norge/DrivData|DRIV-Kongsveien/DrivData|Maps|RoutePhotos|Profiles)/[a-z0-9_-]+(?:\.[0-9]{3})?\.(?:csv|dmap|bin|base|dhd|jpg|svg)\z"))
                && paths.Add(e.path),"Ugyldig fil i kanalen");
        return doc;
    }
    internal static byte[] Latest(Func<string,int,bool,byte[]> read=null){
        var get=read??Get;
        var head=Store.Json().Deserialize<Revision>(Encoding.UTF8.GetString(get(Commit,2097152,false)));
        Require(Sha.IsMatch(head.sha) && head.author.login=="github-actions[bot]" && head.commit.verification.verified,
            "Utgiver er ikke bekreftet");
        var msg=Regex.Match(head.commit.message.Split('\n')[0].TrimEnd('\r'),@"\ADRIV live ([1-9][0-9]{0,18}) ([0-9a-f]{64})\z");
        Require(msg.Success,"Ukjent publisering");
        byte[] data=get("https://raw.githubusercontent.com/"+Repo+"/"+head.sha+"/live.json",1048576,false);
        Require(Hash(data)==msg.Groups[2].Value && Parse(data).sequence.ToString(System.Globalization.CultureInfo.InvariantCulture)==msg.Groups[1].Value,
            "Ugyldig katalogversjon");
        return data;
    }
}

public sealed partial class Store {
    static readonly byte[] Entropy=Encoding.UTF8.GetBytes("no.driv.live.data.1");
    volatile Dictionary<string,string> photos=new Dictionary<string,string>();
    Catalog signedBase;
    public string LiveStatus="";
    public string Picture(string key){
        string path;
        return photos.TryGetValue(key,out path)?path:Path.Combine(view,"RoutePhotos",key+".jpg");
    }
    static void Ensure(bool ok){SharedFeed.Require(ok,"Denne oppdateringen krever en annen spillversjon.");}
    // Call before enabling Start. No change to custom/offline servers or test profiles.
    public void RefreshForLaunch(){
        fetchLive=null;openObject=null;
        if(signedBase!=null){current=signedBase;photos=new Dictionary<string,string>();LiveStatus="";}
        Refresh();
        signedBase=current;
        // The 19-route legacy channel contains older Hamar scenery and photographs.
        // Use only the signed 50-route catalogue, never older descriptions or photos.
        if(Feed!="" || (Environment.GetEnvironmentVariable("DRIV_QA_HOME")!=null &&
                        Environment.GetEnvironmentVariable("DRIV_QA_LIVE")!="1"))return;
        if(current.Find("fr-champs")!=null){
            if((int)ServicePointManager.SecurityProtocol!=0)ServicePointManager.SecurityProtocol|=SecurityProtocolType.Tls12;
            openObject=SharedFeed.OpenObject;
            return;
        }
        stage="Kontrollerer oppdateringer";
        try{
            if((ServicePointManager.SecurityProtocol & SecurityProtocolType.Tls12)==0 && (int)ServicePointManager.SecurityProtocol!=0)
                ServicePointManager.SecurityProtocol|=SecurityProtocolType.Tls12;
            ApplyLatest(()=>SharedFeed.Latest(),SharedFeed.Asset);
        }catch(Exception e){
            Trace("live-error\t"+e.GetType().Name);
            LiveStatus="Frakoblet · lokale ruter";
        }
    }
    internal void ApplyLatest(Func<byte[]> read,Func<string,int,byte[]> fetch){
        if(signedBase==null)signedBase=current;
        // Only validated, selected data can reach the fixed public object endpoint.
        // A custom server, a local mirror and the signed seed retain precedence.
        fetchLive=(part,target)=>{
            if(Feed!="" || fetch==null || !current.packages.Contains(part) ||
               !Regex.IsMatch(part.path,@"\.(?:csv|dmap|bin|base|dhd)\z"))return false;
            EnsureObject(target,part.sha256,part.size,fetch);
            return true;
        };
        var state=Path.Combine(home,"driv-live-v1.dat");
        byte[] saved=null;
        if(File.Exists(state)){
            try{
                saved=ProtectedData.Unprotect(File.ReadAllBytes(state),Entropy,DataProtectionScope.CurrentUser);
                SharedFeed.Parse(saved);
            }catch(CryptographicException){Trace("live-cache-unreadable");saved=null;}
        }
        // Keep only the small, protected manifests for installed route versions.
        // A newer menu is not proof that a particular replacement map works yet.
        var history=Path.Combine(home,"LiveCatalogs");
        var needed=new HashSet<int>(prefs.versions.Where(x=>x.Value<0 && signedBase.Find(x.Key)!=null).Select(x=>x.Value));
        if(Directory.Exists(history)){
            foreach(var path in Directory.GetFiles(history,"*.dat")){
                int version;
                if(!int.TryParse(Path.GetFileNameWithoutExtension(path),out version) || version>=0)continue;
                try{
                    if(!needed.Contains(version)){File.Delete(path);continue;}
                    var raw=ProtectedData.Unprotect(File.ReadAllBytes(path),Entropy,DataProtectionScope.CurrentUser);
                    var previous=LiveCatalog(SharedFeed.Parse(raw));
                    if(previous.sequence==version)catalogs[version]=previous;
                }catch(Exception ex){Trace("live-history\t"+ex.GetType().Name);}
            }
        }
        try{
            var bytes=read();
            var next=SharedFeed.Parse(bytes);
            if(saved!=null){
                var old=SharedFeed.Parse(saved);
                Ensure(next.sequence>old.sequence || (next.sequence==old.sequence && SharedFeed.Hash(saved)==SharedFeed.Hash(bytes)));
            }
            StageLive(next,fetch,delegate{
                if(saved!=null && saved.SequenceEqual(bytes))return;
                if(saved!=null){
                    var previous=LiveCatalog(SharedFeed.Parse(saved));
                    if(needed.Contains(previous.sequence)){
                        Directory.CreateDirectory(history);
                        Atomic(Path.Combine(history,previous.sequence+".dat"),ProtectedData.Protect(saved,Entropy,DataProtectionScope.CurrentUser));
                        catalogs[previous.sequence]=previous;
                    }
                }
                Atomic(state,ProtectedData.Protect(bytes,Entropy,DataProtectionScope.CurrentUser));
            });
            LiveStatus="Synkronisert · "+next.source.Substring(0,7);
            Trace("live\t"+next.sequence+"\t"+next.source);
        }catch(Exception e){
            Trace("live-fallback\t"+e.GetType().Name);
            if(saved==null)throw;
            var old=SharedFeed.Parse(saved);
            StageLive(old,null,delegate{});
            LiveStatus="Lagret versjon · "+old.source.Substring(0,7);
        }
        notice=LiveStatus;
    }
    Catalog LiveCatalog(SharedFeed.Manifest doc){
        // The signed game determines the entire path set, dependencies and route IDs.
        var files=doc.files.Where(x=>x.windows).ToDictionary(x=>x.id);
        var cards=doc.routes.ToDictionary(x=>x.id);
        var original=signedBase;
        var next=new Catalog {schema=original.schema,platform=original.platform,version=original.version,
            minGame=original.minGame,maxGame=original.maxGame,sequence=-(int)(1+doc.sequence%2147483646L)};
        // A signed local build can include Flanders before the shared
        // channel does. Require the channel to cover all other routes.
        var localOnly=original.routes.Where(r=>IsIncludedLoop(r.id) && !cards.ContainsKey(r.id)).ToArray();
        var localFiles=new HashSet<string>(localOnly.SelectMany(r=>r.depends));
        next.packages=original.packages.Select(p=>{
            if(localFiles.Contains(p.id) && !files.ContainsKey(p.id))return p;
            if(IsFlandersScene(p.path)){
                if(files.ContainsKey(p.id)){
                    Ensure(files[p.id].sha256==p.sha256 && files[p.id].path==p.path && files[p.id].size==p.size);
                    files.Remove(p.id);
                }
                return p;
            }
            if(!Regex.IsMatch(p.path,@"\.(?:csv|dmap|bin|base|dhd)\z"))return p;
            var obj=files[p.id];
            Ensure(obj.path==p.path);files.Remove(p.id);
            if(obj.sha256==p.sha256){Ensure(obj.size==p.size);return p;}
            return new Part{id=p.id,path=p.path,size=obj.size,sha256=obj.sha256,version=obj.sha256.Substring(0,16)};
        }).ToArray();
        Ensure(files.Count==0 && cards.Count+localOnly.Length==original.routes.Length);
        next.routes=original.routes.Select(r=>{
            if(localOnly.Contains(r))return r;
            var info=cards[r.id];
            Ensure(info.platform=="windows" && info.depends.SequenceEqual(r.depends) && info.line.Length==180 &&
                info.line.All(v=>v.Length==3 && v.All(x=>Math.Abs(x)<10000000)) && info.distance_m>0 && info.distance_m<=1000000 &&
                info.ascent_m>=0 && info.ascent_m<50000 && info.title.Length>0 && info.title.Length<=90 &&
                info.region==r.region && info.country==r.country);
            return new CourseCard{id=r.id,title=info.title,region=r.region,country=r.country,km=info.distance_m/1000d,
                ascent=info.ascent_m,updated=r.updated,line=info.line,step=r.step,depends=r.depends,variants=r.variants};
        }).ToArray();
        return next;
    }
    void StageLive(SharedFeed.Manifest doc,Func<string,int,byte[]> fetch,Action commit){
        var next=LiveCatalog(doc);
        var previews=new Dictionary<string,string>();
        var imageFolder=Path.Combine(home,"LivePhotos");Directory.CreateDirectory(imageFolder);
        var images=doc.files.Where(x=>x.path.StartsWith("RoutePhotos/",StringComparison.Ordinal)).ToDictionary(x=>x.path);
        foreach(var card in next.routes)for(int i=1;i<=2;i++){
            if(IsIncludedLoop(card.id) && !doc.routes.Any(e=>e.id==card.id))continue;
            var name=card.id+"-"+i;
            var image=images["RoutePhotos/"+name+".jpg"];Ensure(image.size<=600000);
            var builtIn=Path.Combine(view,"RoutePhotos",name+".jpg");
            if(File.Exists(builtIn) && Trust.Hash(builtIn)==image.sha256)continue;
            var dest=Path.Combine(imageFolder,image.sha256+".jpg");
            EnsureObject(dest,image.sha256,image.size,fetch);
            using(var picture=System.Drawing.Image.FromFile(dest))Ensure(picture.Width==640 && picture.Height==320);
            previews.Add(name,dest);
        }
        // Geometry and maps are requested by Prepare or Ride, never by menu refresh.
        Check();
        commit();
        photos=previews;
        catalogs[next.sequence]=next;
        current=next;
    }
    void EnsureObject(string path,string sha,long size,Func<string,int,byte[]> fetch){
        Check();
        if(File.Exists(path) && new FileInfo(path).Length==size && Trust.Hash(path)==sha)return;
        if(fetch==null)throw new IOException("Ufullstendig lokal utgave");
        CheckFree(Free(),size);
        stage="Henter oppdatering";
        byte[] bytes=fetch(sha,checked((int)size));
        Ensure(bytes.LongLength==size && SharedFeed.Hash(bytes)==sha);
        Check();
        Atomic(path,bytes);
        System.Threading.Interlocked.Add(ref downloaded,size);
    }
}
