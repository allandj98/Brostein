using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using System.Windows.Forms;

// A single signed companion owns the socket. Room secrets never travel via
// command line arguments, child environment, launcher preferences or logs.
sealed partial class Window {
    Process group;
    int groupPort;
    string groupCourse;
    string GroupHelper { get {return Path.Combine(s.slot,@"Online\rooms5a\Brostein-Group.exe");} }
    internal static string ParseRoom(Catalog catalog,string[] lines,out string course,out int port){
        course=null;port=0;
        if(lines.Length!=2 || !int.TryParse(lines[1],out port) || port<1024 || port>65535)
            throw new InvalidDataException("Ugyldig romvalg.");
        string selected=lines[0];
        var card=catalog.Find(selected)??catalog.routes.FirstOrDefault(r=>r.variants!=null&&r.variants.Contains(selected));
        if(card==null)throw new InvalidDataException("Ruten finnes ikke i denne versjonen.");
        course=selected;
        return card.id;
    }
    // Room station versions belong to the engine's signed catalogue. Check
    // the actual mounted selection too, including pinned or fallback maps.
    internal static bool SameStations(Catalog shipped,Catalog mounted,string parent,string selected){
        Func<Catalog,string[]> lines=c=>{
            var card=c.Find(parent);
            if(card==null || (selected!=parent && !(card.variants??new string[0]).Contains(selected)))
                return null;
            return c.Parts(card).Where(p=>p.path.EndsWith(".csv",StringComparison.OrdinalIgnoreCase) ||
                p.id=="maps.track.dmap").Select(p=>p.id+"="+p.sha256).OrderBy(t=>t,StringComparer.Ordinal).ToArray();
        };
        var expected=lines(shipped);var actual=lines(mounted);
        return expected!=null && expected.Length>0 && actual!=null && expected.SequenceEqual(actual);
    }
    void LeaveGroup(){
        if(together51!=null){together51.Cancel();together51=null;}
        groupPort=0;groupCourse=null;
        if(group==null)return;
        try{if(!group.HasExited)group.CloseMainWindow();}
        catch(InvalidOperationException){}catch(System.ComponentModel.Win32Exception){}
        finally{group.Dispose();group=null;}
    }
    System.Threading.CancellationTokenSource together51;
    void GroupRide(){GroupRide(false,null);}
    async void GroupRide(bool join,string invitation){
        if(busy)return;
        var file=Path.Combine(s.home,"group-"+Guid.NewGuid().ToString("N")+".txt");
        busy=true;s.Reset();msg=L("Velg et privat rom i vinduet for fellestur.","Choose a private room in the group window.");
        Invalidate();
        bool selected=false;
        try{
            var info=new ProcessStartInfo(GroupHelper,"--select \""+file+"\""){
                UseShellExecute=false,WorkingDirectory=Path.GetDirectoryName(GroupHelper)};
            info.EnvironmentVariables["BROSTEIN_GROUP_EN"]=s.prefs.english?"1":"0";
            info.EnvironmentVariables["BROSTEIN_GROUP_ROUTE"]=id;
            info.EnvironmentVariables["BROSTEIN_GROUP_ACTION"]=join?"join":"create";
            bool social=!guestOnce && DrivCloud.Enabled51() && DrivCloud.HasProfile;
            if(invitation!=null && !social)throw new InvalidOperationException();
            if(social){
                info.RedirectStandardOutput=info.RedirectStandardInput=true;
                info.EnvironmentVariables["BROSTEIN_SOCIAL_PIPE"]="1";
            }else info.EnvironmentVariables.Remove("BROSTEIN_SOCIAL_PIPE");
            info.EnvironmentVariables.Remove("DRIV_READY_FILE");
            info.EnvironmentVariables.Remove("DRIV_BAD_GAME_FILE");
            group=Process.Start(info);
            if(social){
                together51=new System.Threading.CancellationTokenSource();
                group.StandardInput.WriteLine(invitation??"");
                group.StandardInput.Flush();
                WatchHost51(group,together51.Token);
            }
            while(!File.Exists(file)&&!group.HasExited&&!s.cancel)await Task.Delay(125);
            if(!s.cancel&&!group.HasExited&&File.Exists(file)){
                if(new FileInfo(file).Length>256)throw new InvalidDataException();
                id=ParseRoom(s.current,File.ReadAllLines(file),out groupCourse,out groupPort);
                selected=true;
            }
            msg="";
        }catch(Exception){
            msg=L("Kunne ikke åpne fellesturen. Prøv på nytt.","Could not open the group ride. Please retry.");
        }finally{
            try{File.Delete(file);}catch(IOException){}catch(UnauthorizedAccessException){}
            busy=false;
            if(!selected)LeaveGroup();
            Invalidate();
        }
        if(selected)Play(s.DefaultStream(id));
    }
}
