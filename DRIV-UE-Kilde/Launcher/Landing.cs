using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Threading.Tasks;
using System.Windows.Forms;

sealed partial class Window {
    bool hasIdentity;
    void Landing(){
        if(poster!=null)Cover(poster,163,0,1120,630);
        else Photo(R,160,0,1120,630);
        var dark=Color.FromArgb(5,15,28);
        Rect(0,0,166,630,dark);
        using(var layer=new LinearGradientBrush(new Rectangle(164,0,660,630),dark,Color.Transparent,0f)){
            layer.InterpolationColors=new ColorBlend{Positions=new[]{0f,.32f,.7f,1f},
                Colors=new[]{dark,Color.FromArgb(236,dark),Color.FromArgb(76,dark),Color.FromArgb(0,dark)}};
            g.FillRectangle(layer,164,0,660,630);
        }
        Shade(new Rectangle(0,444,1120,186),Color.FromArgb(0,dark),Color.FromArgb(143,dark),90);
        Logo(69,151,79);
        bool selected=hasIdentity&&!guestOnce;
        using(var pen=new Pen(selected?mint:fog,2)){
            g.DrawEllipse(pen,79,271,12,12);
            g.DrawArc(pen,73,287,24,17,184,172);
        }
        TextAt(selected?profile:"Gjest",110,261,266,43,23,white,true);
        var start=new Rectangle(72,329,306,66);
        if(!busy)actions.Add(Tuple.Create(start,(Action)(()=>Page(1))));
        Color fill=busy?line:start.Contains(cursor)?white:cyan;
        using(var path=new GraphicsPath()){
            path.AddArc(72,329,20,20,180,90);path.AddArc(358,329,20,20,270,90);
            path.AddArc(358,375,20,20,0,90);path.AddArc(72,375,20,20,90,90);path.CloseFigure();
            using(var b=new SolidBrush(fill))g.FillPath(b,path);
        }
        TextAt(busy?"Gjør klar …":"Velg rute",94,328,210,66,25,busy?fog:ink,true);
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
        TextAt(selected?"Velg gjest":hasIdentity?"Velg "+profile:"Logg inn",72,405,306,46,17,
            login.Contains(cursor)?cyan:fog,true,1);
        var gear=new Rectangle(1041,23,50,50);
        if(!busy)actions.Add(Tuple.Create(gear,(Action)Settings));
        using(var brush=new SolidBrush(Color.FromArgb(gear.Contains(cursor)?246:168,ink)))g.FillEllipse(brush,gear);
        using(var pen=new Pen(white,2)){
            g.DrawEllipse(pen,1056,38,20,20);g.DrawEllipse(pen,1062,44,8,8);
            for(int i=0;i<8;i++){
                double a=i*Math.PI/4;float dx=(float)Math.Cos(a),dy=(float)Math.Sin(a);
                g.DrawLine(pen,1066+dx*10,48+dy*10,1066+dx*13,48+dy*13);
            }
        }
        if(msg!="")TextAt(msg,70,471,486,72,16,white);
        else if(!busy && s.LiveStatus!="")TextAt(s.LiveStatus,74,552,410,32,14,fog);
    }
    void Account(){
        DrivCloud.Open(this);
        guestOnce=false;
        Run(DrivCloud.Sync,"");
    }
    void SignIn(){
        bool create=!File.Exists(Path.Combine(DrivCloud.Home,"local-user.dat"));
        using(var dialog=new Form{Text="DRIV",StartPosition=FormStartPosition.CenterParent,
            ClientSize=new Size(418,365),FormBorderStyle=FormBorderStyle.FixedDialog,
            ShowInTaskbar=false,BackColor=ink,ForeColor=white,MinimizeBox=false,MaximizeBox=false,
            Font=new Font("Segoe UI",11)}){
            var title=new Label{Text=create?"Opprett lokal profil":"Logg inn",Font=new Font("Segoe UI Semibold",19),
                Bounds=new Rectangle(27,18,365,45)};
            var name=new TextBox{Bounds=new Rectangle(32,104,353,34),MaxLength=32};
            var pass=new TextBox{Bounds=new Rectangle(32,178,353,34),UseSystemPasswordChar=true,MaxLength=128};
            var err=new Label{Bounds=new Rectangle(29,219,362,51),ForeColor=Color.FromArgb(255,181,149),Font=new Font("Segoe UI",10)};
            var ok=new Button{Text=create?"Opprett og logg inn":"Logg inn",Bounds=new Rectangle(32,272,353,49),
                FlatStyle=FlatStyle.Flat,BackColor=cyan,ForeColor=ink};
            var hint=new Label{Text="Huskes på denne Windows-brukeren",Bounds=new Rectangle(29,329,360,27),
                ForeColor=fog,TextAlign=ContentAlignment.TopCenter,Font=new Font("Segoe UI",9)};
            dialog.Controls.AddRange(new Control[]{title,new Label{Text="Brukernavn",ForeColor=fog,Bounds=new Rectangle(29,75,350,25)},name,
                new Label{Text=create?"Passord (minst 8 tegn)":"Passord",ForeColor=fog,Bounds=new Rectangle(29,149,350,25)},pass,err,ok,hint});
            dialog.AcceptButton=ok;
            bool pending=false;
            dialog.FormClosing+=(a,b)=>{if(pending)b.Cancel=true;};
            ok.Click+=async(a,b)=>{
                if(pending)return;
                pending=true;ok.Enabled=false;err.Text="";
                string user=name.Text.Trim(),secret=pass.Text;pass.Clear();
                try{
                    await Task.Run(()=>DrivCloud.EnterLocal(user,secret,create));
                    pending=false;dialog.DialogResult=DialogResult.OK;
                }catch(Exception ex){
                    err.Text=ex is ApplicationException?ex.Message:"Kunne ikke åpne profilen. Prøv igjen.";
                    pass.Focus();
                }finally{pending=false;ok.Enabled=true;secret=null;}
            };
            if(dialog.ShowDialog(this)==DialogResult.OK){guestOnce=false;Run(DrivCloud.Sync,"");}
        }
    }
}
