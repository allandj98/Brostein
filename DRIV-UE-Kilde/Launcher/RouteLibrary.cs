using System;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Globalization;

sealed partial class Window {
    const int PageSize=6;
    string country="";
    static readonly StringComparer ByName=StringComparer.Create(CultureInfo.GetCultureInfo("nb-NO"),true);

    // Keep the signed catalogue in its original order, including ties and
    // any future routes from the live feed. Only reorder the visible view.
    internal static CourseCard[] Ordered(CourseCard[] all,string folder,string order){
        var rows=all.Where(r=>folder=="" || r.country==folder);
        switch(order){
            case "shortest":return rows.OrderBy(r=>r.km).ToArray();
            case "climb":return rows.OrderByDescending(r=>r.ascent).ToArray();
            case "leastClimb":return rows.OrderBy(r=>r.ascent).ToArray();
            case "name":return rows.OrderBy(r=>r.title,ByName).ToArray();
            case "nameReverse":return rows.OrderByDescending(r=>r.title,ByName).ToArray();
            default:return rows.OrderByDescending(r=>r.km).ToArray();
        }
    }
    CourseCard[] VisibleRoutes(){return Ordered(s.current.routes,country,s.prefs.routeOrder);}
    void Page(int n){
        if(busy)return;
        page=n;msg="";
        if(n==1)ScrollList(0);
        Invalidate();
    }
    void OpenFolder(string folder){
        if(busy)return;
        country=folder;offset=0;msg="";
        var list=VisibleRoutes();
        if(list.Length!=0)id=list[0].id;
        Invalidate();
    }
    void ChangeOrder(string order){
        if(busy)return;
        s.prefs.routeOrder=order;
        offset=0;msg="";
        try{s.Save();}
        catch(IOException){msg="Kunne ikke lagre sorteringen.";}
        catch(UnauthorizedAccessException){msg="Kunne ikke lagre sorteringen.";}
        Invalidate();
    }
    void ScrollList(int n){
        offset=Math.Max(0,Math.Min(VisibleRoutes().Length-PageSize,offset+n));
        Invalidate();
    }
    void SelectRoute(CourseCard choice){
        if(busy)return;
        int i=Array.IndexOf(VisibleRoutes(),choice);
        if(i<0)return;
        id=choice.id;msg="";
        if(i<offset)offset=i;
        if(i>=offset+PageSize)offset=i+1-PageSize;
        Invalidate();
    }
    void StepRoute(int delta){
        var list=VisibleRoutes();
        if(list.Length==0)return;
        int i=Array.IndexOf(list,R);
        if(i<offset||i>=offset+PageSize)i=offset;
        else i+=delta;
        SelectRoute(list[Math.Max(0,Math.Min(list.Length-1,i))]);
    }
    void Folder(int x,int w,string name){
        bool chosen=country==name;
        int count=s.current.routes.Count(row=>name=="" || row.country==name);
        var bounds=new Rectangle(x,91,w,49);
        if(!busy)actions.Add(Tuple.Create(bounds,(Action)(()=>OpenFolder(name))));
        Rect(x,91,w,49,chosen?Color.FromArgb(22,60,87):bounds.Contains(cursor)?line:navy);
        if(chosen)Rect(x,137,w,3,cyan);
        var tone=chosen?cyan:fog;
        using(var pen=new Pen(tone,1.7f)){
            int l=x+14,t=108;
            g.DrawPolygon(pen,new[]{new Point(l,t),new Point(l+7,t),new Point(l+10,t+3),
                new Point(l+19,t+3),new Point(l+19,t+15),new Point(l,t+15)});
            g.DrawLine(pen,l,t+5,l+19,t+5);
        }
        TextAt(name==""?"Alle":name,x+40,91,w-70,48,16,chosen?cyan:white,true);
        TextAt(count.ToString(),x+w-36,92,24,46,14,tone,true,2);
    }
    void SortChoice(int x,int w,string label,string ascending,string descending,bool startDown){
        string order=s.prefs.routeOrder;
        bool active=order==ascending||order==descending,desc=order==descending;
        var area=new Rectangle(x,150,w,37);
        string next=active?(desc?ascending:descending):(startDown?descending:ascending);
        if(!busy)actions.Add(Tuple.Create(area,(Action)(()=>ChangeOrder(next))));
        if(active||area.Contains(cursor))Rect(x,150,w,37,active?Color.FromArgb(19,48,72):navy);
        var tone=active?cyan:area.Contains(cursor)?white:fog;
        TextAt(label,x+4,150,w-25,37,15,tone,true,1);
        int cx=x+w-17;
        using(var pen=new Pen(tone,1.8f)){
            if(active){
                int sign=desc?1:-1;
                g.DrawLine(pen,cx,168-sign*6,cx,168+sign*6);
                g.DrawLines(pen,new[]{new Point(cx-5,168+sign),new Point(cx,168+sign*6),new Point(cx+5,168+sign)});
            }else{
                g.DrawLines(pen,new[]{new Point(cx-4,166),new Point(cx,162),new Point(cx+4,166)});
                g.DrawLines(pen,new[]{new Point(cx-4,170),new Point(cx,174),new Point(cx+4,170)});
            }
        }
    }
    void Library(){
        Folder(32,123,"");Folder(163,140,"Norge");Folder(311,141,"Belgia");Folder(460,143,"Spania");
        SortChoice(32,108,"Lengde","shortest","longest",true);
        SortChoice(146,110,"Stigning","leastClimb","climb",false);
        SortChoice(262,91,"Navn","name","nameReverse",false);
        var list=VisibleRoutes();
        if(list.Length==0){
            TextAt("Ingen ruter i "+country+" ennå",32,281,1056,55,27,white,true,1);
            TextAt("Nye ruter vises her når de er tilgjengelige.",32,336,1056,36,17,fog,false,1);
            Button("Vis alle ruter",450,396,220,48,()=>OpenFolder(""),2,16);
            return;
        }
        TextAt((offset+1)+"–"+Math.Min(offset+PageSize,list.Length)+" av "+list.Length,364,150,135,37,15,fog,false,2);
        if(offset>0)Button("↑",519,150,39,37,()=>ScrollList(-PageSize),0,20);
        if(offset+PageSize<list.Length)Button("↓",564,150,39,37,()=>ScrollList(PageSize),0,20);
        int y=198;
        foreach(var row in list.Skip(offset).Take(PageSize)){
            var area=new Rectangle(32,y,571,66);
            if(!busy)actions.Add(Tuple.Create(area,(Action)(()=>SelectRoute(row))));
            bool sel=row.id==id;
            Rect(32,y,571,66,sel?Color.FromArgb(22,60,87):area.Contains(cursor)?line:navy);
            Photo(row,42,y+7,93,52);
            if(sel)Rect(32,y,4,66,cyan);
            TextAt(row.title,148,y+4,293,30,18,white,true);
            TextAt((country==""?row.country:row.region)+"  ·  "+row.km.ToString("0.##")+" km  ·  "+row.ascent+" hm",148,y+32,290,26,14,fog);
            TextAt(Status(row),440,y+6,151,26,14,sel?cyan:mint,true,2);
            TextAt(SizeOf(row),440,y+33,151,26,13,fog,false,2);
            y+=73;
        }
        Details(list.FirstOrDefault(c=>c.id==id)??list[0]);
    }
}
