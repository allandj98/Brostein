using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using System.Windows.Forms;

sealed class Window:Form {
    readonly Store s;
    readonly Color ink=Color.FromArgb(8,17,32),navy=Color.FromArgb(17,33,54),
        line=Color.FromArgb(38,60,83),cyan=Color.FromArgb(98,218,255),
        white=Color.FromArgb(242,248,255),fog=Color.FromArgb(161,184,207),mint=Color.FromArgb(101,234,192);
    readonly List<Tuple<Rectangle,Action>> actions=new List<Tuple<Rectangle,Action>>();
    readonly Dictionary<string,Image> images=new Dictionary<string,Image>();
    readonly Timer timer=new Timer{Interval=250};
    string id,msg="",profile="",sync="";
    int page,offset;
    bool busy,stream,playing,loading;
    Point cursor;
    Graphics g;
    CourseCard R{get{return s.current.Find(id)??s.current.routes[0];}}
    static string MB(long b){return (b/1048576d).ToString(b<1048576?"0.00":"0.0")+" MB";}
    string SizeOf(CourseCard r){return MB(s.current.Parts(r).Sum(p=>p.size));}
    public Window(Store store,string route){
        s=store;id=route;stream=s.DefaultStream(id);
        Text="DRIV   /   Sykling";BackColor=ink;DoubleBuffered=true;
        Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        StartPosition=FormStartPosition.CenterScreen;
        var area=Screen.PrimaryScreen.WorkingArea;
        float scale=Math.Min(1f,Math.Min((area.Width-34)/1120f,(area.Height-60)/708f));
        ClientSize=new Size((int)(1120*scale),(int)(708*scale));
        MinimumSize=new Size(800,552);
        KeyPreview=true;
        timer.Tick+=(a,b)=>{if(busy && WindowState!=FormWindowState.Minimized)Invalidate();};
        timer.Start();
        MouseMove+=(a,e)=>{
            cursor=new Point(e.X*1120/ClientSize.Width,e.Y*708/ClientSize.Height);
            Cursor=actions.Any(h=>h.Item1.Contains(cursor))?Cursors.Hand:Cursors.Default;Invalidate();
        };
        MouseClick+=(a,e)=>{
            var hit=actions.LastOrDefault(h=>h.Item1.Contains(e.X*1120/ClientSize.Width,e.Y*708/ClientSize.Height));
            if(hit!=null)hit.Item2();
        };
        MouseWheel+=(a,e)=>{if(!busy&&page==1){ScrollList(e.Delta<0?2:-2);}};
        KeyDown+=(a,e)=>{
            if(busy)return;
            if(e.KeyCode==Keys.Enter)Play(false);
            if(e.KeyCode==Keys.Escape)Page(0);
            if(e.KeyCode==Keys.Down||e.KeyCode==Keys.Up){
                var list=s.current.routes;
                SelectRoute(list[Math.Max(0,Math.Min(list.Length-1,Array.IndexOf(list,R)+(e.KeyCode==Keys.Down?1:-1)))]);
            }
        };
        FormClosing+=(a,e)=>{if(busy){e.Cancel=true;if(playing)WindowState=FormWindowState.Minimized;else s.cancel=true;}};
        Shown+=(a,e)=>{
            Program.Ready();
            loading=true;
            Run(()=>{
                try{s.RefreshForLaunch();}catch(Exception){s.notice="Frakoblet · siste gyldige katalog";}
                s.AutoUpdate();DrivCloud.Sync();
            },"");
        };
    }
    protected override void Dispose(bool disposing){
        if(disposing){timer.Dispose();foreach(var im in images.Values)im.Dispose();}
        base.Dispose(disposing);
    }
    async void Run(Action action,string success){
        if(busy)return;
        s.Reset();busy=true;msg="";Invalidate();
        try{await Task.Run(action);msg=success;}
        catch(OperationCanceledException){msg="Avbrutt. Du kan gjenoppta ved å velge samme rute.";}
        catch(Exception ex){msg=ex is System.Net.WebException?"Ingen forbindelse. Prøv igjen eller velg en lagret rute.":ex.GetBaseException().Message;}
        finally{
            busy=false;playing=false;s.stage="";profile=DrivCloud.Profile;sync=profile=="Gjest"?"Midlertidig økt":DrivCloud.Status;
            if(WindowState==FormWindowState.Minimized)WindowState=FormWindowState.Normal;
            Invalidate();
            if(loading && Program.qa && Program.Value("--capture")!=""){
                var folder=Program.Value("--capture");Directory.CreateDirectory(folder);
                foreach(int index in new[]{0,1,2}){
                    Page(index);Refresh();
                    using(var bitmap=new Bitmap(Width,Height)){
                        DrawToBitmap(bitmap,new Rectangle(0,0,Width,Height));bitmap.Save(Path.Combine(folder,new[]{"Launcher","Ruter","Nytt"}[index]+".png"),ImageFormat.Png);
                    }
                }
                Close();
            }
            loading=false;
        }
    }
    void Play(bool quick){
        if(busy)return;
        if(quick && s.current.Find(s.prefs.last)!=null){id=s.prefs.last;stream=s.DefaultStream(id);}
        Run(()=>{
            int result=Program.Play(s,id,stream,false,quick,()=>{
                playing=true;BeginInvoke(new Action(()=>WindowState=FormWindowState.Minimized));
            });
            DrivCloud.Sync();
            if(result!=0)throw new IOException("Spillet ble avsluttet uventet. Prøv å reparere spillfilene.");
        },"Tilbake i DRIV");
    }
    void Page(int n){if(busy)return;page=n;msg="";offset=Array.IndexOf(s.current.routes,R)-2;ScrollList(0);Invalidate();}
    void ScrollList(int n){offset=Math.Max(0,Math.Min(s.current.routes.Length-6,offset+n));Invalidate();}
    void SelectRoute(CourseCard choice){
        if(busy)return;id=choice.id;stream=s.DefaultStream(id);msg="";
        int i=Array.IndexOf(s.current.routes,choice);
        if(i<offset||i>=offset+6){offset=i;ScrollList(0);}
        Invalidate();
    }
    void Rect(int x,int y,int w,int h,Color c){using(var b=new SolidBrush(c))g.FillRectangle(b,x,y,w,h);}
    void TextAt(string str,int x,int y,int w,int h,float size,Color c,bool bold=false,int align=0){
        using(var font=new Font(bold?"Segoe UI Semibold":"Segoe UI",size,FontStyle.Regular,GraphicsUnit.Pixel))
        using(var brush=new SolidBrush(c))
        using(var fmt=new StringFormat{Alignment=(StringAlignment)align,LineAlignment=StringAlignment.Center,Trimming=StringTrimming.EllipsisCharacter,FormatFlags=StringFormatFlags.NoWrap})
            g.DrawString(str??"",font,brush,new RectangleF(x,y,w,h),fmt);
    }
    void Button(string text,int x,int y,int w,int h,Action click,int style=0,int size=15,bool live=false){
        var r=new Rectangle(x,y,w,h);
        bool ok=!busy||live;
        if(ok)actions.Add(Tuple.Create(r,click));
        var fill=style==1?cyan:style==2?Color.FromArgb(25,60,86):style==3?ink:navy;
        if(ok&&r.Contains(cursor))fill=style==1?white:line;
        Rect(x,y,w,h,fill);
        TextAt(text,x+4,y,w-8,h,size,style==1?ink:style==2?cyan:ok?white:fog,true,1);
    }
    void Photo(CourseCard r,int x,int y,int w,int h,int number=1){
        string key=r.id+"-"+number;
        string name=s.Picture(key);key=name;
        if(!images.ContainsKey(key) && File.Exists(name))images[key]=Image.FromFile(name);
        Image pic;if(!images.TryGetValue(key,out pic))return;
        float k=Math.Max((float)w/pic.Width,(float)h/pic.Height);
        g.DrawImage(pic,new Rectangle(x,y,w,h),(pic.Width-w/k)/2,(pic.Height-h/k)/2,w/k,h/k,GraphicsUnit.Pixel);
    }
    void Map(CourseCard c,int x,int y,int w,int h){
        Rect(x,y,w,h,navy);
        for(int i=x+20;i<x+w;i+=28)Rect(i,y,1,h,Color.FromArgb(25,46,67));
        for(int i=y+20;i<y+h;i+=28)Rect(x,i,w,1,Color.FromArgb(25,46,67));
        double left=c.line.Min(p=>p[0]),right=c.line.Max(p=>p[0]),top=c.line.Max(p=>p[1]),bottom=c.line.Min(p=>p[1]);
        double k=Math.Min((w-50)/Math.Max(1,right-left),(h-40)/Math.Max(1,top-bottom));
        var points=c.line.Select(p=>new PointF(x+w/2+(float)(k*(p[0]-(right+left)*.5)),y+h/2-(float)(k*(p[1]-(top+bottom)*.5)))).ToArray();
        using(var pen=new Pen(cyan,3){LineJoin=LineJoin.Round})g.DrawLines(pen,points);
        var a=points.First();
        using(var b=new SolidBrush(mint))g.FillEllipse(b,a.X-5,a.Y-5,10,10);
        TextAt("N ↑",x+w-43,y+5,38,24,12,fog,true);
    }
    void Profile(CourseCard c,int x,int y,int w,int h){
        double low=c.line.Min(p=>p[2]),high=c.line.Max(p=>p[2]);
        var list=c.line.Select((p,i)=>new PointF(x+i*w/(float)(c.line.Length-1),y+h-5-(float)((h-10)*(p[2]-low)/Math.Max(1,high-low)))).ToList();
        using(var pen=new Pen(cyan,2))g.DrawLines(pen,list.ToArray());
        list.Add(new PointF(x+w,y+h));list.Add(new PointF(x,y+h));
        using(var b=new SolidBrush(Color.FromArgb(60,cyan)))g.FillPolygon(b,list.ToArray());
    }
    void Metrics(CourseCard r,int x,int y,int w){
        double minutes=r.km*2+r.ascent*.041;
        string[] vals={r.km.ToString("0.##")+" km",r.ascent+" m","~ "+(minutes<1?"30 sek":Math.Round(minutes)+" min")};
        string[] labels={"DISTANSE","STIGNING","ANSÅTT TID"};
        for(int i=0;i<3;i++){
            TextAt(labels[i],x+i*w/3,y,w/3,18,11,fog,true);
            TextAt(vals[i],x+i*w/3,y+19,w/3,35,w<300?14:22,white,true);
        }
    }
    string Status(CourseCard c){
        if(s.Available(s.Installed(c.id),c.id))return s.prefs.pinned.Contains(c.id)?"Lagret offline":"Klar på PC";
        return c.id=="ghettodromen"?"Inkludert":"Hentes ved start";
    }
    void Home(){
        var r=R;
        Photo(r,32,92,714,391);
        using(var b=new LinearGradientBrush(new Rectangle(32,92,714,392),Color.Transparent,Color.FromArgb(248,ink),90f))
            g.FillRectangle(b,32,194,714,289);
        TextAt((r.country+"   /   "+r.region).ToUpperInvariant(),55,313,625,26,14,cyan,true);
        TextAt(r.title,52,339,680,63,r.title.Length>23?36:45,white,true);
        Metrics(r,56,410,620);
        Rect(766,92,322,391,navy);
        Map(r,766,92,322,207);Profile(r,786,306,282,55);
        TextAt(Status(r),786,370,177,31,15,mint,true);TextAt(SizeOf(r),962,370,108,31,14,fog,false,2);
        Button("Åpne rutebibliotek  →",784,415,286,45,()=>Page(1),2);
        TextAt("NYTT I DRIV     /     04",32,493,330,28,12,cyan,true);
        TextAt("Velg én rute. På Hamar og i Spania strømmer detaljene mens du sykler.",32,519,710,30,16,white);
        Button("Endringslogg  →",908,500,180,42,()=>Page(2),3);
        Button("SPILL    ▸",32,567,275,63,()=>Play(false),1,24);
        Button(r.step>0?"Hele ruten":"Spill nå",320,567,134,63,()=>{stream=false;Invalidate();},stream?0:2);
        if(r.step>0)Button("Strøm underveis",460,567,174,63,()=>{stream=true;Invalidate();},stream?2:0);
        if(string.IsNullOrEmpty(s.prefs.last))TextAt("Velg første rute i rutebiblioteket",650,567,438,63,16,fog,false,2);
        if(!string.IsNullOrEmpty(s.prefs.last) && s.current.Find(s.prefs.last)!=null){
            TextAt("Sist brukt  ·  "+s.current.Find(s.prefs.last).title,652,551,436,31,14,fog,false,2);
            Button("Hurtigstart med forrige oppsett",748,586,340,44,()=>Play(true),0);
        }
    }
    void Library(){
        var r=R;var list=s.current.routes;
        TextAt("Rutebibliotek",30,82,395,52,30,white,true);
        TextAt((offset+1)+"–"+Math.Min(offset+6,list.Length)+" av "+list.Length,389,92,115,35,14,fog,false,2);
        Button("↑",519,92,39,35,()=>ScrollList(-6));Button("↓",564,92,39,35,()=>ScrollList(6));
        int y=146;
        foreach(var row in list.Skip(offset).Take(6)){
            var area=new Rectangle(32,y,571,75);
            if(!busy)actions.Add(Tuple.Create(area,(Action)(()=>SelectRoute(row))));
            bool sel=row.id==id;
            Rect(32,y,571,75,sel?Color.FromArgb(22,60,87):area.Contains(cursor)?line:navy);
            Photo(row,41,y+9,101,57);
            if(sel)Rect(32,y,4,75,cyan);
            TextAt(row.title,154,y+7,306,29,18,white,true);
            TextAt(row.country+"  ·  "+row.km.ToString("0.##")+" km  ·  "+row.ascent+" hm",154,y+38,282,26,13,fog);
            TextAt(Status(row),440,y+8,151,26,14,sel?cyan:mint,true,2);
            TextAt(SizeOf(row),440,y+38,151,26,13,fog,false,2);y+=82;
        }
        Photo(r,626,92,462,175,2);
        TextAt(r.title,626,272,462,42,24,white,true);
        Map(r,626,317,203,123);Metrics(r,839,321,255);
        TextAt("Oppdatert  "+r.updated,839,388,247,23,14,fog);
        TextAt(r.region+"  ·  "+SizeOf(r),839,413,247,23,14,cyan,true);
        bool pin=s.prefs.pinned.Contains(id);
        Button(pin?"Fjern lokal nedlasting":"Last ned for offline bruk",626,454,291,42,()=>Offline(pin),2);
        Button("Reparer",924,454,164,42,()=>Run(()=>s.Prepare(id,false,pin,true),"Rutefiler kontrollert"));
        if(pin)Button((s.prefs.auto.Contains(id)?"✓  ":"")+"Hold oppdatert automatisk",626,502,291,40,()=>{
            if(!s.prefs.auto.Remove(id))s.prefs.auto.Add(id);s.Save();Invalidate();},s.prefs.auto.Contains(id)?2:0,14);
        Button("Hent "+r.region, pin?924:626,502,pin?164:291,40,()=>DownloadRegion(r.region),0,14);
        bool automatic=s.DefaultStream(id);
        Button(automatic?"STRØM NÅ   ▸":"SPILL NÅ   ▸",626,561,r.step>0?216:462,63,()=>{stream=automatic;Play(false);},1,19);
        if(r.step>0)Button(automatic?"Hele ruten":"Strøm underveis",851,561,237,63,()=>{stream=!automatic;Play(false);},2,17);
    }
    void Offline(bool remove){
        if(remove){
            long size=s.Remove(id,false);
            if(MessageBox.Show(this,"Fjern "+R.title+" fra PC-en? Du frigjør "+MB(size)+". Økter og delte filer beholdes.","Fjern nedlasting",MessageBoxButtons.YesNo)==DialogResult.Yes){
                msg=MB(s.Remove(id,true))+" frigjort";Invalidate();
            }
        }else Run(()=>s.Prepare(id,false,true,true),"Ruten er lagret for offline bruk");
    }
    void DownloadRegion(string name){
        var region=s.current.routes.Where(x=>x.region==name).ToList();
        long size=region.SelectMany(x=>s.current.Parts(x)).GroupBy(p=>p.sha256).Select(g=>g.First()).Where(p=>!s.Has(p,false)).Sum(p=>p.size);
        if(MessageBox.Show(this,"Hent "+region.Count+" ruter i "+name+" ("+MB(size)+") for offline bruk?","Lagre område",MessageBoxButtons.YesNo)==DialogResult.Yes)
            Run(()=>{foreach(var r in region)s.Prepare(r.id,false,true,true);},"Området er lagret på PC-en");
    }
    void News(){
        TextAt("Nytt i DRIV",32,90,700,58,34,white,true);
        string[] rows={"04   /   Rutebibliotek","Velg hele ruten, lagre området eller strøm detaljer i Hamar og Torrox.",
          "03   /   Landskap og lyd","Bedre sykkel, rytter, vær, kameravalg og lyd. Du finner innstillingene med F9.",
          "02   /   Treningsverktøy","40 økter, ERG og SIM, intervaller, pause og gjenoppretting.",
          "01   /   Ny meny","Favoritter, siste tur, hurtigstart, Ghost Rider og treningsdagbok."};
        for(int i=0;i<4;i++){
            Rect(32,166+i*112,1056,99,navy);Photo(s.current.routes[i+1],42,176+i*112,157,79);
            TextAt(rows[i*2],222,174+i*112,825,39,21,cyan,true);TextAt(rows[i*2+1],222,216+i*112,840,33,16,white);
        }
    }
    protected override void OnPaint(PaintEventArgs e){
        g=e.Graphics;g.ScaleTransform(ClientSize.Width/1120f,ClientSize.Height/708f);
        g.SmoothingMode=SmoothingMode.AntiAlias;g.InterpolationMode=InterpolationMode.HighQualityBicubic;
        g.TextRenderingHint=System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;
        actions.Clear();g.Clear(ink);
        for(int i=0;i<3;i++)using(var pen=new Pen(cyan,5))g.DrawLine(pen,36+i*9,49,46+i*9,24);
        TextAt("DRIV",72,14,114,47,30,white,true);
        Button("Hjem",201,15,92,45,()=>Page(0),page==0?2:3);
        Button("Ruter",299,15,95,45,()=>Page(1),page==1?2:3);
        Button("Nytt",398,15,87,45,()=>Page(2),page==2?2:3);
        Button("Innstillinger",497,15,136,45,Settings,3);
        TextAt(sync,647,19,255,39,13,mint,false,2);
        Button((profile==""?"Konto":profile+"  /  Konto")+"  ›",918,15,170,45,()=>{DrivCloud.Open(this);Run(DrivCloud.Sync,"");},0);
        Rect(32,73,1056,1,line);
        if(page==0)Home();else if(page==1)Library();else News();
        Rect(32,647,1056,1,line);
        if(busy){
            double rate=s.downloaded/Math.Max(.1,s.transfer.Elapsed.TotalSeconds);
            long got=s.downloaded+s.local+s.reused;
            Rect(32,644,(int)(1056*Math.Min(1,got/(double)Math.Max(1,s.goal))),4,cyan);
            TextAt(s.paused?"På pause":loading?"Kontrollerer innhold …":s.stage,32,652,355,25,15,cyan,true);
            try{TextAt((s.Free()/1073741824d).ToString("0.0")+" GB ledig  ·  "+MB(s.reused)+" gjenbrukt",32,677,430,22,12,fog);}catch(IOException){}
            TextAt(s.goal==0?"":MB(s.downloaded)+" hentet  ·  "+MB(s.goal)+" totalt"+(rate>0?"  ·  "+MB((long)rate)+"/s  ·  "+Math.Max(0,Math.Ceiling((s.goal-got)/rate))+" s":""),384,655,465,39,13,white);
            if(!playing&&!loading){
                Button(s.paused?"Gjenoppta":"Pause",855,656,115,39,()=>s.paused=!s.paused,0,14,true);
                Button("Avbryt",978,656,110,39,()=>s.cancel=true,0,14,true);
            }
        }else{
            string ver="v"+(Environment.GetEnvironmentVariable("DRIV_RELEASE_VERSION")??"0.4.0.0");
            TextAt(ver+"   ·   "+(Environment.GetEnvironmentVariable("DRIV_UPDATE_STATUS")??"Lokal versjon"),32,656,330,40,13,fog);
            TextAt(msg==""?s.notice:msg,359,656,563,40,14,msg==""?fog:cyan,true,1);
            try{TextAt((s.Free()/1073741824d).ToString("0.0")+" GB ledig",925,656,162,40,14,fog,false,2);}catch(IOException){}
        }
    }
    void Settings(){
        using(var f=new Form{Text="DRIV  /  Innstillinger",ClientSize=new Size(625,468),BackColor=ink,ForeColor=white,Font=new Font("Segoe UI",10),StartPosition=FormStartPosition.CenterParent,FormBorderStyle=FormBorderStyle.FixedDialog,MaximizeBox=false}){
            Action<string,int> header=(text,y)=>f.Controls.Add(new Label{Text=text,AutoSize=true,Location=new Point(22,y),ForeColor=cyan});
            header("Lagringssted for ruter",18);header("Filserver for signerte rutepakker   ·   tomt felt bruker standard",97);header("Grense for hurtigbuffer i MB   ·   lagrede ruter kommer i tillegg",175);
            var path=new TextBox{Text=s.prefs.location,Bounds=new Rectangle(23,47,465,32),ReadOnly=true};
            var server=new TextBox{Text=s.prefs.server,Bounds=new Rectangle(23,124,575,32)};
            var limit=new NumericUpDown{Minimum=64,Maximum=500000,Value=s.prefs.limit,Bounds=new Rectangle(23,201,167,34)};
            var fast=new CheckBox{Text="Hurtigstart ved åpning   ·   hold Shift for å se launcheren",Checked=s.prefs.direct,Bounds=new Rectangle(23,243,575,34)};
            f.Controls.AddRange(new Control[]{path,server,limit,fast});
            Action<string,int,int,int,Action> add=(label,x,y,w,cb)=>{
                var b=new Button{Text=label,BackColor=navy,FlatStyle=FlatStyle.Flat,Bounds=new Rectangle(x,y,w,41)};b.FlatAppearance.BorderColor=line;b.Click+=(a,e)=>cb();f.Controls.Add(b);
            };
            add("Velg …",500,40,98,()=>{using(var d=new FolderBrowserDialog{SelectedPath=path.Text})if(d.ShowDialog()==DialogResult.OK)path.Text=d.SelectedPath;});
            header("Spillfiler   ·   utføres ved neste oppstart",300);
            foreach(var op in new[]{"repair","rollback"}){
                add(op=="repair"?"Reparer spillet":"Forrige versjon",op=="repair"?23:230,330,195,()=>{
                    File.WriteAllText(Path.Combine(s.slot,@"..\"+op+".request"),"");msg="Start DRIV på nytt";f.Close();
                });
            }
            add("Lagre",400,402,198,()=>{
                if(server.Text.Trim()!=""&&!Store.SafeUrl(server.Text.Trim())){MessageBox.Show("Velg HTTPS eller lokal testserver.");return;}
                string old=s.Cache;
                var location=path.Text;
                s.prefs.limit=(int)limit.Value;s.prefs.direct=fast.Checked;s.prefs.server=server.Text.Trim();
                f.Close();
                Run(()=>{
                    if(location!=s.prefs.location){
                        var dest=Directory.CreateDirectory(Path.Combine(location,"DRIV-Packages-v1")).FullName;
                        foreach(var entry in Directory.GetFiles(old)){
                            var name=Path.GetFileName(entry);
                            if(!System.Text.RegularExpressions.Regex.IsMatch(name,"^[a-f0-9]{64}$")||Trust.Hash(entry)!=name)continue;
                            var to=Path.Combine(dest,name);
                            if(!File.Exists(to))File.Copy(entry,to);
                            if(Trust.Hash(to)!=name)throw new IOException("Feil ved kopiering til ny mappe.");
                        }
                        s.prefs.location=location;
                    }
                    s.Save();s.Evict(s.prefs.last);s.RefreshForLaunch();s.AutoUpdate();
                },"Innstillingene er lagret");
            });
            f.ShowDialog(this);
        }
    }
}
