#if DRIV_CLOUD_TEST
using System;
using System.IO;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;
public static partial class DrivCloud { internal static string MockProfile(){return Active().profile;} }
public static class FriendsTests {
    static void Assert(bool result){if(!result)throw new Exception("Unexpected account result");}
    static void Denied(Action use){
        bool denied=false;
        try{use();}catch(InvalidDataException){denied=true;}
        Assert(denied);
    }
    public static int Main(string[] args){
        if(args.Length!=2 || Directory.Exists(args[0]) || !Path.IsPathRooted(args[0]))return 1;
        Environment.SetEnvironmentVariable("DRIV_QA_HOME",args[0]);
        var config=DrivCloud.Config();
        if(!config.url.StartsWith("http://127.0.0.1:") || !config.social51)return 2;
        DrivCloud.EnterLocal("MockRider",Guid.NewGuid().ToString("N"),true);
        string otp=Environment.GetEnvironmentVariable("DRIV_TEST_OTP");
        using(var api=new DrivCloud.Api())api.Verify("member@example.invalid",otp);
        Denied(()=>DrivCloud.Social51("list",""));
        // Only the mock profile can authorize network operations in this test.
        var home=DrivCloud.MockProfile();
        DrivCloud.Link(Path.GetFileName(home),args[1],true,false);
        var me=DrivCloud.Social51("list","");
        Assert(DrivCloud.Tag51(me.tag) && me.friends.Length==1 && me.friends[0].join);
        var inviter=me.friends[0].tag;
        var invitation=DrivCloud.Social51("join",inviter);
        Assert(DrivCloud.RoomCode51(invitation.code));
        var catalog=new Catalog{routes=new[]{new CourseCard{id="tryvann"}}};
        var issue=DrivCloud.Preview51(catalog,"tryvann","core2");
        Assert(DrivCloud.Issue51(issue));
        using(var cancel=new CancellationTokenSource()){
            var task=Task.Run(()=>DrivCloud.Pulse51("tryvann|"+invitation.code,cancel.Token));
            for(int n=0;n<120 && !File.Exists(Path.Combine(args[0],"shared"));n++)Thread.Sleep(50);
            cancel.Cancel();
            Assert(task.Wait(12000) && File.Exists(Path.Combine(args[0],"clear")));
        }
        using(var api=new DrivCloud.Api())api.Verify("second@example.invalid",otp);
        Denied(()=>DrivCloud.Social51("list",""));
        Denied(()=>DrivCloud.Issue51(issue));
        Console.WriteLine("PASS opt-in profile binding, friend list, join, presence clear, issue allowlist and account switch.");
        return 0;
    }
}
#endif
