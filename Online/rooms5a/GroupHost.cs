using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Drawing;
using System.Diagnostics;
using System.Windows.Forms;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Collections.Generic;
using System.Web.Script.Serialization;

// This window owns exactly the process it started. No PID lookups, shared
// stop files, shell commands, router changes or background service installs.
sealed partial class GroupWindow {
    Button serverToggle,serverSetup;
    Label serverTitle,serverDetail;
    Panel serverPanel;
    Process ownedHost;
    bool switching,entering,shuttingDown;
    string phase="OFF";
    const int ServerSpace=54;
    static string ConfigDir {
        get {
            string home=Environment.GetEnvironmentVariable("DRIV_QA_HOME");
            if(String.IsNullOrWhiteSpace(home))
                home=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"DRIV-Unreal");
            return Path.GetFullPath(Path.Combine(home,"PrivatServer"));
        }
    }
    static string ConfigFile {get{return Path.Combine(ConfigDir,"tunnel.json");}}
    bool DefaultAddress {
        get {
            return (Environment.GetEnvironmentVariable("BROSTEIN_ROOM_HOST")??"127.0.0.1")=="127.0.0.1" &&
                (Environment.GetEnvironmentVariable("BROSTEIN_ROOM_PORT")??"45670")=="45670";
        }
    }
    void AddHostPanel(){
        foreach(Control c in Controls)if(c.Top>=100)c.Top+=ServerSpace;
        serverPanel=new Panel{Bounds=new Rectangle(28,77,570,67),BackColor=Color.FromArgb(34,36,33)};
        serverTitle=new Label{Bounds=new Rectangle(12,8,307,25),Font=new Font("Segoe UI Semibold",11),UseMnemonic=false};
        serverDetail=new Label{Bounds=new Rectangle(12,34,319,25),Font=new Font("Segoe UI",9.5f),ForeColor=fog,UseMnemonic=false,AutoEllipsis=true};
        serverToggle=ActionButton("",429,12,129);
        serverSetup=ActionButton(Tr("Oppsett","Setup"),333,12,89);
        serverSetup.Font=new Font("Segoe UI",10);
        serverPanel.Controls.AddRange(new Control[]{serverTitle,serverDetail,serverSetup,serverToggle});
        Controls.Add(serverPanel);
        serverToggle.Click+=async(s,e)=>await ToggleServer();
        serverSetup.Click+=async(s,e)=>await OpenSetup();
        FormClosed+=(s,e)=>{
            shuttingDown=true;
            var child=ownedHost;
            ownedHost=null;
            if(child!=null)EndOwnedServer(child);
        };
    }
    void DrawHost(){
        if(IsDisposed || shuttingDown)return;
        bool enabled=DefaultAddress && !old;
        bool mine=ownedHost!=null;
        serverToggle.Visible=enabled && (!active || mine);
        serverSetup.Visible=enabled && !active && !mine;
        serverTitle.ForeColor=phase=="PRIVATE"?lime:ForeColor;
        serverPanel.Enabled=true;
        serverSetup.Enabled=!switching && !entering && !active && !mine;
        serverToggle.Enabled=!switching && !entering && (!active || mine);
        serverToggle.Text=switching?Tr("Vent litt …","Please wait …"):mine?Tr("Stopp server","Stop server"):Tr("Start server","Start server");
        serverToggle.ForeColor=mine?Color.FromArgb(255,205,184):lime;
        serverToggle.BackColor=mine?Color.FromArgb(75,47,41):Color.FromArgb(50,67,42);
        legacy.Enabled=!mine && !switching && !entering;
        legacy.Visible=!mine && !active;
        findRides.Enabled=!switching && !entering;
        if(!active && !entering)create.Enabled=join.Enabled=!switching;
        if(!enabled){
            serverTitle.Text=old?Tr("Eldre rom","Legacy room"):Tr("Ekstern server","Remote server");
            serverDetail.Text=old?Tr("Bruk adressen fra verten.","Use the host’s address."):Tr("Du bruker en valgt serveradresse.","A server address has been configured.");
            return;
        }
        serverTitle.Text=Tr("Server av","Server off");
        serverDetail.Text=Tr("Start her hvis du vil være vert.","Start here to host a ride.");
        if(mine)serverTitle.Text=Tr("Server på · kun denne PC-en","Running · this PC only");
        switch(phase){
            case "STARTING":serverTitle.Text=Tr("Starter server …","Starting server …");serverDetail.Text=Tr("Sjekker lokal tilkobling.","Checking local connection.");break;
            case "STOPPING":serverTitle.Text=Tr("Stopper server …","Stopping server …");serverDetail.Text="";break;
            case "LOCAL":serverDetail.Text=Tr("Sjekker Tailscale …","Checking Tailscale …");break;
            case "MISSING":serverDetail.Text=Tr("Tailscale mangler. Stopp og velg Oppsett.","Tailscale missing. Stop and open Setup.");break;
            case "SETUP":serverDetail.Text=Tr("Stopp og velg Oppsett for privat nett.","Stop and select Setup for private access.");break;
            case "LINKING":serverDetail.Text=Tr("Kobler til privat nett …","Connecting to your private network …");break;
            case "PRIVATE":serverTitle.Text=Tr("Server på · privat nett","Running · private network");serverDetail.Text=Tr("Tailscale er tilkoblet.","Tailscale is connected.");break;
            case "OFFLINE":serverDetail.Text=Tr("Ingen privat forbindelse. Sjekk Tailscale.","Private link down. Check Tailscale.");break;
            case "BUSY":serverTitle.Text=Tr("Porten er i bruk","Port in use");serverDetail.Text=Tr("En annen server kan allerede være i gang.","Another server may already be running.");break;
            case "ERROR":serverTitle.Text=Tr("Serveren er stoppet","Server stopped");serverDetail.Text=Tr("Prøv igjen eller sjekk spillfilene.","Try again or check your game files.");break;
            case "SAVED":serverDetail.Text=Tr("Privat oppsett lagret. Start for å koble til.","Private setup saved. Start to connect.");break;
        }
        if(active && !mine){
            serverTitle.Text=phase=="ERROR"?Tr("Serveren stoppet","Server stopped"):Tr("Fellestur","Group ride");
            serverDetail.Text=phase=="ERROR"?Tr("Lukk vinduet og start serveren igjen.","Close the window and restart the server."):Tr("Du bruker en annen server.","Connected to another host.");
        }
        if(active && mine && bridge!=null){
            note.Text=phase=="PRIVATE"?
                Tr("Del romkoden privat. Minimer vinduet for å beholde serveren under turen. Serveren stopper når vinduet lukkes.",
                   "Share the code privately. Minimize this window to keep hosting. Closing it stops the server."):
                Tr("Bare spillere på denne PC-en kan koble til nå. Minimer vinduet for å beholde serveren. Lukker du det, stopper serveren.",
                   "Only this PC can connect right now. Minimize to keep hosting. Closing this window stops the server.");
            if(owner)SendInvitation(phase!="PRIVATE" || DateTimeOffset.UtcNow.ToUnixTimeMilliseconds()>=bridge.Expires);
        }
    }
    static ProcessStartInfo LocalTool(string exe,string args){
        var info=new ProcessStartInfo(exe,args){WorkingDirectory=Path.GetDirectoryName(exe),
            UseShellExecute=false,CreateNoWindow=true,RedirectStandardInput=true,RedirectStandardOutput=true,RedirectStandardError=true};
        foreach(var name in new[]{"NODE_OPTIONS","NODE_PATH","NODE_EXTRA_CA_CERTS","NODE_COMPILE_CACHE","NODE_V8_COVERAGE",
                "BROSTEIN_SOCIAL_PIPE","DRIV_ROOM_CODE","DRIV_READY_FILE","DRIV_BAD_GAME_FILE","BROSTEIN_ROOM_HOST","BROSTEIN_ROOM_PORT"})
            info.EnvironmentVariables.Remove(name);
        return info;
    }
    void HostMessage(Process child,string msg){
        if(ownedHost!=child || shuttingDown || phase=="STOPPING")return;
        switch(msg){
            case "LOCAL":case "SETUP":case "MISSING":case "LINKING":case "PRIVATE":case "OFFLINE":
                phase=msg;switching=false;DrawHost();break;
            case "BUSY":case "ERROR":phase=msg;break;
            case null:
                ownedHost=null;switching=false;
                if(phase!="BUSY")phase="ERROR";
                try{child.Dispose();}catch{}
                if(active){SendInvitation(true);copy.Enabled=false;clock.Stop();if(!started)launch.Enabled=false;}
                DrawHost();break;
        }
    }
    // Keep stdout separate from the launcher's invitation pipe. The child
    // also stops on EOF if the window process disappears without a close event.
    async Task ToggleServer(){
        if(switching || entering || old || !DefaultAddress || shuttingDown)return;
        if(active){
            if(ownedHost!=null && MessageBox.Show(this,Tr("Stoppe serveren og koble alle rytterne fra fellesturen?","Stop hosting and disconnect everyone?"),
              Tr("Stopp server","Stop server"),MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)==DialogResult.Yes)Close();
            return;
        }
        switching=true;
        var child=ownedHost;
        if(child!=null){
            phase="STOPPING";DrawHost();
            await Task.Run(()=>EndOwnedServer(child));
            if(shuttingDown)return;
            ownedHost=null;switching=false;phase="OFF";DrawHost();return;
        }
        phase="STARTING";DrawHost();
        try {
            string dir=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"private");
            string node=Path.Combine(dir,"node.exe"), main=Path.Combine(dir,"game-host.mjs");
            if(!File.Exists(node)||!File.Exists(main))throw new FileNotFoundException();
            child=new Process{StartInfo=LocalTool(node,"\""+main+"\" \""+ConfigFile+"\"")};
            child.OutputDataReceived+=(s,e)=>Post(()=>HostMessage(child,e.Data));
            child.ErrorDataReceived+=(s,e)=>{};
            if(!child.Start())throw new IOException();
            ownedHost=child;
            child.BeginOutputReadLine();child.BeginErrorReadLine();
            await Task.Delay(8500);
            if(ownedHost!=child || shuttingDown || phase!="STARTING")return;
            throw new TimeoutException();
        }catch{
            if(ownedHost==child)ownedHost=null;
            if(child!=null)EndOwnedServer(child);
            switching=false;phase="ERROR";DrawHost();
        }
    }
    static void EndOwnedServer(Process child){
        try{
            try{child.StandardInput.WriteLine("stop");child.StandardInput.Close();}catch{}
            if(!child.WaitForExit(2200) && !child.HasExited){child.Kill();child.WaitForExit(1000);}
        }catch(InvalidOperationException){}catch(System.ComponentModel.Win32Exception){}
        finally{child.Dispose();}
    }

    sealed class Machine {
        public string ID {get;set;}
        public string DNSName {get;set;}
        public string HostName {get;set;}
        public string OS {get;set;}
        public string[] TailscaleIPs {get;set;}
        public override string ToString(){return (HostName??"")+"  ·  "+OS+"  ·  "+TailscaleIPs[0];}
    }
    sealed class Network {
        public string BackendState {get;set;}
        public Machine Self {get;set;}
        public Dictionary<string,Machine> Peer {get;set;}
    }
    static Network ReadNetwork(string cli){
        using(var p=Process.Start(LocalTool(cli,"status --json"))){
            var text=p.StandardOutput.ReadToEndAsync();
            var errors=p.StandardError.ReadToEndAsync();
            p.StandardInput.Close();
            if(!p.WaitForExit(5500)){p.Kill();throw new TimeoutException();}
            if(p.ExitCode!=0 || !Task.WaitAll(new Task[]{text,errors},1000) || text.Result.Length>1048576)throw new IOException();
            return new JavaScriptSerializer().Deserialize<Network>(text.Result);
        }
    }
    void SaveGuest(string dns,Machine guest){
        var doc=new {host=dns,allow=guest.TailscaleIPs,accessChecked=true,peerId=guest.ID};
        Directory.CreateDirectory(ConfigDir);
        var tmp=Path.Combine(ConfigDir,Guid.NewGuid().ToString("N")+".tmp");
        try{
            File.WriteAllText(tmp,new JavaScriptSerializer().Serialize(doc),new UTF8Encoding(false));
            if(File.Exists(ConfigFile))File.Replace(tmp,ConfigFile,null);else File.Move(tmp,ConfigFile);
        }finally{if(File.Exists(tmp))File.Delete(tmp);}
    }
    async Task OpenSetup(){
        if(entering || ownedHost!=null || old || switching || active || !DefaultAddress)return;
        string cli=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),"Tailscale","tailscale.exe");
        bool installed=File.Exists(cli);
        Network network=null;
        if(installed){
            switching=true;DrawHost();
            try{network=await Task.Run(()=>ReadNetwork(cli));}catch{}
            if(shuttingDown || IsDisposed)return;
            switching=false;DrawHost();
        }
        string name=network!=null && network.Self!=null?(network.Self.DNSName??"").TrimEnd('.'):"";
        bool online=network!=null && network.BackendState=="Running";
        bool named=online && Regex.IsMatch(name,@"\Abrostein(?:-[a-z0-9]+)?\.[a-z0-9-]+\.ts\.net\z");
        var peers=network==null || network.Peer==null?new Machine[0]:network.Peer.Values.Where(x=>x!=null &&
            !String.IsNullOrEmpty(x.ID) && x.TailscaleIPs!=null && x.TailscaleIPs.Length>=1 && x.TailscaleIPs.Length<=2 &&
            !String.IsNullOrEmpty(x.HostName) && x.HostName.Length<=128).ToArray();
        using(var setup=new Form{Text=Tr("Brostein · Serveroppsett","Brostein · Server setup"),ClientSize=new Size(566,514),
            StartPosition=FormStartPosition.CenterParent,Font=Font,Icon=Icon,FormBorderStyle=FormBorderStyle.FixedDialog,
            MaximizeBox=false,MinimizeBox=false,ForeColor=ForeColor,BackColor=BackColor}){
            Func<string,int,int,Label> label=(t,y,h)=>{
                var v=new Label{Text=t,Bounds=new Rectangle(23,y,520,h),UseMnemonic=false,ForeColor=fog,Font=new Font("Segoe UI",10)};
                setup.Controls.Add(v);return v;
            };
            Func<string,int,int,int,Button> button=(t,x,y,w)=>{
                var b=new Button{Text=t,Bounds=new Rectangle(x,y,w,39),BackColor=field,FlatStyle=FlatStyle.Flat,Cursor=Cursors.Hand,Font=new Font("Segoe UI Semibold",10)};
                b.FlatAppearance.BorderSize=0;setup.Controls.Add(b);return b;
            };
            var title=label(Tr("Privat nett med Tailscale","Private network with Tailscale"),17,42);
            title.Font=new Font("Segoe UI Semibold",18);title.ForeColor=ForeColor;
            label(Tr("For å sykle fra hver deres PC eller Mac må begge logge inn i Tailscale med hver sin konto. Den lokale serveren virker også uten Tailscale.",
                "To ride from different computers, both riders sign in to Tailscale with separate accounts. Local hosting also works without Tailscale."),65,55);
            var guide=label(!installed?Tr("Tailscale mangler. Installer det, logg inn og åpne Oppsett igjen.","Install Tailscale, sign in and reopen Setup."):
                !online?Tr("Logg inn i Tailscale og åpne Oppsett igjen.","Sign in to Tailscale and reopen Setup."):
                !named?Tr("Gi PC-en navnet brostein i Tailscale og aktiver MagicDNS.","Name this PC brostein in Tailscale and enable MagicDNS."):
                peers.Length==0?Tr("Ingen gjester funnet. Sjekk tilgang og åpne Oppsett igjen.","No devices found. Check access and reopen Setup."):
                Tr("Velg gjesten etter at du har begrenset tilgangen.","Choose a guest after restricting access."),124,46);
            guide.ForeColor=lime;
            var open=button(!installed?Tr("Hent Tailscale","Get Tailscale"):Tr("Åpne Tailscale","Open Tailscale"),24,169,181);
            open.Click+=(s,e)=>{
                try{Process.Start(new ProcessStartInfo(installed?"https://login.tailscale.com/admin/machines":"https://tailscale.com/download/windows"){UseShellExecute=true});}
                catch{guide.Text=Tr("Gå til tailscale.com i nettleseren.","Visit tailscale.com in your browser.");}
            };
            var remove=button(Tr("Fjern lokalt oppsett","Clear local setup"),312,169,229);
            remove.Visible=File.Exists(ConfigFile);
            remove.Click+=(s,e)=>{
                if(MessageBox.Show(setup,Tr("Fjerne gjesten fra Brostein? Administrer også eventuell deling i Tailscale.","Remove this guest from Brostein? Manage device shares in Tailscale separately."),setup.Text,
                    MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
                try{File.Delete(ConfigFile);phase="OFF";setup.Close();}catch{guide.Text=Tr("Kunne ikke fjerne oppsettet.","Could not clear setup.");}
            };
            label(Tr("Bruk et nøytralt navn som brostein i Tailscale. Aktiver MagicDNS og HTTPS. Sertifikatnavnet føres i en offentlig logg. Begrens delingen til den valgte enheten på TCP 443 før du lagrer.",
                "Use a neutral Tailscale name such as brostein. Enable MagicDNS and HTTPS. The certificate name is logged publicly. Before saving, restrict sharing to the selected device on TCP 443."),225,77);
            var pick=new ComboBox{Bounds=new Rectangle(24,307,517,32),BackColor=field,ForeColor=ForeColor,DropDownStyle=ComboBoxStyle.DropDownList,Enabled=named && peers.Length>0};
            if(named)pick.Items.AddRange(peers);
            setup.Controls.Add(pick);
            var check=new CheckBox{Text=Tr("Jeg har begrenset tilgangen til kun spillporten.","I have restricted access to the game port."),Bounds=new Rectangle(24,347,518,32),Enabled=false};
            setup.Controls.Add(check);
            var endpoint=button(Tr("Kopier Mac-oppsett","Copy Mac settings"),24,390,194);
            endpoint.Visible=named;
            endpoint.Click+=(s,e)=>{
                try{Clipboard.SetText(new JavaScriptSerializer().Serialize(new{host=name,port=443}));endpoint.Text=Tr("Kopiert","Copied");}
                catch{guide.Text=Tr("Kunne ikke kopiere.","Could not copy.");}
            };
            var hint=label(Tr("Kun servernavn og port. Del privat med den som bygger Mac-appen.","Server name and port only. Share privately with the Mac builder."),386,52);
            hint.Visible=named;hint.Left=230;hint.Width=310;hint.Font=new Font("Segoe UI",9);
            var cancel=button(Tr("Lukk","Close"),24,454,150);
            cancel.DialogResult=DialogResult.Cancel;setup.CancelButton=cancel;
            var save=button(Tr("Lagre gjest","Save guest"),342,454,199);
            save.ForeColor=lime;save.Enabled=false;
            pick.Visible=pick.Enabled;
            check.Visible=false;save.Visible=false;
            pick.SelectedIndexChanged+=(s,e)=>{check.Checked=false;check.Enabled=check.Visible=pick.SelectedItem!=null;};
            check.CheckedChanged+=(s,e)=>save.Enabled=save.Visible=check.Checked && pick.SelectedItem!=null;
            save.Click+=(s,e)=>{
                if(!check.Checked || !named || pick.SelectedItem==null)return;
                try{ SaveGuest(name,(Machine)pick.SelectedItem);phase="SAVED";setup.Close(); }
                catch{guide.Text=Tr("Kunne ikke lagre gjesten.","Could not save the guest.");}
            };
            setup.ShowDialog(this);DrawHost();
        }
    }
}

sealed partial class GroupWindow {
    Button findRides;
    readonly CheckBox visibleRider=new CheckBox();
    readonly CheckBox shareMetrics=new CheckBox();
    sealed class RiderRow {
        internal GroupWire.Listing ride;
        internal string name,metrics;
        public override string ToString(){return name+"  ·  "+ride.course.title+(metrics==""?"":"  ·  "+metrics);}
    }
    async void BrowseRides(){
        if(active || switching || old || entering || shuttingDown)return;
        GroupWire.Listing choice=null;
        string server=Environment.GetEnvironmentVariable("BROSTEIN_ROOM_HOST")??"127.0.0.1";
        int port;
        if(!int.TryParse(Environment.GetEnvironmentVariable("BROSTEIN_ROOM_PORT")??"45670",out port))return;
        using(var screen=new Form{Text=Tr("Brostein · Ryttere på nett","Brostein · Online riders"),ClientSize=new Size(606,510),
              Font=Font,Icon=Icon,BackColor=BackColor,ForeColor=ForeColor,MaximizeBox=false,MinimizeBox=false,
              FormBorderStyle=FormBorderStyle.FixedDialog,StartPosition=FormStartPosition.CenterParent})
        using(var poll=new Timer{Interval=10000})
        using(var bold=new Font("Segoe UI Semibold",12))
        using(var small=new Font("Segoe UI",10)){
            var header=new Label{Text=Tr("Ryttere på nett","Online riders"),Bounds=new Rectangle(21,14,363,42),Font=new Font("Segoe UI Semibold",19)};
            var context=new Label{Text=DefaultAddress && ownedHost!=null && phase!="PRIVATE"?
                Tr("Kun denne PC-en. Privat nett er ikke tilkoblet.","Local PC only. Private network is disconnected."):
                Tr("Synlige fellesturer på samme server. Velg en tur for å bli med.","Visible rides on this server. Select a ride to join."),Bounds=new Rectangle(23,61,558,31),ForeColor=fog,Font=small};
            var rides=new ListBox{Name="rides",Bounds=new Rectangle(24,99,558,296),IntegralHeight=false,ItemHeight=73,
                DrawMode=DrawMode.OwnerDrawFixed,BorderStyle=BorderStyle.None,ForeColor=ForeColor,BackColor=Color.FromArgb(32,33,32),AccessibleName=header.Text};
            var message=new Label{Name="result",Text=Tr("Henter turer …","Loading rides …"),Bounds=new Rectangle(37,124,532,220),
                ForeColor=fog,TextAlign=ContentAlignment.MiddleCenter,BackColor=rides.BackColor};
            var detail=new Label{Bounds=new Rectangle(23,401,560,40),Font=small,ForeColor=fog,UseMnemonic=false};
            var pick=new Button{Name="pick",Text=Tr("Bli med","Join ride"),Bounds=new Rectangle(374,449,208,42),
                FlatStyle=FlatStyle.Flat,ForeColor=BackColor,BackColor=lime,Font=bold,Cursor=Cursors.Hand,Enabled=false};
            var reload=new Button{Name="reload",Text=Tr("Oppdater","Refresh"),Bounds=new Rectangle(452,18,130,36),FlatStyle=FlatStyle.Flat,
                BackColor=field,Cursor=Cursors.Hand,Font=small};
            var back=new Button{Text=Tr("Tilbake","Back"),Bounds=new Rectangle(24,449,135,42),BackColor=field,FlatStyle=FlatStyle.Flat,
                DialogResult=DialogResult.Cancel,Cursor=Cursors.Hand};
            foreach(var b in new[]{pick,reload,back})b.FlatAppearance.BorderSize=0;
            screen.Controls.AddRange(new Control[]{header,context,message,rides,detail,pick,reload,back});
            message.BringToFront();
            screen.AcceptButton=pick;screen.CancelButton=back;
            rides.DrawItem+=(s,e)=>{
                if(e.Index<0 || e.Index>=rides.Items.Count)return;
                var row=(RiderRow)rides.Items[e.Index];
                var b=e.Bounds;
                bool sel=(e.State&DrawItemState.Selected)!=0;
                using(var brush=new SolidBrush(sel?Color.FromArgb(47,65,40):e.Index%2==0?rides.BackColor:Color.FromArgb(39,40,39)))
                    e.Graphics.FillRectangle(brush,b);
                if(sel)using(var strip=new SolidBrush(lime))e.Graphics.FillRectangle(strip,b.Left,b.Top,4,b.Height);
                var flags=TextFormatFlags.NoPrefix|TextFormatFlags.SingleLine|TextFormatFlags.EndEllipsis|TextFormatFlags.VerticalCenter;
                string phaseLabel=row.ride.started?Tr("På tur","Riding"):Tr("Venter","Waiting");
                TextRenderer.DrawText(e.Graphics,row.name,bold,new Rectangle(b.X+11,b.Y+9,b.Width-281,25),ForeColor,flags);
                TextRenderer.DrawText(e.Graphics,row.metrics,small,new Rectangle(b.Right-268,b.Y+10,254,24),lime,flags|TextFormatFlags.Right);
                TextRenderer.DrawText(e.Graphics,row.ride.course.title,small,new Rectangle(b.X+12,b.Y+37,b.Width-221,24),fog,flags);
                TextRenderer.DrawText(e.Graphics,phaseLabel+"   ·   "+row.ride.online+Tr(" i rommet"," in room"),small,
                    new Rectangle(b.Right-206,b.Y+37,192,24),row.ride.started?lime:Color.FromArgb(238,204,144),flags|TextFormatFlags.Right);
            };
            Action updateSelection=()=>{
                var row=rides.SelectedItem as RiderRow;
                pick.Enabled=row!=null;
                detail.Text=row==null?Tr("Bare delte data vises. Km angir posisjon på ruten. Oppdateres hvert 10. sekund.",
                   "Only shared data is shown. Km is position on the route. Updates every 10 seconds."):
                   Tr("Bli med på ","Join ")+row.ride.course.title+Tr(" med "," with ")+row.name;
            };
            rides.SelectedIndexChanged+=(s,e)=>updateSelection();
            bool loading=false,leaving=false;
            Func<Task> refresh=async()=>{
                if(loading || leaving || screen.IsDisposed)return;
                loading=true;reload.Enabled=false;
                GroupWire.Listing[] rows=null;
                string empty=Tr("Ingen synlige turer akkurat nå.\r\nKryss av for «Vis meg på nett» når du oppretter en tur,\r\neller bruk en privat romkode.",
                   "No visible rides right now.\r\nSelect Show me online when hosting a ride,\r\nor use a private code.");
                try{rows=await Task.Run(()=>GroupWire.Browse(server,port));}
                catch(InvalidDataException ex){empty=ex.Message=="limited"?Tr("Vent litt før du oppdaterer.","Please wait before refreshing."):
                    Tr("Serveren støtter ikke rytterlisten ennå.","This server does not support the rider list yet.");}
                catch{empty=DefaultAddress && ownedHost==null?
                    Tr("Ingen server er tilkoblet.\r\nVelg Tilbake og Start server for å være vert.","No server is connected.\r\nGo back and start the server to host a ride."):
                    Tr("Får ikke kontakt med serveren. Sjekk nettet og prøv igjen.","Server unavailable. Check the connection and try again.");}
                if(leaving || screen.IsDisposed || shuttingDown)return;
                var oldRow=rides.SelectedItem as RiderRow;
                int top=rides.TopIndex;
                rides.BeginUpdate();
                try{
                    rides.Items.Clear();
                    if(rows!=null)foreach(var room in rows){
                        for(int i=0;i<room.names.Length;i++){
                            var stats=room.stats==null?null:room.stats.FirstOrDefault(x=>x.index==i);
                            var riderRow=new RiderRow{ride=room,name=room.names[i],metrics=stats==null?"":stats.ToString()};
                            int ix=rides.Items.Add(riderRow);
                            if(oldRow!=null && room.handle==oldRow.ride.handle && riderRow.name==oldRow.name)
                                rides.SelectedIndex=ix;
                        }
                    }
                    if(top>=0 && top<rides.Items.Count)rides.TopIndex=top;
                }finally{rides.EndUpdate();}
                rides.Visible=rides.Items.Count>0;message.Visible=!rides.Visible;message.Text=empty;
                updateSelection();
                reload.Enabled=true;loading=false;
            };
            poll.Tick+=async(s,e)=>await refresh();
            reload.Click+=async(s,e)=>await refresh();
            screen.Shown+=async(s,e)=>{poll.Start();await refresh();};
            screen.FormClosing+=(s,e)=>{leaving=true;poll.Stop();};
            pick.Click+=(s,e)=>{
                var selected=rides.SelectedItem as RiderRow;
                if(selected!=null){choice=selected.ride;screen.Close();}
            };
            rides.MouseDoubleClick+=(s,e)=>{
                if(e.Button==MouseButtons.Left && pick.Enabled && rides.IndexFromPoint(e.Location)==rides.SelectedIndex)pick.PerformClick();
            };
            screen.ShowDialog(this);
        }
        if(choice!=null && !shuttingDown && !IsDisposed)await EnterRoom(false,choice);
    }
}
