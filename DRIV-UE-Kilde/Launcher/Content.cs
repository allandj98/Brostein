using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;

public sealed class Part {
    public string id,sha256,path,version;
    public long size;
    public int Group {get{return path.EndsWith(".dhd") ? int.Parse(path.Split('.').Reverse().Skip(1).First()) : -1;}}
}
public sealed class CourseCard {
    public string id,title,country,region,updated;
    public double km;
    public int ascent,step;
    public double[][] line;
    public string[] depends,variants;
}
public sealed class Catalog {
    public string platform,version,minGame,maxGame;
    public int schema,sequence;
    public Part[] packages;
    public CourseCard[] routes;
    public IEnumerable<Part> Parts(CourseCard c){return packages.Where(p=>c.depends.Contains(p.id));}
    public CourseCard Find(string id){return routes.FirstOrDefault(r=>r.id==id);}
    public static Catalog Read(byte[] data,string signature,string key){
        if(data.Length>4194304 || !Trust.Verify(data,signature,key))throw new InvalidDataException("Ugyldig signatur på rutekatalogen.");
        var c=Store.Json().Deserialize<Catalog>(Encoding.UTF8.GetString(data));
        var game=new Version(Environment.GetEnvironmentVariable("DRIV_RELEASE_VERSION")??"0.5.2.0");
        if(c.schema!=1 || c.sequence<1 || c.platform!="windows-x64" || new Version(c.minGame)>game || new Version(c.maxGame)<game)
            throw new InvalidDataException("Rutekatalogen krever en annen spillversjon.");
        var paths=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var ids=new HashSet<string>();
        foreach(var p in c.packages){
            if(!Regex.IsMatch(p.sha256,@"\A[0-9a-f]{64}\z") || p.size<1 || p.size>1073741824 ||
                (!Store.IsFlandersScene(p.path) && !Regex.IsMatch(p.path,@"\A(?:Norge/DrivData|DRIV-Kongsveien/DrivData|Maps)/[a-z0-9_-]+(?:\.[0-9]{3}\.dhd|\.(?:base|csv|bin|drv|dmap|pcm|json|bgra))\z")) ||
                !ids.Add(p.id) || !paths.Add(p.path) || p.version!=p.sha256.Substring(0,16))
                throw new InvalidDataException("Ugyldig innhold i rutepakke.");
        }
        paths.Clear();
        foreach(var r in c.routes){
            if(!Regex.IsMatch(r.id,@"\A[a-z0-9-]{1,64}\z") || !paths.Add(r.id) || r.depends.Length==0 ||
               !r.depends.All(ids.Contains) || r.line.Length<2 || r.line.Any(x=>x.Length!=3) ||
               r.step<0 || !(r.km>0) || (r.step>0 && !c.Parts(r).Any(p=>p.Group==0)))
                throw new InvalidDataException("Ufullstendig rutekatalog.");
        }
        foreach(var r in c.routes)
            foreach(var extra in r.variants??new string[0])
                if(!Regex.IsMatch(extra,@"\A[a-z0-9-]{1,64}\z") || !paths.Add(extra))
                    throw new InvalidDataException("Ugyldig rutevariant.");
        if(c.routes.Length==0)throw new InvalidDataException("Tom katalog.");
        return c;
    }
}
public sealed class Choices {
    public string routeOrder="longest";
    public string last="",location="",server="";
    public int limit=1024;
    public List<string> pinned=new List<string>(),auto=new List<string>();
    public Dictionary<string,int> versions=new Dictionary<string,int>();
    public bool direct,english;
}
public sealed partial class Store {
    public static JavaScriptSerializer Json(){return new JavaScriptSerializer{MaxJsonLength=4194304};}
    public readonly string home,slot,view,signal;
    public Choices prefs;
    public Catalog current;
    public readonly Catalog bundled;
    // Set only after the signed catalog has been loaded and the shared channel selected.
    Func<Part,string,bool> fetchLive;
    // The immutable release mirror serves only exact hashes in the signed catalogue.
    internal Func<Part,long,HttpWebResponse> openObject;
    public bool Included(CourseCard c){
        return current.Parts(c).All(p=>File.Exists(Path.Combine(slot,"Seed",p.sha256)) ||
            File.Exists(Mirror(p.sha256)));
    }
    internal static bool IsIncludedLoop(string id){
        return id.StartsWith("fr-") || id.StartsWith("city-") || id.StartsWith("troll-") || id.StartsWith("geir-") || id.StartsWith("custom-") || id=="calpecosta" || id=="calpevall" || id=="calperates" || id=="rvvblue" || id=="rvvyellow" || id=="rvvred";
    }
    internal static bool IsFlandersScene(string path){
        return path=="Norge/DrivData/rvvblue.be" || path=="Norge/DrivData/rvvyellow.be" ||
               path=="Norge/DrivData/rvvred.be";
    }
    public bool DefaultStream(string id){
        var card=current.Find(id);
        return card!=null && card.step>0 && !prefs.pinned.Contains(id) && !Included(card);
    }
    readonly Dictionary<int,Catalog> catalogs=new Dictionary<int,Catalog>();
    readonly string key;
    readonly object logLock=new object();
    public string notice="";
    public readonly Stopwatch clock=Stopwatch.StartNew();
    public long goal,downloaded,reused,local,pre,first=-1,peak,resumed;
    public volatile bool cancel,paused;
    public volatile string stage="";
    public Stopwatch transfer=new Stopwatch();
    public string Cache {get{return Path.Combine(prefs.location,"DRIV-Packages-v1");}}
    public string Feed {get{
        string str=Environment.GetEnvironmentVariable("DRIV_FEED");
        if(string.IsNullOrWhiteSpace(str))str=prefs.server;
        if(string.IsNullOrWhiteSpace(str)&&File.Exists(Path.Combine(slot,"routes.txt")))str=File.ReadAllText(Path.Combine(slot,"routes.txt")).Trim();
        return (str??"").TrimEnd('/');
    }}
    public static void Atomic(string name,byte[] data){
        string tmp=name+"."+Guid.NewGuid().ToString("N")+".new";
        File.WriteAllBytes(tmp,data);
        try{if(File.Exists(name))File.Replace(tmp,name,null);else File.Move(tmp,name);}
        finally{File.Delete(tmp);}
    }
    public void Save(){Atomic(Path.Combine(home,"choices.json"),Encoding.UTF8.GetBytes(Json().Serialize(prefs)));}
    public void Trace(string msg){
        if(Environment.GetEnvironmentVariable("DRIV_QA_HOME")==null)return;
        lock(logLock)File.AppendAllText(Path.Combine(home,"transfer.tsv"),clock.ElapsedMilliseconds+"\t"+msg+"\n");
    }
    public Store(string folder,string data){
        slot=folder;home=data;Directory.CreateDirectory(home);
        signal=Path.Combine(home,"progress.tsv");
        view=Path.Combine(slot,@"Worlds\DRIV-Beta\DrivOslo\Content\Rides");
        key=File.ReadAllText(Path.Combine(slot,@"..\..\DRIV-Release.pub"));
        string config=Path.Combine(home,"choices.json");
        prefs=File.Exists(config)?Json().Deserialize<Choices>(File.ReadAllText(config)):new Choices();
        prefs.limit=Math.Max(64,Math.Min(500000,prefs.limit));
        if(!new[]{"longest","shortest","climb","leastClimb","name","nameReverse"}.Contains(prefs.routeOrder))
            prefs.routeOrder="longest";
        if(string.IsNullOrWhiteSpace(prefs.location))prefs.location=home;
        Directory.CreateDirectory(Cache);
        string path=Path.Combine(slot,"catalog.json");
        current=Catalog.Read(File.ReadAllBytes(path),File.ReadAllText(path+".sig"),key);
        bundled=current;
        catalogs[current.sequence]=current;
        foreach(var file in Directory.GetFiles(home,"catalog-*.json")){
            try{
                var c=Catalog.Read(File.ReadAllBytes(file),File.ReadAllText(file+".sig"),key);
                catalogs[c.sequence]=c;
                if(c.sequence>current.sequence)current=c;
            }catch(Exception){notice="En ugyldig katalog ble hoppet over.";}
        }
        Trace("start\t"+current.sequence);
    }
    public static bool SafeUrl(string url){
        Uri u;
        return Uri.TryCreate(url,UriKind.Absolute,out u) && u.UserInfo=="" && u.Query=="" && u.Fragment=="" &&
            (u.Scheme=="https" || (u.Scheme=="http" && (u.Host=="127.0.0.1" || u.Host=="[::1]" || u.Host=="localhost")));
    }
    HttpWebRequest Request(string rel){
        if(!SafeUrl(Feed))throw new InvalidDataException("Velg en HTTPS-server eller lokal testserver.");
        var req=(HttpWebRequest)WebRequest.Create(Feed+"/"+rel);
        req.Timeout=4500;req.ReadWriteTimeout=6000;req.AllowAutoRedirect=false;req.Proxy=null;
        req.KeepAlive=true;return req;
    }
    string Mirror(string rel){return Path.Combine(slot,@"..\..\DRIV-Rutepakker",rel);}
    byte[] Metadata(string name,int limit){
        if(Feed==""){
            if(!File.Exists(Mirror(name)))return null;
            return File.ReadAllBytes(Mirror(name));
        }
        using(var res=(HttpWebResponse)Request(name).GetResponse())
        using(var stream=res.GetResponseStream())
        using(var buf=new MemoryStream()){
            if(res.StatusCode!=HttpStatusCode.OK)throw new InvalidDataException("Feil svar fra filserveren.");
            byte[] bytes=new byte[32768];int n;
            while((n=stream.Read(bytes,0,bytes.Length))>0){
                if(buf.Length+n>limit)throw new InvalidDataException("For stor katalog.");
                buf.Write(bytes,0,n);
            }
            return buf.ToArray();
        }
    }
    public void Refresh(){
        byte[] bytes=Metadata("catalog.json",4194304);
        if(bytes==null){notice="Frakoblet · lokalt innhold";return;}
        byte[] sig=Metadata("catalog.json.sig",4096);
        var next=Catalog.Read(bytes,Encoding.UTF8.GetString(sig),key);
        if(next.sequence<current.sequence)throw new InvalidDataException("Eldre rutekatalog avvist.");
        if(next.sequence>current.sequence){
            string path=Path.Combine(home,"catalog-"+next.sequence+".json");
            Atomic(path+".sig",sig);Atomic(path,bytes);
            catalogs[next.sequence]=next;current=next;
        }
        notice=Feed==""?"Lokalt rutearkiv":"Rutekatalog kontrollert";
    }
    public Catalog Installed(string id){
        int seq;Catalog c;
        return prefs.versions.TryGetValue(id,out seq) && catalogs.TryGetValue(seq,out c) && c.Find(id)!=null ? c : current;
    }
    public string ObjectPath(Part p){return Path.Combine(Cache,p.sha256);}
    string Seed(Part p){return Path.Combine(slot,"Seed",p.sha256);}
    static bool Matches(string path,Part p,bool hash){
        var f=new FileInfo(path);
        return f.Exists && f.Length==p.size && (!hash || Trust.Hash(f.FullName)==p.sha256);
    }
    // Immutable signed files stay in the installation. A separate mirror may vanish
    // and is not counted as an offline copy until the file has been saved.
    public bool Has(Part p,bool hash){
        return Matches(Seed(p),p,hash) || Matches(ObjectPath(p),p,hash);
    }
    public Part[] UniqueParts(IEnumerable<CourseCard> cards){
        var ids=new HashSet<string>(cards.SelectMany(r=>r.depends));
        return current.packages.Where(p=>ids.Contains(p.id)).GroupBy(p=>p.sha256).Select(g=>g.First()).ToArray();
    }
    public long CacheBytes(){
        return new DirectoryInfo(Cache).GetFiles().Where(f=>Regex.IsMatch(f.Name,@"\A[a-f0-9]{64}\z")).Sum(f=>f.Length);
    }
    public void SaveOffline(CourseCard[] cards){
        CheckFree(Free(),UniqueParts(cards).Where(p=>!Has(p,false)).Sum(p=>p.size));
        // A cancelled batch leaves completed routes playable, and resumes the next
        // one from the saved prefix. Do not upgrade a previously pinned route.
        foreach(var card in cards)Prepare(card.id,false,true);
    }
    public bool Available(Catalog c,string id,bool verify=false){
        var r=c.Find(id);return r!=null && c.Parts(r).All(p=>Has(p,verify));
    }
    public long Free(){return new DriveInfo(Path.GetPathRoot(Cache)).AvailableFreeSpace;}
    static long Required(long need){return checked(need+8*1024*1024);}
    public static void CheckFree(long free,long need){
        if(free<Required(need))throw new IOException("For lite plass. Frigjør "+Math.Ceiling((Required(need)-free)/1048576d)+" MB.");
    }
    void Check(){
        while(paused && !cancel)Thread.Sleep(80);
        if(cancel)throw new OperationCanceledException();
    }
    void Transfer(Part p,string target){
        var tmp=target+".part";
        long offset=File.Exists(tmp)?new FileInfo(tmp).Length:0;
        if(offset>=p.size){File.Delete(tmp);offset=0;}
        CheckFree(Free(),p.size-offset);
        string seed=Path.Combine(slot,"Seed",p.sha256);
        var src=File.Exists(seed)?seed:Feed==""?Mirror(p.sha256):null;
        bool fromRelease=src!=null && !File.Exists(src) && openObject!=null;
        if(fromRelease)src=null;
        if(src!=null && !File.Exists(src) && fetchLive!=null && fetchLive(p,target))return;
        HttpWebResponse response=null;
        long received=0;
        try{
            if(src==null){
                if(fromRelease)response=openObject(p,offset);
                else{
                    var req=Request(p.sha256);
                    if(offset>0)req.AddRange(offset);
                    response=(HttpWebResponse)req.GetResponse();
                }
                if(response.StatusCode==HttpStatusCode.OK)offset=0;
                else if(response.StatusCode!=HttpStatusCode.PartialContent ||
                    response.Headers["Content-Range"]!="bytes "+offset+"-"+(p.size-1)+"/"+p.size)
                    throw new IOException("Serveren støtter ikke korrekt gjenopptakelse.");
            }else if(!File.Exists(src))throw new IOException("Rutefilen mangler. Velg filserver i Innstillinger.");
            if(response!=null && response.ContentLength>=0 && response.ContentLength!=p.size-offset)
                throw new InvalidDataException("Feil størrelse på rutefil.");
            // Count a resumed prefix only once the full file verifies.
            Trace("begin\t"+p.path+"\t"+offset);
            using(var input=src!=null?File.OpenRead(src):response.GetResponseStream())
            using(var output=new FileStream(tmp,offset>0?FileMode.Append:FileMode.Create,FileAccess.Write,FileShare.None)){
                if(src!=null)input.Position=offset;
                long total=offset;
                byte[] buf=new byte[65536];
                while(total<p.size){
                    Check();
                    int n=input.Read(buf,0,(int)Math.Min(buf.Length,p.size-total));
                    if(n<=0)throw new EndOfStreamException("Avbrutt nedlasting.");
                    output.Write(buf,0,n);total+=n;received+=n;
                    if(src==null)Interlocked.Add(ref downloaded,n);else Interlocked.Add(ref local,n);
                }
            }
            if(Trust.Hash(tmp)!=p.sha256){File.Delete(tmp);throw new InvalidDataException("Kontrollsum stemmer ikke. Prøv reparasjon.");}
            if(File.Exists(target))File.Replace(tmp,target,null);else File.Move(tmp,target);
            Interlocked.Add(ref resumed,offset);
            Trace((src==null?"http":"local")+"\t"+p.path+"\t"+(p.size-offset));
        }catch{
            if(src==null)Interlocked.Add(ref downloaded,-received);
            else Interlocked.Add(ref local,-received);
            throw;
        }finally{if(response!=null)response.Dispose();}
    }
    void Obtain(Part p){
        Check();
        string f=ObjectPath(p);
        if(Matches(Seed(p),p,true)){
            Interlocked.Add(ref local,p.size);
            Trace("seed\t"+p.path+"\t"+p.size);return;
        }
        if(Matches(f,p,true)){
            File.SetLastWriteTimeUtc(f,DateTime.UtcNow);Interlocked.Add(ref reused,p.size);
            Trace("hit\t"+p.path+"\t"+p.size);return;
        }
        for(int attempt=0;;attempt++){
            try{Transfer(p,f);return;}
            catch(WebException ex){if(ex.Response!=null)ex.Response.Dispose();if(attempt>=1)throw;}
            catch(EndOfStreamException){if(attempt>=1)throw;}
            Thread.Sleep(180);
        }
    }
    public void Reset(){
        paused=cancel=false;downloaded=goal=local=reused=resumed=pre=peak=0;first=-1;
        transfer.Restart();
    }
    public Catalog Prepare(string id,bool stream,bool pin,bool repair=false){
        var c=current;
        if(!repair && prefs.pinned.Contains(id) && !prefs.auto.Contains(id) && Available(Installed(id),id))c=Installed(id);
        var r=c.Find(id);
        if(r==null || (stream&&r.step==0))throw new InvalidDataException("Dette rutevalget er ikke tilgjengelig.");
        var parts=c.Parts(r).Where(p=>!stream || p.Group<=0).GroupBy(p=>p.sha256).Select(g=>g.First()).ToList();
        stage="Klargjør "+r.title;
        goal+=parts.Sum(p=>p.size);
        try{
            CheckFree(Free(),parts.Where(p=>!Has(p,false)).Sum(p=>p.size));
            Parallel.ForEach(parts,new ParallelOptions{MaxDegreeOfParallelism=2},Obtain);
        }catch(Exception e){
            if(cancel)throw new OperationCanceledException();
            var prev=Installed(id);
            if(repair || !Available(prev,id,true))throw (e is AggregateException ? ((AggregateException)e).Flatten().InnerExceptions[0] : e).GetBaseException();
            c=prev;notice="Bruker forrige kontrollerte utgave";
        }
        Check();
        if(!stream)prefs.versions[id]=c.sequence;
        if(pin && !prefs.pinned.Contains(id))prefs.pinned.Add(id);
        Save();pre=downloaded;
        Trace("ready\t"+id+"\t"+pre+"\t"+reused);
        return c;
    }
    public void AutoUpdate(){
        foreach(string id in prefs.auto.ToArray()){
            if(!prefs.pinned.Contains(id)||current.Find(id)==null)continue;
            if(Installed(id).sequence==current.sequence && Available(current,id))continue;
            try{Prepare(id,false,true,true);}catch(Exception){notice="Kunne ikke oppdatere "+id+". Prøv på nytt.";}
            if(cancel)break;
        }
    }
    [System.Runtime.InteropServices.DllImport("kernel32.dll",CharSet=System.Runtime.InteropServices.CharSet.Unicode)]
    static extern bool CreateHardLink(string link,string file,IntPtr reserved);
    readonly Dictionary<string,string> localPaths=new Dictionary<string,string>();
    string Local(Part p){
        string path;
        if(localPaths.TryGetValue(p.sha256,out path))return path;
        foreach(string file in new[]{Seed(p),ObjectPath(p),Mirror(p.sha256)}){
            var item=new FileInfo(file);
            if(item.Exists && item.Length==p.size && Trust.Hash(file)==p.sha256)
                return localPaths[p.sha256]=file;
        }
        return null;
    }
    void Mount(Part p){
        string dest=Path.Combine(view,p.path),source=Local(p);
        if(source==null)throw new IOException("Mangler verifisert rutefil.");
        Directory.CreateDirectory(Path.GetDirectoryName(dest));
        if(File.Exists(dest)){
            if(Trust.Hash(dest)==p.sha256)return;
            throw new IOException("En annen pakke bruker samme fil.");
        }
        if(!CreateHardLink(dest,source,IntPtr.Zero)){
            var tmp=dest+".new";
            File.Copy(source,tmp,true);File.Move(tmp,dest);
        }
    }
    public void Unmount(){
        string list=Path.Combine(slot,".mounted");
        if(!File.Exists(list))return;
        foreach(string path in File.ReadAllLines(list)){
            if(!IsFlandersScene(path) && !Regex.IsMatch(path,@"\A(?:Maps|DRIV-Kongsveien/DrivData|Norge/DrivData)/[a-z0-9_-]+(?:\.[0-9]{3}\.dhd|\.(?:base|csv|bin|drv|dmap|pcm|json|bgra))\z"))continue;
            File.Delete(Path.Combine(view,path));File.Delete(Path.Combine(view,path)+".new");
        }
        File.Delete(list);
    }
    public string MountRide(Catalog c,string id,bool stream){
        Unmount();
        localPaths.Clear();
        File.Delete(signal);File.Delete(signal+".log");
        var targets=new Dictionary<string,Part>();
        var active=new List<string>();
        // A pinned older route can coexist with new independent packages.
        foreach(var r in c.routes.Concat(current.routes.Where(extra=>c.Find(extra.id)==null)).OrderBy(x=>x.id==id?0:1)){
            var index=c.Find(r.id)==null?current:c;
            var files=index.Parts(r).ToArray();
            if(r.id!=id){
                // Make already-local bytes available to the menu without fetching
                // any unselected package from the network or copying the mirror.
                if(!files.All(p=>Local(p)!=null))continue;
            }
            foreach(var p in files)targets[p.path]=p;
            active.Add(r.id);
            if(r.variants!=null)active.AddRange(r.variants);
        }
        Atomic(Path.Combine(slot,".mounted"),Encoding.UTF8.GetBytes(string.Join("\n",targets.Keys)));
        foreach(var p in targets.Values)if(!stream || p.Group<=0 || !c.Find(id).depends.Contains(p.id) || Has(p,true))Mount(p);
        Trace("mounted\t"+string.Join(",",active));
        return string.Join(",",active);
    }
    public void Ride(Process game,Catalog c,string id,bool stream){
        var r=c.Find(id);
        var details=c.Parts(r).Where(p=>p.Group>=0).OrderBy(p=>p.Group).ToArray();
        var loaded=new HashSet<int>();
        double rate=Math.Max(30000,downloaded/Math.Max(.01,transfer.Elapsed.TotalSeconds));
        stage=stream?"Venter på første tråkk":"På tur";
        if(stream)goal+=details.Where(p=>p.Group>0).Sum(p=>p.size);
        bool started=false;
        while(!game.WaitForExit(stream?90:350)){
            try{
                game.Refresh();peak=Math.Max(peak,game.WorkingSet64);
                if(!stream || !File.Exists(signal))continue;
                var data=File.ReadAllText(signal).Trim().Split('\t');
                if(data.Length!=5||data[0]!=id||data[4]!="1")continue;
                int station=int.Parse(data[1]),v=int.Parse(data[2]);
                if(!started){first=clock.ElapsedMilliseconds;Trace("pedal\t"+station);started=true;}
                int lead=(int)Math.Min(16000,Math.Max(5000,5000+v*120+v*details.Average(x=>x.size)*3/rate));
                int end=station+lead;
                stage="Strømmer  ·  "+(station/1000d).ToString("0.0")+" km  ·  "+(lead/1000d).ToString("0.0")+" km foran";
                var queue=details.Where(p=>p.Group>0 && !loaded.Contains(p.Group) &&
                    ((p.Group+1)*r.step>=station && p.Group*r.step<end ||
                     data[3]=="1" && end>=22486 && p.Group*r.step<8956+lead && (p.Group+1)*r.step>=8956 ||
                     end>=r.km*1000 && p.Group*r.step<lead))
                    .OrderBy(p=>p.Group*r.step<station-r.step?int.MaxValue:p.Group).ToList();
                if(queue.Count==0)continue;
                var part=queue[0];
                long start=downloaded;
                var sw=Stopwatch.StartNew();
                Obtain(part);Mount(part);loaded.Add(part.Group);
                if(downloaded>start)rate=.4*rate+.6*(downloaded-start)/Math.Max(.01,sw.Elapsed.TotalSeconds);
                Trace("ahead\t"+part.Group+"\t"+station);
            }catch(Exception e){
                Trace("retry\t"+e.GetType().Name);stage="Lokale veier · prøver tilkoblingen igjen";
                if(game.WaitForExit(1100))break;
            }
        }
        if(stream && Available(c,id,true)){prefs.versions[id]=c.sequence;Save();}
        Trace("exit\t"+game.ExitCode+"\t"+peak+"\t"+(downloaded-pre)+"\t"+first);
    }
    IEnumerable<string> Referenced(IEnumerable<string> routes){
        foreach(var id in routes){
            var c=Installed(id);var r=c.Find(id);if(r==null)continue;
            foreach(var p in c.Parts(r))yield return p.sha256;
        }
    }
    // Only discard recognized objects with another verified copy. Availability
    // by name alone (including HTTP HEAD) does not protect an offline rider.
    bool Recoverable(FileInfo file){
        var p=catalogs.Values.SelectMany(c=>c.packages).FirstOrDefault(x=>x.sha256==file.Name);
        if(p==null || (file.Attributes&FileAttributes.ReparsePoint)!=0)return false;
        try{
            if(!Matches(file.FullName,p,true))return false;
            if(Matches(Seed(p),p,true) || Matches(Mirror(p.sha256),p,true))return true;
            // A loopback file server is another local archive. Check its bytes,
            // but never spend internet bandwidth to evict the cache.
            string feed=Feed;
            if(!SafeUrl(feed) || !new Uri(feed).IsLoopback)return false;
            var req=Request(p.sha256);
            if(!req.RequestUri.IsLoopback)return false;
            using(var res=(HttpWebResponse)req.GetResponse()){
                if(res.StatusCode!=HttpStatusCode.OK || res.ContentLength!=p.size)return false;
                using(var input=res.GetResponseStream())
                using(var sha=System.Security.Cryptography.SHA256.Create())
                    return BitConverter.ToString(sha.ComputeHash(input)).Replace("-","").ToLowerInvariant()==file.Name;
            }
        }catch(WebException ex){if(ex.Response!=null)ex.Response.Dispose();return false;}
        catch(IOException){return false;}
        catch(UnauthorizedAccessException){return false;}
    }
    public long Remove(string id,bool confirm){
        var other=new HashSet<string>(Referenced(prefs.versions.Keys.Concat(prefs.pinned).Where(x=>x!=id)));
        long total=0;
        foreach(string key in Referenced(new[]{id}).Distinct().Where(k=>!other.Contains(k))){
            string path=Path.Combine(Cache,key);if(!File.Exists(path))continue;
            var file=new FileInfo(path);
            if(!Recoverable(file))continue;
            total+=file.Length;if(confirm)File.Delete(path);
        }
        if(confirm){prefs.pinned.Remove(id);prefs.auto.Remove(id);prefs.versions.Remove(id);Save();}
        return total;
    }
    public long Evict(string protect,bool clear=false){
        var keep=new HashSet<string>(Referenced(prefs.pinned.Concat(new[]{protect})));
        var other=current.Find(protect);
        if(other!=null)foreach(var part in current.Parts(other))keep.Add(part.sha256);
        var files=new DirectoryInfo(Cache).GetFiles().Where(f=>Regex.IsMatch(f.Name,"^[a-f0-9]{64}$") && !keep.Contains(f.Name)).OrderBy(f=>f.LastWriteTimeUtc).ToList();
        long bytes=files.Sum(f=>f.Length),removed=0;
        foreach(var f in files){
            if(!clear && bytes<=prefs.limit*1048576L)break;
            if(cancel || !Recoverable(f))continue;
            long size=f.Length;f.Delete();bytes-=size;removed+=size;
        }
        return removed;
    }
}
