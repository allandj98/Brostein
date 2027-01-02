using System;
using System.Drawing;
using System.Diagnostics;
using System.IO;
using System.Text;
using System.Linq;
using System.Threading.Tasks;
using System.Windows.Forms;
using System.Text.RegularExpressions;
using System.Globalization;
using System.Reflection;
using System.Runtime.InteropServices;
[assembly: AssemblyProduct("Brostein")]
[assembly: AssemblyVersion("0.5.2.0")]
[assembly: AssemblyTitle("Brostein Group Ride")]

sealed partial class GroupWindow : Form {
    readonly string output;
    // Never send an invitation to a console or redirected log file. Both
    // standard handles must be private pipes created by the opted-in launcher.
    [DllImport("kernel32.dll")] static extern IntPtr GetStdHandle(int id);
    [DllImport("kernel32.dll")] static extern uint GetFileType(IntPtr handle);
    bool pipe,shared;
    string ReceiveInvitation(){
        try{
            var input=Console.In;
            var value=new StringBuilder();
            while(value.Length<=8){
                int ch=input.Read();
                if(ch<0 || ch=='\n' || ch=='\r')break;
                value.Append((char)ch);
            }
            var incoming=value.ToString();
            return Regex.IsMatch(incoming,@"\A[A-HJ-NP-Z2-9]{8}\z")?incoming:"";
        }catch(IOException){return "";}
        catch(DecoderFallbackException){return "";}
    }
    void SendInvitation(bool clear){
        if(!pipe || (clear ? !shared : shared))return;
        try{
            Console.Out.WriteLine(clear?"clear":"share|"+Selected.id+"|"+bridge.Code);
            Console.Out.Flush();
            shared=!clear;
        }catch(IOException){pipe=false;}
    }
    async void ReadLauncher(){
        if(output==null || Environment.GetEnvironmentVariable("BROSTEIN_SOCIAL_PIPE")!="1" ||
           GetFileType(GetStdHandle(-10))!=3 || GetFileType(GetStdHandle(-11))!=3)return;
        try{
            var utf=new UTF8Encoding(false,true);
            Console.SetIn(new StreamReader(Console.OpenStandardInput(),utf,false,128,true));
            Console.SetOut(new StreamWriter(Console.OpenStandardOutput(),utf,128,true){NewLine="\n"});
            pipe=true;
            string incoming=await Task.Run(()=>ReceiveInvitation());
            if(IsDisposed || active || old || incoming=="" || code.Text.Length!=0 || !join.Enabled)return;
            code.Text=incoming;
            join.Focus();
        }catch(IOException){pipe=false;}
    }
    readonly bool english=Environment.GetEnvironmentVariable("BROSTEIN_GROUP_EN")=="1";
    readonly Color lime=Color.FromArgb(188,245,119),fog=Color.FromArgb(184,183,178),field=Color.FromArgb(44,44,44);
    readonly ComboBox route=new ComboBox();
    readonly TextBox host,code,port,rider,country,kg,pins,roster;
    readonly Button create,join,legacy,copy,close,launch;
    readonly Label status,routeLabel,caption,hostLabel,portLabel,key,expiry,note;
    readonly CheckBox hold=new CheckBox();
    readonly Timer clock=new Timer{Interval=1000};
    GroupWire bridge;
    Process game;
    bool active,started,owner,old;
    string last;
    string Tr(string no,string en){return english?en:no;}
    Label Caption(string text,int x,int y,int w,int h,int size,Color c){
        var label=new Label{Text=text,Bounds=new Rectangle(x,y,w,h),ForeColor=c,Font=new Font("Segoe UI",size),UseMnemonic=false};
        Controls.Add(label);return label;
    }
    TextBox Input(int x,int y,int w,int len){
        var box=new TextBox{Bounds=new Rectangle(x,y,w,31),MaxLength=len,BackColor=field,ForeColor=ForeColor,BorderStyle=BorderStyle.FixedSingle};
        Controls.Add(box);return box;
    }
    Button ActionButton(string text,int x,int y,int width,bool main=false){
        var b=new Button{Text=text,Bounds=new Rectangle(x,y,width,43),BackColor=main?lime:field,Cursor=Cursors.Hand,
            ForeColor=main?BackColor:ForeColor,FlatStyle=FlatStyle.Flat,Font=new Font("Segoe UI Semibold",11)};
        b.FlatAppearance.BorderSize=0;Controls.Add(b);return b;
    }
    public GroupWindow(string path){
        output=path;
        Font=new Font("Segoe UI",11);
        Text=Tr("Brostein · Fellestur","Brostein · Group ride");
        Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        ClientSize=new Size(626,617+ServerSpace);StartPosition=FormStartPosition.CenterScreen;
        FormBorderStyle=FormBorderStyle.FixedDialog;MaximizeBox=false;
        BackColor=Color.FromArgb(23,23,23);ForeColor=Color.FromArgb(241,240,236);

        Caption("BROSTEIN    /    0.5.2",26,9,300,25,11,lime);
        Caption(Tr("Privat fellestur","Private group ride"),24,31,378,44,22,ForeColor);
        legacy=ActionButton("",414,552,183);
        findRides=ActionButton(Tr("Ryttere på nett","Online riders"),404,18,193);
        findRides.ForeColor=lime;
        findRides.Click+=(s,e)=>BrowseRides();
        Caption(Tr("Visningsnavn · selvvalgt","Display name · unverified"),27,102,288,23,10,fog);
        Caption(Tr("Land (NO)","Country (NO)"),332,102,125,23,10,fog);
        Caption(Tr("Vekt (kg)","Weight (kg)"),469,102,127,23,10,fog);
        rider=Input(29,127,292,18);country=Input(334,127,123,2);kg=Input(471,127,126,6);
        rider.Text=Tr("Rytter ","Rider ")+Guid.NewGuid().ToString("N").Substring(0,4).ToUpperInvariant();
        Caption(Tr("Marker navn lokalt · skill med komma · navn er ikke bekreftede venner",
                   "Highlight names locally · comma separated · names are not verified friends"),27,167,570,23,10,fog);
        pins=Input(29,192,568,500);
        note=Caption(Tr("Rommet ser navn, status, rute, fart, posisjon, watt og kadens. Land er valgfritt. Tom vekt skjuler W/kg. Watt og W/kg sammen kan avsløre vekt.",
                   "The room sees name, status, route, speed, position, power and cadence. Country is optional. Blank weight hides W/kg. Watts and W/kg can reveal weight."),
                27,231,570,48,10,fog);

        routeLabel=Caption("",27,285,322,22,10,fog);
        route.DropDownStyle=ComboBoxStyle.DropDownList;route.BackColor=field;route.ForeColor=ForeColor;
        route.DrawMode=DrawMode.OwnerDrawFixed;
        route.ItemHeight=25;route.DropDownWidth=475;
        route.DrawItem+=(s,e)=>{
            bool highlighted=(e.State&DrawItemState.Selected)!=0 && route.DroppedDown;
            using(var brush=new SolidBrush(highlighted?lime:field))e.Graphics.FillRectangle(brush,e.Bounds);
            var item=e.Index<0?route.SelectedItem:route.Items[e.Index];
            if(item!=null)TextRenderer.DrawText(e.Graphics,item.ToString(),route.Font,e.Bounds,highlighted?BackColor:ForeColor,
                TextFormatFlags.VerticalCenter|TextFormatFlags.EndEllipsis|TextFormatFlags.SingleLine|TextFormatFlags.NoPrefix);
        };
        route.Bounds=new Rectangle(29,310,322,34);route.MaxDropDownItems=12;route.IntegralHeight=false;route.DropDownHeight=300;
        var all=GroupWire.Courses();
        var preferred=Environment.GetEnvironmentVariable("BROSTEIN_GROUP_ROUTE");
        route.Items.AddRange(all);route.SelectedItem=all.FirstOrDefault(x=>x.id==preferred)??all.First(x=>x.id=="tryvann");Controls.Add(route);
        create=ActionButton(Tr("Opprett fellestur","Create group ride"),365,302,232,true);
        hostLabel=Caption(Tr("Vert","Server"),27,352,200,22,10,fog);
        portLabel=Caption("Port",263,352,90,22,10,fog);
        host=Input(29,377,223,253);port=Input(265,377,86,5);port.Text="45670";
        caption=Caption("",27,352,325,22,10,fog);
        code=Input(29,377,322,32);code.CharacterCasing=CharacterCasing.Upper;
        join=ActionButton("",365,369,232,true);
        hold.Text=Tr("Hold sammen mens vi tråkker · assistert tur uten rekorder",
                     "Keep together while pedalling · assisted ride without records");
        hold.Bounds=new Rectangle(29,417,567,27);hold.CheckedChanged+=(s,e)=>{if(bridge!=null)bridge.Hold=hold.Checked;};
        Controls.Add(hold);
        visibleRider.Text=Tr("Vis meg på nett · alle på serveren kan bli med når jeg er vert",
                             "Show me online · anyone on this server can join rides I host");
        visibleRider.Bounds=new Rectangle(29,444,568,27);
        Controls.Add(visibleRider);
        shareMetrics.Text=Tr("Del også posisjon på ruten, watt og eventuell W/kg i listen",
                             "Also show route position, watts and available W/kg in the list");
        shareMetrics.Bounds=new Rectangle(29,471,568,27);
        shareMetrics.Visible=shareMetrics.Enabled=false;
        visibleRider.CheckedChanged+=(s,e)=>{
            shareMetrics.Visible=shareMetrics.Enabled=visibleRider.Checked;
            if(!visibleRider.Checked)shareMetrics.Checked=false;
        };
        Controls.Add(shareMetrics);
        status=Caption("",27,473,570,79,11,ForeColor);

        key=Caption("",26,280,323,46,22,lime);
        expiry=Caption("",27,326,570,23,10,fog);
        copy=ActionButton(Tr("Kopier kode","Copy code"),365,281,232);
        close=ActionButton(Tr("Lukk rommet","Close room"),29,552,186);
        launch=ActionButton(Tr("Til spillet","Continue to game"),227,552,370,true);
        roster=Input(29,353,568,4096);roster.ReadOnly=true;
        roster.Multiline=true;roster.Height=59;roster.ScrollBars=ScrollBars.Vertical;
        roster.BorderStyle=BorderStyle.None;roster.Font=new Font("Segoe UI",10);
        AddHostPanel();
        if(Screen.FromControl(this).WorkingArea.Height<Height){
            AutoScroll=true;AutoScrollMinSize=ClientSize;Height=Screen.FromControl(this).WorkingArea.Height-8;
        }
        SetMode(false);
        Shown+=(s,e)=>{
            var action=Environment.GetEnvironmentVariable("BROSTEIN_GROUP_ACTION");
            if(action=="join")code.Focus();
            ReadLauncher();
            if(action=="browse")BrowseRides();
        };
        legacy.Click+=(s,e)=>SetMode(!old);
        code.TextChanged+=(s,e)=>{if(!active)AcceptButton=old || code.Text.Length>0?join:create;};
        copy.Click+=(s,e)=>{
            try{
                if(old)Clipboard.SetText("brostein://"+host.Text.Trim()+":"+port.Text.Trim()+"/"+Selected.id+"#"+bridge.Code);
                else Clipboard.SetText(bridge.Code);
                copy.Text=Tr("Kopiert","Copied");
            }catch{status.Text=Tr("Kunne ikke kopiere koden.","Unable to copy code.");}
        };
        create.Click+=async(s,e)=>await EnterRoom(true);
        join.Click+=async(s,e)=>await EnterRoom(false);
        launch.Click+=(s,e)=>Play();
        close.Click+=async(s,e)=>{
            close.Enabled=false;
            try{
                var current=bridge;
                if(await Task.Run(()=>current.CloseRoom())){Close();return;}
            }catch{}
            if(IsDisposed)return;
            status.Text=Tr("Kunne ikke lukke rommet. Kontroller nettet og prøv igjen.","Unable to close the room. Check your connection and retry.");
            close.Enabled=true;
        };
        clock.Tick+=(s,e)=>ShowExpiry();
        FormClosed+=(s,e)=>{SendInvitation(true);clock.Dispose();if(bridge!=null)bridge.Dispose();if(game!=null)game.Dispose();};
    }
    void SetMode(bool previous){
        old=previous;
        legacy.Text=old?Tr("Bruk kort kode","Use short code"):Tr("Eldre rom","Legacy room");
        routeLabel.Text=old?Tr("Rute i det eldre rommet","Legacy room route"):Tr("Velg rute når du er vert","Choose the route when hosting");
        host.Visible=port.Visible=hostLabel.Visible=portLabel.Visible=old;
        code.Clear();code.MaxLength=old?32:16;code.UseSystemPasswordChar=old;
        create.Visible=hold.Visible=!old;
        caption.Text=old?Tr("Romkode","Room code"):Tr("Har du en kode? Vi finner riktig rute.","Have a code? We’ll find the route.");
        caption.Top=ServerSpace+(old?420:352);
        code.Top=ServerSpace+(old?445:377);join.Top=ServerSpace+(old?437:369);
        join.Text=old?Tr("Bli med på turen","Join ride"):Tr("Bli med med kode","Join with code");
        key.Visible=expiry.Visible=copy.Visible=close.Visible=launch.Visible=roster.Visible=false;
        status.Top=ServerSpace+(old?493:502);
        status.Height=50;
        visibleRider.Visible=findRides.Visible=!old;
        shareMetrics.Visible=!old && visibleRider.Checked;
        if(old)visibleRider.Checked=false;
        if(old){
            create.Visible=true;
            create.Text=Tr("Lim inn invitasjon","Paste invitation");
            status.Text=Tr("Bruk bare en kjent vert. Dette er eldre rom med adresse og port.","Only use a trusted server. Legacy rooms use a host and port.");
        }else{
            create.Text=Tr("Opprett fellestur","Create group ride");
            status.Text=Tr("Du kan bli med uten å vise navnet ditt i listen. Som vert kan du invitere med kode i 30 minutter.",
                 "You can join without listing your name. Hosts can invite riders by code for 30 minutes.");
        }
        AcceptButton=old?join:create;
        DrawHost();
    }
    void PasteLegacy(){
        try{
            var m=Regex.Match(Clipboard.GetText().Trim(),@"\Abrostein://([a-zA-Z0-9.-]{1,253}):(\d{4,5})/([a-z0-9-]+)#([A-Z0-9]{8,32})\z");
            if(!m.Success)throw new FormatException();
            route.SelectedItem=route.Items.Cast<GroupWire.Course>().Single(x=>x.id==m.Groups[3].Value);
            host.Text=m.Groups[1].Value;port.Text=m.Groups[2].Value;code.Text=m.Groups[4].Value;
            status.Text=Tr("Kontroller verten før du kobler til.","Check the server before connecting.");rider.Focus();
        }catch{status.Text=Tr("Ugyldig invitasjon.","Invalid invitation.");}
    }
    async Task EnterRoom(bool make,GroupWire.Listing picked=null){
        if(entering || switching || active)return;
        if(old && make){PasteLegacy();return;}
        var invite=make?"":code.Text.Trim().Replace(" ","").Replace("-","").ToUpperInvariant();
        if(picked!=null)invite="";
        if(!make && picked==null && !Regex.IsMatch(invite,old?@"\A[A-Z0-9]{8,32}\z":@"\A[A-HJ-NP-Z2-9]{8}\z")){
            status.Text=Tr("Kontroller romkoden.","Check your room code.");code.Focus();return;
        }
        if(!GroupWire.ValidName(rider.Text.Trim())){
            status.Text=Tr("Bruk et navn på 1–18 bokstaver eller tall.","Use a name with 1–18 letters or digits.");rider.Focus();return;
        }
        entering=true;
        foreach(Control c in Controls)if(!(c is Label))c.Enabled=false;
        status.Text=Tr("Kontrollerer rom og kartversjon …","Checking room and map version …");
        try{
            string cc=country.Text.Trim().ToUpperInvariant();
            string mass=kg.Text.Trim().Replace(',','.');
            var server=old?host.Text.Trim():(Environment.GetEnvironmentVariable("BROSTEIN_ROOM_HOST")??"127.0.0.1");
            var number=old?port.Text.Trim():(Environment.GetEnvironmentVariable("BROSTEIN_ROOM_PORT")??"45670");
            bridge=new GroupWire(server,int.Parse(number,CultureInfo.InvariantCulture),invite,
                rider.Text.Trim(),Selected,cc==""?"-":cc,mass==""?0:double.Parse(mass,NumberStyles.AllowDecimalPoint,CultureInfo.InvariantCulture),
                pins.Text.Split(new[]{','},StringSplitOptions.RemoveEmptyEntries).Select(x=>x.Trim()),Report,!old);
            var current=bridge;
            current.VisibleRider=!old && visibleRider.Checked;
            current.ShareMetrics=current.VisibleRider && shareMetrics.Checked;
            if(old)await Task.Run(()=>current.Probe());
            else await Task.Run(()=>current.Prepare(picked));
            if(IsDisposed)return;
            entering=false;active=true;owner=make;
            route.SelectedItem=route.Items.Cast<GroupWire.Course>().Single(x=>x.id==bridge.Route.id);
            shareMetrics.Visible=visibleRider.Visible=findRides.Visible=false;
            legacy.Visible=routeLabel.Visible=route.Visible=caption.Visible=hostLabel.Visible=portLabel.Visible=false;
            host.Visible=port.Visible=code.Visible=join.Visible=create.Visible=false;
            status.Top=ServerSpace+470;
            rider.Enabled=country.Enabled=kg.Enabled=pins.Enabled=true;
            rider.ReadOnly=country.ReadOnly=kg.ReadOnly=pins.ReadOnly=true;
            launch.Visible=launch.Enabled=copy.Visible=copy.Enabled=roster.Visible=roster.Enabled=true;
            close.Visible=close.Enabled=owner;
            hold.Visible=hold.Enabled=!old;
            key.Visible=expiry.Visible=true;
            key.Text=old?Selected.title:bridge.Code;
            ShowExpiry();clock.Start();
            note.Text=Tr("Del bare koden med dem du vil sykle med. Minimer dette vinduet underveis. Åpne det igjen for å endre «Hold sammen».",
                         "Share your code only with riders you trust. Minimize this window during the ride. Reopen it to change Keep together.");
            if(old)copy.Text=Tr("Kopier invitasjon","Copy invitation");
            status.Text=Tr("Velg utstyr i spillet for å bli klar.","Select equipment in game to get ready.");
            AcceptButton=launch;
            bridge.Hold=!old && hold.Checked;
            bridge.Roster=Roster;
            bridge.Start();
            DrawHost();
            if(make){
                if(ownedHost==null)SendInvitation(false);
                else close.Text=Tr("Lukk og stopp","Close and stop");
            }else Play();
        }catch(Exception ex){
            if(bridge!=null)bridge.Dispose();bridge=null;
            if(IsDisposed)return;
            entering=false;active=false;
            foreach(Control c in Controls)c.Enabled=true;
            shareMetrics.Enabled=visibleRider.Checked;
            DrawHost();
            if(ex.Message=="limited")status.Text=Tr("For mange forsøk. Vent et minutt.","Too many attempts. Wait a minute.");
            else if(ex.Message=="expired")status.Text=Tr("Koden har utløpt. Be verten om en ny tur.","Code expired. Ask the host for a new ride.");
            else if(ex.Message=="version")status.Text=Tr("Kartversjonen passer ikke. Oppdater Brostein.","Map version mismatch. Update Brostein.");
            else if(ex.Message=="invalid" && picked!=null)status.Text=Tr("Turen er lukket eller navnet er opptatt. Oppdater listen eller velg et annet navn.","Ride closed or name taken. Refresh the list or try a different name.");
            else if(ex.Message=="invalid")status.Text=Tr("Kontroller koden. Rommet kan ha blitt lukket.","Check the code. The room may have closed.");
            else if(ex is FormatException || ex is InvalidDataException)status.Text=Tr("Kontroller navn, land, vekt og kode.","Check name, country, weight and code.");
            else if(!old && DefaultAddress && ownedHost==null)status.Text=Tr("Velg «Start server» hvis du er vert. Skal du bli med, sjekk at du bruker riktig server.","Choose Start server to host. If joining, check that you are using the right server.");
            else status.Text=Tr("Romtjenesten er utilgjengelig. Prøv igjen eller gå tilbake og sykle alene.",
                                "Room service unavailable. Retry or go back and ride solo.");
        }
    }
    void ShowExpiry(){
        if(old){expiry.Text=Tr("Eldre rom","Legacy room");return;}
        bool ended=DateTimeOffset.UtcNow.ToUnixTimeMilliseconds()>=bridge.Expires;
        expiry.Text=Selected.title+"   ·   "+(ended?Tr("Koden er utløpt","Code expired"):
            Tr("Gyldig til ","Valid until ")+DateTimeOffset.FromUnixTimeMilliseconds(bridge.Expires).LocalDateTime.ToString("HH:mm"));
        copy.Enabled=!ended;
        if(ended)SendInvitation(true);
    }
    void Play(){
        if(!started){
            try{
                if(output!=null){
                    var temp=output+"."+Guid.NewGuid().ToString("N")+".tmp";
                    try{
                        File.WriteAllText(temp,Selected.id+"\n"+bridge.Port+"\n",new UTF8Encoding(false));
                        File.Move(temp,output);
                    }finally{if(File.Exists(temp))File.Delete(temp);}
                }else{
                    var root=new DirectoryInfo(AppDomain.CurrentDomain.BaseDirectory);
                    while(root!=null && !File.Exists(Path.Combine(root.FullName,"DRIV-Unreal.exe")))root=root.Parent;
                    if(root==null)throw new FileNotFoundException();
                    var start=new ProcessStartInfo(Path.Combine(root.FullName,"DRIV-Unreal.exe")){
                        UseShellExecute=false,WorkingDirectory=root.FullName};
                    start.EnvironmentVariables["DRIV_5A_ROUTE"]=Selected.id;
                    start.EnvironmentVariables["DRIV_5A_UDP"]=bridge.Port.ToString(CultureInfo.InvariantCulture);
                    start.EnvironmentVariables.Remove("DRIV_ROOM_CODE");
                    game=Process.Start(start);
                    game.Exited+=(s,a)=>Post(()=>Close());game.EnableRaisingEvents=true;
                }
                started=true;
            }catch{
                status.Text=Tr("Kunne ikke starte spillet. Åpne Brostein på nytt.","Could not start the game. Reopen Brostein.");
                return;
            }
        }
        launch.Text=Tr("Minimer · behold tilkoblingen","Minimize · stay connected");
        WindowState=FormWindowState.Minimized;
    }
    GroupWire.Course Selected {get{return (GroupWire.Course)route.SelectedItem;}}
    void Post(Action action){
        try{if(!IsDisposed && IsHandleCreated)BeginInvoke(action);}catch(InvalidOperationException){}
    }
    void Roster(string[] ready,string[] waiting,int delay){
        string names=Tr("Klar    ","Ready    ")+(ready.Length==0?"–":string.Join(", ",ready))+"\r\n"+
            Tr("Venter på utstyr    ","Waiting for equipment    ")+(waiting.Length==0?"–":string.Join(", ",waiting));
        string line=waiting.Length>0?Tr("Velg utstyr og start ruten i spillet.","Select equipment and start the route in game."):
            delay==999000?Tr("Venter på verten og minst én medrytter.","Waiting for the host and at least one other rider."):
            delay>0?Tr("Start om ","Starting in ")+((delay+999)/1000)+" s":
            Tr("Turen er i gang.","Ride in progress.");
        if(last==names+line)return;
        last=names+line;Post(()=>{if(roster.Text!=names)roster.Text=names;status.Text=line;});
    }
    void Report(int online,string friends){
        if(!old && online>=0)return;
        var line=online<0?Tr("Frakoblet · prøver igjen …","Offline · reconnecting …"):
            online==0?Tr("Venter på spillet …","Waiting for game …"):online+Tr(" på nett"," online")+
            (friends==""?"":Tr(" · Markert  "," · Highlighted  ")+friends);
        if(line!=last){last=line;Post(()=>{status.Text=line;if(online<=0)roster.Clear();});}
    }
    [STAThread] static int Main(string[] args){
        string output=null;
        if(args.Length!=0){
            if(args.Length!=2 || args[0]!="--select")return 2;
            output=Path.GetFullPath(args[1]);
            string home=Environment.GetEnvironmentVariable("DRIV_QA_HOME");
            if(String.IsNullOrEmpty(home))home=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"DRIV-Unreal");
            if(!String.Equals(Path.GetDirectoryName(output),Path.GetFullPath(Path.Combine(home,"Launcher")),StringComparison.OrdinalIgnoreCase) ||
                !Regex.IsMatch(Path.GetFileName(output),@"\Agroup-[0-9a-f]{32}\.txt\z") || File.Exists(output))return 2;
        }
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new GroupWindow(output));
        return 0;
    }
}
