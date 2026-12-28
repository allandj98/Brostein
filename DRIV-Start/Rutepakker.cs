// .NET Framework launcher. Only the publisher's generated partial class contains
// a public key. The game server and the CDN never supply a verification key.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Net;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;

internal static partial class Rutepakker
{
    const int MaxManifest = 16 * 1024 * 1024, BlockSize = 4 * 1024 * 1024;
    const long GiB = 1024L * 1024 * 1024;
    static partial void Key(ref string modulus, ref string exponent);
    static partial void Authenticate(System.Net.HttpWebRequest request);
    const string ExtraRoutePattern = @"r-[a-z0-9][a-z0-9-]{0,23}";
    static readonly Regex ExtraRoute = new Regex(@"\A"+ExtraRoutePattern+@"\z");
    static readonly Regex PackDir = new Regex(@"^(tryvann|kongsveien|solara|"+ExtraRoutePattern+@")-[0-9a-f]{24}(\.part)?\z");
    static readonly Regex DeviceName = new Regex(@"^(CON|PRN|AUX|NUL|LPT[1-9¹²³]|COM[1-9¹²³])(\.|\z)", RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
    static readonly StringComparer IgnoreCase = StringComparer.OrdinalIgnoreCase;
    static readonly object LeaseLock = new object();
    static FileStream lease;
    static string leasedFolder;

    sealed class Envelope { public string signature {get;set;} public string payload {get;set;} }
    sealed class Entry { public string path {get;set;} public long bytes {get;set;} }
    sealed class Block { public string sha256 {get;set;} public int bytes {get;set;} }
    sealed class Manifest
    {
        public int format {get;set;}
        public string pack {get;set;}
        public bool development {get;set;}
        public long issued {get;set;}
        public long expires {get;set;}
        public Entry[] files {get;set;}
        public Block[] blocks {get;set;}
        internal string Id;
        internal long Size;
    }
    sealed class Segment { internal string Path; internal long Offset; internal int Length; }
    sealed class Cached { internal string Path; internal long Size; }
    static void Require(bool ok, string message)
    {
        if (!ok) throw new InvalidDataException(message);
    }
    static string Hash(byte[] data, int length)
    {
        using (var hash = SHA256.Create())
            return BitConverter.ToString(hash.ComputeHash(data,0,length)).Replace("-","").ToLowerInvariant();
    }
    internal static bool IsExtraRoute(string route)
    {
        return route!=null && ExtraRoute.IsMatch(route);
    }
    static string Pack(string route)
    {
        if (route == "tryvann" || route == "kongsveien" || IsExtraRoute(route)) return route;
        if (route != null && Regex.IsMatch(route,@"^s([1-9]|10)\z")) return "solara";
        throw new ArgumentException("Ukjent rute.");
    }
    static long Budget()
    {
#if DRIV_PACK_TEST
        long test;
        if (long.TryParse(Environment.GetEnvironmentVariable("DRIV_TEST_BYTES"),out test)) return test;
#endif
        int gb;
        return (int.TryParse(Environment.GetEnvironmentVariable("DRIV_CACHE_GB"),out gb) && gb>=1 && gb<=256 ? gb : 24)*GiB;
    }
    static string Cache()
    {
#if DRIV_PACK_TEST
        return Path.GetFullPath(Environment.GetEnvironmentVariable("DRIV_TEST_CACHE"));
#else
        return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"DRIV","Pakker");
#endif
    }
    static byte[] VerifyEnvelope(byte[] raw, JavaScriptSerializer json)
    {
        const string invalid = "Rutelisten er ugyldig. Prøv igjen senere.";
        string n = null, e = null;
        Key(ref n, ref e);
        Require(n != null && e != null, "Denne DRIV-versjonen mangler nøkkel for nedlasting.");
        Require(raw.Length <= json.MaxJsonLength, invalid);
        var envelope = json.Deserialize<Envelope>(Encoding.UTF8.GetString(raw));
        Require(envelope != null && envelope.payload != null && envelope.signature != null,invalid);
        var body = Convert.FromBase64String(envelope.payload);
        using (var rsa = RSA.Create())
        {
            rsa.ImportParameters(new RSAParameters { Modulus=Convert.FromBase64String(n), Exponent=Convert.FromBase64String(e) });
            Require(rsa.KeySize >= 3072 && rsa.VerifyData(body, Convert.FromBase64String(envelope.signature),
                HashAlgorithmName.SHA256, RSASignaturePadding.Pkcs1), "Ugyldig signatur på rutepakken.");
        }
        return body;
    }
    static Manifest Read(byte[] raw, string pack, string root)
    {
        const string invalid = "Rutelisten er ugyldig. Prøv igjen senere.";
        var json = new JavaScriptSerializer { MaxJsonLength=MaxManifest, RecursionLimit=12 };
        var body=VerifyEnvelope(raw,json);
        var m = json.Deserialize<Manifest>(Encoding.UTF8.GetString(body));
        Require(m!=null && m.format==1 && m.pack==pack && m.files!=null && m.blocks!=null &&
            m.files.Length<=60000 && m.blocks.Length<=100000,invalid);
        long now = DateTimeOffset.UtcNow.ToUnixTimeMilliseconds();
        Require(m.issued>0 && m.issued<=now+300000 && m.expires>now && m.expires>m.issued &&
            m.expires-m.issued<=91L*86400000,"Rutepakken er utløpt eller PC-klokken er feil.");
        m.Id = pack+"-"+Hash(body,body.Length).Substring(0,24);
        var names = new HashSet<string>(IgnoreCase);
        foreach (var file in m.files)
        {
            Require(file!=null && !string.IsNullOrWhiteSpace(file.path) && file.bytes>=0 && file.bytes<=256*GiB,invalid);
            var parts = file.path.Split('/');
            foreach (var part in parts) Require(part.Length>0 && part.Length<=180 &&
                part.IndexOfAny(Path.GetInvalidFileNameChars())<0 && !part.EndsWith(".") && !part.EndsWith(" ") &&
                !DeviceName.IsMatch(part),invalid);
            file.path = string.Join(Path.DirectorySeparatorChar.ToString(),parts);
            Require(names.Add(file.path) && Path.Combine(root,m.Id+".part",file.path).Length<247,invalid);
            m.Size += file.bytes;
        }
        string binary = m.development ? @"DrivOslo\Binaries\Win64\DrivOslo.exe" :
            @"DrivOslo\Binaries\Win64\DrivOslo-Win64-Shipping.exe";
        Require(m.files.Any(f=>f.path=="DrivOslo.exe" && f.bytes>0) &&
            m.files.Any(f=>f.path==binary && f.bytes>0),invalid);
        foreach (var block in m.blocks)
            Require(block!=null && block.bytes>0 && block.bytes<=BlockSize && block.sha256!=null &&
                Regex.IsMatch(block.sha256,@"^[0-9a-f]{64}\z"),invalid);
        Require(m.blocks.Sum(b=>(long)b.bytes)==m.Size,invalid);
        return m;
    }

    static byte[] Fetch(string url, int max, CancellationToken ct)
    {
        for (int attempt=0;;attempt++)
        {
            ct.ThrowIfCancellationRequested();
            var request = (HttpWebRequest)WebRequest.Create(url);
            Authenticate(request);
            request.AllowAutoRedirect=false;
            request.Timeout=12000;
            request.ReadWriteTimeout=30000;
            request.CachePolicy=new System.Net.Cache.RequestCachePolicy(System.Net.Cache.RequestCacheLevel.BypassCache);
            using (ct.Register(request.Abort))
            {
                try
                {
                    using (var response = (HttpWebResponse)request.GetResponse())
                    using (var input = response.GetResponseStream())
                    {
                        Require(response.StatusCode==HttpStatusCode.OK && response.ContentLength<=max,"Uventet svar ved nedlasting.");
                        var bytes=new byte[response.ContentLength>=0 ? (int)response.ContentLength : max];
                        int pos=0;
                        while (pos<bytes.Length)
                        {
                            int read=input.Read(bytes,pos,bytes.Length-pos);
                            if (read==0) break;
                            pos+=read;
                        }
                        Require(input.ReadByte()<0 && (response.ContentLength<0 || pos==response.ContentLength),"Feil pakkestørrelse.");
                        if (pos<bytes.Length) Array.Resize(ref bytes,pos);
                        return bytes;
                    }
                }
                catch (WebException ex)
                {
                    ct.ThrowIfCancellationRequested();
                    if (ex.Response!=null) { ex.Response.Dispose(); throw; }
                    if (attempt>=1) throw;
                    ct.WaitHandle.WaitOne(350);
                }
                catch (IOException) { ct.ThrowIfCancellationRequested(); throw; }
            }
        }
    }

    static void NoLink(string path)
    {
        Require((File.GetAttributes(path)&FileAttributes.ReparsePoint)==0,"Uventet kobling i rutelageret.");
    }
    static IEnumerable<FileInfo> Files(DirectoryInfo dir)
    {
        NoLink(dir.FullName);
        foreach (var file in dir.EnumerateFiles()) { NoLink(file.FullName); yield return file; }
        foreach (var sub in dir.EnumerateDirectories())
            foreach (var file in Files(sub)) yield return file;
    }
    static bool Busy(string folder)
    {
        var exe = Path.Combine(folder,"DrivOslo.exe");
        if (!File.Exists(exe)) return false;
        try { using (File.Open(exe,FileMode.Open,FileAccess.Read,FileShare.None)) return false; }
        catch (IOException) { return true; }
    }
    static void Remove(string root,string path)
    {
        Require(IgnoreCase.Equals(Path.GetDirectoryName(path),root) && PackDir.IsMatch(Path.GetFileName(path)),"Ugyldig rutemappe.");
        Files(new DirectoryInfo(path)).Count(); // reject junctions before removing anything
        Directory.Delete(path,true);
    }
    static List<string> Reserve(string root,Manifest m,string target,string stage)
    {
        var budget=Budget();
        Require(m.Size<=budget,"Rutepakken er større enn grensen for rutelageret.");
        var old = new List<Cached>();
        long used=0, present=0;
        foreach (var dir in new DirectoryInfo(root).EnumerateDirectories().OrderBy(d=>d.LastWriteTimeUtc))
        {
            if (!PackDir.IsMatch(dir.Name)) continue;
            long size = Files(dir).Sum(file=>file.Length);
            if (IgnoreCase.Equals(dir.FullName,target) || IgnoreCase.Equals(dir.FullName,stage)) { present+=size; continue; }
            used+=size;
            old.Add(new Cached { Path=dir.FullName,Size=size });
        }
        var disk = new DriveInfo(Path.GetPathRoot(root));
        long need=Math.Max(0,m.Size-present)+128*1024*1024;
        foreach (var dir in old.ToArray())
        {
            if (used+m.Size<=budget && disk.AvailableFreeSpace>=need) break;
            if (Busy(dir.Path)) continue;
            Remove(root,dir.Path);
            old.Remove(dir); used-=dir.Size;
        }
        Require(used+m.Size<=budget && disk.AvailableFreeSpace>=need,"Ikke nok ledig plass til ruten. Lukk andre DRIV-vinduer eller frigjør plass.");
        old.Reverse();
        return old.Select(x=>x.Path).ToList();
    }
    static bool Fits(string folder,Manifest m,bool partial)
    {
        var names=m.files.ToDictionary(x=>x.path,x=>x.bytes,IgnoreCase);
        foreach (var file in Files(new DirectoryInfo(folder)))
        {
            long size;
            string rel=file.FullName.Substring(folder.Length+1);
            if (!names.TryGetValue(rel,out size) || file.Length>size || (!partial && file.Length!=size)) return false;
            names.Remove(rel);
        }
        return partial || names.Count==0;
    }
    // The signed list describes one continuous byte stream plus file lengths.
    // Read interrupted staging files and older installs through the same verifier.
    static List<Segment> Split(Manifest m,int count,ref int index,ref long offset)
    {
        var parts=new List<Segment>();
        while (count>0)
        {
            var file=m.files[index];
            int take=(int)Math.Min(file.bytes-offset,count);
            if (take>0) parts.Add(new Segment { Path=file.path,Offset=offset,Length=take });
            count-=take; offset+=take;
            if (offset==file.bytes) { index++; offset=0; }
        }
        return parts;
    }
    static bool Reuse(string folder,List<Segment> parts,Block block,byte[] bytes)
    {
        try
        {
            int pos=0;
            foreach (var part in parts)
            {
                string path=Path.Combine(folder,part.Path);
                if (!File.Exists(path)) return false;
                using (var input = File.OpenRead(path))
                {
                    input.Position=part.Offset;
                    int left=part.Length;
                    while (left>0)
                    {
                        int n=input.Read(bytes,pos,left);
                        if (n<=0) return false;
                        pos+=n; left-=n;
                    }
                }
            }
            return Hash(bytes,pos)==block.sha256;
        }
        catch (IOException) { return false; }
    }
    static void Save(string folder,List<Segment> parts,byte[] bytes)
    {
        int pos=0;
        foreach (var part in parts)
        {
            string path=Path.Combine(folder,part.Path);
            Directory.CreateDirectory(Path.GetDirectoryName(path));
            using (var output=File.Open(path,FileMode.OpenOrCreate,FileAccess.Write,FileShare.None))
            {
                output.Position=part.Offset;
                output.Write(bytes,pos,part.Length);
            }
            pos+=part.Length;
        }
    }
    // Windows can briefly hold a newly written directory open during indexing.
    // Retry only an atomic rename in our cache, never overwrite a destination.
    static void MoveFolder(string from,string to,CancellationToken ct)
    {
        for(int attempt=0;;attempt++)
        {
            ct.ThrowIfCancellationRequested();
            try { Directory.Move(from,to);return; }
            catch(IOException e)
            {
                int error=e.HResult&0xffff;
                if(attempt>=5 || (error!=5 && error!=32 && error!=33) ||
                   !Directory.Exists(from) || Directory.Exists(to))throw;
                ct.WaitHandle.WaitOne(80<<attempt);
            }
        }
    }
    static void Install(string url,string root,Manifest m,string target,Action<string> status,CancellationToken ct)
    {
        string stage=target+".part";
        bool complete=Directory.Exists(target);
        if (complete && Directory.Exists(stage)) Remove(root,stage);
        if (complete && !Fits(target,m,false))
        {
            Require(!Busy(target),"Ruten er allerede i bruk.");
            // Never execute a package containing an unlisted file.
            Remove(root,target); complete=false;
        }
        if (Directory.Exists(stage) && !Fits(stage,m,true)) Remove(root,stage);
        var sources=Reserve(root,m,target,stage);
        if (!complete) Directory.CreateDirectory(stage);
        var buffer=new byte[BlockSize];
        long offset=0,done=0,downloaded=0;
        int index=0,progress=-1;
        foreach (var block in m.blocks)
        {
            ct.ThrowIfCancellationRequested();
            var parts=Split(m,block.bytes,ref index,ref offset);
            if (!Reuse(complete ? target : stage,parts,block,buffer))
            {
                if (complete)
                {
                    Require(!Busy(target),"Ruten er allerede i bruk.");
                    MoveFolder(target,stage,ct); complete=false;
                }
                var data=buffer;
                if (!sources.Any(src=>Reuse(src,parts,block,buffer)))
                {
                    data=Fetch(url+"chunks/"+block.sha256+".bin",block.bytes,ct);
                    Require(data.Length==block.bytes && Hash(data,data.Length)==block.sha256,"En nedlastet del er skadet. Prøv igjen.");
                    downloaded+=data.Length;
                }
                Save(stage,parts,data);
            }
            done+=block.bytes;
            int percent=(int)(100*done/m.Size);
            if (percent!=progress)
            {
                progress=percent;
                status((downloaded>0 ? "Henter rute" : "Kontrollerer rute")+"  "+percent+" %   ·   "+
                    (downloaded/1048576d).ToString("0.#",CultureInfo.GetCultureInfo("nb-NO"))+" MB hentet");
            }
        }
        ct.ThrowIfCancellationRequested();
        if (!complete)
        {
            foreach (var file in m.files.Where(f=>f.bytes==0))
            {
                var path=Path.Combine(stage,file.path);
                Directory.CreateDirectory(Path.GetDirectoryName(path));
                using (File.Create(path)) {}
            }
            Require(Fits(stage,m,false),"Ufullstendig rutepakke.");
            MoveFolder(stage,target,ct);
        }
        Directory.SetLastWriteTimeUtc(target,DateTime.UtcNow);
    }
    static void Remember(string path,byte[] raw)
    {
        var temp=path+".new";
        if (File.Exists(temp)) { NoLink(temp); File.Delete(temp); }
        using (var f=File.Open(temp,FileMode.CreateNew,FileAccess.Write,FileShare.None)) f.Write(raw,0,raw.Length);
        if (File.Exists(path)) File.Replace(temp,path,null); else File.Move(temp,path);
    }
    static string PackUrl(string rootUrl)
    {
        Uri uri;
        Require(Uri.TryCreate(rootUrl,UriKind.Absolute,out uri) && (uri.Scheme=="https" ||
            (uri.Scheme=="http" && (uri.Host=="127.0.0.1" || uri.Host=="[::1]" || uri.Host=="localhost"))) &&
            uri.UserInfo=="" && uri.Query=="" && uri.Fragment=="","Rutepakker krever HTTPS.");
        return uri.AbsoluteUri.TrimEnd('/')+"/packs/";
    }
    static string Ensure(string rootUrl,string route,Action<string> status,CancellationToken ct)
    {
        string url=PackUrl(rootUrl), pack=Pack(route), root=Cache();
        Directory.CreateDirectory(root); NoLink(root);
        var sync=Path.Combine(root,"cache.lock");
        if (File.Exists(sync)) NoLink(sync);
        using (File.Open(sync,FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None))
        {
            status("Ser etter oppdateringer …");
            string current=Path.Combine(root,pack+".json");
            Manifest previous=null;
            if (File.Exists(current))
            {
                NoLink(current);
                if (new FileInfo(current).Length<=MaxManifest)
                    try { previous=Read(File.ReadAllBytes(current),pack,root); }
                    catch (InvalidDataException) {} // An expired manifest can be refreshed.
            }
            byte[] raw=null;
            try { raw=Fetch(url+pack+".json",MaxManifest,ct); }
            catch (WebException ex)
            {
                if (previous==null || !Directory.Exists(Path.Combine(root,previous.Id)) ||
                    !(ex.Status==WebExceptionStatus.ConnectFailure || ex.Status==WebExceptionStatus.NameResolutionFailure ||
                      ex.Status==WebExceptionStatus.Timeout || ex.Status==WebExceptionStatus.ProxyNameResolutionFailure)) throw;
                status("Frakoblet. Kontrollerer lagret rute …");
            }
            var m=raw==null ? previous : Read(raw,pack,root);
            Require(previous==null || m.Id==previous.Id || m.issued>previous.issued,"Serveren tilbyr en eldre versjon av ruten.");
            string folder=Path.Combine(root,m.Id);
            Install(url,root,m,folder,status,ct);
            if (raw!=null && (previous==null || m.Id!=previous.Id)) Remember(current,raw);
            lock (LeaseLock)
            {
                if (lease!=null) lease.Dispose();
                lease=File.OpenRead(Path.Combine(folder,"DrivOslo.exe")); leasedFolder=folder;
            }
            return folder;
        }
    }
    internal static void Release(string folder)
    {
        lock (LeaseLock)
            if (lease!=null && IgnoreCase.Equals(leasedFolder,folder)) { lease.Dispose(); lease=null; leasedFolder=null; }
    }
    internal static Task<string> EnsureAsync(string rootUrl,string route,Action<string> status,CancellationToken ct)
    {
        return Task.Run(delegate {
            try { return Ensure(rootUrl,route,status ?? delegate {},ct); }
            catch (WebException) { ct.ThrowIfCancellationRequested(); throw new IOException("Kan ikke hente ruten nå. Kontroller forbindelsen og prøv igjen."); }
            catch (FormatException) { throw new InvalidDataException("Ugyldig data i rutelisten."); }
        },ct);
    }
}
