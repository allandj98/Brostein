using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using System.Windows.Forms;

sealed partial class Window:Form {
    readonly Store s;
    readonly Color ink=Color.FromArgb(23,23,23),card=Color.FromArgb(32,32,32),
        surface=Color.FromArgb(44,44,44),line=Color.FromArgb(67,67,67),
        paper=Color.FromArgb(240,239,236),fog=Color.FromArgb(184,183,178),positive=Color.FromArgb(188,245,119);
    readonly List<Tuple<Rectangle,Action>> actions=new List<Tuple<Rectangle,Action>>();
    readonly Dictionary<string,Image> images=new Dictionary<string,Image>();
    readonly Timer timer=new Timer{Interval=250};
    string id,msg="",profile="",sync="";
    int page,offset;
    bool busy,loading; volatile bool playing;
    Point cursor;
    Graphics g;
    CourseCard R{get{return s.current.Find(id)??s.current.routes[0];}}
    static string MB(long b){return (b/1048576d).ToString(b<1048576?"0.00":"0.0")+" MB";}
    string SizeOf(CourseCard r){return MB(s.current.Parts(r).Sum(p=>p.size));}
    public Window(Store store,string route){
        s=store;id=route;
        Text="Brostein";BackColor=ink;DoubleBuffered=true;
        Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        StartPosition=FormStartPosition.CenterScreen;
        var area=Screen.PrimaryScreen.WorkingArea;
        float scale=Math.Min(1f,Math.Min((area.Width-34)/1120f,(area.Height-60)/630f));
        ClientSize=new Size((int)(1120*scale),(int)(630*scale));
        MinimumSize=new Size(640,392);
        if(Program.Preview){ShowInTaskbar=false;Opacity=0;}
        LoadFilm();
        KeyPreview=true;
        timer.Tick+=(a,b)=>{if(showMovie)Advance();else if(busy && WindowState!=FormWindowState.Minimized)Invalidate();};
        timer.Start();
        MouseMove+=(a,e)=>{
            cursor=new Point(e.X*1120/Math.Max(1,ClientSize.Width),e.Y*DesignHeight/Math.Max(1,ClientSize.Height));
            Cursor=actions.Any(h=>h.Item1.Contains(cursor))?Cursors.Hand:Cursors.Default;Invalidate();
        };
        MouseClick+=(a,e)=>{
            if(e.Button!=MouseButtons.Left)return;
            var hit=actions.LastOrDefault(h=>h.Item1.Contains(e.X*1120/Math.Max(1,ClientSize.Width),e.Y*DesignHeight/Math.Max(1,ClientSize.Height)));
            if(hit!=null)hit.Item2();
        };
        MouseWheel+=(a,e)=>{if(!busy&&page==1){ScrollList(e.Delta<0?2:-2);}};
        KeyDown+=(a,e)=>{
            if(busy)return;
            if(e.KeyCode==Keys.Enter){
                Play(s.DefaultStream(id));
                e.SuppressKeyPress=true;
            }
            if(e.KeyCode==Keys.Escape)Page(0);
            if(page==1 && (e.KeyCode==Keys.Down||e.KeyCode==Keys.Up)){
                StepRoute(e.KeyCode==Keys.Down?1:-1);
                e.SuppressKeyPress=true;
            }
        };
        FormClosing+=(a,e)=>{if(busy){e.Cancel=true;if(playing)HandOff("dismissed");else s.cancel=true;}};
        Shown+=(a,e)=>{
            Program.Ready();
            loading=true;
            Run(()=>{
                try{s.RefreshForLaunch();}catch(Exception){s.notice="Frakoblet · siste gyldige katalog";}
                if(!Program.Preview){s.AutoUpdate();DrivCloud.Sync();}
            },"");
        };
    }
    protected override void Dispose(bool disposing){
        if(disposing){timer.Dispose();DisposeFilm();wordmark.Dispose();foreach(var im in images.Values)im.Dispose();}
        base.Dispose(disposing);
    }
    async void Run(Action action,string success){
        if(busy)return;
        s.Reset();busy=true;msg="";Invalidate();
        try{await Task.Run(action);msg=success;}
        catch(OperationCanceledException){msg="Avbrutt. Du kan gjenoppta ved å velge samme rute.";}
        catch(Exception ex){msg=ex is System.Net.WebException?"Ingen forbindelse. Prøv igjen eller velg en lagret rute.":ex.GetBaseException().Message;}
        CompleteAction();
    }
    void CompleteAction(){
            bool wasPlaying=playing;
            if(showMovie)HandOff("ended");
            busy=false;playing=false;s.stage="";profile=DrivCloud.Profile;sync=profile=="Gjest"?"Midlertidig økt":DrivCloud.Status;
            hasIdentity=DrivCloud.HasProfile;
            // Reconcile the view after a catalogue refresh, even if a route disappeared.
            var rows=VisibleRoutes();
            if(rows.Length>0 && !rows.Any(row=>row.id==id))id=rows[0].id;
            ScrollList(0);
            if(wasPlaying && (Program.Preview || msg=="" || msg=="Tilbake i Brostein")){Close();return;}
            if(Program.Preview && !loading){s.Trace("preview-error\t"+msg);Close();return;}
            if(ticket!=null){ticket.Dispose();ticket=null;}
            if(!Visible)Show();
            if(WindowState==FormWindowState.Minimized)WindowState=FormWindowState.Normal;
            Invalidate();
            if(loading && Program.Preview){
                loading=false;
                CaptureFrame("Gate");
                BeginInvoke(new Action(()=>Play(false)));
                return;
            }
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
    void Play(bool stream){
        if(busy || (page==1 && !VisibleRoutes().Any(r=>r.id==id)))return;
        string mode=guestOnce||!DrivCloud.HasProfile?"guest":"profile";
        bool fromList=page==1;
        StartMovie();
        Run(()=>{
            int result=Program.Play(s,id,stream,false,false,pid=>{
                gameId=pid;playing=true;
            },ticketId,mode,fromList);
            if(!Program.Preview && mode!="guest")DrivCloud.Sync();
            if(result!=0)throw new IOException("Spillet ble avsluttet uventet. Prøv å reparere spillfilene.");
        },"Tilbake i Brostein");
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
        var fill=style==1?paper:style==2?surface:style==3?ink:card;
        if(ok&&r.Contains(cursor))fill=style==1?Color.White:line;
        Pill(new Rectangle(x,y,w,h),fill,style==1?h:Math.Min(18,h));
        TextAt(text,x+4,y,w-8,h,size,style==1?ink:ok?paper:fog,true,1);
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
        Rect(x,y,w,h,card);
        for(int i=x+20;i<x+w;i+=28)Rect(i,y,1,h,surface);
        for(int i=y+20;i<y+h;i+=28)Rect(x,i,w,1,surface);
        double left=c.line.Min(p=>p[0]),right=c.line.Max(p=>p[0]),top=c.line.Max(p=>p[1]),bottom=c.line.Min(p=>p[1]);
        double k=Math.Min((w-50)/Math.Max(1,right-left),(h-40)/Math.Max(1,top-bottom));
        var points=c.line.Select(p=>new PointF(x+w/2+(float)(k*(p[0]-(right+left)*.5)),y+h/2-(float)(k*(p[1]-(top+bottom)*.5)))).ToArray();
        using(var pen=new Pen(paper,3){LineJoin=LineJoin.Round})g.DrawLines(pen,points);
        var a=points.First();
        using(var b=new SolidBrush(positive))g.FillEllipse(b,a.X-5,a.Y-5,10,10);
        TextAt("N ↑",x+w-43,y+5,38,24,12,fog,true);
    }
    void Profile(CourseCard c,int x,int y,int w,int h){
        double low=c.line.Min(p=>p[2]),high=c.line.Max(p=>p[2]);
        var list=c.line.Select((p,i)=>new PointF(x+i*w/(float)(c.line.Length-1),y+h-5-(float)((h-10)*(p[2]-low)/Math.Max(1,high-low)))).ToList();
        using(var pen=new Pen(paper,2))g.DrawLines(pen,list.ToArray());
        list.Add(new PointF(x+w,y+h));list.Add(new PointF(x,y+h));
        using(var b=new SolidBrush(Color.FromArgb(60,paper)))g.FillPolygon(b,list.ToArray());
    }
    void Metrics(CourseCard r,int x,int y,int w){
        // 220 W, 90 kg rider. Calpe/clockride.py integrates the road-bike physics with corner braking.
        double minutes=r.id=="calpecosta"?64:r.id=="calpevall"?119:r.id=="calperates"?183:r.km*2+r.ascent*.041;
        string[] vals={r.km.ToString("0.##")+" km",r.ascent+" m","~ "+(minutes<1?"30 sek":Math.Round(minutes)+" min")};
        string[] labels={"DISTANSE","STIGNING","ANSÅTT TID"};
        for(int i=0;i<3;i++){
            TextAt(labels[i],x+i*w/3,y,w/3,18,11,fog,true);
            TextAt(vals[i],x+i*w/3,y+19,w/3,35,w<300?14:22,paper,true);
        }
    }
    string Status(CourseCard c){
        if(s.Available(s.Installed(c.id),c.id))return s.prefs.pinned.Contains(c.id)?"Lagret offline":"Klar på PC";
        return (c.id=="ghettodromen" || Store.IsIncludedLoop(c.id))?"Inkludert":"Hentes ved start";
    }
    void Details(CourseCard r){
        Photo(r,626,92,462,175,2);
        TextAt(r.title,626,272,462,42,24,paper,true);
        Map(r,626,317,203,123);Metrics(r,839,321,255);
        TextAt("Oppdatert  "+r.updated,839,388,247,23,14,fog);
        TextAt(r.region+"  ·  "+SizeOf(r),839,413,247,23,14,paper,true);
        bool pin=s.prefs.pinned.Contains(id);
        Button(pin?"Fjern lokal nedlasting":"Last ned for offline bruk",626,454,291,42,()=>Offline(pin),2);
        Button("Reparer",924,454,164,42,()=>Run(()=>s.Prepare(id,false,pin,true),"Rutefiler kontrollert"));
        if(pin)Button((s.prefs.auto.Contains(id)?"✓  ":"")+"Hold oppdatert automatisk",626,502,291,40,()=>{
            if(!s.prefs.auto.Remove(id))s.prefs.auto.Add(id);s.Save();Invalidate();},s.prefs.auto.Contains(id)?2:0,14);
        Button("Hent "+r.region, pin?924:626,502,pin?164:291,40,()=>DownloadRegion(r.region),0,14);
        bool automatic=s.DefaultStream(id);
        Button(automatic?"STRØM NÅ   ▸":"Velg rute   ▸",626,561,r.step>0?216:462,63,()=>Play(automatic),1,19);
        if(r.step>0)Button(automatic?"Hele ruten":"Strøm underveis",851,561,237,63,()=>Play(!automatic),2,17);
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
        TextAt("Nytt i Brostein",32,90,700,58,34,paper,true);
        string[] rows={"Calpe   /   Costa Blanca","Tre runder på ca. 1, 2 og 3 timer. Trykk K for å vise tider på Coll de Rates.",
          "Belgia   /   Ronde van Vlaanderen","Tre runder fra Oudenaarde med brostein og publikum langs løypa.",
          "03   /   Landskap og lyd","Bedre sykkel, rytter, vær, kameravalg og lyd. Du finner innstillingene med F9.",
          "02   /   Treningsverktøy","40 økter, ERG og SIM, intervaller, pause og gjenoppretting.",
          "01   /   Ny meny","Favoritter, siste tur, hurtigstart, Ghost Rider og treningsdagbok."};
        for(int i=0;i<5;i++){
            Rect(32,160+i*104,1056,99,card);Photo((i==0?s.current.Find("calperates"):i==1?s.current.Find("rvvblue"):null)??s.current.routes[i+1],42,170+i*104,157,79);
            TextAt(rows[i*2],222,168+i*104,825,39,21,paper,true);TextAt(rows[i*2+1],222,210+i*104,840,33,16,paper);
        }
    }
    protected override void OnPaint(PaintEventArgs e){
        g=e.Graphics;g.ScaleTransform(ClientSize.Width/1120f,ClientSize.Height/(float)DesignHeight);
        g.SmoothingMode=SmoothingMode.AntiAlias;g.InterpolationMode=InterpolationMode.HighQualityBicubic;
        g.TextRenderingHint=System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;
        actions.Clear();g.Clear(ink);
        if(showMovie){PaintMovie();return;}
        if(page==0){Landing();return;}
        Logo(31,21,148);
        Button("Tilbake",201,15,92,45,()=>Page(0),page==0?2:3);
        Button("Ruter",299,15,95,45,()=>Page(1),page==1?2:3);
        Button("Nytt",398,15,87,45,()=>Page(2),page==2?2:3);
        Button("Innstillinger",497,15,136,45,Settings,3);
        TextAt(sync,647,19,255,39,13,positive,false,2);
        Button((profile==""?"Konto":profile+"  /  Konto")+"  ›",918,15,170,45,()=>{DrivCloud.Open(this);Run(DrivCloud.Sync,"");},0);
        Rect(32,73,1056,1,line);
        if(page==1)Library();else News();
        Rect(32,647,1056,1,line);
        if(busy){
            double rate=s.downloaded/Math.Max(.1,s.transfer.Elapsed.TotalSeconds);
            long got=s.downloaded+s.local+s.reused;
            Rect(32,644,(int)(1056*Math.Min(1,got/(double)Math.Max(1,s.goal))),4,paper);
            TextAt(s.paused?"På pause":loading?"Kontrollerer innhold …":s.stage,32,652,355,25,15,paper,true);
            try{TextAt((s.Free()/1073741824d).ToString("0.0")+" GB ledig  ·  "+MB(s.reused)+" gjenbrukt",32,677,430,22,12,fog);}catch(IOException){}
            TextAt(s.goal==0?"":MB(s.downloaded)+" hentet  ·  "+MB(s.goal)+" totalt"+(rate>0?"  ·  "+MB((long)rate)+"/s  ·  "+Math.Max(0,Math.Ceiling((s.goal-got)/rate))+" s":""),384,655,465,39,13,paper);
            if(!playing&&!loading){
                Button(s.paused?"Gjenoppta":"Pause",855,656,115,39,()=>s.paused=!s.paused,0,14,true);
                Button("Avbryt",978,656,110,39,()=>s.cancel=true,0,14,true);
            }
        }else{
            string ver="v"+(Environment.GetEnvironmentVariable("DRIV_RELEASE_VERSION")??"0.4.9.0");
            TextAt(ver+"   ·   "+(Environment.GetEnvironmentVariable("DRIV_UPDATE_STATUS")??"Lokal versjon"),32,656,330,40,13,fog);
            TextAt(msg==""?s.notice:msg,359,656,563,40,14,msg==""?fog:paper,true,1);
            try{TextAt((s.Free()/1073741824d).ToString("0.0")+" GB ledig",925,656,162,40,14,fog,false,2);}catch(IOException){}
        }
    }
    void Settings(){
        using(var f=new Form{Text="Brostein  /  Innstillinger",Icon=Icon,ClientSize=new Size(625,468),BackColor=ink,ForeColor=paper,Font=new Font("Segoe UI",10),StartPosition=FormStartPosition.CenterParent,FormBorderStyle=FormBorderStyle.FixedDialog,MaximizeBox=false}){
            Action<string,int> header=(text,y)=>f.Controls.Add(new Label{Text=text,AutoSize=true,Location=new Point(22,y),ForeColor=paper});
            header("Lagringssted for ruter",18);header("Filserver for signerte rutepakker   ·   tomt felt bruker standard",97);header("Grense for hurtigbuffer i MB   ·   lagrede ruter kommer i tillegg",175);
            var path=new TextBox{BackColor=surface,ForeColor=paper,Text=s.prefs.location,Bounds=new Rectangle(23,47,465,32),ReadOnly=true};
            var server=new TextBox{BackColor=surface,ForeColor=paper,Text=s.prefs.server,Bounds=new Rectangle(23,124,575,32)};
            var limit=new NumericUpDown{BackColor=surface,ForeColor=paper,Minimum=64,Maximum=500000,Value=s.prefs.limit,Bounds=new Rectangle(23,201,167,34)};
            f.Controls.AddRange(new Control[]{path,server,limit});
            Action<string,int,int,int,Action> add=(label,x,y,w,cb)=>{
                var b=new Button{Text=label,BackColor=label=="Lagre"?paper:surface,ForeColor=label=="Lagre"?ink:paper,FlatStyle=FlatStyle.Flat,Bounds=new Rectangle(x,y,w,41)};b.FlatAppearance.BorderColor=line;b.Click+=(a,e)=>cb();f.Controls.Add(b);
            };
            add("Velg …",500,40,98,()=>{using(var d=new FolderBrowserDialog{SelectedPath=path.Text})if(d.ShowDialog()==DialogResult.OK)path.Text=d.SelectedPath;});
            add("Administrer nedlastinger",23,245,266,()=>{f.Close();Page(1);});
            add("Konto og synkronisering",302,245,296,()=>{f.Close();Account();});
            header("Spillfiler   ·   utføres ved neste oppstart",300);
            foreach(var op in new[]{"repair","rollback"}){
                add(op=="repair"?"Reparer spillet":"Forrige versjon",op=="repair"?23:230,330,195,()=>{
                    File.WriteAllText(Path.Combine(s.slot,@"..\"+op+".request"),"");msg="Start Brostein på nytt";f.Close();
                });
            }
            add("Lagre",400,402,198,()=>{
                if(server.Text.Trim()!=""&&!Store.SafeUrl(server.Text.Trim())){MessageBox.Show("Velg HTTPS eller lokal testserver.");return;}
                string old=s.Cache;
                var location=path.Text;
                s.prefs.limit=(int)limit.Value;s.prefs.direct=false;s.prefs.server=server.Text.Trim();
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
