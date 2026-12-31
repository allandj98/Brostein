using System;
using System.IO;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;

partial class Driv {
    // Keep 0..9 in the normal DRIV set matrix. Model IDs 10..18 never select a jersey or a bike.
    static Outfit HelmetModel(string label,string colour,string edge,string detail){
        return new Outfit{Label=label,A=colour,B="#1E2933",C=edge,Detail=detail};
    }
    static readonly Outfit[] TeamHelmets={
        HelmetModel("Specialized S-Works Prevail 3","#FAFCFC","#ABBDC4","Åpne luftkanaler"),
        HelmetModel("Giro Aries Spherical","#BBD9EB","#D9F2FF","Lys blå med smale ribber"),
        HelmetModel("MET Trenta 3K Carbon","#20252C","#B5BBBF","Svart og sølv"),
        HelmetModel("Specialized S-Works Evade 3","#AD213B","#F9BCB0","Dyp rød med kort hale"),
        HelmetModel("KASK Nirvana","#F3F6F7","#AECFE4","Hvit med lav profil"),
        HelmetModel("ABUS GameChanger 2.0","#15366B","#77CDFF","Mørk blå med lyse detaljer"),
        HelmetModel("Giro Aerohead II Mips","#FFD52D","#6AD3FF","Gul med bredt visir"),
        HelmetModel("KASK Bambino Pro Evo","#282B30","#99C6D5","Matt svart med visir"),
        HelmetModel("Specialized S-Works TT 5","#EFF5F8","#66C2D8","Hvit med visir")
    };
    static readonly string[] HGroups={"Brostein","Landevei","Aero","Tempo"};
    int helmetGroup;
    bool helmetPhotos;
    string helmetKey="";
    readonly BitmapSource[] helmetImages=new BitmapSource[9];
    static int GroupOfHelmet(int id){return id<10?0:1+(id-10)/3;}
    void HelmetSide(){closeup=true;angle=0;Draw();}
    void ShowHelmetGroup(int group){
        helmetGroup=group;
        if(group>0)HelmetSide();else Draw();
    }
    int ShownHelmet(){
        return GroupOfHelmet(rider.Kit[1])==helmetGroup?rider.Kit[1]:10+3*(helmetGroup-1);
    }
    static void TestTeamHelmets(string target){
        var t=new Driv(true,Path.Combine(target,Guid.NewGuid().ToString("N")));
        t.EnterManual();t.ConfirmManual();t.Go(1);t.FocusPart(1);
        var kit=(int[])t.rider.Kit.Clone();
        var gear=t.GearArgs();
        for(int group=1;group<=3;group++){
            int previous=t.rider.Kit[1];
            t.ShowHelmetGroup(group);
            Assert(Rider.Read(t.dir).Kit[1]==previous,"Helmet preview changed selection");
            for(int k=0;k<3;k++){
                int id=10+(group-1)*3+k;
                t.Choose(id);
                Rider saved=Rider.Read(t.dir);
                Assert(saved.Kit[1]==id && saved.StudioKit()[1]==id && saved.Args().Contains("-KitHelmet="+id),"Helmet persistence");
                Assert(t.Equipped(1).Label==TeamHelmets[id-10].Label && t.GearArgs()==gear,"Helmet affected performance");
                if(k==0){
                    t.Capture(Path.Combine(target,"DRIV-Hjelmer-"+HGroups[group]+".png"));
                    t.helmetPhotos=true;t.Draw();t.Capture(Path.Combine(target,"DRIV-Referanse-"+HGroups[group]+".png"));t.helmetPhotos=false;
                }
            }
        }
        t.MatchSet();
        Assert(t.rider.Kit[1]==18 && t.rider.Kit.Where((v,i)=>i!=1&&kit[i]!=v).Count()==0,"Helmet changed matching kit");
        t.OpenRoster();t.PickRider(1);t.EquipPersona();Assert(Rider.Read(t.dir).Kit[1]==18,"Lost custom helmet");
        t.FocusPart(1);t.ShowHelmetGroup(0);t.Choose(0);
        Assert(t.rider.Persona==0 && t.rider.Kit.SequenceEqual(kit),"Lost standard helmet");
    }
}
