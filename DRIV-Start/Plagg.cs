using System;
using System.Linq;

// The original jersey IDs still control ownership, price and aero.
// Only the rendering boundary sees a different finish.
sealed class CollectionKit {
    internal readonly int Id,BaseId;
    internal readonly string Brand,Model,Shirt,Shorts,Url;
    CollectionKit(int id,string brand,string model,string shirt,string shorts,string url,int baseId=0){
        BaseId=baseId==0?id:baseId;
        Id=id;Brand=brand;Model=model;Shirt=shirt;Shorts=shorts;Url=url;
    }
    internal static readonly CollectionKit[] All={
        new CollectionKit(1,"Pissei","Primapelle Ultra","#F5F3EB","#17191F",
            "https://www.pissei.com/en/man/top/short-sleeve-jerseys/primapelle-ultra-short-sleeve-jersey-812450.html"),
        new CollectionKit(3,"Castelli","Aero Race 7.0","#CD2135","#20171E",
            "https://www.castelli-cycling.com/en-eu/products/aero-race-7-0-jersey-4524005?variant=58603904500096"),
        new CollectionKit(4,"MAAP","Evade Pro Base","#375996","#14253D",
            "https://maap.cc/eu/products/evade-pro-base-jersey-space-blue"),
        new CollectionKit(7,"MAAP","Training","#B9A7DA","#302336",
            "https://maap.cc/products/training-jersey-lavender"),
        new CollectionKit(8,"Pas Normal Studios","Mechanism Pro","#12625E","#29342A",
            "https://pasnormalstudios.com/en-eu/products/mens-mechanism-pro-jersey-petroleum-dark-olive"),
        // All Uno-X finishes use the same Brostein equipment and aero.
        new CollectionKit(2,"Uno-X","Mobility","#E51320","#11131B","https://www.unoxteam.com/",1),
        new CollectionKit(5,"Uno-X","Norge","#DB1028","#11131B","https://www.unoxteam.com/",1),
        new CollectionKit(6,"Uno-X","Danmark","#DB1028","#11131B","https://www.unoxteam.com/",1)
    };
    internal static CollectionKit Find(int id){return Array.Find(All,a=>a.Id==id);}
    internal static bool Matches(int id,int item){
        var set=Find(id);
        return set!=null && set.BaseId==item;
    }
    internal void Preview(int[] render){
        render[3]=render[4]=-(100+Id);
    }
    internal bool Wearing(Rider r){
        return r.Persona==0 && r.Edition[3]==Id && r.Edition[4]==Id && r.Kit[3]==BaseId && r.Kit[4]==BaseId;
    }
}

sealed partial class Rider {
    // Keep a preferred colour even while a different jersey or helmet is worn.
    internal readonly int[] Dye=Enumerable.Repeat(-1,8).ToArray();
    internal readonly int[] Edition=new int[8];
    internal static readonly int[] Basics={4,3,1};
    internal void Wear(int part,int id){
        Kit[part]=id;
        Edition[part]=0;
    }
    internal void Dress(CollectionKit set){
        Wear(3,set.BaseId);Wear(4,set.BaseId);
        Edition[3]=Edition[4]=set.Id;
    }
    internal int[] Appearance(int persona){
        int[] result=(int[])Kit.Clone();
        if(persona==0)foreach(int i in Basics){
            if(Kit[i]==0 && Dye[i]>=0)result[i]=-(0x1000000+Dye[i]);
            else if(Edition[i]>0 && CollectionKit.Matches(Edition[i],Kit[i]))result[i]=-(100+Edition[i]);
        }
        return result;
    }
    // Optional final line keeps earlier profiles readable. -1 means factory finish.
    string Colours(){
        return string.Join(",",new[]{Dye[4],Dye[3],Dye[1],Edition[3],Edition[4]});
    }
    void ReadColours(string line){
        var values=line.Split(',');
        if(values.Length!=5)return;
        for(int i=0;i<values.Length;i++){
            int n;if(!int.TryParse(values[i],out n))continue;
            if(i<3){
                if(n>=0&&n<=0xFFFFFF)Dye[Basics[i]]=n;
            }else if(CollectionKit.Matches(n,Kit[i]))Edition[i]=n;
        }
    }
}
