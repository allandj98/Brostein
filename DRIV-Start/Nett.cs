using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Http;
using System.Net.Http.Headers;
using System.Net.Sockets;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;

// All network data for a ride goes through this process. The renderer never
// sees an internet credential, a URL, a heart rate from a peer or a diary.
sealed class Nett {
    internal static readonly DateTime Epoch = new DateTime(1970,1,1,0,0,0,DateTimeKind.Utc);
    internal static readonly string Url=ReadUrl();
    static string ReadUrl(){
        string pinned=Driv.ProductionOrigin();
        if(pinned!=null)return CheckUrl(pinned);
        string v=Environment.GetEnvironmentVariable("DRIV_ONLINE_URL");
        string config=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Online.txt");
        if(string.IsNullOrWhiteSpace(v)&&File.Exists(config))v=Course.ReadText(config);
        return string.IsNullOrWhiteSpace(v)?"http://127.0.0.1:8787":v.Trim().TrimEnd('/');
    }
    internal static string CheckUrl(string root){
        Uri u;
        if(!Uri.TryCreate(root,UriKind.Absolute,out u)||u.AbsolutePath!="/"||u.UserInfo!=""||u.Query!=""||u.Fragment!=""||
           (u.Scheme!="https"&&!(u.Scheme=="http"&&(u.Host=="127.0.0.1"||u.Host=="localhost"))))
            throw new InvalidOperationException("Ugyldig serveradresse. Bruk HTTPS.");
        return u.GetLeftPart(UriPartial.Authority);
    }
    internal sealed class Event {
        public string id {get;set;}
        public string title {get;set;}
        public string route {get;set;}
        public long start {get;set;}
        public int capacity {get;set;}
        public int joined {get;set;}
        public int online {get;set;}
        public bool joinedByMe {get;set;}
        internal string Path {
            get{
                if(id==null||!Regex.IsMatch(id,@"\A[A-Za-z0-9_-]{1,80}\z"))throw new InvalidDataException("Ugyldig turkode.");
                return "events/"+id;
            }
        }
    }
    internal sealed class Position {
        public long id {get;set;}
        public string name {get;set;}
        public double m {get;set;}
        public double speed {get;set;}
        public int dir {get;set;}
        public double rpm {get;set;}
        public double w {get;set;}
    }
    internal sealed class Reply {
        public string account {get;set;}
        public string version {get;set;}
        public string supabase {get;set;}
        public string publishable {get;set;}
        public string website {get;set;}
        public string error {get;set;}
        public bool @private {get;set;}
        public string nickname {get;set;}
        public long now {get;set;} public long? rides {get;set;} public long? metres {get;set;} public long? seconds {get;set;}
        public Event[] events {get;set;}
        public Event @event {get;set;}
        public Position[] peers {get;set;}
    }
    internal sealed class Failure:Exception {
        internal readonly int Status;
        internal Failure(int status,string error):base(error){Status=status;}
    }
    static readonly HttpClient Http=new HttpClient(new HttpClientHandler{AllowAutoRedirect=false,UseCookies=false}){
        Timeout=TimeSpan.FromSeconds(9),MaxResponseContentBufferSize=512*1024
    };
    public readonly string Root;
    readonly string identity;
    internal string Device { get { return identity; } }
    // A fresh in-memory credential for every launch of the signed-in app.
    internal Nett(string root) {
        Root=CheckUrl(root);
        byte[] key=new byte[32];using(var rng=RandomNumberGenerator.Create())rng.GetBytes(key);
        identity=BitConverter.ToString(key).Replace("-","").ToLowerInvariant();
    }
    internal Nett(string dir,string root){
        Root=CheckUrl(root);
        // Separate credentials per service. DPAPI binds each to this Windows user.
        byte[] purpose=Encoding.UTF8.GetBytes(Root);
        string slug;
        using(var sha=SHA256.Create())slug=BitConverter.ToString(sha.ComputeHash(purpose),0,10).Replace("-","");
        string path=Path.Combine(dir,"nett-"+slug+".dat");
        byte[] key;
        if(File.Exists(path))key=ProtectedData.Unprotect(File.ReadAllBytes(path),purpose,DataProtectionScope.CurrentUser);
        else {
            key=new byte[32];using(var rng=RandomNumberGenerator.Create())rng.GetBytes(key);
            File.WriteAllBytes(path,ProtectedData.Protect(key,purpose,DataProtectionScope.CurrentUser));
        }
        if(key.Length!=32)throw new InvalidDataException("Manglende nettprofil.");
        identity=BitConverter.ToString(key).Replace("-","").ToLowerInvariant();
    }
    internal async Task<Reply> Call(string method,string path,object data=null,string admin=null,CancellationToken ct=default(CancellationToken)){
        var json=new JavaScriptSerializer{MaxJsonLength=512*1024,RecursionLimit=10};
        using(var req=new HttpRequestMessage(new HttpMethod(method),Root+"/v1/"+path)){
            req.Headers.Authorization=new AuthenticationHeaderValue("Bearer",admin??identity);
            if(data!=null)req.Content=new StringContent(json.Serialize(data),Encoding.UTF8,"application/json");
            using(var res=await Http.SendAsync(req,ct).ConfigureAwait(false)){
                var body=await res.Content.ReadAsStringAsync().ConfigureAwait(false);
                Reply result;
                try{result=json.Deserialize<Reply>(body);}
                catch(Exception){throw new InvalidDataException("Uventet svar fra DRIV.");}
                if(result==null)throw new InvalidDataException("Tomt svar fra DRIV.");
                if(!res.IsSuccessStatusCode)throw new Failure((int)res.StatusCode,result.error??"Kunne ikke utføre handlingen.");
                return result;
            }
        }
    }
    internal Task<Reply> Join(Event ev,string name,CancellationToken ct){
        return Call("POST",ev.Path+"/join",new{name},null,ct);
    }
}

// A single non-blocking UDP endpoint on 127.0.0.1, separate from FTMS.
// Only a confirmed server start unlocks the gate. A stale countdown never does.
sealed class Feltbro:IDisposable {
    readonly Nett api;
    readonly Nett.Event ev;
    readonly string name;
    readonly UdpClient udp=new UdpClient(new IPEndPoint(IPAddress.Loopback,0));
    readonly Stopwatch clock=Stopwatch.StartNew();
    readonly CancellationTokenSource stop=new CancellationTokenSource();
    readonly object gate=new object();
    static readonly CultureInfo Inv=CultureInfo.InvariantCulture;
    Nett.Position last=new Nett.Position{dir=1};
    long received=-10000;
    volatile byte[] answer=Encoding.UTF8.GetBytes("G1|-1|0");
    internal int Port {get{return ((IPEndPoint)udp.Client.LocalEndPoint).Port;}}
    internal Feltbro(Nett api,Nett.Event ev,string name){
        this.api=api;this.ev=ev;this.name=name;
        Task.Run((Func<Task>)Listen);Task.Run((Func<Task>)Exchange);
    }
    internal static Nett.Position Read(string s){
        string[] f=s.Split('|');
        if(f.Length!=6||f[0]!="D1")return null;
        double[] a=new double[5];
        for(int i=0;i<5;i++){
            if(!double.TryParse(f[i+1],NumberStyles.Float,Inv,out a[i])||double.IsNaN(a[i])||double.IsInfinity(a[i]))return null;
        }
        if(a[0]<0||a[0]>9000||a[1]<0||a[1]>45||Math.Abs(a[2])!=1||a[3]<-1||a[3]>260||a[4]<0||a[4]>3500)return null;
        return new Nett.Position{m=a[0],speed=a[1],dir=(int)a[2],rpm=Math.Max(0,Math.Round(a[3])),w=Math.Round(a[4])};
    }
    internal static byte[] Frame(Nett.Reply reply){
        var ev=reply.@event;
        if(reply.now<=0||ev==null||ev.start<0)throw new InvalidDataException();
        long ms=Math.Max(0,Math.Min(2000000000L,ev.start-reply.now));
        var sb=new StringBuilder().AppendFormat(Inv,"G1|{0}|{1}",ms,ev.online);
        foreach(var p in (reply.peers??new Nett.Position[0]).Take(8)){
            if(p==null||p.id<=0||string.IsNullOrWhiteSpace(p.name)||p.name.Any(ch=>ch=='|'||char.IsControl(ch)))continue;
            string label=p.name.Substring(0,Math.Min(18,p.name.Length));
            sb.AppendFormat(Inv,"\n{0}|{1}|{2:0.###}|{3:0.###}|{4}|{5:0}|{6:0}",p.id,label,p.m,p.speed,p.dir,p.rpm,p.w);
        }
        return Encoding.UTF8.GetBytes(sb.ToString());
    }
    async Task Listen(){
        IPEndPoint peer=null;
        try{
            while(!stop.IsCancellationRequested){
                var msg=await udp.ReceiveAsync().ConfigureAwait(false);
                if(!msg.RemoteEndPoint.Address.Equals(IPAddress.Loopback)||(peer!=null&&!peer.Equals(msg.RemoteEndPoint))||msg.Buffer.Length>128)continue;
                var pos=Read(Encoding.ASCII.GetString(msg.Buffer));if(pos==null)continue;
                peer=msg.RemoteEndPoint;
                lock(gate){last=pos;received=clock.ElapsedMilliseconds;}
                byte[] frame=answer;
                await udp.SendAsync(frame,frame.Length,peer).ConfigureAwait(false);
            }
        }catch(ObjectDisposedException){}catch(SocketException){}
    }
    async Task Exchange(){
        var ct=stop.Token;
        while(!ct.IsCancellationRequested){
            long begin=clock.ElapsedMilliseconds;
            int delay=200;bool rejoin=false;
            try{
                Nett.Position p;
                lock(gate){p=last;if(begin-received>1500){p=new Nett.Position{m=p.m,dir=p.dir};delay=1000;}}
                using(var timeout=CancellationTokenSource.CreateLinkedTokenSource(ct)){
                    timeout.CancelAfter(2000);
                    var r=await api.Call("POST",ev.Path+"/tick",new{p.m,p.speed,p.dir,p.rpm,p.w},null,timeout.Token).ConfigureAwait(false);
                    if(r.@event==null||r.@event.id!=ev.id||r.@event.route!=ev.route)throw new InvalidDataException();
                    answer=Frame(r);
                }
            }catch(Exception ex){
                answer=Encoding.UTF8.GetBytes("G1|-1|0");delay=1500;
                var fail=ex as Nett.Failure;
                rejoin=fail!=null&&fail.Status==403&&ev.id.StartsWith("open-")&&!ct.IsCancellationRequested;
            }
            if(rejoin)try{await api.Join(ev,name,ct).ConfigureAwait(false);}catch(Exception){}
            try{await Task.Delay((int)Math.Max(5,delay-(clock.ElapsedMilliseconds-begin)),ct).ConfigureAwait(false);}
            catch(OperationCanceledException){break;}
        }
    }
    public void Dispose(){
        stop.Cancel();udp.Close();
        // Scheduled entries survive returning to the launcher so a connection
        // loss or renderer restart never forfeits a rider's place.
        if(ev.id.StartsWith("open-"))Task.Run(async delegate{
            try{await api.Call("DELETE",ev.Path+"/join").ConfigureAwait(false);}catch(Exception){}
        });
    }
}
