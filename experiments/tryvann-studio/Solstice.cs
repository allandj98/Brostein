// DRIV Solstice. Original print panels in flat pattern coordinates, 2:1.
// Build with Windows .NET Framework csc /r:System.Drawing.dll Solstice.cs
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Collections.Generic;
class Solstice {
    static Graphics g; static Random r = new Random(1814);
    const string Snow="FFF1D1", Milk="FFF7E6", Ink="0D1932", Sea="105263", Glaze="77EDD5", Hot="FF540E", Pepper="E12B17", Sky="FFD760";
    static Color C(string h){return ColorTranslator.FromHtml("#"+h);}
    static void Quad(string h,float x,float y,float w,float d){using(var b=new SolidBrush(C(h)))g.FillRectangle(b,x,y,w,d);}
    static void Vert(string h,string k,int start,int end){
        using(var b=new LinearGradientBrush(new Rectangle(0,start-1,2048,end-start+2),C(h),C(k),90f))g.FillRectangle(b,0,start,2048,end-start);
    }
    static void Poly(string h,params float[] pts){
        PointF[] p = new PointF[pts.Length/2];
        for(int i=0;i<p.Length;i++)p[i]=new PointF(pts[i*2],pts[i*2+1]);
        using(var b=new SolidBrush(C(h)))g.FillPolygon(b,p);
    }
    static void Track(string c,float w,params float[] pts){
        PointF[] p = new PointF[pts.Length/2];
        for(int i=0;i<p.Length;i++)p[i]=new PointF(pts[i*2],pts[i*2+1]);
        using(Pen pen=new Pen(C(c),w))g.DrawLines(pen,p);
    }
    static void Label(string label,string col,float x,float y,float w,float h,bool fast=false){
        using(var gp=new GraphicsPath())
        using(var fam=new FontFamily(fast?"Arial Black":"Arial"))
        using(var ink=new SolidBrush(C(col))) {
            gp.AddString(label,fam,fast?0:1,180,new PointF(0,0),StringFormat.GenericTypographic);
            var bb=gp.GetBounds();var sx=w/bb.Width; var sy=h/bb.Height;
            var slant=fast?-.18f*sy:0f;
            using(var m=new Matrix(sx,0,slant,sy,x-bb.X*sx-slant*bb.Bottom,y-bb.Y*sy)){gp.Transform(m);g.FillPath(ink,gp);}
        }
    }
    static void Pine(string col,float x,float y,float h){
        Quad(col,x-h*.021f,y-h*.88f,h*.04f,h*.98f);
        for(int i=0;i<5;i++){
            float w=h*(.081f+i*.025f),v=y-h+i*h*.146f;
            Poly(col,x-w,v+.34f*h,x,v,x+w,v+h*.318f,x+w*.4f,v+h*.285f,x+.49f*w,v+h*.34f,x,v+h*.29f,x-w*.45f,v+.33f*h,x-w*.36f,v+.29f*h);
        }
    }
    static void Artwork(){
        Vert("FF340C","FFA028",0,305);Vert("FFA028","FFDF69",305,544); Vert("126678",Ink,544,1024);
        using(var b=new SolidBrush(C("FFF4B2")))g.FillEllipse(b,1008,142,176,232);
        Poly("FFE383",602,218,830,205,880,214,1054,219,838,226);
        Poly("FFAF37",1136,250,1341,243,1476,257,1250,254);
        // The ridge winds around the entire pattern.
        Poly("F76929",0,346,121,310,208,345,416,255,530,301,669,224,746,264,922,294,985,247,1120,333,1260,220,1303,249,1397,204,1592,322,1748,285,2015,340,2048,346,2048,600,0,600);
        Poly("C13D39",0,423,200,321,362,382,573,279,675,312,762,271,804,278,858,224,991,334,1037,309,1133,355,1263,298,1294,267,1478,281,1581,399,1930,361,2048,423,2048,565,0,565);
        Poly("FFB049",722,298,858,224,823,276,804,266,803,303,781,283);
        Poly("FF6F22",847,260,858,229,928,296,902,290,926,323);
        Poly("794059",0,429,369,365,668,312,774,285,853,334,928,322,1005,356,1111,351,1222,297,1322,276,1362,289,1462,243,1685,354,2048,429,2048,600,0,600);
        Poly("234263",0,480,432,353,601,372,724,338,823,382,922,376,1092,382,1257,331,1414,295,1664,419,1874,366,2048,480,2048,666,0,666);
        // Tryvann mast on the easterly slope.
        Poly(Ink,1229,335,1236,197,1242,193,1250,340);
        Quad(Ink,1236,149,4,83);Quad(Ink,1224,203,29,7);Quad(Ink,1224,221,29,6);Quad(Hot,1236,149,4,10);
        for(int x=0;x<2048;x+=r.Next(4,12)){
            float y=(float)(361+37*Math.Cos(.008*(x-987))+7*Math.Sin(x/21.0));
            Quad(Ink,x,y,16,183);
            Pine(Ink,x,y+2,r.Next(10,55));
        }
        Vert(Ink,"143F54",519,696);
        // The wordmark is a separate screen-print layer, not baked lighting.
        Label("DRIV",Ink,770,410,480,139,true);
        Label("DRIV",Milk,770,403,480,139,true);
        for(int i=0;i<3;i++)Poly(i==2?Glaze:Hot,747-i*24,442,766-i*24,442,748-i*24,503,729-i*24,503);
        Label("N O R G E",Glaze,941,572,166,29);
        Track("578795",2,853,586,913,586);Track("578795",2,1138,586,1199,586);
        // Cut pieces along inside sleeves, cobalt and seafoam binding.
        for(int i=0;i<2;i++){
            GraphicsState state=g.Save();if(i==1){g.TranslateTransform(2048,0);g.ScaleTransform(-1,1);}
            Poly("102740",418,0,528,0,651,262,703,652,656,950,442,1024,338,582);
            Poly(Hot,582,201,644,334,683,583,607,702,630,532);
            Track(Glaze,7,586,80,664,260,711,638,680,858);
            for(int k=0;k<7;k++)Poly("177880",561,654+k*29,659,586+k*29,656,599+k*29,560,666+k*29);
            g.Restore(state);
        }
        // Pocket binding, event insignia, tiny woven tabs and zipper.
        Quad(Ink,665,674,718,323);
        for(int i=-1;i<=1;i++){
            float x=1024+i*225;
            Quad(i==0?"115263":"113854",x-110,696,220,246);
            Quad(Glaze,x-110,692,220,8);Quad("197788",x-110,705,220,6);
            Quad("0F293F",x-110,912,220,33);
            for(int j=0;j<20;j++)Quad("337D86",x-101+j*10.5f,931,6,2);
            if(i==0){
                Poly(Snow,x-55,839,x,756,x+23,793,x+37,772,x+82,839,x+52,839,x+37,817,x+22,839,x,804,x-22,839);
                Label("O S L O",Snow,x-52,856,113,20);
            }else{
                for(int j=0;j<3;j++)Poly(i==-1?Hot:Glaze,x-62+j*37,837,x-41+j*37,837,x-14+j*37,796,x-35+j*37,796);
                Quad(Milk,x-56,872,112,6);
            }
        }
        Quad(Hot,1297,684,45,57);Label("01",Ink,1304,700,28,21);
        Quad(Ink,0,942,2048,82);Quad(Hot,0,961,2048,12);Quad("5CCEC3",0,990,2048,4);
        // Chest and split zip.
        for(int side=0;side<2;side++){
            GraphicsState state=g.Save();g.TranslateTransform(side==0?0:2048,0);if(side==1)g.ScaleTransform(-1,1);
            Poly(Hot,0,17,446,0,377,295,216,356,0,339);
            Poly(Ink,0,340,360,281,442,412,377,604,0,604);
            Track(Milk,11,0,329,350,274);Track(Glaze,10,0,611,370,613);
            Quad(Ink,0,0,10,1024);Quad("8298A2",10,0,3,1024);
            for(int j=0;j<97;j++)Quad("485566",1,j*10,5,4);
            g.Restore(state);
        }
        Label("DRIV",Milk,42,387,256,98,true);Label("OSLO",Milk,1760,392,216,73,true);
        Label("R A C I N G",Glaze,1805,480,135,20);
        Quad(Ink,0,0,2048,61);Quad(Snow,0,55,2048,7);Quad(Hot,0,10,2048,7);
        Quad(Milk,969,86,110,78);Quad("D61639",973,90,102,70);
        Quad(Milk,1000,90,19,70);Quad(Milk,973,115,102,20);
        Quad(Ink,1005,90,9,70);Quad(Ink,973,120,102,10);
    }
    static void Main(string[] args){
        using(Bitmap atlas=new Bitmap(4096,2048,PixelFormat.Format24bppRgb)){
            using(g=Graphics.FromImage(atlas)){
                g.SmoothingMode=SmoothingMode.AntiAlias;g.ScaleTransform(2,2);
                Artwork();
            }
            using(Bitmap dst=new Bitmap(atlas,2048,1024))dst.Save("T_DrivSolstice.png",ImageFormat.Png);
        }
    }
}
