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
        int port;string course;
        var library=new Catalog{routes=cards};
        Expect(Window.ParseRoom(library,new[]{"ob-extra","45123"},out course,out port)=="ob"&&course=="ob-extra"&&port==45123,"private room selected variant uses parent assets");
        foreach(var pair in new[]{new[]{"oa","-4"},new[]{"oa","65536"},new[]{"unknown","45123"},new[]{"oa","45123","bad"}}){
            bool rejected=false;
            try{Window.ParseRoom(library,pair,out course,out port);}catch(InvalidDataException){rejected=true;}
            Expect(rejected,"reject invalid private room handoff");
        }
        return 0;
    }
}
