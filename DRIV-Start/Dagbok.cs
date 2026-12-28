using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Automation;

partial class Driv {
    const string DiaryIcon="M2,4 Q8,2 12,5 Q16,2 22,4 L22,20 Q16,18 12,21 Q8,18 2,20 Z M12,5 V21 M5,9 L9,9 M5,13 L9,13 M15,9 L19,9 M15,13 L19,13";
    List<Tour> diaryAll=new List<Tour>(),diaryList=new List<Tour>();
    bool diaryTrainer,diaryReward,diarySummary;
    int diaryIndex,diaryFirst,diaryTab,diaryBack,diaryLap,diaryDamaged;
    string diaryJust="",diaryMsg="";
    Tour currentTour;
    RideStats diaryStats;
    string diaryNote="";
    int diaryRpe;
    bool diaryUnsaved;
    static string Jval(double v,string unit="",int places=0) {
        return double.IsNaN(v)||double.IsInfinity(v)?"—":v.ToString("N"+places,nb)+(unit.Length>0?" "+unit:"");
    }
    static string Jtime(double seconds){
        int sec=(int)Math.Round(seconds);
        return (sec/3600).ToString("00")+":"+((sec/60)%60).ToString("00")+":"+(sec%60).ToString("00");
    }
    void DiaryButton(double x,double y,bool full) {
        if(full)Box(canvas,x,y,245,52,"#EB1D262D",11,Line);
        PathIcon(canvas,x+(full?16:6),y+(full?15:11),DiaryIcon,full?Lime:Faint,1.8,.93);
        Label(canvas,full?"Treningsdagbok":"Dagbok",x+(full?52:36),y+(full?13:8),18,full?Text:Faint,600);
        if(full)Label(canvas,"F6",x+201,y+16,14,Faint,650);
        Hit(canvas,x,y,full?245:122,full?52:44,()=>OpenDiary(),"Treningsdagbok   ·   F6");
    }
    void OpenDiary(string newId="",bool reward=false) {
        if(page==8)return;
        diaryBack=page==3||page==4?3:page==2?2:page==1?1:0;
        diaryAll=DiaryIndex(out diaryDamaged);
        diaryJust=newId;diaryReward=reward;diaryMsg="";diaryUnsaved=false;
        var recent=diaryAll.Find(x=>x.Id==newId);
        bool type=recent!=null?recent.Sensor:diaryAll.Any(t=>t.Sensor)||!diaryAll.Any();
        diarySummary=recent!=null;
        page=8;DiaryFilter(type,newId);
    }
    void DiaryFilter(bool trainer,string key="") {
        if(!DiarySaveNote())return;
        diaryTrainer=trainer;diaryList=diaryAll.Where(t=>t.Sensor==trainer).ToList();
        diaryFirst=0;DiarySelect(Math.Max(0,diaryList.FindIndex(t=>t.Id==key)));
    }
    void DiarySelect(int idx) {
        if(!DiarySaveNote())return;
        diaryIndex=Math.Max(0,Math.Min(idx,diaryList.Count-1));
        diaryFirst=Math.Max(0,Math.Min(diaryFirst,diaryIndex));
        if(diaryIndex>=diaryFirst+6)diaryFirst=diaryIndex-5;
        currentTour=diaryList.Count>0?diaryList[diaryIndex]:null;
        diaryLap=diaryTab=diaryMetric=0;diaryNote="";diaryRpe=0;diaryMsg="";
        diaryStats=null;
        if(currentTour!=null){
            diaryStats=RideStats.Read(currentTour.Location+".stream",currentTour.Seconds,currentTour.Kg);
            if(!diaryStats.HasData)diaryTab=1;
            try{
                string path=currentTour.Location+".note";
                if(File.Exists(path)&&new FileInfo(path).Length<17000){
                    string[] note=File.ReadAllText(path,dutf).Split(new[]{'\n'},2);
                    if(note.Length==2){
                        int.TryParse(note[0],out diaryRpe);diaryNote=note[1];
                        if(diaryRpe<0||diaryRpe>10)diaryRpe=0;
                    }
                }
            }catch(Exception){diaryMsg="Kunne ikke lese notatet.";}
        }
        Draw();
    }
    bool DiarySaveNote() {
        if(!diaryUnsaved||currentTour==null)return true;
        try{
            WriteDiaryFile(currentTour.Location+".note",diaryRpe+"\n"+diaryNote);
            diaryUnsaved=false;diaryMsg="Lagret";return true;
        }catch(Exception){
            if(!testing)MessageBox.Show("Kunne ikke lagre notatet. Kontroller ledig plass og skrivetilgang.","DRIV",MessageBoxButton.OK,MessageBoxImage.Warning);
            return false;
        }
    }
    void DiaryReturn() {
        if(!DiarySaveNote())return;
        diaryStats=null;diaryJust="";diarySummary=false;toast="";
        Go(diaryBack);
    }
    void DiaryKey(KeyEventArgs e){
        if(e.Key==Key.Escape||e.Key==Key.F6){e.Handled=true;DiaryReturn();return;}
        if(diarySummary)return;
        if(e.OriginalSource is TextBox)return;
        if(e.Key==Key.Up||e.Key==Key.Down||e.Key==Key.PageUp||e.Key==Key.PageDown){
            e.Handled=true;DiarySelect(diaryIndex+(e.Key==Key.Up?-1:e.Key==Key.Down?1:e.Key==Key.PageUp?-6:6));
        }
    }
    void DiaryPage(){
        if(diarySummary&&currentTour!=null){SummaryPage();return;}
        Logo(canvas,49,20);Box(canvas,230,25,1,40,Line);
        Label(canvas,"Treningsdagbok",257,23,29,Text,700);
        Box(canvas,48,87,1344,1,Line);
        if(diaryReward&&chosen){
            Label(canvas,lastChestText,579,33,15,Teal,600,432,TextAlignment.Right);
            Button(canvas,"Til garasjen",1035,22,172,45,()=>{if(DiarySaveNote()){toast="";Go(1);}});
        }
        else if(diaryDamaged>0)Label(canvas,diaryDamaged==1?"Én økt kunne ikke leses":diaryDamaged+" økter kunne ikke leses",810,33,15,"#FFBB83",600,390,TextAlignment.Right);
        else Label(canvas,"LAGRET PÅ DENNE PC-EN",926,35,13,Faint,650,264,TextAlignment.Right);
        Button(canvas,diaryBack==0?"Til rutevalg":"Tilbake",1222,22,170,45,DiaryReturn,true);
        Box(canvas,48,111,352,50,Surface,12);
        for(int i=0;i<2;i++){
            bool trainer=i==0,active=trainer==diaryTrainer;
            double x=52+172*i;
            if(active)Box(canvas,x,115,172,42,Lime,9);
            string caption=(trainer?"Rulle":"Manuelt")+"  ·  "+diaryAll.Count(t=>t.Sensor==trainer);
            Center(canvas,caption,x,115,172,42,16,active?Ink:Faint,650);
            Hit(canvas,x,115,172,42,()=>DiaryFilter(trainer),caption);
        }
        Box(canvas,48,178,352,98,"#172025",13);
        Label(canvas,diaryTrainer?"SAMLET PÅ RULLA":"MANUELLE TESTER",66,189,13,Teal,700);
        Label(canvas,Jval(diaryList.Sum(t=>t.Meters)*.001,"km",1),65,208,27,Text,700,162);
        Label(canvas,Jtime(diaryList.Sum(t=>t.Seconds)),225,212,21,Text,600,156,TextAlignment.Right);
        Label(canvas,Jval(diaryList.Sum(t=>t.Climb),"høydemeter")+"    ·    "+Jval(diaryList.Sum(t=>t.Kcal),"kcal"),66,245,15,Faint,500,315);
        for(int n=0;n<6&&diaryFirst+n<diaryList.Count;n++){
            int idx=diaryFirst+n,y=293+n*81;
            Tour t=diaryList[idx];bool active=idx==diaryIndex;
            Box(canvas,48,y,352,73,active?"#222F2A":Surface,11,active?"#678144":null);
            if(active)Box(canvas,48,y+15,4,43,Lime,2);
            Label(canvas,t.Route.Title,65,y+9,18,active?Lime:Text,650,202);
            Label(canvas,t.Day.ToString("dd.MM.yy",nb),271,y+11,15,Faint,500,112,TextAlignment.Right);
            Label(canvas,t.Day.ToString("HH:mm",nb)+"   ·   "+Jval(t.Meters/1000,"km",2)+"   ·   "+Jtime(t.Seconds),65,y+38,15,"#BCC8CD",500,320);
            Hit(canvas,48,y,352,73,()=>DiarySelect(idx),t.Route.Title+" "+t.Day.ToString("g",nb));
        }
        if(diaryList.Count>6){
            if(diaryFirst>0)Button(canvas,"‹",48,785,59,38,()=>DiarySelect(Math.Max(0,diaryFirst-6)));
            Center(canvas,(diaryFirst+1)+"–"+Math.Min(diaryFirst+6,diaryList.Count)+" av "+diaryList.Count,110,785,224,38,15,Faint);
            if(diaryFirst+6<diaryList.Count)Button(canvas,"›",341,785,59,38,()=>{
                if(!DiarySaveNote())return;diaryFirst+=6;DiarySelect(diaryFirst);
            });
        }
        if(currentTour==null){
            var empty=Pane(canvas,430,111,962,707,18);
            Box(empty,0,0,962,707,Surface).Background=Photo("inngang",1280)??B(Surface);
            Box(empty,0,0,962,707,Ink).Background=Fade("#120C1014","#FF0C1014");
            Label(empty,diaryTrainer?"Din første økt på rulla":"Ingen manuelle turer ennå",39,520,35,Text,700);
            Label(empty,"Når du avslutter en tur, lagres den automatisk her.",41,581,19,Text,500);
            Label(empty,"Rulleturer og manuelle tester har hver sin logg.",41,617,17,"#C8D0D5");
            return;
        }
        Tour r=currentTour;
        var hero=Pane(canvas,430,111,962,122,14);
        Box(hero,290,-66,672,254,Surface).Background=Photo(r.Route.Photo,800)??B(Surface);
        Box(hero,0,0,962,122,Surface).Background=Fade("#FF182228","#10182228",0);
        Box(hero,0,0,530,122,Surface).Background=Fade("#FF182228","#00182228",0);
        bool fresh=diaryJust==r.Id;
        Label(hero,(fresh?"TUR LAGRET    /    ":"")+r.Day.ToString("dd. MMMM yyyy   ·   HH:mm",nb).ToUpper(nb),24,12,14,Lime,700);
        Label(hero,r.Route.Title,22,30,34,Text,700,670);
        string completion=r.Route.IsFree?"Fri sykling":r.Laps==0?"Del av rute":r.Laps==1?"Rute fullført":r.Laps+" fullføringer";
        Label(hero,fresh&&lastRideGain!=""?lastRideGain:r.Route.World+"   ·   "+completion+"   ·   "+(r.Sensor?"Rulle":"Manuelt"),24,82,16,Text,550,875);
        Box(canvas,430,245,962,84,Surface,13);
        string[] names={"Distanse","Aktiv tid","Høydemeter","Anslått energi"};
        string[] values={Jval(r.Meters/1000,"km",2),Jtime(r.Seconds),Jval(r.Climb,"m"),Jval(r.Kcal,"kcal")};
        for(int k=0;k<4;k++){
            int x=454+237*k;
            if(k>0)Box(canvas,x-23,264,1,46,Line);
            Label(canvas,names[k],x,255,15,Faint,550);Label(canvas,values[k],x,276,27,Text,650,214);
        }
        string[] tabs={"Kurver","Statistikk","Rundetider","Notat"};
        int[] px={430,553,702,863};
        Box(canvas,430,377,962,1,Line);
        for(int i=0;i<tabs.Length;i++){
            int k=i;bool active=diaryTab==k;
            Label(canvas,tabs[k],px[i]+6,341,17,active?Lime:Faint,650);
            if(active)Box(canvas,px[i]+4,375,98,3,Lime,2);
            Hit(canvas,px[i],333,119,45,()=>{if(DiarySaveNote()){diaryTab=k;diaryMsg="";Draw();}},tabs[i]);
        }
        if(diaryStats.HasData) {
            Label(canvas,"Eksporter CSV  ↓",1023,343,15,Teal,600,159,TextAlignment.Right);
            Hit(canvas,1020,333,170,43,ExportDiary,"Lagre målinger i en CSV-fil");
        }
        Button(canvas,"Last ned FIT  ↓",1211,335,181,38,ExportFit,true);
        if(diaryTab==0)DiaryChart(diaryStats,r.Seconds);
        if(diaryTab==1)DiaryNumbers();
        if(diaryTab==2)DiaryRounds();
        if(diaryTab==3)DiaryNotes();
    }
}
