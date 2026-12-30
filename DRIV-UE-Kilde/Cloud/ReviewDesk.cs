// Optional Windows review client for the same private portal API.
// The browser portal additionally manages invitations, images and copy.
using System;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Net.Http;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;
using System.Web.Script.Serialization;
using Dict=System.Collections.Generic.Dictionary<string,object>;

sealed class ReviewDesk : Form {
    static readonly Color Bg=Color.FromArgb(8,20,36),Card=Color.FromArgb(17,37,59),
        Input=Color.FromArgb(28,53,80),Ink=Color.FromArgb(237,245,255),Muted=Color.FromArgb(166,192,215),
        Blue=Color.FromArgb(104,210,255),Green=Color.FromArgb(98,226,185);
    readonly JavaScriptSerializer json=new JavaScriptSerializer{MaxJsonLength=10000000};
    readonly HttpClient api=new HttpClient(new HttpClientHandler{AllowAutoRedirect=false,UseProxy=false}){
        Timeout=TimeSpan.FromSeconds(90)};
    Dict state,review;
    Panel login,desk;TextBox email,code;
    ComboBox channel,package;
    Label status;
    Button approve,undo;
    Panel preview;
    static Label Put(Control parent,string text,int x,int y,int w,int h,float size,Color color,bool strong=false){
        var l=new Label{Text=text,ForeColor=color,Font=new Font("Segoe UI",size,strong?FontStyle.Bold:FontStyle.Regular),
            BackColor=Color.Transparent,UseMnemonic=false,AutoEllipsis=true};
        l.SetBounds(x,y,w,h);parent.Controls.Add(l);return l;
    }
    static Panel Box(Control parent,int x,int y,int w,int h){
        var p=new Panel{BackColor=Card};p.SetBounds(x,y,w,h);parent.Controls.Add(p);return p;
    }
    Button Btn(Control p,string text,int x,int y,int w,Func<Task> act,bool primary=false){
        var b=new Button{BackColor=primary?Blue:Input,ForeColor=primary?Bg:Ink,
            Text=text,FlatStyle=FlatStyle.Flat,Font=new Font("Segoe UI",10,FontStyle.Bold)};
        b.FlatAppearance.BorderSize=0;
        b.SetBounds(x,y,w,40);b.Click+=async(sender,e)=>{
            if(!Enabled)return;
            Enabled=false;
            try{status.Text="Kontrollerer …";await act();}
            catch(ApplicationException ex){status.Text=ex.Message;}
            catch(Exception){status.Text="Start den private portalen og kontroller tilkoblingen.";}
            finally{Enabled=true;}
        };p.Controls.Add(b);return b;
    }
    static TextBox Field(Control p,int y,bool mask){
        var t=new TextBox{BackColor=Input,ForeColor=Ink,UseSystemPasswordChar=mask,Font=new Font("Segoe UI",13)};
        t.SetBounds(26,y,370,36);p.Controls.Add(t);return t;
    }
    static ComboBox Choice(Control p,int x,int w,string[] items){
        var c=new ComboBox{DropDownStyle=ComboBoxStyle.DropDownList,BackColor=Input,ForeColor=Ink,
            FlatStyle=FlatStyle.Flat,Font=new Font("Segoe UI",12)};
        c.SetBounds(x,121,w,38);c.Items.AddRange(items);if(items.Length>0)c.SelectedIndex=0;
        p.Controls.Add(c);return c;
    }
    async Task<Dict> Call(string path,object body){
        using(var content=new StringContent(json.Serialize(body),Encoding.UTF8,"application/json")){
            content.Headers.ContentType.CharSet=null;
            using(var res=await api.PostAsync(path,content)){
                var data=json.Deserialize<Dict>(await res.Content.ReadAsStringAsync());
                if(!res.IsSuccessStatusCode)throw new ApplicationException((string)data["error"]);
                return data;
            }
        }
    }
    static object[] Rows(Dict obj,string key){return ((System.Collections.IEnumerable)obj[key]).Cast<object>().ToArray();}
    ReviewDesk(int port){
        var origin="http://127.0.0.1:"+port;
        api.BaseAddress=new Uri(origin);
        api.DefaultRequestHeaders.Add("X-DRIV","portal");api.DefaultRequestHeaders.Add("Origin",origin);
        ClientSize=new Size(1120,732);FormBorderStyle=FormBorderStyle.FixedSingle;
        Text="DRIV  ·  Privat administrasjon";MaximizeBox=false;BackColor=Bg;
        Put(this,"DRIV",32,19,144,54,26,Blue,true).Font=new Font("Segoe UI",26,FontStyle.Bold|FontStyle.Italic);
        Put(this,"ADMINISTRASJON    /    UTGIVELSER",160,36,550,22,10,Muted,true);
#if DRIV_PORTAL_TEST
        Put(this,"●   Isolert testmiljø",914,33,180,30,11,Green,true);
#else
        Put(this,"●   Privat miljø",929,33,160,30,11,Green,true);
#endif
        status=Put(this,"Logg inn med kontoen som har tilgang til portalen.",32,688,1064,33,11,Muted);
        login=Box(this,350,203,420,306);
        Put(login,"Logg inn",24,22,350,36,18,Ink,true);
        Put(login,"E-post",24,74,355,24,11,Muted);email=Field(login,100,false);
        Put(login,"Engangskode",24,154,355,24,11,Muted);code=Field(login,180,true);
        Btn(login,"Send kode",26,242,170,async()=>{await Call("request",new{email=email.Text});status.Text="Se etter en kode i e-posten.";});
        Btn(login,"Logg inn",208,242,188,Login,true);
    }
    async Task Login(){
        var request=new{email=email.Text,token=code.Text};code.Clear();
        state=await Call("login",request);
        login.Visible=false;Build();
    }
    void Build(){
        if(desk!=null)desk.Dispose();
        desk=Box(this,32,84,1056,584);desk.BackColor=Bg;
        Put(desk,"Godkjenn utgave",0,0,700,46,23,Ink,true);
        Put(desk,(string)state["role"]=="admin"?"Administrator":"Redaktør",754,12,162,29,11,Muted,true);
        Btn(desk,"Logg ut",931,4,125,async()=>{await Call("logout",new{});desk.Dispose();desk=null;review=state=null;
            login.Visible=true;status.Text="Logget ut.";});
        Put(desk,"Signert pakke",1,92,310,24,10,Muted,true);
        Put(desk,"Kanal",327,92,149,24,10,Muted,true);
        package=Choice(desk,2,305,Rows(state,"folders").Cast<string>().ToArray());
        channel=Choice(desk,327,143,new[]{"Beta","Stabil"});
        package.SelectedIndexChanged+=Clear;channel.SelectedIndexChanged+=Clear;
        Btn(desk,"Valider og vis",491,116,161,Review,true);
        var side=Box(desk,684,82,372,499);
        Put(side,"Siste 7 dager",20,18,310,32,15,Ink,true);
        Put(side,"Aktive profiler",20,69,161,24,10,Muted);Put(side,"Feilrapporter",202,69,153,24,10,Muted);
        Put(side,state["active"]+"",20,92,153,50,23,Blue,true);Put(side,state["reports"]+"",202,92,153,50,23,Blue,true);
        Put(side,"Hendelseslogg",20,164,309,35,15,Ink,true);
        int y=212;
        foreach(Dict e in Rows(state,"events").Take(4)){
            Put(side,(string)e["event"],20,y,332,24,10,Ink,true);
            Put(side,DateTimeOffset.FromUnixTimeMilliseconds(Convert.ToInt64(e["at"])).LocalDateTime.ToString("dd.MM.yyyy   HH:mm"),
                20,y+24,322,22,10,Muted);y+=59;
        }
        Put(side,"Kun privat godkjenning",20,450,319,30,11,Green,true);
        Clear(null,null);
    }
    void Clear(object sender,EventArgs e){
        if(preview!=null)preview.Dispose();
        review=null;preview=Box(desk,2,181,650,400);
        Put(preview,"Velg pakke og kanal for å kontrollere filene.",22,26,580,34,12,Muted);
        status.Text="Ingen endringer publiseres fra dette vinduet.";
    }
    string Channel {get{return channel.SelectedIndex==0?"beta":"stable";}}
    async Task Review(){
        var item=await Call("review",new{tag=package.Text,channel=Channel});
        review=item;preview.Dispose();preview=Box(desk,2,181,650,400);
        var routes=Rows(item,"routes");var files=Rows(item,"files");
        bool catalog=(string)item["type"]=="catalog";
        Put(preview,(catalog?"Rutepakke":"Windows")+"  "+item["version"],20,18,376,40,17,Ink,true);
        Put(preview,"✓  Signatur bekreftet",431,25,211,28,11,Green,true);
        var count=catalog?routes.Length+" ruter   /   ":"";
        Put(preview,count+files.Length+" verifiserte filer   /   "+(Convert.ToInt64(item["size"])/1e6).ToString("0.0")+" MB",21,68,606,30,11,Blue);
        int y=122;
        foreach(Dict r in routes.Cast<Dict>().OrderByDescending(x=>(bool)x["stream"]).Take(5)){
            Put(preview,(string)r["title"],20,y,310,27,11,Ink,true);
            Put(preview,Convert.ToDouble(r["km"]).ToString("0.0")+" km    /    "+r["ascent"]+" hm",328,y,180,28,10,Muted);
            Put(preview,(bool)r["stream"]?"Strømming":"Hele ruten",519,y,120,28,10,Blue);
            y+=36;
        }
        if(!catalog)Put(preview,(string)item["notes"],21,122,590,145,11,Ink);
        var current=Rows(state,"live").Cast<Dict>().FirstOrDefault(row=>(string)row["name"]==Channel+"-"+item["type"]);
        bool admin=(string)state["role"]=="admin";
        Put(preview,Rows(item,"changed").Length+" endret   ·   "+Rows(item,"removed").Length+" fjernet",20,344,270,30,10,Muted);
        undo=Btn(preview,"Rull tilbake",310,334,143,()=>Change(true,current));
        approve=Btn(preview,"Godkjenn",466,334,161,()=>Change(false,current),true);
        undo.Enabled=admin&&current!=null&&current["previous"]!=null;
        approve.Enabled=admin&&(current==null||!Equals(current["sha256"],item["sha256"]));
        status.Text="SHA-256    "+item["sha256"];
    }
    async Task Change(bool rollback,Dict current){
        if(review==null || MessageBox.Show(this,rollback?"Velge forrige godkjente utgave?":"Godkjenne "+package.Text+" i "+channel.Text+"?",
            "DRIV",MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
        state=await Call(rollback?"rollback":"approve",new{tag=review["tag"],channel=review["channel"],type=review["type"],
            sha256=review["sha256"],current=current==null?null:current["current"]});
        Build();status.Text="Valget er lagret og loggført privat.";
    }
    protected override void Dispose(bool disposing){if(disposing)api.Dispose();base.Dispose(disposing);}
    [STAThread] public static void Main(string[] args){
        Application.EnableVisualStyles();
#if DRIV_PORTAL_TEST
        using(var form=new ReviewDesk(int.Parse(args[0]))){
            form.Opacity=0;form.ShowInTaskbar=false;
            form.Shown+=async(sender,e)=>{
                try{
                    form.email.Text="admin@example.invalid";form.code.Text=Environment.GetEnvironmentVariable("DRIV_TEST_OTP");
                    await form.Login();await form.Review();
                    using(var image=new Bitmap(form.ClientSize.Width,form.ClientSize.Height)){
                        form.FormBorderStyle=FormBorderStyle.None;form.ClientSize=image.Size;
                        form.DrawToBitmap(image,form.ClientRectangle);
                        image.Save(args[1],System.Drawing.Imaging.ImageFormat.Png);
                    }
                }catch(Exception ex){Console.Error.WriteLine(ex.GetType().Name+" "+ex.Message);Environment.ExitCode=1;}
                finally{form.Close();}
            };Application.Run(form);
        }
#else
        Application.Run(new ReviewDesk(17746));
#endif
    }
}
