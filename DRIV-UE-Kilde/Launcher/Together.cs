using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;

// Site-authenticated friendships and the anonymous room roster are separate.
// The API migration is opt-in for an isolated environment. Never send a bearer
// token to either the room server or the helper process.
public static partial class DrivCloud {
    internal class Contact51 {
        public string tag {get;set;} public string name {get;set;}
        public bool online {get;set;} public string route {get;set;}
        public bool join {get;set;} public bool training {get;set;}
    }
    internal class Time51 {
        public string tag {get;set;} public string name {get;set;}
        public int ms {get;set;} public string route {get;set;} public string period {get;set;}
    }
    internal class Friends {
        public string tag {get;set;} public string code {get;set;}
        public Contact51[] friends {get;set;} public Contact51[] incoming {get;set;}
        public Time51[] boards {get;set;}
        public bool status {get;set;} public bool routeVisible {get;set;}
        public bool training {get;set;} public bool allowJoin {get;set;}
    }
    internal static bool Enabled51(){
        try{return Config().social51;}catch{return false;}
    }
    static Session Bound51(){
        var s=Account();
        if(s.user==null || !Valid(s.linked) || Active().profile!=s.linked ||
            Unseal<string>(Path.Combine(State,s.linked+".owner"))!=Owner(s))throw new InvalidDataException();
        return s;
    }
    internal static bool RoomCode51(string code){return Regex.IsMatch(code??"",@"\A[A-HJ-NP-Z2-9]{8}\z");}
    internal static bool Tag51(string tag){return Regex.IsMatch(tag??"",@"\A[A-F0-9]{10}\z");}
    internal static Friends Social51(string action,string value){
        if(!Enabled51())throw new InvalidOperationException();
        using(Lock())using(var api=new Api()){
            var s=api.Refresh(Bound51());
            if(action=="publish"){
                var before=api.Rpc<Friends>(s,"social",new{p_action="list",p_value=""});
                if(before==null || !before.training)throw new UnauthorizedAccessException();
                var path=Path.Combine(ProfileDir(s.linked),"segments-v1.dat");
                if(File.Exists(path)){
                    Check(path);
                    if(new FileInfo(path).Length>1048576)throw new InvalidDataException();
                    var scope=Utf.GetBytes("Brostein/segment-v1/"+s.linked);
                    var bytes=ProtectedData.Unprotect(Convert.FromBase64String(File.ReadAllText(path)),scope,DataProtectionScope.CurrentUser);
                    // Active choice shares only today's validated local minima.
                    foreach(var r in Today51(Utf.GetString(bytes),DateTime.Today))
                        api.Rpc<Friends>(s,"social",new{p_action="record",p_value=r});
                }
                action="list";value="";
            }
            return api.Rpc<Friends>(s,"social",new{p_action=action,p_value=value});
        }
    }
    internal static IEnumerable<string> Today51(string rows,DateTime day){
        var inv=CultureInfo.InvariantCulture;
        foreach(var row in rows.Split('\n')){
            var f=row.Split('|');int ms;
            if(f.Length!=3 || (f[0]!="tryvann" && f[0]!="calperates") ||
               f[1]!=day.ToString("yyyyMMdd",inv) || !int.TryParse(f[2],NumberStyles.None,inv,out ms) ||
               ms<(f[0]=="tryvann"?5540:6500)*1000/35 || ms>604800000)continue;
            yield return f[0]+"|"+ms.ToString(inv)+"|"+day.ToString("yyyy-MM-dd",inv);
        }
    }
    // A ride owns the diary lock, so this worker only reads the sealed
    // session. It cannot refresh/change accounts or hold a game file open.
    internal static void Pulse51(string value,CancellationToken stop){
        using(var api=new Api()){
            if(!api.cfg.social51)return;
            var session=Bound51();
            var initial=api.Rpc<Friends>(session,"social",new{p_action="list",p_value=""});
            if(initial==null || !initial.status)return;
            var parts=value.Split('|');
            if(parts.Length!=2 || !RoomCode51(parts[1]) || !Regex.IsMatch(parts[0],@"\A[a-z0-9-]{1,64}\z"))return;
            var exposure=!initial.routeVisible?"|":(initial.allowJoin?value:parts[0]+"|");
            try{
                while(!stop.IsCancellationRequested){
                    var fresh=Bound51();
                    if(fresh.linked!=session.linked || Owner(fresh)!=Owner(session))break;
                    api.Rpc<Friends>(fresh,"social",new{p_action="presence",p_value=exposure});
                    if(stop.WaitHandle.WaitOne(40000))break;
                }
            }finally{
                try{api.Rpc<Friends>(session,"social",new{p_action="presence",p_value=""});}catch{}
            }
        }
    }
    internal static readonly string[] Trainers={"unknown","manual","kickr","core","core2","ftms","read"};
    internal sealed class Issue {
        public string p_version {get;set;} public string p_route {get;set;}
        public string p_platform {get;set;} public string p_trainer {get;set;}
    }
    internal static Issue Preview51(Catalog library,string route,string trainer){
        // No exception text, free text, session files, device name or identity.
        return new Issue{p_version="0.5.1.0",p_platform="windows",
            p_route=Regex.IsMatch(route??"",@"\A[a-z0-9-]{1,64}\z") && !route.StartsWith("custom-") &&
                library.Find(route)!=null ? route:"unknown",
            p_trainer=Trainers.Contains(trainer)?trainer:"unknown"};
    }
    internal static bool Issue51(Issue issue){
        if(!Enabled51())return false;
        using(Lock())using(var api=new Api())
            return api.Rpc<bool>(api.Refresh(Bound51()),"issue",issue);
    }
}

sealed partial class Window {
    async void WatchHost51(Process proc,CancellationToken stop){
        try{
            var input=proc.StandardOutput;
            string value=await input.ReadLineAsync().ConfigureAwait(false);
            if(value==null || !value.StartsWith("share|",StringComparison.Ordinal) || value.Length>85)return;
            using(var life=CancellationTokenSource.CreateLinkedTokenSource(stop)){
                var publish=Task.Run(()=>DrivCloud.Pulse51(value.Substring(6),life.Token));
                try{await input.ReadLineAsync().ConfigureAwait(false);}
                catch(IOException){} finally{life.Cancel();}
                await publish.ConfigureAwait(false);
            }
        }catch(Exception){ /* Privacy by default. The private code still works. */ }
    }
    Form Panel51(string title,int height){
        return new Form{Text=title,Icon=Icon,StartPosition=FormStartPosition.CenterParent,
            ClientSize=new Size(616,height),FormBorderStyle=FormBorderStyle.FixedDialog,ShowInTaskbar=false,
            BackColor=ink,ForeColor=paper,MinimizeBox=false,MaximizeBox=false,Font=new Font("Segoe UI",10)};
    }
    Label Copy51(Form f,string title,int x,int y,int width,int height,bool bold=false){
        var c=new Label{Text=title,TextAlign=ContentAlignment.MiddleLeft,UseMnemonic=false,
            Font=new Font("Segoe UI",bold?12:10,bold?FontStyle.Bold:FontStyle.Regular),
            Bounds=new Rectangle(x,y,width,height),ForeColor=bold?paper:fog};
        f.Controls.Add(c);return c;
    }
    Button Click51(Form f,string text,int x,int y,int width,bool primary=false){
        var b=new Button{Text=text,Bounds=new Rectangle(x,y,width,36),FlatStyle=FlatStyle.Flat,
            BackColor=primary?positive:surface,ForeColor=primary?ink:paper,UseVisualStyleBackColor=false};
        b.FlatAppearance.BorderSize=0;f.Controls.Add(b);return b;
    }
    string Unavailable51(){return L("Koble profilen til et testmiljø som støtter fellesturer.","Link your profile to a test server with group rides.");}
    void Issue51(){
        using(var f=Panel51(L("Rapporter feil","Report an issue"),364)){
            Copy51(f,L("Se gjennom før du sender","Review before sending"),24,14,560,40,true);
            Copy51(f,L("Velg rulla du brukte","Select your trainer"),24,58,255,36);
            var list=new ComboBox{DropDownStyle=ComboBoxStyle.DropDownList,Bounds=new Rectangle(285,60,300,32)};
            list.Items.AddRange(new object[]{L("Ukjent","Unknown"),L("Manuell test","Manual test"),"Wahoo KICKR","KICKR CORE","KICKR CORE 2","FTMS",L("Kun målinger","Read only")});
            f.Controls.Add(list);
            var preview=Copy51(f,"",24,103,555,90,true);
            var status=Copy51(f,"",24,200,562,90);
            var send=Click51(f,L("Send rapport","Send report"),385,305,200,true);
            var cancel=Click51(f,L("Lukk","Close"),24,305,144);
            cancel.Click+=(a,e)=>f.Close();
            bool available=!guestOnce && DrivCloud.HasProfile && DrivCloud.Enabled51();
            send.Enabled=available;
            status.Text=available?L("Bare disse fire feltene sendes. Rapporten krever innlogging.","Only these four fields are sent. A linked account is required."):Unavailable51();
            DrivCloud.Issue data=null;
            list.SelectedIndexChanged+=(a,e)=>{
                data=DrivCloud.Preview51(s.current,id,DrivCloud.Trainers[list.SelectedIndex]);
                preview.Text="Brostein "+data.p_version+"   ·   "+data.p_platform+"\n"+
                    L("Rute  ","Route  ")+data.p_route+"   ·   "+L("Rulle  ","Trainer  ")+data.p_trainer;
            };
            list.SelectedIndex=0;
            send.Click+=async(a,e)=>{
                send.Enabled=list.Enabled=false;
                bool ok=false;
                try{ok=await Task.Run(()=>DrivCloud.Issue51(data));}catch{}
                if(!f.IsDisposed){
                    status.Text=ok?L("Rapport sendt.","Report sent."):L("Kunne ikke bekrefte sendingen.","Could not confirm submission.");
                    send.Enabled=list.Enabled=!ok;
                }
            };
            f.ShowDialog(this);
        }
    }
    void Friends51(){
        if(guestOnce || !DrivCloud.HasProfile || !DrivCloud.Enabled51()){msg=Unavailable51();Invalidate();return;}
        string invite=null;
        using(var f=Panel51(L("Venner og personvern","Friends and privacy"),576)){
            var title=Copy51(f,L("Henter venner …","Loading friends …"),20,10,580,33,true);
            var box=new ListBox{Bounds=new Rectangle(20,52,576,145),BackColor=surface,ForeColor=paper,BorderStyle=BorderStyle.None,ItemHeight=22};
            f.Controls.Add(box);
            var join=Click51(f,L("Bli med på turen","Join ride"),20,207,185,true);
            var accept=Click51(f,L("Godta","Accept"),214,207,109);
            var remove=Click51(f,L("Fjern","Remove"),332,207,110);
            var refresh=Click51(f,L("Oppdater","Refresh"),451,207,145);
            var input=new TextBox{Bounds=new Rectangle(20,258,203,32),BackColor=surface,ForeColor=paper,
                CharacterCasing=CharacterCasing.Upper,MaxLength=10};
            f.Controls.Add(input);
            var request=Click51(f,L("Legg til med vennekode","Add by friend code"),235,253,224);
            var board=Click51(f,L("Resultater","Results"),469,253,127);
            var flags=new[]{L("Vis nettstatus","Show online status"),L("Vis rute","Show route"),L("Del segmenttider","Share segment times"),L("Tillat å bli med","Allow joining")}.Select((label,i)=>{
                var c=new CheckBox{Text=label,ForeColor=paper,Bounds=new Rectangle(21+280*(i%2),310+(i/2)*34,270,30)};
                f.Controls.Add(c);return c;}).ToArray();
            var save=Click51(f,L("Lagre valg","Save settings"),20,390,158);
            var times=Click51(f,L("Del dagens beste segmenttider","Share today's segment bests"),188,390,311);
            var hint=Copy51(f,L("Nettstatus gjelder mens du er vert for en tur. Venner må ha tilgang til ruten for å kunne bli med.","Status is shared while hosting. Joining requires route visibility."),20,437,570,61);
            var close=Click51(f,L("Lukk","Close"),452,515,144);close.Click+=(a,e)=>f.Close();
            DrivCloud.Friends state=null;
            var rows=new List<DrivCloud.Contact51>();
            int pending=0;bool loading51=false;
            Action enable=()=>{
                int k=box.SelectedIndex;
                bool selected=k>=0 && k<rows.Count && !loading51;
                join.Enabled=selected && k>=pending && rows[k].join;
                accept.Enabled=selected && k<pending;
                remove.Enabled=selected;
                board.Enabled=state!=null && !loading51;
                times.Enabled=board.Enabled && state.training;
                save.Enabled=request.Enabled=board.Enabled;
                refresh.Enabled=!loading51;
            };
            box.SelectedIndexChanged+=(a,e)=>enable();
            Func<string,string,Task> act=async(action,value)=>{
                if(loading51)return;
                loading51=true;enable();
                try{
                    var reply=await Task.Run(()=>DrivCloud.Social51(action,value));
                    if(f.IsDisposed)return;
                    if(action=="join"){
                        if(!DrivCloud.RoomCode51(reply.code))throw new InvalidDataException();
                        invite=reply.code;f.Close();return;
                    }
                    if(action!="list")reply=await Task.Run(()=>DrivCloud.Social51("list",""));
                    if(f.IsDisposed)return;
                    if(reply==null || !DrivCloud.Tag51(reply.tag))throw new InvalidDataException();
                    state=reply;title.Text=L("Min vennekode   ","My friend code   ")+reply.tag;
                    box.Items.Clear();rows.Clear();
                    rows.AddRange(reply.incoming??new DrivCloud.Contact51[0]);pending=rows.Count;
                    rows.AddRange(reply.friends??new DrivCloud.Contact51[0]);
                    foreach(var c in rows){
                        string label=box.Items.Count<pending?L("Forespørsel","Request"):c.online?L("På tur","Riding"):L("Venn","Friend");
                        box.Items.Add(label+"   ·   "+c.name+"   ·   "+c.tag+(String.IsNullOrEmpty(c.route)?"":"   /   "+c.route));
                    }
                    flags[0].Checked=state.status;flags[1].Checked=state.routeVisible;
                    flags[2].Checked=state.training;flags[3].Checked=state.allowJoin;
                    hint.Text=L("Du deler nettstatus som vert. Bli med krever delt rute og nettstatus. Tider deles kun med egen knapp.","Host status only. Joining requires status and route. Use the separate button to share times.");
                }catch{if(!f.IsDisposed){hint.Text=Unavailable51();title.Text=L("Venner er utilgjengelige","Friends unavailable");}}
                finally{loading51=false;if(!f.IsDisposed)enable();}
            };
            Func<string,string,Task> peer=async(action,tag)=>{
                if(DrivCloud.Tag51(tag))await act(action,tag);
                else hint.Text=L("Sjekk vennekoden.","Check the friend code.");
            };
            request.Click+=async(a,e)=>await peer("request",input.Text);
            accept.Click+=async(a,e)=>await peer("accept",rows[box.SelectedIndex].tag);
            remove.Click+=async(a,e)=>await peer("remove",rows[box.SelectedIndex].tag);
            join.Click+=async(a,e)=>await peer("join",rows[box.SelectedIndex].tag);
            refresh.Click+=async(a,e)=>await act("list","");
            times.Click+=async(a,e)=>await act("publish","");
            save.Click+=async(a,e)=>{
                if(flags[3].Checked && (!flags[0].Checked || !flags[1].Checked)){
                    hint.Text=L("Velg både nettstatus og rute for å tillate at venner blir med.","Enable status and route to let friends join.");return;}
                await act("settings",String.Concat(flags.Select(c=>c.Checked?"1":"0")));
            };
            board.Click+=(a,e)=>{
                using(var results=Panel51(L("Vennetider · Uoffisielt","Friends · Unofficial times"),480)){
                    var grid=new ListBox{Bounds=new Rectangle(18,58,580,399),BackColor=surface,ForeColor=paper,BorderStyle=BorderStyle.None};
                    results.Controls.Add(grid);
                    Copy51(results,L("Gul trøye   /   Beste tid per periode","Yellow jersey   /   Fastest in each period"),18,10,573,40,true);
                    foreach(var group51 in (state.boards??new DrivCloud.Time51[0]).GroupBy(r=>r.route+" / "+r.period)){
                        grid.Items.Add(group51.Key);
                        int best=group51.Min(r=>r.ms);
                        foreach(var entry in group51.OrderBy(r=>r.ms))
                            grid.Items.Add((entry.ms==best?"  "+L("GUL","YELLOW")+"  ":"            ")+TimeSpan.FromMilliseconds(entry.ms).ToString(@"hh\:mm\:ss\.fff")+"   "+entry.name);
                    }
                    if(grid.Items.Count==0)grid.Items.Add(L("Ingen delte tider.","No shared times."));
                    results.ShowDialog(f);
                }
            };
            f.Shown+=async(a,e)=>await act("list","");
            f.ShowDialog(this);
        }
        if(invite!=null)GroupRide(true,invite);
    }
}

