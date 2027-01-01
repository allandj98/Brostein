// Built into the Windows launcher. No secrets or service role in the client.
// Keep the profile lock and DPAPI purposes in sync with Standalone.cs.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Net.Http;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows.Forms;

public static partial class DrivCloud
{
    internal class Identity { public string profile {get;set;} public string nickname {get;set;} }
    internal class LocalUser {
        public string username {get;set;} public string profile {get;set;}
        public string salt {get;set;} public string verifier {get;set;}
        public double kg {get;set;} public int cm {get;set;}
    }
    internal class Settings { public bool social51 {get;set;} public string url {get;set;} public string publishable {get;set;} }
    internal class AuthUser { public string id {get;set;} public string email {get;set;} }
    internal class Session {
        public AuthUser user {get;set;} public string access_token {get;set;} public string refresh_token {get;set;}
        public string origin {get;set;} public string linked {get;set;} public bool reports {get;set;}
    }
    internal class Entry { public string key {get;set;} public string digest {get;set;} public string data {get;set;} }
    internal class Journal {
        public Dictionary<string,string> previous = new Dictionary<string,string>();
        public Dictionary<string,string> pending = new Dictionary<string,string>();
        public Dictionary<string,string> conflict = new Dictionary<string,string>();
    }

    static readonly UTF8Encoding Utf=new UTF8Encoding(false,true);
    const string LocalScope="DRIV/local-user/v1", CloudScope="DRIV/cloud/v1",
                 ProfileScope="DRIV/Windows/v1/https://driv-allan.lovable.app/api/driv/claim";
    const string Waiting="Venter på synk", OnDisk="Lagret på PC", Synced="Synkronisert";
    static JavaScriptSerializer Json {get{return new JavaScriptSerializer{MaxJsonLength=32*1024*1024, RecursionLimit=32};}}
    internal static string Home {get{return Environment.GetEnvironmentVariable("DRIV_QA_HOME") ??
        Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"DRIV-Unreal");}}
    static string LocalFile {get{return Path.Combine(Home,"local-user.dat");}}
    static string ActiveFile {get{return Path.Combine(Home,"profile.dat");}}
    static string State {get{return Path.Combine(Home,"Cloud-v1");}}
    static string SessionFile {get{return Path.Combine(State,"session.dat");}}
    static volatile string status=OnDisk;
    public static string Status {
        get{try {if(status==OnDisk && !string.IsNullOrEmpty(Account().linked))return Waiting;}catch{}
            return status;}
    }
    public static string Profile {get{try{return Active().nickname;}catch{return "Gjest";}}}
    public static bool HasProfile {get{try{return Valid(Active().profile);}catch{return false;}}}
    static void Check(string path){
        if((File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)throw new InvalidDataException();
    }
    static void Make(string path){Directory.CreateDirectory(path);Check(path);}
    static IDisposable Lock(){
        Make(Home); Make(State);
        return File.Open(Path.Combine(Home,"driv-session.lock"),FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None);
    }
    static void Atomic(string path,byte[] data,bool replace=true){
        string temp=path+"."+Guid.NewGuid().ToString("N")+".tmp";
        try{
            using(var f=new FileStream(temp,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
                f.Write(data,0,data.Length);f.Flush(true);
            }
            if(replace && File.Exists(path)){Check(path);File.Replace(temp,path,null);}
            else File.Move(temp,path);
        }finally{if(File.Exists(temp))File.Delete(temp);}
    }
    static void Seal(string path,object record,string scope=CloudScope,bool b64=false,bool replace=true){
        byte[] data=ProtectedData.Protect(Utf.GetBytes(Json.Serialize(record)),Utf.GetBytes(scope),DataProtectionScope.CurrentUser);
        Atomic(path,b64?Utf.GetBytes(Convert.ToBase64String(data)):data,replace);
    }
    static T Unseal<T>(string path,string scope=CloudScope,bool b64=false){
        Check(path);
        var bytes=b64?Convert.FromBase64String(File.ReadAllText(path)):File.ReadAllBytes(path);
        return Json.Deserialize<T>(Utf.GetString(ProtectedData.Unprotect(bytes,Utf.GetBytes(scope),DataProtectionScope.CurrentUser)));
    }
    static Session Account(){return File.Exists(SessionFile)?Unseal<Session>(SessionFile):new Session();}
    static string Hex(byte[] input){return BitConverter.ToString(input).Replace("-","").ToLowerInvariant();}
    static string Hash(byte[] bytes){using(var sha=SHA256.Create())return Hex(sha.ComputeHash(bytes));}
    static bool Valid(string id){return Regex.IsMatch(id??"",@"\A[a-f0-9]{64}\z");}
    static Identity Active(){
        if(!File.Exists(ActiveFile))return new Identity{nickname="Gjest"};
        var id=Unseal<Identity>(ActiveFile,ProfileScope,true);
        if(!Valid(id.profile) || string.IsNullOrWhiteSpace(id.nickname))throw new InvalidDataException();
        return id;
    }
    static string OnceFile {get{return Path.Combine(State,"launcher-once");}}
    // Clear only the exact local sign-in explicitly marked as temporary. If
    // Unreal or another account has changed it meanwhile, respect that choice.
    internal static void EndTemporaryLogin(){
        if(!File.Exists(OnceFile))return;
        using(Lock()){
            if(!File.Exists(OnceFile))return;
            Check(OnceFile);
            if(File.Exists(ActiveFile)){
                Check(ActiveFile);
                if(File.ReadAllText(OnceFile)==Hash(File.ReadAllBytes(ActiveFile)))File.Delete(ActiveFile);
            }
            File.Delete(OnceFile);
        }
    }
    internal static void EnterLocal(string name,string password,bool create,bool remember=true){
        if(!Regex.IsMatch(name,@"\A[\p{L}0-9_.-]{1,32}\z") || password.Length<8 || password.Length>128 ||
           password.IndexOfAny(new[]{'\r','\n'})>=0)throw new ApplicationException("Velg et kort brukernavn og 8–128 tegn i passordet.");
        using(Lock()){
            if(create && File.Exists(LocalFile))throw new ApplicationException("Det finnes allerede en lokal bruker. Velg Logg inn lokalt.");
            if(!create && !File.Exists(LocalFile))throw new ApplicationException("Opprett først en lokal bruker.");
            var local=create?new LocalUser{username=name,kg=75,cm=175}:Unseal<LocalUser>(LocalFile,LocalScope);
            var salt=create?new byte[16]:Convert.FromBase64String(local.salt);
            if(create)using(var rng=RandomNumberGenerator.Create()){
                var id=new byte[32];rng.GetBytes(id);rng.GetBytes(salt);
                local.profile=Hex(id);local.salt=Convert.ToBase64String(salt);
            }
            using(var kdf=new Rfc2898DeriveBytes(password,salt,600000,HashAlgorithmName.SHA256)){
                byte[] candidate=kdf.GetBytes(32);
                if(create){
                    local.verifier=Convert.ToBase64String(candidate);
                    Seal(LocalFile,local,LocalScope,false,false);
                }else{
                    var verify=Convert.FromBase64String(local.verifier);
                    int diff=0; for(int i=0;i<32;i++)diff|=verify[i]^candidate[i];
                    if(diff!=0||!string.Equals(local.username,name,StringComparison.OrdinalIgnoreCase))
                        throw new ApplicationException("Feil brukernavn eller passord.");
                }
                Array.Clear(candidate,0,candidate.Length);
            }
            if(!Valid(local.profile))throw new InvalidDataException();
            var identity=new Identity{profile=local.profile,nickname=local.username};
            if(remember)Seal(ActiveFile,identity,ProfileScope,true);
            else{
                var encrypted=ProtectedData.Protect(Utf.GetBytes(Json.Serialize(identity)),Utf.GetBytes(ProfileScope),DataProtectionScope.CurrentUser);
                var record=Utf.GetBytes(Convert.ToBase64String(encrypted));
                Atomic(OnceFile,Utf.GetBytes(Hash(record)));
                Atomic(ActiveFile,record);
            }
        }
    }
    internal static Settings Config(){
        var path=Environment.GetEnvironmentVariable("DRIV_CLOUD_CONFIG") ?? Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"cloud.json");
        if(!File.Exists(path))throw new ApplicationException("Skytjenesten er ikke satt opp. Du kan sykle lokalt.");
        var cfg=Json.Deserialize<Settings>(File.ReadAllText(path));
        Uri uri;
        if(!Uri.TryCreate(cfg.url,UriKind.Absolute,out uri)||uri.AbsolutePath!="/"||uri.UserInfo!=""||uri.Query!=""||uri.Fragment!="" ||
            (uri.Scheme!="https"
#if DRIV_CLOUD_TEST
             && !(uri.Scheme=="http" && uri.Host=="127.0.0.1")
#endif
            ) || !(cfg.publishable??"").StartsWith("sb_publishable_",StringComparison.Ordinal))
            throw new ApplicationException("Kontroller adressen og den publiserbare nøkkelen i cloud.json.");
        cfg.url=uri.GetLeftPart(UriPartial.Authority);return cfg;
    }
    internal sealed class Api : IDisposable {
        internal readonly Settings cfg=Config();
        readonly HttpClient client=new HttpClient(new HttpClientHandler{AllowAutoRedirect=false,UseCookies=false,UseDefaultCredentials=false}) {
            Timeout=TimeSpan.FromSeconds(12), MaxResponseContentBufferSize=32*1024*1024};
        internal T Request<T>(string path,object body,Session s=null){
            if(s!=null && !String.Equals(cfg.url,s.origin,StringComparison.Ordinal))throw new InvalidDataException();
            using(var req=new HttpRequestMessage(HttpMethod.Post,cfg.url+path)){
                req.Headers.Add("apikey",cfg.publishable);
                if(s!=null)req.Headers.Authorization=new System.Net.Http.Headers.AuthenticationHeaderValue("Bearer",s.access_token);
                req.Content=new StringContent(Json.Serialize(body),Utf,"application/json");
                using(var reply=client.SendAsync(req).GetAwaiter().GetResult()){
                    if(!reply.IsSuccessStatusCode){
                        int code=(int)reply.StatusCode;
                        if(code==401||code==403||code==400||code==422)
                            throw new ApplicationException("Kontroller koden og tilgangen. Logg inn på nytt.");
                        if(code==429)throw new ApplicationException("For mange forsøk. Prøv igjen senere.");
                        throw new ApplicationException("Tjenesten svarer ikke som forventet. Prøv igjen senere.");
                    }
                    string result=reply.Content.ReadAsStringAsync().GetAwaiter().GetResult();
                    return string.IsNullOrWhiteSpace(result)?default(T):Json.Deserialize<T>(result);
                }
            }
        }
        internal T Rpc<T>(Session s,string action,object body){
            return Request<T>("/rest/v1/rpc/driv4_"+action,body,s);
        }
        internal void SendCode(string email,bool register){
            if(!Regex.IsMatch(email,@"\A[^@\s]+@[^@\s]+\.[^@\s]+\z"))throw new ApplicationException("Skriv inn en e-postadresse.");
            Request<object>("/auth/v1/otp",new{email,create_user=register});
        }
        internal void Verify(string email,string code){
            if(!Regex.IsMatch(code,@"\A[0-9]{6,10}\z"))throw new ApplicationException("Skriv inn engangskoden fra e-posten.");
            using(Lock()){
                var session=Request<Session>("/auth/v1/verify",new{email,token=code,type="email"});
                session.origin=cfg.url;
                Guid authId;
                if(!Guid.TryParse(session.user.id,out authId)||string.IsNullOrEmpty(session.access_token)||string.IsNullOrEmpty(session.refresh_token))
                    throw new InvalidDataException();
                if(!Request<bool>("/rest/v1/rpc/driv_access",new{},session))
                    throw new ApplicationException("Kontoen mangler tilgang til Brostein. Kontakt en administrator.");
                session.linked=null;session.reports=false;
                Seal(SessionFile,session);status=OnDisk;
            }
        }
        internal Session Refresh(Session s){
            if(s.origin!=cfg.url)throw new ApplicationException("Skytjenesten er endret. Logg inn på nytt.");
            var fresh=Request<Session>("/auth/v1/token?grant_type=refresh_token",new{refresh_token=s.refresh_token});
            if(fresh.user.id!=s.user.id||string.IsNullOrEmpty(fresh.access_token)||string.IsNullOrEmpty(fresh.refresh_token))
                throw new InvalidDataException();
            fresh.origin=s.origin;fresh.linked=s.linked;fresh.reports=s.reports;
            Seal(SessionFile,fresh);
            return fresh;
        }
        public void Dispose(){client.Dispose();}
    }
    internal static void Logout(bool guest){
        Session s;
        using(Lock()){
            s=Account();
            File.Delete(SessionFile);if(guest)File.Delete(ActiveFile);
            status=OnDisk;
        }
        if(s.user!=null)try{using(var api=new Api())api.Request<object>("/auth/v1/logout?scope=local",new{},s);}catch{}
    }
    static string Owner(Session s){return Hash(Utf.GetBytes(s.origin+"\n"+s.user.id));}
    internal static void Link(string profile,string user,bool enabled,bool reports){
        using(Lock()){
            var s=Account();if(s.user==null||s.user.id!=user)throw new ApplicationException("Logg inn på nytt.");
            if(enabled){
                var active=Active();
                if(active.profile!=profile || !Valid(profile))throw new ApplicationException("Logg inn på en lokal profil først.");
                string key=Path.Combine(State,profile+".owner");
                if(File.Exists(key)){
                    if(Unseal<string>(key)!=Owner(s))throw new ApplicationException("Profilen er koblet til en annen konto. Bruk den samme e-postadressen.");
                }else Seal(key,Owner(s));
            }
            s.linked=enabled?profile:null;s.reports=reports;
            Seal(SessionFile,s);status=enabled?Waiting:OnDisk;
        }
    }

    // A ride uses the game's existing course_GUID id. Its stream is stored before
    // the .tour commit marker, and test/trainer mode travels with the original bytes.
    static readonly string[] Files={"rytter.txt","training-v2.txt","diary-ftp.txt","routes-v1.json",
        "workouts-v1.json","controls-v2.txt","karriere-v1.xml"};
    static bool Allowed(string key){
        return Files.Contains(key) || Regex.IsMatch(key??"",
          @"\A(?:Treningsdagbok/[a-z0-9-]{1,64}_[a-f0-9]{32}\.(?:tour|stream|note)|GhostRider/[a-z0-9-]{1,64}-[0-9]{1,9}-[0-9]{1,9}-[01]-[01]\.(?:pb|last))\z");
    }
    static string Target(string dir,string key){
        if(!Allowed(key))throw new InvalidDataException();
        var p=Path.Combine(dir,key.Replace('/','\\'));
        Make(Path.GetDirectoryName(p));
        if(File.Exists(p))Check(p);
        return p;
    }
    static IEnumerable<string> Keys(string dir){
        foreach(string key in Files)if(File.Exists(Target(dir,key)))yield return key;
        foreach(string sub in new[]{"Treningsdagbok","GhostRider"}){
            string folder=Path.Combine(dir,sub);
            if(!Directory.Exists(folder))continue;
            Check(folder);
            foreach(string file in Directory.EnumerateFiles(folder)){
                string key=sub+"/"+Path.GetFileName(file);
                if(Allowed(key)&&(sub!="Treningsdagbok"||File.Exists(Path.ChangeExtension(file,".tour"))))yield return key;
            }
        }
    }
    static int Limit(string key){
        if(key.EndsWith(".tour"))return 2048;
        if(key.EndsWith(".stream"))return 128000000;
        if(key.EndsWith(".pb") || key.EndsWith(".last"))return 40000000;
        if(key=="karriere-v1.xml")return 32000000;
        if(key=="workouts-v1.json")return 8388608;
        return 65536;
    }
    static void Validate(string key,byte[] data){
        if(data.Length>Limit(key))throw new InvalidDataException();
        string text=Utf.GetString(data,0,key.EndsWith(".tour")||key=="rytter.txt"?data.Length:0).TrimStart('\ufeff');
        if(key.EndsWith(".tour")){
            var fields=text.Trim().Split('|');
            if(fields.Length!=11 || fields[0]!="DRIV1" || (fields[7]!="0"&&fields[7]!="1"))throw new InvalidDataException();
        }
        if(key.EndsWith(".json")){
            var body=Json.Deserialize<Dictionary<string,object>>(Utf.GetString(data).TrimStart('\ufeff'));
            if(body==null||!body.ContainsKey("version")||Convert.ToInt32(body["version"])!=1)throw new InvalidDataException();
            var names=key=="routes-v1.json"?new[]{"version","favorites","last"}:new[]{"version","stars","history","mine"};
            if(body.Keys.Except(names).Any())throw new InvalidDataException();
        }
        if(key=="karriere-v1.xml")ReadCareer(data);
        if(key=="rytter.txt" && text.Split('\n').Length<6)throw new InvalidDataException();
        if(!key.EndsWith(".stream") && !key.StartsWith("GhostRider/",StringComparison.Ordinal) &&
           Regex.IsMatch(Utf.GetString(data),@"(?i)(?:[a-z]:\\|\\\\[^\\\s]+\\|bluetooth(?:address|id)|deviceid)"))
            throw new ApplicationException("En fil inneholder lokal enhetsinformasjon. Kontroller profilen.");
    }
    static string Zip(byte[] data){
        using(var output=new MemoryStream()){
            using(var gz=new GZipStream(output,CompressionMode.Compress,true))gz.Write(data,0,data.Length);
            if(output.Length>16000000)throw new ApplicationException("Én økt er for stor. Den ligger fortsatt på PC-en.");
            return Convert.ToBase64String(output.ToArray());
        }
    }
    static byte[] Pull(Api api,Session s,string key,string hash){
        var value=api.Rpc<string>(s,"get",new{p_key=key,p_digest=hash});
        using(var input=new MemoryStream(Convert.FromBase64String(value)))
        using(var gz=new GZipStream(input,CompressionMode.Decompress))
        using(var output=new MemoryStream()){
            var buffer=new byte[65536];int count;
            while((count=gz.Read(buffer,0,buffer.Length))>0){
                if(output.Length+count>Limit(key))throw new InvalidDataException();
                output.Write(buffer,0,count);
            }
            var data=output.ToArray();
            if(Hash(data)!=hash)throw new InvalidDataException();
            Validate(key,data);return data;
        }
    }
    static Dictionary<string,string> Inventory(Api api,Session s){
        var all=new Dictionary<string,string>();string cursor="";
        while(true){
            var page=api.Rpc<Entry[]>(s,"list",new{p_after=cursor});
            foreach(var item in page){
                if(!Allowed(item.key)||!Valid(item.digest)||all.Count>=100000)throw new InvalidDataException();
                all.Add(item.key,item.digest);cursor=item.key;
            }
            if(page.Length<250)return all;
        }
    }
    static System.Xml.XmlDocument ReadCareer(byte[] data){
        var doc=new System.Xml.XmlDocument{XmlResolver=null};
        using(var r=System.Xml.XmlReader.Create(new MemoryStream(data),new System.Xml.XmlReaderSettings{
            DtdProcessing=System.Xml.DtdProcessing.Prohibit,XmlResolver=null,MaxCharactersInDocument=32000000}))doc.Load(r);
        if(doc.DocumentElement.Name!="career"||doc.DocumentElement.GetAttribute("version")!="1")throw new InvalidDataException();
        return doc;
    }
    static readonly System.Globalization.CultureInfo Inv=System.Globalization.CultureInfo.InvariantCulture;
    // Union the paid GUIDs and timing records. Reconcile only missing trainer
    // receipts, never add career totals together or grant credit for manual power.
    static byte[] MergeCareer(string dir,byte[] left,byte[] right){
        var doc=ReadCareer(left);var local=doc.DocumentElement;
        var remote=ReadCareer(right).DocumentElement;
        var have=new HashSet<string>(local.SelectNodes("ride").Cast<System.Xml.XmlElement>().Select(x=>x.InnerText));
        var missing=remote.SelectNodes("ride").Cast<System.Xml.XmlElement>().Where(x=>!have.Contains(x.InnerText)).ToArray();
        if(local.SelectNodes("live").Count!=0||remote.SelectNodes("live").Count!=0)return null;
        if(missing.Length>0){
            var paths=Keys(dir).Where(x=>x.EndsWith(".tour")).ToDictionary(x=>Path.GetFileNameWithoutExtension(x).Split('_').Last(),x=>x);
            foreach(var item in missing){
                string key;if(!paths.TryGetValue(item.InnerText,out key))return null;
                string[] f=File.ReadAllText(Target(dir,key)).Trim().Split('|');
                if(f.Length!=11 || f[0]!="DRIV1")return null;
                if(f[7]=="1"){
                    int pos=2;
                    foreach(var attr in new[]{"metres","climb","kcal"}){
                        decimal delta=decimal.Parse(f[pos++],Inv);
                        if(delta<0)return null;
                        local.SetAttribute(attr,(decimal.Parse(local.GetAttribute(attr),Inv)+delta).ToString(Inv));
                    }
                }
                local.AppendChild(doc.ImportNode(item,true));
            }
        }
        var known=new HashSet<string>(local.SelectNodes("time|own|finished").Cast<System.Xml.XmlElement>().Select(x=>x.OuterXml));
        foreach(System.Xml.XmlElement item in remote.SelectNodes("time|own|finished"))
            if(known.Add(item.OuterXml))local.AppendChild(doc.ImportNode(item,true));
        using(var output=new MemoryStream()){doc.Save(output);return output.ToArray();}
    }
    static double GhostTime(byte[] data){
        return double.Parse(Utf.GetString(data).Trim().Split(' ').Last().Split(',')[0],Inv);
    }
    static string ProfileDir(string id){
        if(!Valid(id))throw new InvalidDataException();
        string root=Path.Combine(Home,"Profiles");Make(root);
        string dir=Path.Combine(root,id); Make(dir);return dir;
    }
    static string Ledger(string id){return Path.Combine(State,id+".queue");}
    static Journal ReadJournal(string id){
        return File.Exists(Ledger(id))?Unseal<Journal>(Ledger(id)):new Journal();
    }
    static void Backup(string id,string key,byte[] data){
        var dir=Path.Combine(State,"Versions");Make(dir);
        string path=Path.Combine(dir,Hash(Utf.GetBytes(id+":"+key))+"-"+Hash(data)+".dat");
        if(!File.Exists(path))Atomic(path,ProtectedData.Protect(data,Utf.GetBytes(CloudScope),DataProtectionScope.CurrentUser));
    }
    static void Run(){
        var session=Account();
        if(session.user==null||!Valid(session.linked)||session.linked!=Active().profile){status=OnDisk;return;}
        using(Lock()){
            session=Account();var id=session.linked;
            if(!Valid(id)||Active().profile!=id || Unseal<string>(Path.Combine(State,id+".owner"))!=Owner(session))
                throw new InvalidDataException();
            status=Waiting;
            string dir=ProfileDir(id);
            var journal=ReadJournal(id);
            var disk=new Dictionary<string,string>();
            foreach(var key in Keys(dir)){
                string p=Target(dir,key);
                if(new FileInfo(p).Length>Limit(key))throw new InvalidDataException();
                string hash=Hash(File.ReadAllBytes(p));disk.Add(key,hash);
                string previous;journal.previous.TryGetValue(key,out previous);
                if(previous!=hash)journal.pending[key]=hash;
            }
            // Queue is recoverable before the first network request, including
            // failure during refresh. Unacknowledged receipts stay in the diary.
            Seal(Ledger(id),journal);
            using(var api=new Api()){
                var s=api.Refresh(session);
                var cloud=Inventory(api,s);
                var keys=disk.Keys.Union(cloud.Keys).OrderBy(x=>x=="karriere-v1.xml"?3:x.EndsWith(".tour")?2:1);
                bool retry=false;
                foreach(var key in keys){
                    string here,there,previous;
                    disk.TryGetValue(key,out here);cloud.TryGetValue(key,out there);journal.previous.TryGetValue(key,out previous);
                    string path=Target(dir,key);
                    if(here!=there){
                        byte[] local=here==null?null:File.ReadAllBytes(path);
                        if(here!=null&&Hash(local)!=here)throw new IOException();
                        bool download=there!=null && (here==null||here==previous);
                        if(there!=null && here!=null && here!=previous && there!=previous){
                            byte[] other=Pull(api,s,key,there);
                            Backup(id,key,local);Backup(id,key,other);
                            if(key.EndsWith(".pb"))download=GhostTime(other)<GhostTime(local);
                            else if(key=="karriere-v1.xml"){
                                byte[] merged=MergeCareer(dir,local,other);
                                if(merged==null){journal.conflict[key]=there;continue;}
                                Atomic(path,merged);local=merged;here=Hash(merged);
                            }else{
                                journal.conflict[key]=there;continue;
                            }
                        }
                        if(download){
                            var data=Pull(api,s,key,there);
                            if(local!=null)Backup(id,key,local);
                            Atomic(path,data);here=there;
                        }else{
                            Validate(key,local);
                            // No blind overwrite. CAS also rejects a stale device.
                            if(!api.Rpc<bool>(s,"put",new{p_key=key,p_digest=here,p_data=Zip(local),p_before=there})){
                                retry=true;continue;
                            }
                        }
                    }
                    journal.previous[key]=here;
                    journal.pending.Remove(key);journal.conflict.Remove(key);
                }
                Seal(Ledger(id),journal);
                status=journal.conflict.Count>0?Waiting+" · Velg versjon i Konto":
                    retry||journal.pending.Count>0?Waiting+" · Prøv på nytt":Synced;
            }
        }
    }
    internal static void Resolve(string id,string key,bool keepLocal){
        using(Lock()){
            if(!Valid(id)||id!=Account().linked||id!=Active().profile||!Allowed(key))throw new InvalidDataException();
            var journal=ReadJournal(id);
            string server=journal.conflict[key];
            string path=Target(ProfileDir(id),key);
            byte[] data=File.ReadAllBytes(path);Backup(id,key,data);
            journal.previous[key]=keepLocal?server:Hash(data);
            journal.conflict.Remove(key);Seal(Ledger(id),journal);
        }
    }
    static readonly object Gate=new object();
    public static void Sync(){
        lock(Gate){
            try{Run();}
            catch(ApplicationException ex){status=Waiting+" · "+ex.Message;}
            catch(IOException){status=Waiting+" · Lukk spillet og prøv på nytt.";}
            catch(Exception){status=Waiting+" · Sjekk nettet og prøv igjen i Konto.";}
        }
    }

    // The existing web app also uses Supabase email OTP. A fresh code restores
    // access without changing the local password or creating a second identity.
    sealed class AccountForm : Form {
        readonly Color background=Color.FromArgb(23,23,23), card=Color.FromArgb(44,44,44),
            paper=Color.FromArgb(240,239,236), soft=Color.FromArgb(184,183,178);
        readonly TextBox name=new TextBox(),password=new TextBox(),email=new TextBox(),code=new TextBox();
        readonly Label profile=new Label(),cloud=new Label(),message=new Label();
        readonly List<Button> actions=new List<Button>();
        readonly CheckBox reports=new CheckBox();
        readonly ComboBox choices=new ComboBox();
        Label TextAt(string text,int x,int y,int w,int h,float size,Color color,Label node=null){
            if(node==null)node=new Label();
            node.SetBounds(x,y,w,h);node.Text=text;
            node.Font=new Font("Segoe UI",size,size>=13?FontStyle.Bold:FontStyle.Regular);
            node.ForeColor=color;Controls.Add(node);return node;
        }
        void Box(TextBox control,int x,int y,int w,string title,bool mask=false){
            TextAt(title,x,y,w,23,10,soft);control.SetBounds(x,y+26,w,34);
            control.Font=new Font("Segoe UI",12);control.BackColor=card;control.ForeColor=paper;
            control.AccessibleName=title;control.UseSystemPasswordChar=mask;control.MaxLength=mask?128:254;
            Controls.Add(control);
        }
        void ActionAt(string title,int x,int y,int w,Func<string> run,bool primary=false){
            var b=new Button{Text=title,BackColor=primary?paper:card,ForeColor=primary?background:paper,
                FlatStyle=FlatStyle.Flat,Font=new Font("Segoe UI",10,FontStyle.Bold)};
            b.FlatAppearance.BorderSize=0;b.SetBounds(x,y,w,38);
            b.Click+=async(sender,args)=>{
                foreach(var a in actions)a.Enabled=false;
                message.Text="Jobber …";
                try{message.Text=await Task.Run(run);}
                catch(ApplicationException ex){message.Text=ex.Message;}
                catch(IOException){message.Text="Lukk Brostein før du endrer profil. Kontroller også ledig plass.";}
                catch(Exception){message.Text="Kontroller nettilkobling og profil. Prøv på nytt.";}
                finally{
                    if(!IsDisposed){
                        code.Clear();password.Clear();Reload();
                        foreach(var a in actions)a.Enabled=true;
                    }
                }
            };actions.Add(b);Controls.Add(b);
        }
        // Read controls and ask for confirmation only on the window thread.
        string Field(TextBox t){return (string)Invoke(new Func<string>(()=>t.Text));}
        bool Confirm(string text){return (bool)Invoke(new Func<bool>(()=>MessageBox.Show(this,text,"Brostein",
            MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)==DialogResult.Yes));}
        void Reload(){
            try{
                var active=Active();var s=Account();
                profile.Text="1    På PC-en   ·   "+active.nickname;
                cloud.Text=s.user==null?"2    Nettkonto   ·   Logget ut":"2    "+s.user.email;
                reports.Checked=s.reports;choices.Items.Clear();
                if(Valid(s.linked)&&s.linked==active.profile){
                    foreach(var key in ReadJournal(s.linked).conflict.Keys)choices.Items.Add(key);
                    if(choices.Items.Count>0)choices.SelectedIndex=0;
                }
                choices.Visible=choices.Items.Count>0;
                foreach(var a in actions.Where(x=>x.Top==520))a.Visible=choices.Visible;
            }catch{message.Text="Kunne ikke åpne lokal profil. Ingen data er endret.";}
        }
        string SelectLocal(bool create){
            EnterLocal(Field(name).Trim(),Field(password),create);Sync();return "Lokal profil valgt. "+Status;
        }
        string Send(bool create){
            using(var api=new Api())api.SendCode(Field(email).Trim(),create);
            return "Bruk engangskoden i e-posten for å bekrefte kontoen.";
        }
        string Choose(bool usePC){
            string key=(string)Invoke(new Func<string>(()=>choices.SelectedItem as string));
            if(key!=null&&Confirm("Bruk versjonen fra "+(usePC?"PC-en":"skyen")+" for "+key+"? Begge kopier bevares lokalt.")){
                Resolve(Active().profile,key,usePC);Sync();
            }
            return Status;
        }
        string Connect(bool enable){
            var a=Active();var s=Account();if(s.user==null)return "Logg først inn på nett med e-post.";
            if(enable && a.profile==null)return "Velg en lokal bruker først.";
            bool telemetry=(bool)Invoke(new Func<bool>(()=>reports.Checked));
            if(enable&&!Confirm("Koble «"+a.nickname+"» til "+s.user.email+
                "?\n\nProfil, utstyr, treningsdata, inkludert puls, notater, favoritter, tester og Ghost-spor fra før og fremover vil synkroniseres. Denne profilen bindes til samme konto på denne PC-en."))return "Ingen endring.";
            Link(a.profile,s.user.id,enable,enable&&telemetry);
            if(enable)Sync();return Status;
        }
        string Report(){
            var s=Account();
            if(!s.reports || !((bool)Invoke(new Func<bool>(()=>reports.Checked))))return "Merk valget og bekreft synkronisering først.";
            if(!Confirm("Sende feilkoden «sync_retry» og dato til Brostein? Ingen logger eller enhetsdetaljer følger med."))return "Ingen rapport sendt.";
            using(Lock())using(var api=new Api())api.Rpc<object>(api.Refresh(Account()),"report",new{p_kind="sync_retry"});
            return "Feilkode sendt.";
        }
        internal AccountForm(){
            AutoScaleMode=AutoScaleMode.Dpi;
            ClientSize=new Size(804,648);StartPosition=FormStartPosition.CenterParent;FormBorderStyle=FormBorderStyle.FixedDialog;
            MaximizeBox=false;MinimizeBox=false;BackColor=background;Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);Text="Brostein  ·  Konto og lagring";
            TextAt("Brostein   /   Konto og lagring",28,20,746,38,19,paper);
            TextAt("",28,74,353,31,13,paper,profile);
            Box(name,28,117,349,"Lokalt brukernavn");Box(password,28,184,349,"Lokalt passord",true);
            ActionAt("Logg inn lokalt",28,261,170,()=>SelectLocal(false),true);
            ActionAt("Opprett lokal",206,261,171,()=>SelectLocal(true));
            ActionAt("Bruk gjest",28,308,170,()=>{Logout(true);return "Velg Gjest i spillet. Turene slettes når du logger ut.";});
            TextAt("Lokal innlogging huskes i Windows. Gjester lagrer ingen økter. Du kan alltid sykle uten nett.",28,361,347,94,10,soft);
            TextAt("",418,74,364,36,13,paper,cloud);
            Box(email,418,117,358,"E-post for ny konto eller ny tilgang");Box(code,418,184,358,"Engangskode",true);
            ActionAt("Send ny kode",418,261,175,()=>Send(false));ActionAt("Registrer",601,261,175,()=>Send(true));
            ActionAt("Bekreft og logg inn",418,308,175,()=>{
                using(var api=new Api())api.Verify(Field(email).Trim(),Field(code).Trim());
                return "Innlogget på nett. Velg Koble og synk for å dele treningsdata.";},true);
            ActionAt("Logg ut av nett",601,308,175,()=>{Logout(false);return "Logget ut på denne PC-en. Lokale data er beholdt.";});
            ActionAt("Koble og synk",418,355,175,()=>Connect(true),true);
            ActionAt("Stopp synk",601,355,175,()=>Connect(false));
            reports.SetBounds(418,401,352,30);reports.Text="Tillat rapportering av feilkoder";reports.ForeColor=soft;
            reports.Font=new Font("Segoe UI",10);Controls.Add(reports);
            ActionAt("Synk nå",418,442,175,()=>{Sync();return Status;});
            ActionAt("Rapporter synkfeil",601,442,175,Report);
            TextAt("Velg versjon ved konflikt",28,488,348,25,10,soft);
            choices.SetBounds(28,522,349,32);choices.DropDownStyle=ComboBoxStyle.DropDownList;choices.Font=new Font("Segoe UI",11);
            Controls.Add(choices);
            ActionAt("Bruk PC",418,520,175,()=>Choose(true));ActionAt("Bruk sky",601,520,175,()=>Choose(false));
            TextAt(Status,28,578,740,60,11,paper,message);
            Reload();
            FormClosing+=(sender,args)=>{if(actions.Any(a=>!a.Enabled))args.Cancel=true;};
        }
    }
    public static void Open(IWin32Window owner){
        using(var form=new AccountForm())form.ShowDialog(owner);
    }
}
