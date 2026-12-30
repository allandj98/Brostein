#if DRIV_CLOUD_TEST
using System;
using System.IO;
using System.Collections.Generic;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;

static class VerifyCloud {
    static string root, password, code, ownerA, ownerB, first, second;
    static void Check(bool ok,string text){if(!ok)throw new Exception(text);Console.WriteLine("OK  "+text);}
    static void Device(string folder){
        Environment.SetEnvironmentVariable("DRIV_QA_HOME",Path.Combine(root,folder));
    }
    static string SecretFile(string file,string purpose,bool b64=false){
        byte[] d=b64?Convert.FromBase64String(File.ReadAllText(file)):File.ReadAllBytes(file);
        return Encoding.UTF8.GetString(ProtectedData.Unprotect(d,Encoding.UTF8.GetBytes(purpose),DataProtectionScope.CurrentUser));
    }
    static string Create(string device,string name){
        Device(device);
        DrivCloud.EnterLocal(name,password,true);
        Check(DrivCloud.Profile==name,"local profile remembered by standalone format");
        var stored=SecretFile(Path.Combine(DrivCloud.Home,"local-user.dat"),"DRIV/local-user/v1");
        var id=new JavaScriptSerializer().Deserialize<DrivCloud.LocalUser>(stored);
        string path=Path.Combine(DrivCloud.Home,"Profiles",id.profile);
        Directory.CreateDirectory(path);
        DrivCloud.Logout(true);
        Check(DrivCloud.Profile=="Gjest","logout permits a temporary guest");
        DrivCloud.EnterLocal(name,password,false);
        return path;
    }
    static void Verify(string email){
        using(var api=new DrivCloud.Api()){
            api.SendCode(email,true);api.Verify(email,code);
        }
    }
    static void Connect(string path,string user){DrivCloud.Link(Path.GetFileName(path),user,true,false);}
    static void Sync(){DrivCloud.Sync();Check(DrivCloud.Status=="Synkronisert",DrivCloud.Status);}
    static string Ride(string path,bool trainer){
        string ride="tryvann_"+Guid.NewGuid().ToString("N");
        string dir=Path.Combine(path,"Treningsdagbok");Directory.CreateDirectory(dir);
        string dest=Path.Combine(dir,ride);
        File.WriteAllText(dest+".stream","DRIV-INTERVAL-DEMO");
        File.WriteAllText(dest+".note","5\nFiktiv intervalløkt");
        File.WriteAllText(dest+".tour","DRIV1|1|1000|40|10|45|100|"+(trainer?"1":"0")+"|"+DateTime.UtcNow.Ticks+"|75|Sykkel");
        return ride;
    }
    static string Career(string ride,bool trainer){
        return "<career version=\"1\" metres=\""+(trainer?1000:0)+"\" climb=\""+(trainer?40:0)+"\" kcal=\""+(trainer?10:0)+
            "\" slices=\"0\" beers=\"0\"><ride>"+ride.Substring(8)+"</ride></career>";
    }
    public static void Main(string[] args){
        root=args[0];code=Environment.GetEnvironmentVariable("DRIV_TEST_OTP");
        password=Guid.NewGuid().ToString("N");ownerA=args[1];ownerB=args[2];
        string a=Create("a","TestA");first=Ride(a,false);
        File.WriteAllText(Path.Combine(a,"karriere-v1.xml"),Career(first,false));
        File.WriteAllText(Path.Combine(a,"rytter.txt"),"75\n0,1,0,0,0,0,0,0,175,1\ntryvann\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\nbike-v2=gravel");
        File.WriteAllText(Path.Combine(a,"workouts-v1.json"),"{\"version\":1,\"mine\":[],\"stars\":[],\"history\":[]}");
        File.WriteAllText(Path.Combine(a,"routes-v1.json"),"{\"version\":1,\"favorites\":[\"tryvann\"]}");
        File.WriteAllText(Path.Combine(a,"training-v2.txt"),"FTP demo");
        File.WriteAllText(Path.Combine(a,"diary-ftp.txt"),"300");
        File.WriteAllText(Path.Combine(a,"controls-v2.txt"),"C2 210 5");
        Directory.CreateDirectory(Path.Combine(a,"GhostRider"));
        File.WriteAllText(Path.Combine(a,"GhostRider","tryvann-0-100-0-0.pb"),"0.000000,0.00000 9.000000,100.00000 ");
        File.WriteAllText(Path.Combine(a,"sensor.dat"),"never upload");
        File.WriteAllText(Path.Combine(a,"graphics.ini"),"never upload");
        string guestDir=Path.Combine(DrivCloud.Home,"Guests","test");
        Directory.CreateDirectory(guestDir);Ride(guestDir,true);
        Verify("rider-a@example.invalid");
        DrivCloud.Sync();Check(DrivCloud.Status=="Lagret på PC","registration does not authorize uploading");
        Connect(a,ownerA);
        File.WriteAllText(Path.Combine(root,"offline"),"");
        DrivCloud.Sync();
        Check(DrivCloud.Status.StartsWith("Venter på synk") &&
            Directory.EnumerateFiles(Path.Combine(DrivCloud.Home,"Cloud-v1"),"*.queue").Any(),"durable encrypted queue while offline");
        File.Delete(Path.Combine(root,"offline"));
        File.WriteAllText(Path.Combine(root,"lost-response"),"");
        DrivCloud.Sync();Check(DrivCloud.Status.StartsWith("Venter på synk"),"interrupted journal put");
        Sync();Sync();
        string b=Create("b","TestB");
        second=Ride(b,true);File.WriteAllText(Path.Combine(b,"karriere-v1.xml"),Career(second,true));
        Verify("rider-a@example.invalid");Connect(b,ownerA);Sync();
        Check(Directory.EnumerateFiles(Path.Combine(b,"Treningsdagbok"),"*.tour").Count()==2 &&
            File.ReadAllText(Path.Combine(b,"Treningsdagbok",first+".tour")).Split('|')[7]=="0","two devices, manual test and trainer ride kept apart");
        Check(!File.Exists(Path.Combine(b,"graphics.ini")) && !File.Exists(Path.Combine(b,"sensor.dat")) &&
            File.ReadAllText(Path.Combine(b,"rytter.txt")).Contains("bike-v2=gravel") &&
            File.ReadAllText(Path.Combine(b,"routes-v1.json")).Contains("tryvann") &&
            Directory.EnumerateFiles(Path.Combine(b,"GhostRider")).Count()==1,"profile, kit, favourites and Ghost transferred without machine settings");
        Check(File.ReadAllText(Path.Combine(b,"karriere-v1.xml")).Contains("metres=\"1000\""),"manual tests excluded from career totals");
        File.WriteAllText(Path.Combine(b,"diary-ftp.txt"),"330");Sync();
        Device("a");File.WriteAllText(Path.Combine(a,"diary-ftp.txt"),"315");DrivCloud.Sync();
        Check(DrivCloud.Status.Contains("Konto") && File.ReadAllText(Path.Combine(a,"diary-ftp.txt"))=="315","profile conflict retains local version");
        Check(Directory.EnumerateFiles(Path.Combine(a,"Treningsdagbok"),"*.tour").Count()==2,"unrelated rides still merged");
        DrivCloud.Resolve(Path.GetFileName(a),"diary-ftp.txt",false);Sync();
        Check(File.ReadAllText(Path.Combine(a,"diary-ftp.txt"))=="330","explicit conflict resolution and retained versions");
        using(File.Open(Path.Combine(DrivCloud.Home,"driv-session.lock"),FileMode.Open,FileAccess.ReadWrite,FileShare.None)){
            DrivCloud.Sync();Check(DrivCloud.Status.StartsWith("Venter på synk"),"ride lock prevents profile writes");
        }
        DrivCloud.Logout(false);Verify("rider-b@example.invalid");
        bool denied=false;try{Connect(a,ownerB);}catch(ApplicationException){denied=true;}
        Check(denied,"refuse to link profile to a different account");
        string c=Create("c","TestC");Verify("rider-b@example.invalid");Connect(c,ownerB);Sync();
        Check(!File.Exists(Path.Combine(c,"rytter.txt")),"second account cannot read first account");
        File.WriteAllText(Path.Combine(c,"diary-ftp.txt"),"150");Sync();
        Device("a");DrivCloud.Logout(false);Verify("rider-a@example.invalid");Connect(a,ownerA);Sync();
        Check(File.ReadAllText(Path.Combine(a,"diary-ftp.txt"))=="330","second account cannot change first account");
        Check(!Directory.EnumerateFiles(Path.Combine(a,"Treningsdagbok")).Any(p=>p.Contains("guest")),"guest excluded");
    }
}
#endif
