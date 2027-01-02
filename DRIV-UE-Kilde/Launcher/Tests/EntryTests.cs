using System;
using System.IO;
using System.Linq;
public static class EntryTests {
    static void Expect(bool ok,string name){if(!ok)throw new Exception(name);Console.WriteLine("PASS "+name);}
    public static int Main(string[] args){
        if(args.Length!=1||Directory.Exists(args[0]))throw new Exception("New isolated QA root required");
        Environment.SetEnvironmentVariable("DRIV_QA_HOME",Path.GetFullPath(args[0]));
        string pass=Guid.NewGuid().ToString("N");
        DrivCloud.EnterLocal("BetaLocal",pass,true,false);
        Expect(DrivCloud.HasProfile&&DrivCloud.Profile=="BetaLocal","one-time local sign-in");
        DrivCloud.EndTemporaryLogin();
        Expect(!DrivCloud.HasProfile,"forget temporary local sign-in");
        bool denied=false;
        try{DrivCloud.EnterLocal("BetaLocal",Guid.NewGuid().ToString("N"),false,true);}
        catch(ApplicationException){denied=true;}
        Expect(denied&&!DrivCloud.HasProfile,"incorrect password cannot open or remember local profile");
        DrivCloud.EnterLocal("BetaLocal",pass,false,false);
        DrivCloud.EnterLocal("BetaLocal",pass,false,true);
        DrivCloud.EndTemporaryLogin();
        Expect(DrivCloud.HasProfile&&DrivCloud.Profile=="BetaLocal","remember me and respect an intervening sign-in");
        DrivCloud.Logout(true);
        Expect(!DrivCloud.HasProfile,"guest after logout");
        var cards=new[]{new CourseCard{id="ae",region="Fosen",country="Norge",km=90},
            new CourseCard{id="oa",region="Oslo",country="Norge",km=12},
            new CourseCard{id="ob",region="Oslo",country="Norge",km=18,variants=new[]{"ob-extra"}}};
        var rows=Window.ByArea(cards,"Norge","longest");
        Expect(rows.Select(c=>c.id).SequenceEqual(new[]{"ob","oa","ae"}),"Oslo first, length sorted by area");
        var abroad=new[]{new CourseCard{id="fr",region="Nice",country="Frankrike",km=90},
            new CourseCard{id="es",region="Calpe",country="Spania",km=60},
            new CourseCard{id="be",region="Vlaanderen",country="Belgia",km=110}};
        var everywhere=Window.ByArea(cards.Concat(abroad).ToArray(),"","longest");
        Expect(everywhere.Select(c=>c.id).SequenceEqual(new[]{"ob","oa","ae","be","es","fr"}),"Oslo, rest of Norway, Belgium, Spain, France");
        int port;string course;
        var library=new Catalog{routes=cards};
        Expect(Window.ParseRoom(library,new[]{"ob-extra","45123"},out course,out port)=="ob"&&course=="ob-extra"&&port==45123,"private room selected variant uses parent assets");
        foreach(var pair in new[]{new[]{"oa","-4"},new[]{"oa","65536"},new[]{"unknown","45123"},new[]{"oa","45123","bad"}}){
            bool rejected=false;
            try{Window.ParseRoom(library,pair,out course,out port);}catch(InvalidDataException){rejected=true;}
            Expect(rejected,"reject invalid private room handoff");
        }
        cards[2].depends=new[]{"road"};
        library.packages=new[]{new Part{id="road",path="Norge/DrivData/road.csv",sha256="first"}};
        var changed=new Catalog{routes=cards,packages=new[]{new Part{id="road",path="Norge/DrivData/road.csv",sha256="second"}}};
        Expect(Window.SameStations(library,library,"ob","ob-extra"),"same track on variant");
        Expect(!Window.SameStations(library,changed,"ob","ob-extra") && !Window.SameStations(library,library,"ob","oa"),"map update or variant mismatch blocks entry");
        var issue=DrivCloud.Preview51(library,"bad|test","unknown model serial");
        Expect(issue.p_version=="0.5.1.0" && issue.p_platform=="windows" && issue.p_route=="unknown" && issue.p_trainer=="unknown","anonymous report allowlist");
        Expect(DrivCloud.Preview51(library,"ob","core2").p_trainer=="core2","model survives sanitization");
        Expect(!DrivCloud.Tag51("QA rider") && !DrivCloud.RoomCode51("12345678") && DrivCloud.Tag51("ABCD012345"),"friend tag and display name are distinct");
        Expect(DrivCloud.Today51("tryvann|20260101|1200000\ncalperates|20260101|1000\ntryvann|20251231|900000",new DateTime(2026,1,1)).Single()=="tryvann|1200000|2026-01-01","only share today, known gates and bounded duration");
        return 0;
    }
}
