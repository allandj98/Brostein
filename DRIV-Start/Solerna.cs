using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Web.Script.Serialization;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using Shape=System.Windows.Shapes.Path;

sealed partial class Course {
    internal const string Island="Solerna Island",FreeId="solerna-11";
    // Mirrors FSolernaGraph::Free and the ten slots in the UE route menu.
    const int FirstIsland=11,IslandCount=10;
    internal bool IsFree {get{return Id==FreeId||Id=="oslo-free";}}
    internal bool IsIsland {get{return Region==Island;}}
    internal IslandCard Atlas;
    internal sealed class IslandCard {
        public int id {get;set;}
        public string title {get;set;}
        public string type {get;set;}
        public string description {get;set;}
        public int length {get;set;}
        public int ascent {get;set;}
        public int networkMetres {get;set;}
        public double[][] xyz {get;set;}
        public double[][][] lines {get;set;}
    }
    internal static bool IslandId(string route){
        const string prefix="solerna-";
        int n;
        return route!=null&&route.StartsWith(prefix,StringComparison.Ordinal)&&
            int.TryParse(route.Substring(prefix.Length),NumberStyles.None,CultureInfo.InvariantCulture,out n)&&
            n>=FirstIsland&&n<FirstIsland+IslandCount&&route==prefix+n.ToString(CultureInfo.InvariantCulture);
    }
    // This local world needs the new Unreal module and the road graph together.
    // Never substitute a cached download for the earlier, linear Solara routes.
    bool IslandInstalled {get{return Atlas!=null&&Installed(Project)&&File.Exists(Data)&&
        File.Exists(Path.Combine(Path.GetDirectoryName(Data),"roads.bin"));}}
    static bool ValidLine(double[][] line,int dimensions){
        return line!=null&&line.Length>=2&&line.Length<=20000&&
            line.All(p=>p!=null&&p.Length==dimensions&&p.All(v=>Math.Abs(v)<=1000000));
    }
    static string IslandCaption(string label,int limit){
        if(string.IsNullOrWhiteSpace(label)||label.Length>limit||label.Any(char.IsControl))
            throw new InvalidDataException("Ugyldig tekst i øykartet.");
        return label;
    }
    internal static List<Course> IslandRoutes(string project){
        var file=Path.Combine(project,"Content","DrivData","Solerna","menu.json");
        const int max=8*1024*1024;
        try{
            if(!File.Exists(file)||new FileInfo(file).Length>max)return new List<Course>();
            var json=new JavaScriptSerializer{MaxJsonLength=max,RecursionLimit=12};
            var cards=json.Deserialize<IslandCard[]>(File.ReadAllText(file));
            if(cards==null||cards.Length!=IslandCount||cards.Any(c=>c==null))
                throw new InvalidDataException("Ufullstendig øykart.");
            var atlas=cards.FirstOrDefault(c=>c.id==FirstIsland);
            if(atlas==null||atlas.lines==null||atlas.lines.Length==0||atlas.lines.Any(l=>!ValidLine(l,2)))
                throw new InvalidDataException("Mangler veinett.");
            var routes=new List<Course>();
            var ids=new HashSet<int>();
            foreach(var c in cards){
                if(!ids.Add(c.id)||c.id<FirstIsland||c.id>=FirstIsland+IslandCount||!ValidLine(c.xyz,3)||c.ascent<0||c.ascent>c.length||
                    c.length>1000000||(c.id==FirstIsland?c.length!=0:c.length<10))throw new InvalidDataException("Ugyldig øyrute.");
                string number=c.id.ToString(CultureInfo.InvariantCulture);
                routes.Add(new Course{
                    Id="solerna-"+number,Title=IslandCaption(c.title,60),Region=Island,Type=IslandCaption(c.type,25),
                    Description=IslandCaption(c.description,220),Project=project,Photo="solerna-"+number,Data=file,
                    Params=" -Solara="+number+" -RideNow",Length=c.length,Ascent=c.ascent,Atlas=atlas,
                    East=c.xyz.Select(p=>p[0]).ToArray(),North=c.xyz.Select(p=>p[1]).ToArray(),
                    curve=c.xyz.Select(p=>p[2]).ToArray()
                });
            }
            return routes;
        }catch(Exception ex){
            // Missing or partially regenerated local files must not block Oslo or Solara.
            if(!(ex is IOException||ex is InvalidDataException||ex is UnauthorizedAccessException||
                ex is ArgumentException||ex is InvalidOperationException||ex is OverflowException||
                ex is FormatException||ex is InvalidCastException))throw;
            System.Diagnostics.Trace.WriteLine("DRIV Solerna: "+ex.Message);
            return new List<Course>();
        }
    }
}

partial class Driv {
    sealed class IslandRelief {
        public double l {get;set;}
        public double t {get;set;}
        public double size {get;set;}
        internal BitmapImage Image;
    }
    IslandRelief islandRelief;
    bool reliefChecked;
    IslandRelief ReadRelief(string project){
        if(reliefChecked)return islandRelief;
        reliefChecked=true;
        try{
            string path=Path.Combine(project,"Route","Solerna","atlas");
            if(!File.Exists(path+".png")||!File.Exists(path+"-bounds.json"))return null;
            var bounds=new JavaScriptSerializer{MaxJsonLength=1024}.Deserialize<IslandRelief>(File.ReadAllText(path+"-bounds.json"));
            if(bounds==null||!(Math.Abs(bounds.l)<50000&&Math.Abs(bounds.t)<50000&&bounds.size>1000&&bounds.size<100000))return null;
            var image=new BitmapImage();image.BeginInit();image.CacheOption=BitmapCacheOption.OnLoad;
            image.UriSource=new Uri(path+".png");image.DecodePixelWidth=860;image.EndInit();image.Freeze();
            bounds.Image=image;islandRelief=bounds;
        }catch(Exception ex){
            if(!(ex is IOException||ex is ArgumentException||ex is FormatException||ex is InvalidOperationException||
                ex is UnauthorizedAccessException||ex is NotSupportedException||ex is OverflowException))throw;
        }
        return islandRelief;
    }
    static void IslandControls(Canvas panel){
        Box(panel,33,487,687,82,"#1C2933",12);
        Box(panel,51,506,61,44,"#304451",7);
        Center(panel,"1 – 4",51,506,61,44,18,Teal,700);
        Label(panel,"Velg vei i krysset",126,515,17,Text,600);
        Box(panel,348,506,44,44,"#304451",7);
        Center(panel,"U",348,506,44,44,18,Teal,700);
        Label(panel,"Snu i neste kryss",407,515,17,Text,600);
    }
    void IslandMap(Canvas p,Course r,bool compact){
        var coast=r.Atlas.xyz;
        double x=coast.Min(a=>a[0]),y=coast.Min(a=>a[1]);
        double w=coast.Max(a=>a[0])-x,h=coast.Max(a=>a[1])-y;
        bool small=p.Width<100;
        double fit=Math.Min((p.Width-8)/Math.Max(1,w),(small?42:compact?230:244)/Math.Max(1,h));
        double ox=p.Width*.5-(x+w*.5)*fit,oy=(small?25:compact?136:146)-(y+h*.5)*fit;
        Func<double,double,Point> project=(a,b)=>new Point(ox+a*fit,oy+b*fit);
        p.Background=B("#082639");
        var relief=ReadRelief(r.Project);
        if(relief!=null){
            var origin=project(relief.l,relief.t);
            double span=relief.size*fit;
            Put(p,new Image{Source=relief.Image,Width=span,Height=span},origin.X,origin.Y);
        }else{
            var shape=new StreamGeometry();
            using(var c=shape.Open()){
                c.BeginFigure(project(coast[0][0],coast[0][1]),true,true);
                for(int i=1;i<coast.Length;i++)c.LineTo(project(coast[i][0],coast[i][1]),true,false);
            }
            Put(p,new Shape{Data=shape,Fill=Fade("#387D77","#214956"),Stroke=B("#278589"),
                StrokeThickness=small?2:10,StrokeLineJoin=PenLineJoin.Round},0,0);
        }
        var roads=new StreamGeometry();
        using(var c=roads.Open())foreach(var road in r.Atlas.lines){
            c.BeginFigure(project(road[0][0],road[0][1]),false,false);
            for(int i=1;i<road.Length;i++)c.LineTo(project(road[i][0],road[i][1]),true,false);
        }
        Put(p,new Shape{Data=roads,Stroke=B("#66112029"),StrokeThickness=small?.9:3.8,StrokeLineJoin=PenLineJoin.Round},0,0);
        Put(p,new Shape{Data=roads,Stroke=B(r.IsFree?"#FAFFED":"#B5DCEBEB"),StrokeThickness=small?.6:r.IsFree?1.85:1.4,StrokeLineJoin=PenLineJoin.Round},0,0);
        var pts=new Point[r.East.Length];
        for(int i=0;i<pts.Length;i++)pts[i]=project(r.East[i],r.North[i]);
        if(!r.IsFree){
            var path=new StreamGeometry();
            using(var c=path.Open()){
                c.BeginFigure(pts[0],false,false);
                for(int i=1;i<pts.Length;i++)c.LineTo(pts[i],true,false);
            }
            Put(p,new Shape{Data=path,Stroke=B("#D7111D25"),StrokeThickness=small?2.8:7,StrokeLineJoin=PenLineJoin.Round},0,0);
            Put(p,new Shape{Data=path,Stroke=B(Lime),StrokeThickness=small?1.7:4.2,StrokeLineJoin=PenLineJoin.Round},0,0);
        }
        if(compact)return;
        var peak=project(0,0);
        Box(p,peak.X,peak.Y,Math.Max(0,544-peak.X),1,"#B9F7F9FB");
        Box(p,peak.X-3,peak.Y-3,6,6,Text,3);
        Label(p,"Monte Solerna",558,peak.Y-26,18,Text,650);
        Label(p,"2 200 moh.",558,peak.Y-1,16,Teal,600);
        var start=pts[0];
        if((start-project(coast[0][0],coast[0][1])).Length<1){
            Box(p,161,start.Y,Math.Max(0,start.X-161),1,"#B9F7F9FB");
            Label(p,"Porto Sole",34,start.Y-16,19,Text,650);
        }
        var f=pts.Last();
        Box(p,pts[0].X-7,pts[0].Y-7,14,14,Ink,7,Text);
        Box(p,pts[0].X-4,pts[0].Y-4,8,8,Lime,4);
        if(!r.IsFree&&(pts[0]-f).Length>15){
            Box(p,f.X-6,f.Y-6,12,12,Lime,6,Ink);
            PathIcon(p,f.X-2,f.Y-19,Flag,Lime,2,.8);
        }
        marker=Box(p,0,0,14,14,Text,7,Ink);marker.Visibility=Visibility.Hidden;mapPoints=pts;
    }
}
