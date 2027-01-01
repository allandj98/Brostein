using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Threading.Tasks;
using System.Windows.Forms;

sealed partial class Window {
    bool hasIdentity;
    string L(string no,string en){return s.prefs.english?en:no;}
    string ReleaseVersion { get {return Environment.GetEnvironmentVariable("DRIV_RELEASE_VERSION")??"0.5.1.0";} }
    void ChangeLanguage(){
        s.prefs.english=!s.prefs.english;
        try{s.Save();}catch(Exception){msg=L("Kunne ikke lagre språk.","Could not save language.");}
        Invalidate();
    }
    void Landing(){
        if(poster!=null)Cover(poster,163,0,1120,630);
        else Photo(R,160,0,1120,630);
        var dark=ink;
        Rect(0,0,166,630,dark);
        using(var layer=new LinearGradientBrush(new Rectangle(164,0,660,630),dark,Color.Transparent,0f)){
            layer.InterpolationColors=new ColorBlend{Positions=new[]{0f,.32f,.7f,1f},
                Colors=new[]{dark,Color.FromArgb(236,dark),Color.FromArgb(76,dark),Color.FromArgb(0,dark)}};
            g.FillRectangle(layer,164,0,660,630);
        }
        Shade(new Rectangle(0,444,1120,186),Color.FromArgb(0,dark),Color.FromArgb(143,dark),90);
        Logo(68,142,320);
        TextAt("v"+ReleaseVersion+"    /    "+L("LUKKET BETA","CLOSED BETA"),74,211,372,28,13,positive,true);
        bool selected=hasIdentity&&!guestOnce;
        using(var pen=new Pen(selected?positive:fog,2)){
            g.DrawEllipse(pen,79,271,12,12);
            g.DrawArc(pen,73,287,24,17,184,172);
        }
        TextAt(selected?profile:L("Gjest","Guest"),110,261,266,43,23,paper,true);
        var start=new Rectangle(72,329,306,66);
        if(!busy)actions.Add(Tuple.Create(start,(Action)(()=>Play(s.DefaultStream(id)))));
        Pill(start,busy?line:start.Contains(cursor)?Color.White:positive,start.Height);
        TextAt(busy?L("Gjør klar …","Preparing …"):L("Sykle alene","Ride solo"),95,328,217,66,24,busy?fog:ink,true);
        if(!busy)using(var pen=new Pen(ink,2.6f)){
            pen.LineJoin=LineJoin.Round;pen.StartCap=pen.EndCap=LineCap.Round;
            g.DrawLine(pen,321,362,349,362);
            g.DrawLines(pen,new[]{new Point(338,351),new Point(349,362),new Point(338,373)});
        }
        var login=new Rectangle(72,404,306,48);
        if(!busy)actions.Add(Tuple.Create(login,(Action)(()=>{
            if(hasIdentity){guestOnce=!guestOnce;Invalidate();}
            else SignIn();
        })));
        TextAt(selected?L("Velg gjest","Use guest"):hasIdentity?L("Velg ","Use ")+profile:L("Logg inn / opprett profil","Log in / create profile"),72,405,306,46,17,
            login.Contains(cursor)?paper:fog,true,1);
        Button(L("Ruter","Routes"),72,465,144,46,()=>Page(1),2,16);
        if(File.Exists(GroupHelper)){
            Button(L("Fellestur","Group ride"),225,465,153,46,GroupRide,2,16);
            Button(L("Bli med med kode","Join with code"),393,465,209,46,()=>GroupRide(true,null),2,16);
        }
        Button(L("Venner","Friends"),516,27,111,42,Friends51,0);
        Button(L("Rapporter feil","Report issue"),342,27,164,42,Issue51,0);
        Button(L("Nytt","News"),637,27,98,42,()=>Page(2),0);
        Button(L("Konto og synk","Account & sync"),744,27,175,42,Account,0);
        Button(L("EN","NO"),928,27,89,42,ChangeLanguage,0);
        var gear=new Rectangle(1041,23,50,50);
        if(!busy)actions.Add(Tuple.Create(gear,(Action)Settings));
        using(var brush=new SolidBrush(Color.FromArgb(gear.Contains(cursor)?246:168,ink)))g.FillEllipse(brush,gear);
        using(var pen=new Pen(paper,2)){
            g.DrawEllipse(pen,1056,38,20,20);g.DrawEllipse(pen,1062,44,8,8);
            for(int i=0;i<8;i++){
                double a=i*Math.PI/4;float dx=(float)Math.Cos(a),dy=(float)Math.Sin(a);
                g.DrawLine(pen,1066+dx*10,48+dy*10,1066+dx*13,48+dy*13);
            }
        }
        string condition=Environment.GetEnvironmentVariable("DRIV_UPDATE_STATUS")??"";
        if(msg!="")TextAt(msg,70,531,820,61,16,paper);
        else if(!busy){
            TextAt(s.LiveStatus!=""?s.LiveStatus:Notice(condition),74,548,560,32,14,fog);
            TextAt(L("Velg rulle og rute i spillet","Choose sensors and route in game"),74,575,550,30,14,fog);
        }
    }
    void Account(){
        DrivCloud.Open(this);
        guestOnce=false;
        Run(DrivCloud.Sync,"");
    }
    void SignIn(){
        bool create=!File.Exists(Path.Combine(DrivCloud.Home,"local-user.dat"));
        using(var dialog=new Form{Text="Brostein",Icon=Icon,StartPosition=FormStartPosition.CenterParent,
            ClientSize=new Size(418,365),FormBorderStyle=FormBorderStyle.FixedDialog,
            ShowInTaskbar=false,BackColor=ink,ForeColor=paper,MinimizeBox=false,MaximizeBox=false,
            Font=new Font("Segoe UI",11)}){
            var title=new Label{Text=create?L("Opprett lokal profil","Create local profile"):L("Logg inn","Log in"),Font=new Font("Segoe UI Semibold",19),
                Bounds=new Rectangle(27,18,365,45)};
            var name=new TextBox{BackColor=surface,ForeColor=paper,Bounds=new Rectangle(32,104,353,34),MaxLength=32};
            var pass=new TextBox{BackColor=surface,ForeColor=paper,Bounds=new Rectangle(32,178,353,34),UseSystemPasswordChar=true,MaxLength=128};
            var err=new Label{Bounds=new Rectangle(29,219,362,51),ForeColor=Color.FromArgb(255,181,149),Font=new Font("Segoe UI",10)};
            var ok=new Button{Text=create?L("Opprett og logg inn","Create and log in"):L("Logg inn","Log in"),Bounds=new Rectangle(32,272,353,49),
                FlatStyle=FlatStyle.Flat,BackColor=paper,ForeColor=ink};
            var hint=new CheckBox{Checked=true,Text=L("Husk meg på denne PC-en","Remember me on this PC"),Bounds=new Rectangle(32,328,350,28),
                ForeColor=fog,TextAlign=ContentAlignment.MiddleLeft,Font=new Font("Segoe UI",9)};
            dialog.Controls.AddRange(new Control[]{title,new Label{Text=L("Brukernavn","User name"),ForeColor=fog,Bounds=new Rectangle(29,75,350,25)},name,
                new Label{Text=create?L("Passord (minst 8 tegn)","Password (at least 8 characters)"):L("Passord","Password"),ForeColor=fog,Bounds=new Rectangle(29,149,350,25)},pass,err,ok,hint});
            dialog.AcceptButton=ok;
            bool pending=false;
            dialog.FormClosing+=(a,b)=>{if(pending)b.Cancel=true;};
            ok.Click+=async(a,b)=>{
                if(pending)return;
                pending=true;ok.Enabled=hint.Enabled=false;err.Text="";
                bool remember=hint.Checked;
                string user=name.Text.Trim(),secret=pass.Text;pass.Clear();
                try{
                    await Task.Run(()=>DrivCloud.EnterLocal(user,secret,create,remember));
                    pending=false;dialog.DialogResult=DialogResult.OK;
                }catch(Exception ex){
                    err.Text=ex is ApplicationException?ex.Message:"Kunne ikke åpne profilen. Prøv igjen.";
                    pass.Focus();
                }finally{pending=false;ok.Enabled=hint.Enabled=true;secret=null;}
            };
            if(dialog.ShowDialog(this)==DialogResult.OK){guestOnce=false;Run(DrivCloud.Sync,"");}
        }
    }
}
