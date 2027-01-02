using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;

partial class Driv {
    static readonly string[] EquipmentGroups={"Sykler","Hjelmer","Briller","Trøyer","Bukser","Hansker","Sokker","Sko"};
    static readonly int[] AvatarIds={0,1,6,7,8};
    static bool AvatarAllowed(int i){return AvatarIds.Contains(i)&&Ryttervalg.Valid(i);}

    // Each bike includes its own wheels. No store or separate wheel options.
    static string BikeMass(RideBike bike){return bike.Kg.ToString("0.##",nb)+" kg";}
    sealed class Option {
        public string id,category,name,detail,price,color;
        public bool owned,active;
        internal int Slot,Index;
    }
    Option Choice(int slot,int index,string category,string name,string detail,string color,
                  bool owned,bool active,string condition=""){
        string key=slot==12?"set":slot==13?"avatar":slot.ToString(dinv);
        return new Option{id=key+":"+index,category=category,name=name,detail=detail,
            price=owned?"":condition,owned=owned,active=active,color=color,Slot=slot,Index=index};
    }
    IEnumerable<Option> Options(){
        foreach(int i in AvatarIds){
            if(!AvatarAllowed(i))continue;
            bool unlocked=Ryttervalg.Unlocked(career,i);
            yield return Choice(13,i,"Ryttere",Ryttervalg.Names[i],Ryttervalg.Goal(career,i),
                unlocked?"#B5ED73":"#8591A2",unlocked,rider.Persona==i,Ryttervalg.Progress(career,i));
        }
        for(int i=0;i<RideBike.All.Length;i++){
            var bike=RideBike.All[i];
            yield return Choice(0,i,EquipmentGroups[0],bike.Name,BikeMass(bike)+" · "+kit[0,i].Detail,
                kit[0,i].A,true,rider.Kit[0]==i);
        }
        for(int slot=1;slot<8;slot++){
            for(int i=0;i<(slot==1?10+TeamHelmets.Length:10);i++){
                var outfit=i>=10?TeamHelmets[i-10]:kit[slot,i];
                bool custom=i==0&&Rider.Basics.Contains(slot)&&rider.Dye[slot]>=0;
                bool active=i==rider.Kit[slot]&&rider.Persona==0&&rider.Edition[slot]==0;
                yield return Choice(slot,i,EquipmentGroups[slot],custom?"Egen farge":outfit.Label,outfit.Detail,
                    custom?"#"+rider.Dye[slot].ToString("X6"):outfit.A,true,active);
            }
        }
        // set:0 pairs the existing Brostein items without a collection finish.
        yield return Choice(12,0,"Sykkeltøy","Brostein","Trøye og bukse",kit[3,1].A,true,
            rider.Persona==0 && rider.Kit[3]==1 && rider.Kit[4]==1 &&
            rider.Edition[3]==0 && rider.Edition[4]==0);
        foreach(var set in CollectionKit.All)
            yield return Choice(12,set.Id,"Sykkeltøy",set.Brand+" "+set.Model,"Trøye og bukse",set.Shirt,
                true,set.Wearing(rider));
    }
    void EquipmentState(Dictionary<string,object> state){
        if(!AvatarAllowed(rider.Persona))rider.Persona=0;
        state["equipment"]=Options().ToList();
        state["kg"]=rider.Kg.ToString("0.0",dinv);
        state["cm"]=rider.Kit[8].ToString(dinv);
        state["body"]=rider.Kit[9].ToString(dinv);
        state["avatar"]=Ryttervalg.Names[rider.Persona];
        state["avatarId"]=rider.Persona.ToString(dinv);
        state["equipmentName"]=rider.Bike.Name+" · "+BikeMass(rider.Bike);
    }
    void EquipItem(string id){
        var item=Options().FirstOrDefault(e=>e.id==id);
        if(item==null)throw new InvalidDataException("Ukjent utstyr.");
        if(!item.owned)throw new InvalidOperationException(item.price);
        int index=item.Index;
        switch(item.Slot){
            case 0:
                rider.Wear(0,index);
                break;
            case 13:
                rider.Persona=index;
                break;
            case 12:
                rider.Persona=0;
                if(index==0){rider.Wear(3,1);rider.Wear(4,1);}
                else rider.Dress(CollectionKit.Find(index));
                break;
            default:
                rider.Persona=0;
                rider.Wear(item.Slot,index);
                break;
        }
        career.Enforce(rider);
        Save();Notify("I bruk · "+item.name);
    }
    void EditProfile(string value){
        string[] p=value.Split(':');
        double n;
        if(p.Length!=2||!double.TryParse(p[1].Replace(',','.'),NumberStyles.AllowDecimalPoint,dinv,out n))
            throw new InvalidDataException("Oppgi et gyldig tall.");
        if(p[0]=="kg"&&n>=35&&n<=200)rider.Kg=Math.Round(n,1,MidpointRounding.AwayFromZero);
        else if(p[0]=="cm"&&n>=135&&n<=225&&n==Math.Truncate(n))rider.Kit[8]=(int)n;
        else if(p[0]=="body"&&n>=0&&n<=2&&n==Math.Truncate(n))rider.Kit[9]=(int)n;
        else throw new InvalidDataException("Velg 35–200 kg, 135–225 cm eller kroppsbygning 0–2.");
        Save();Notify("Profil lagret");
    }
    void EditColor(string value){
        string[] p=value.Split(':');
        int slot;
        if(p.Length!=2||!int.TryParse(p[0],out slot)||!Rider.Basics.Contains(slot))
            throw new InvalidDataException("Velg hjelm, trøye eller bukse.");
        string hex=p[1].TrimStart('#');
        int rgb=-1;
        if(hex!="reset"&&(hex.Length!=6||!int.TryParse(hex,NumberStyles.AllowHexSpecifier,dinv,out rgb)))
            throw new InvalidDataException("Fargen må ha seks tegn, f.eks. FF8800.");
        rider.Persona=0;rider.Wear(slot,0);rider.Dye[slot]=rgb;
        Save();Notify("Farge lagret");
    }
}
