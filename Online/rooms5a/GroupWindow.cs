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
[assembly: AssemblyProduct("Brostein")]
[assembly: AssemblyVersion("0.5.0.0")]
[assembly: AssemblyTitle("Brostein Group Ride")]

sealed class GroupWindow : Form {
    readonly string output;
    readonly bool english=Environment.GetEnvironmentVariable("BROSTEIN_GROUP_EN")=="1";
    readonly Color lime=Color.FromArgb(198,255,61),fog=Color.FromArgb(179,189,197),field=Color.FromArgb(35,44,52);
    readonly ComboBox route=new ComboBox();
    readonly TextBox host,code,port,rider,country,kg,pins;
    readonly Button join,paste,copy;
    readonly Label status;
    GroupWire bridge;
    Process game;
    bool active;
    string last;
    string Tr(string no,string en){return english?en:no;}
    Label Caption(string text,int x,int y,int w,int h,int size,Color c){
        var label=new Label{Text=text,Bounds=new Rectangle(x,y,w,h),ForeColor=c,Font=new Font("Segoe UI",size)};
        Controls.Add(label);return label;
    }
    TextBox Input(string title,int x,int y,int w,int len){
        Caption(title,x-2,y,w,23,10,fog);
        var box=new TextBox{Bounds=new Rectangle(x,y+25,w,31),MaxLength=len,BackColor=field,ForeColor=ForeColor,BorderStyle=BorderStyle.FixedSingle};
        Controls.Add(box);return box;
    }
    Button ActionButton(string text,int x,int y,int width,bool main=false){
        var b=new Button{Text=text,Bounds=new Rectangle(x,y,width,main?48:36),BackColor=main?lime:field,
            ForeColor=main?BackColor:ForeColor,FlatStyle=FlatStyle.Flat,Font=new Font("Segoe UI Semibold",main?13:10)};
        b.FlatAppearance.BorderSize=0;Controls.Add(b);return b;
    }
    public GroupWindow(string path){
        output=path;
        Font=new Font("Segoe UI",11);
        Text=Tr("Brostein · Fellestur","Brostein · Group ride");
        Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        ClientSize=new Size(554,610);StartPosition=FormStartPosition.CenterScreen;
        FormBorderStyle=FormBorderStyle.FixedDialog;MaximizeBox=false;
        BackColor=Color.FromArgb(13,18,23);ForeColor=Color.White;
        Caption("BROSTEIN",26,20,230,30,14,lime);
        Caption(Tr("Privat fellestur","Private group ride"),24,50,310,52,23,Color.White);
        paste=ActionButton(Tr("Lim inn invitasjon","Paste invitation"),345,23,181);
        copy=ActionButton(Tr("Kopier invitasjon","Copy invitation"),345,64,181);
        host=Input(Tr("Vert","Server"),29,111,260,253);port=Input("Port",301,111,72,5);port.Text="45670";
        code=Input(Tr("Romkode","Room code"),385,111,141,32);code.UseSystemPasswordChar=true;
        Caption(Tr("Rute","Route"),27,181,200,23,10,fog);
        route.DropDownStyle=ComboBoxStyle.DropDownList;route.BackColor=field;route.ForeColor=ForeColor;
        route.Bounds=new Rectangle(29,206,497,34);route.MaxDropDownItems=12;route.IntegralHeight=false;route.DropDownHeight=300;
        route.Items.AddRange(GroupWire.Courses());route.SelectedIndex=1;Controls.Add(route);
        rider=Input(Tr("Visningsnavn","Display name"),29,250,251,18);
        country=Input(Tr("Land (NO)","Country (NO)"),292,250,119,2);
        kg=Input(Tr("Vekt (kg)","Weight (kg)"),423,250,103,6);
        pins=Input(Tr("Venner i rommet · skill navn med komma","Room friends · separate names with commas"),29,319,497,500);
        Caption(Tr("Alle i rommet ser navnet ditt, fart, posisjon, watt og kadens. Land og W/kg er valgfritt. Vekt og venneliste behandles lokalt.",
                   "Everyone in the room sees name, speed, position, power and cadence. Country and W/kg are optional. Weight and friends stay local."),
                27,390,501,70,10,fog);
        status=Caption(Tr("Bruk en invitasjon fra verten. Koden er privat.","Use an invitation from the host. Keep the code private."),27,467,502,63,11,Color.White);
        join=ActionButton(Tr("Bli med på turen","Join ride"),29,536,497,true);
        AcceptButton=join;
        paste.Click+=(o,e)=>{
            try{
                var m=Regex.Match(Clipboard.GetText().Trim(),@"\Abrostein://([a-zA-Z0-9.-]{1,253}):(\d{4,5})/([a-z0-9-]+)#([A-Z0-9]{8,32})\z");
                if(!m.Success)throw new FormatException();
                var item=route.Items.Cast<GroupWire.Course>().Single(x=>x.id==m.Groups[3].Value);
                host.Text=m.Groups[1].Value;port.Text=m.Groups[2].Value;route.SelectedItem=item;code.Text=m.Groups[4].Value;
                status.Text=Tr("Kontroller verten før du kobler til.","Check the server before connecting.");rider.Focus();
            }catch{status.Text=Tr("Ugyldig invitasjon.","Invalid invitation.");}
        };
        copy.Click+=(o,e)=>{
            try{
                var key=code.Text.Trim().ToUpperInvariant();
                int n;
                if(!Regex.IsMatch(key,@"\A[A-Z0-9]{8,32}\z") || !int.TryParse(port.Text,out n) || n<1024 || n>65535 ||
                    !Regex.IsMatch(host.Text,@"\A[a-zA-Z0-9.-]{1,253}\z"))throw new FormatException();
                Clipboard.SetText("brostein://"+host.Text+":"+n+"/"+Selected.id+"#"+key);
                status.Text=Tr("Privat kode kopiert. Del kun med deltakerne.","Private code copied. Share only with participants.");
            }catch{status.Text=Tr("Kontroller vert, port og romkode.","Check host, port and room code.");}
        };
        join.Click+=async(o,e)=>{
            if(active){WindowState=FormWindowState.Minimized;return;}
            foreach(Control c in Controls)if(!(c is Label))c.Enabled=false;
            status.Text=Tr("Kontrollerer invitasjonen …","Checking invitation …");
            try{
                var course=Selected;
                string cc=country.Text.Trim().ToUpperInvariant();
                string mass=kg.Text.Trim().Replace(',','.');
                bridge=new GroupWire(host.Text.Trim(),int.Parse(port.Text,CultureInfo.InvariantCulture),code.Text.Trim().ToUpperInvariant(),
                    rider.Text.Trim(),course,cc==""?"-":cc,mass==""?0:double.Parse(mass,NumberStyles.AllowDecimalPoint,CultureInfo.InvariantCulture),
                    pins.Text.Split(new[]{','},StringSplitOptions.RemoveEmptyEntries).Select(x=>x.Trim()),Report);
                var current=bridge;
                await Task.Run(()=>current.Probe());
                if(IsDisposed)return;
                bridge.Start();
                if(output!=null){
                    var temp=output+"."+Guid.NewGuid().ToString("N")+".tmp";
                    try{
                        File.WriteAllText(temp,course.id+"\n"+bridge.Port+"\n",new UTF8Encoding(false));
                        File.Move(temp,output);
                    }finally{if(File.Exists(temp))File.Delete(temp);}
                }else{
                    var root=new DirectoryInfo(AppDomain.CurrentDomain.BaseDirectory);
                    while(root!=null && !File.Exists(Path.Combine(root.FullName,"DRIV-Unreal.exe")))root=root.Parent;
                    if(root==null)throw new FileNotFoundException();
                    var start=new ProcessStartInfo(Path.Combine(root.FullName,"DRIV-Unreal.exe")){
                        UseShellExecute=false,WorkingDirectory=root.FullName};
                    start.EnvironmentVariables["DRIV_5A_ROUTE"]=course.id;
                    start.EnvironmentVariables["DRIV_5A_UDP"]=bridge.Port.ToString();
                    start.EnvironmentVariables.Remove("DRIV_ROOM_CODE");
                    game=Process.Start(start);
                    game.Exited+=(s,a)=>Post(()=>Close());game.EnableRaisingEvents=true;
                }
                active=true;copy.Enabled=true;join.Enabled=true;
                join.Text=Tr("Minimer · behold tilkoblingen","Minimize · stay connected");
                status.Text=Tr("Åpne ruten i spillet. Hold dette vinduet åpent.","Select the route in game. Keep this window open.");
                WindowState=FormWindowState.Minimized;
            }catch{
                if(bridge!=null)bridge.Dispose();bridge=null;
                if(IsDisposed)return;
                foreach(Control c in Controls)c.Enabled=true;
                status.Text=Tr("Kunne ikke bli med. Kontroller nett, vert, romkode, rute og visningsnavn.",
                   "Unable to join. Check your connection, server, room code, route and display name.");
            }
        };
        FormClosed+=(o,e)=>{if(bridge!=null)bridge.Dispose();if(game!=null)game.Dispose();};
    }
    GroupWire.Course Selected {get{return (GroupWire.Course)route.SelectedItem;}}
    void Post(Action action){
        try{if(!IsDisposed && IsHandleCreated)BeginInvoke(action);}catch(InvalidOperationException){}
    }
    void Report(int online,string friends){
        var line=online<0?Tr("Frakoblet · prøver igjen …","Offline · reconnecting …"):
            online==0?Tr("Venter på spillet …","Waiting for game …"):online+Tr(" på nett"," online")+
            (friends==""?"":Tr(" · Venner  "," · Friends  ")+friends);
        if(line!=last){last=line;Post(()=>status.Text=line);}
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
