using System;
using System.IO;
using System.Net;
using System.Net.Http;
using System.Net.Http.Headers;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;

internal static partial class Rutepakker {
    internal static volatile Nett Session;
    static partial void Authenticate(HttpWebRequest request) {
        var session=Session;
        if(session!=null && request.RequestUri.GetLeftPart(UriPartial.Authority)==session.Root
            && request.RequestUri.AbsolutePath.StartsWith("/packs/",StringComparison.Ordinal))
            request.Headers[HttpRequestHeader.Authorization]="Bearer "+session.Device;
    }
}

// The email code and refresh token go only to the configured Supabase Auth
// service. The DRIV API receives an access token when granting a ride session.
sealed class Konto {
    static readonly HttpClient Http=new HttpClient(new HttpClientHandler{AllowAutoRedirect=false,UseCookies=false}){
        Timeout=TimeSpan.FromSeconds(12),MaxResponseContentBufferSize=128*1024
    };
    sealed class Tokens {
        public string access_token {get;set;}
        public string refresh_token {get;set;}
        public int expires_in {get;set;}
    }
    internal readonly Nett Api;
    readonly string home;
    readonly SemaphoreSlim renewal=new SemaphoreSlim(1,1);
    string auth,publicKey,storage,id;
    byte[] purpose;
    Tokens tokens;
    DateTime renewAt;
    bool remember,closed;
    internal string Website {get;private set;}
    internal string Name {get;private set;}
    internal string Profile {get{return Path.Combine(home,"Kontoer",id);}}
    internal bool Saved {get{return storage!=null&&File.Exists(storage);}}
    internal Konto(string server,string data) { Api=new Nett(server);home=data; }
    internal async Task Configure(){
        var p=await Api.Call("GET","desktop");
        string origin=Nett.CheckUrl(p.supabase), site=Nett.CheckUrl(p.website);
        if(Api.Root.StartsWith("https:")&&(!origin.StartsWith("https:")||!site.StartsWith("https:")))
            throw new InvalidDataException("Ugyldige innloggingsinnstillinger.");
        if(string.IsNullOrWhiteSpace(p.publishable))throw new InvalidDataException("Innlogging mangler.");
        auth=origin;publicKey=p.publishable;Website=site+"/konto";
        purpose=Encoding.UTF8.GetBytes("DRIV/desktop/v1/"+Api.Root+"/"+origin);
        using(var sha=SHA256.Create())
            storage=Path.Combine(home,"Innlogging",BitConverter.ToString(sha.ComputeHash(purpose),0,12).Replace("-","")+".dat");
    }
    internal void Forget(){
        if(storage!=null)try{File.Delete(storage);}catch(DirectoryNotFoundException){}
        remember=false;
    }
    void Store(){
        if(!remember||closed)return;
        Directory.CreateDirectory(Path.GetDirectoryName(storage));
        string tmp=storage+"."+Guid.NewGuid().ToString("N");
        try{
            File.WriteAllBytes(tmp,ProtectedData.Protect(Encoding.UTF8.GetBytes(tokens.refresh_token),purpose,DataProtectionScope.CurrentUser));
            if(File.Exists(storage))File.Replace(tmp,storage,null);else File.Move(tmp,storage);
        }finally{if(File.Exists(tmp))File.Delete(tmp);}
    }
    async Task<Tokens> Post(string path,object data,string bearer=null){
        var json=new JavaScriptSerializer{MaxJsonLength=128*1024,RecursionLimit=15};
        using(var req=new HttpRequestMessage(HttpMethod.Post,auth+"/auth/v1/"+path)){
            req.Headers.Add("apikey",publicKey);
            if(bearer!=null)req.Headers.Authorization=new AuthenticationHeaderValue("Bearer",bearer);
            req.Content=new StringContent(json.Serialize(data),Encoding.UTF8,"application/json");
            using(var res=await Http.SendAsync(req)){
                int status=(int)res.StatusCode;
                if(!res.IsSuccessStatusCode){
                    if(status==429)throw new Nett.Failure(status,"Vent litt før du prøver igjen. Sjekk innboksen.");
                    if(status>=500)throw new Nett.Failure(status,"Innlogging er midlertidig utilgjengelig.");
                    throw new Nett.Failure(status,path=="verify"?"Koden er feil eller utløpt. Prøv på nytt.":
                        path=="otp"?"Fikk ikke sendt kode. Kontroller at du er registrert på nettsiden.":"Logg inn på nytt.");
                }
                if(path=="otp"||bearer!=null)return null;
                var result=json.Deserialize<Tokens>(await res.Content.ReadAsStringAsync());
                if(result==null||string.IsNullOrWhiteSpace(result.access_token)||string.IsNullOrWhiteSpace(result.refresh_token)
                    ||result.expires_in<=0)throw new InvalidDataException("Mangler innloggingsinformasjon.");
                return result;
            }
        }
    }
    internal Task Send(string email){return Post("otp",new{email,create_user=false});}
    async Task Grant(){
        var r=await Api.Call("POST","session",new{device=Api.Device},tokens.access_token);
        if(r.account==null||!Regex.IsMatch(r.account,@"\A[a-f0-9]{64}\z")||string.IsNullOrWhiteSpace(r.nickname)
            ||(id!=null&&id!=r.account))throw new InvalidDataException("Ugyldig profil.");
        id=r.account;Name=r.nickname;
        renewAt=DateTime.UtcNow.AddSeconds(Math.Min(1800,Math.Max(1,tokens.expires_in-90)));
    }
    internal async Task Login(string email,string code,bool save){
        tokens=await Post("verify",new{email,token=code,type="email"});
        await Grant();
        if(save){remember=true;Store();}else Forget();
    }
    internal async Task Restore(){
        string refresh;
        try{
            refresh=Encoding.UTF8.GetString(ProtectedData.Unprotect(File.ReadAllBytes(storage),purpose,DataProtectionScope.CurrentUser));
        }catch(CryptographicException){Forget();throw new Nett.Failure(401,"Logg inn på nytt på denne PC-en.");}
        remember=true;
        tokens=new Tokens{refresh_token=refresh};
        await Renew();
    }
    internal async Task Check(){
        if(DateTime.UtcNow>=renewAt)await Renew();
        else {
            var r=await Api.Call("GET","events");
            if(!r.@private||string.IsNullOrEmpty(r.nickname))await Renew();
        }
    }
    internal bool Due {get{return !closed&&DateTime.UtcNow>=renewAt;}}
    internal async Task Renew(){
        await renewal.WaitAsync();
        try{
            if(closed||tokens==null)throw new Nett.Failure(401,"Logg inn på nytt.");
            tokens=await Post("token?grant_type=refresh_token",new{refresh_token=tokens.refresh_token});
            // Persist the rotated credential even if the game server is temporarily down.
            Store();
            await Grant();
        }catch(Nett.Failure e){
            if(e.Status==400||e.Status==401||e.Status==403||e.Status==422)Forget();
            throw;
        }finally{renewal.Release();}
    }
    internal async Task Logout(){
        Forget();closed=true;
        await renewal.WaitAsync();
        try{
            try {await Api.Call("DELETE","session");}catch(Exception){}
            try {if(tokens!=null&&tokens.access_token!=null)await Post("logout?scope=local",new{},tokens.access_token);}catch(Exception){}
            tokens=null;
        }finally{renewal.Release();}
    }
}
