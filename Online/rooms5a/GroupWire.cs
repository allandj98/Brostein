using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Web.Script.Serialization;
using System.Collections.Generic;
using System.Net;
using System.Net.Sockets;
using System.Net.Security;
using System.Security.Authentication;
using System.Security.Cryptography;
using System.Reflection;
using System.Text.RegularExpressions;
using System.Threading;
using System.Diagnostics;
using System.Globalization;

// Dedicated bridge process. Room credentials are never written to disk,
// passed on a command line or sent to UE, and weight stays inside the bridge.
internal sealed class GroupWire : IDisposable {
    internal sealed class Course {
        public string id {get;set;} public string title {get;set;} public string area {get;set;}
        public string version {get;set;} public double end {get;set;} public bool loop {get;set;}
        public override string ToString(){return title;}
    }
    internal static Course[] Courses(){
        using(var input=new StreamReader(Assembly.GetExecutingAssembly().GetManifestResourceStream("Courses"),Encoding.UTF8)){
            var text=input.ReadToEnd();
            int at=text.IndexOf('[');
            return new JavaScriptSerializer().Deserialize<Course[]>(text.Substring(at,text.LastIndexOf(']')-at+1));
        }
    }
    internal sealed class Listing {
        public string handle {get;set;}
        public bool started {get;set;}
        public string route {get;set;}
        public string version {get;set;}
        public int online {get;set;}
        public string[] names {get;set;}
        public RiderSample[] stats {get;set;}
        internal Course course;
        public override string ToString(){return String.Join(", ",names)+"  ·  "+course.title;}
    }
    internal sealed class RiderSample {
        public int? index {get;set;}
        public int? m {get;set;}
        public int? w {get;set;}
        public double? ratio {get;set;}
        public override string ToString(){
            return (m.Value/1000.0).ToString("0.00")+" km   ·   "+w.Value+" W"+
                (ratio.HasValue?"   ·   "+ratio.Value.ToString("0.00")+" W/kg":"");
        }
    }
    internal sealed class Reply {
        public Listing[] rides {get;set;}
        public string code {get;set;} public string route {get;set;} public string version {get;set;}
        public long expires {get;set;} public string error {get;set;} public bool closed {get;set;}
        public int buddy {get;set;} public object[] spawn {get;set;} public string[] waiting {get;set;}

        public int joined {get;set;} public int online {get;set;} public int delay {get;set;}
        public object[][] peers {get;set;} public string[] members {get;set;} public object[][] rates {get;set;}
    }
    static readonly CultureInfo Inv=CultureInfo.InvariantCulture;
    static readonly UTF8Encoding Utf=new UTF8Encoding(false,true);
    static readonly Regex Name=new Regex(@"\A[\p{L}\p{N}][\p{L}\p{N} ._-]{0,17}\z");
    internal static bool ValidName(string value){return value!=null && Name.IsMatch(value) && value.Trim()==value;}
    internal static bool ValidCountry(string value){return Regex.IsMatch(value,@"\A(?:[A-Z]{2}|-)\z");}
    static void Require(bool ok){if(!ok)throw new InvalidDataException();}
    static double Number(object value,double min,double max){
        double n;
        Require(double.TryParse(Convert.ToString(value,Inv),NumberStyles.Float,Inv,out n) && n>=min && n<=max);
        return n;
    }
    static int Integer(object value,int min,int max){
        double d=Number(value,min,max);
        Require(d==Math.Truncate(d));
        return (int)d;
    }
    static double[] Point(object[] data,int offset,Course course){
        double direction=Number(data[offset+2],-1,1);
        Require(direction==1 || direction==-1 && !course.loop);
        return new[]{Number(data[offset],0,course.end),Number(data[offset+1],0,40),direction,
            Number(data[offset+3],0,260),Number(data[offset+4],0,3500)};
    }
    readonly JavaScriptSerializer json=new JavaScriptSerializer{MaxJsonLength=8192,RecursionLimit=6};
    readonly string host,name,country,token;
    string code;
    readonly bool together;
    internal volatile bool Hold;
    internal bool VisibleRider {get;set;}
    internal bool ShareMetrics {get;set;}
    internal Action<string[],string[],int> Roster {get;set;}
    internal string Code {get{return code;}}
    internal long Expires {get;private set;}
    internal Course Route {get{return route;}}
    readonly int port;
    readonly double kg;
    Course route;
    readonly HashSet<string> friends;
    readonly UdpClient udp;
    readonly Action<int,string> report;
    readonly Stopwatch time=Stopwatch.StartNew();
    readonly object sync=new object();
    readonly object sending=new object();
    volatile bool joined;
    IPEndPoint source;
    volatile bool done;
    volatile TcpClient tcp;
    TextReader reader;
    StreamWriter writer;
    long received=-10000;
    string pending;
    internal int Port {get;private set;}
    internal GroupWire(string server,int serverPort,string key,string rider,Course course,string nationality,double weight,
                       IEnumerable<string> pins,Action<int,string> status,bool managed=false){
        together=managed;
        host=server;port=serverPort;code=key;name=rider;country=nationality;route=course;kg=weight;report=status;
        friends=new HashSet<string>(pins,StringComparer.OrdinalIgnoreCase);
        Require((Uri.CheckHostName(host)==UriHostNameType.Dns || Uri.CheckHostName(host)==UriHostNameType.IPv4)
            && (port>=1024 || (managed && port==443)) && port<=65535 &&
            (managed?(String.IsNullOrEmpty(code) || Regex.IsMatch(code,@"\A[A-HJ-NP-Z2-9]{8}\z")):Regex.IsMatch(code,@"\A[A-Z0-9]{8,32}\z")) &&
            ValidName(name) && ValidCountry(country) && (kg==0 || kg>=20 && kg<=250) &&
            friends.Count<=100 && friends.All(ValidName));
        var nonce=new byte[24]; using(var rng=RandomNumberGenerator.Create())rng.GetBytes(nonce);
        token=BitConverter.ToString(nonce).Replace("-","").ToLowerInvariant();
        udp=new UdpClient(new IPEndPoint(IPAddress.Loopback,0));
        Port=((IPEndPoint)udp.Client.LocalEndPoint).Port;
        udp.Client.ReceiveTimeout=300;
    }
    Reply Exchange(object body){
        lock(sending){
            if(done)throw new ObjectDisposedException("GroupWire");
            writer.WriteLine(json.Serialize(body));
        }
        var line=new StringBuilder();
        long deadline=time.ElapsedMilliseconds+2200;
        while(line.Length<8192 && time.ElapsedMilliseconds<=deadline){
            int c=reader.Read();
            if(c==-1)throw new EndOfStreamException();
            if(c=='\n')return json.Deserialize<Reply>(line.ToString());
            line.Append((char)c);
        }
        throw new InvalidDataException();
    }
    static void Open(string host,int port,TcpClient client){
        var ar=client.BeginConnect(host,port,null,null);
        using(ar.AsyncWaitHandle){if(!ar.AsyncWaitHandle.WaitOne(4000))throw new TimeoutException();}
        client.EndConnect(ar);
    }
    static Stream Transport(TcpClient client,string host){
        Stream stream=client.GetStream();
        if(host!="127.0.0.1"){
            var tls=new SslStream(stream,false);
            tls.AuthenticateAsClient(host,null,SslProtocols.Tls12,true);
            return tls;
        }
        return stream;
    }
    Reply Command(object body){return Request(host,port,body,1024);}
    static Reply Request(string host,int port,object body,int limit){
        using(var c=new TcpClient{NoDelay=true,SendTimeout=2200,ReceiveTimeout=2200}){
            Open(host,port,c);
            using(var stream=Transport(c,host))
            using(var input=new StreamReader(stream,Utf,false,1024,true))
            using(var output=new StreamWriter(stream,Utf,1024,true){NewLine="\n",AutoFlush=true}){
                var codec=new JavaScriptSerializer{MaxJsonLength=limit,RecursionLimit=limit>1024?8:6};
                output.WriteLine(codec.Serialize(body));
                var line=new StringBuilder();
                var watch=Stopwatch.StartNew();
                while(line.Length<limit && watch.ElapsedMilliseconds<=2500){
                    int ch=input.Read();
                    if(ch==-1)throw new EndOfStreamException();
                    if(ch=='\n')return codec.Deserialize<Reply>(line.ToString());
                    line.Append((char)ch);
                }
                throw new InvalidDataException();
            }
        }
    }
    internal static Listing[] Browse(string host,int port){
        Require((Uri.CheckHostName(host)==UriHostNameType.Dns || Uri.CheckHostName(host)==UriHostNameType.IPv4) &&
            (port==443 || port>=1024 && port<=65535));
        var reply=Request(host,port,new{op="browse",metrics=true},65536);
        Require(reply!=null);
        if(reply.error!=null)throw new InvalidDataException(reply.error);
        Require(reply.rides!=null && reply.rides.Length<=64);
        var courses=Courses();
        var handles=new HashSet<string>();
        foreach(var row in reply.rides){
            Require(row!=null && row.handle!=null && Regex.IsMatch(row.handle,@"\A[a-f0-9]{24}\z") &&
                row.online>=1 && row.online<=100 && row.names!=null && row.names.Length>0 &&
                row.names.Length<=Math.Min(10,row.online) && row.names.All(ValidName) && handles.Add(row.handle));
            row.course=courses.SingleOrDefault(c=>c.id==row.route && c.version==row.version);
            if(row.course==null || row.stats==null)continue;
            var indices=new HashSet<int>();
            Require(row.stats.Length<=row.names.Length);
            foreach(var point in row.stats)
                Require(row.started && point!=null && point.index>=0 && point.index<row.names.Length &&
                    indices.Add(point.index.Value) && point.m>=0 && point.m<=row.course.end &&
                    point.w>=0 && point.w<=3500 && (!point.ratio.HasValue || point.ratio>=0 && point.ratio<=175));
        }
        return reply.rides.Where(r=>r.course!=null).ToArray();
    }
    internal void Prepare(Listing picked=null){
        Require(together);
        bool create=picked==null && String.IsNullOrEmpty(code);
        var msg=picked!=null?Command(new{op="pick",handle=picked.handle}):
            create?Command(new{op="create",route=route.id,version=route.version,token,listed=VisibleRider}):
            Command(new{op="resolve",code});
        if(msg.error!=null)throw new InvalidDataException(msg.error);
        Require(msg.code!=null && Regex.IsMatch(msg.code,@"\A[A-HJ-NP-Z2-9]{8}\z") &&
                (picked!=null?msg.route==picked.route && msg.version==picked.version:create?msg.route==route.id:msg.code==code));
        var found=Courses().SingleOrDefault(c=>c.id==msg.route && c.version==msg.version);
        if(found==null)throw new InvalidDataException("version");
        Require(msg.expires>0 && msg.expires<=253402300799999L);
        route=found;code=msg.code;Expires=msg.expires;
        try{Connect();}catch{Disconnect();throw;}
    }
    internal bool CloseRoom(){return together && Command(new{op="close",code,token}).closed;}
    void Connect(){
        var client=new TcpClient{NoDelay=true,SendTimeout=2200,ReceiveTimeout=2200};
        tcp=client;
        if(done){client.Close();throw new ObjectDisposedException("GroupWire");}
        Open(host,port,client);
        var stream=Transport(client,host);
        reader=new StreamReader(stream,Utf,false,1024,true);
        writer=new StreamWriter(stream,Utf,1024,true){NewLine="\n",AutoFlush=true};
        var welcome=Exchange(new{op="join",route=route.id,version=route.version,code,name,token,country,extended=true,
            visible=together && VisibleRider,metrics=together && VisibleRider && ShareMetrics});
        if(welcome!=null && welcome.error!=null)throw new InvalidDataException(welcome.error);
        Require(welcome!=null && welcome.joined>0);
        joined=true;
    }
    void Disconnect(){
        joined=false;
        var old=tcp;tcp=null;
        if(old!=null)old.Close();
        reader=null;writer=null;
    }
    // Check access before opening the game. A probe never appears in the roster.
    internal void Probe(){
        try{Connect();writer.WriteLine("{\"leave\":true}");}finally{Disconnect();}
    }
    internal void Start(){
        new Thread(Listen){IsBackground=true,Name="UE loopback"}.Start();
        new Thread(Run){IsBackground=true,Name="Brostein room"}.Start();
    }
    string ReadSample(byte[] bytes){
        Require(bytes.Length<=128);
        var f=Utf.GetString(bytes).Split('|');
        bool rates=route.id=="calperates";
        int expected=rates?8:7;
        bool ready=f.Length==expected || (f.Length==expected+1 && f[expected]=="1");
        Require((ready || (f.Length==expected+1 && f[expected]=="0")) && f[0]==(rates?"D3":"D2") && f[1]==route.id);
        if(Number(f[5],-1,260)==-1)f[5]="0";
        var p=Point(f,2,route);
        var ratio=kg==0?(object)"-":Math.Round(p[4]/kg,2);
        var ms=rates?Integer(f[7],-1,604800000):-1;
        // Serialize on the listener thread using its own serializer.
        return new JavaScriptSerializer().Serialize(new{p,ms,ratio,hold=Hold,ready});
    }
    void Listen(){
        while(!done){
            try{
                IPEndPoint endpoint=null;var bytes=udp.Receive(ref endpoint);
                if(!IPAddress.IsLoopback(endpoint.Address))continue;
                var sample=ReadSample(bytes);
                lock(sync){
                    if(source!=null && !source.Equals(endpoint) && time.ElapsedMilliseconds-received<1500)continue;
                    source=endpoint;received=time.ElapsedMilliseconds;pending=sample;
                    Monitor.Pulse(sync);
                }
            }catch(SocketException){if(!done)Thread.Sleep(15);}
             catch(ObjectDisposedException){return;}
             catch(InvalidDataException){}
             catch(DecoderFallbackException){}
        }
    }
    void Send(string text,IPEndPoint destination){
        if(destination==null || done)return;
        var b=Utf.GetBytes(text);Require(b.Length<2048);
        try{udp.Send(b,b.Length,destination);}catch(SocketException){}catch(ObjectDisposedException){}
    }
    void Publish(Reply r,IPEndPoint destination){
        Require(r!=null && r.online>=1 && r.online<=100 && r.delay>=0 && r.delay<=86400000 &&
                r.peers!=null && r.peers.Length<=Math.Min(8,r.online-1));
        var ids=new HashSet<int>();
        var frame=new StringBuilder("G1|"+r.delay+"|"+r.online);
        if(together){
            Require(r.buddy>=0);
            double station=-1;
            int direction=1;
            if(r.spawn!=null){
                Require(r.spawn.Length==2);
                station=Number(r.spawn[0],0,route.end);
                direction=Integer(r.spawn[1],-1,1);
                Require(direction==1 || (!route.loop && direction==-1));
            }
            frame.Clear();
            frame.AppendFormat(Inv,"G2|{0}|{1}|{2}|{3:F3}|{4}|{5}",r.delay,r.online,Hold?r.buddy:0,station,direction,Hold?1:0);
        }
        foreach(var row in r.peers){
            Require(row.Length==7 || row.Length==9);
            var id=Integer(row[0],1,int.MaxValue);
            var label=row[1] as string;
            Require(ValidName(label) && ids.Add(id));
            var p=Point(row,2,route);
            var cc=row.Length==9?row[7] as string:"-";
            Require(cc!=null && ValidCountry(cc));
            var ratio=row.Length==9 && row[8] as string!="-"?Number(row[8],0,175).ToString("0.00",Inv):"-";
            frame.AppendFormat(Inv,"\n{0}|{1}|{2:F3}|{3:F3}|{4}|{5:F0}|{6:F0}|{7}|{8}|{9}",
                id,label,p[0],p[1],p[2],p[3],p[4],cc,ratio,friends.Contains(label)?1:0);
        }
        if(together && Hold && r.buddy!=0)Require(ids.Contains(r.buddy));
        if(route.id=="calperates"){
            Require(r.rates!=null && r.rates.Length<=4);
            var rows=new List<string>();
            foreach(var row in r.rates){
                Require(row.Length==4 && ValidName(row[3] as string));
                rows.Add(String.Format(Inv,"{0}|{1}|{2}|{3}",Integer(row[0],1,int.MaxValue),
                    Integer(row[1],185714,604800000),Integer(row[2],0,1),row[3]));
            }
            Send("RATES|"+string.Join("\n",rows),destination);
        }
        Send(frame.ToString(),destination);
        var names=(r.members??new string[0]).Where(x=>x!=name && ValidName(x) && friends.Contains(x)).Distinct();
        report(r.online,string.Join(", ",names));
        PublishRoster(r);
    }
    void PublishRoster(Reply r){
        if(!together || Roster==null)return;
        var ready=r.members??new string[0];var waiting=r.waiting??new string[0];
        Require(ready.Length+waiting.Length<=100 && ready.All(ValidName) && waiting.All(ValidName));
        Roster(ready,waiting,r.delay);
    }
    void Run(){
        long retry=0,heartbeat=-2000;
        while(!done){
            IPEndPoint destination=null;
            try{
                string data;
                lock(sync){
                    if(pending==null)Monitor.Wait(sync,250);
                    if(done)return;
                    destination=source;data=pending;pending=null;
                    if(time.ElapsedMilliseconds-received>1500){
                        if(!together){
                            if(tcp!=null){Disconnect();report(0,"");}
                            continue;
                        }
                        data=null;
                    }
                }
                bool idle=data==null && together && time.ElapsedMilliseconds-received>1500;
                if(data==null && (!idle || time.ElapsedMilliseconds-heartbeat<1000))continue;
                if(tcp==null){
                    if(time.ElapsedMilliseconds<retry){Send("G1|-1|0",destination);continue;}
                    Connect();
                }
                if(idle){
                    heartbeat=time.ElapsedMilliseconds;
                    PublishRoster(Exchange(new{waiting=true}));
                    continue;
                }
                if(time.ElapsedMilliseconds-received>1000)continue;
                var start=time.ElapsedMilliseconds;
                var response=Exchange(json.DeserializeObject(data));
                if(time.ElapsedMilliseconds-start>1000)throw new TimeoutException();
                Publish(response,destination);
            }catch(Exception){
                Disconnect();Send("G1|-1|0",destination);
                if(!done)report(-1,"");
                retry=time.ElapsedMilliseconds+1200;
            }
        }
    }
    public void Dispose(){
        // A deliberate exit should release the name immediately. A connection
        // failure instead uses Disconnect() and keeps the rider's rejoin slot.
        if(together && joined && Monitor.TryEnter(sending,100)){
            try{
                done=true;
                var connection=tcp;var stream=writer;
                if(connection!=null && stream!=null && joined){
                    connection.SendTimeout=150;
                    stream.WriteLine("{\"leave\":true}");
                }
            }catch(IOException){}catch(SocketException){}catch(InvalidOperationException){}
            finally{Monitor.Exit(sending);}
        }else done=true;
        var old=tcp;if(old!=null)old.Close();
        udp.Close();lock(sync)Monitor.PulseAll(sync);
    }
}
