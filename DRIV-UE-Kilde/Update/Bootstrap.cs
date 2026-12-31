using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Web.Script.Serialization;
using System.Windows.Forms;

internal sealed class Selection
{
    public string slot { get; set; }
    public string previous { get; set; }
    public string installed { get; set; }
    public string prior { get; set; }
    public string highest { get; set; }
    public bool pending { get; set; }
}

// Keep this executable and its trust anchor outside both launcher slots.
// Activating a signed release changes one small atomic pointer, never a game file.
internal static class Bootstrap
{
    static readonly string Root=AppDomain.CurrentDomain.BaseDirectory;
    static readonly string Store=Path.Combine(Root,"DRIV-Spill");
    static readonly string Pointer=Path.Combine(Store,"active-u4.json");
    static readonly JavaScriptSerializer Json=new JavaScriptSerializer();
    static Selection state;
    static bool quiet;
    static string status="Lokal versjon";
    static string Slot(string id)
    {
        if (id!="U4" && !Regex.IsMatch(id,@"\AU4-[a-f0-9]{32}\z"))
            throw new InvalidDataException("Ukjent versjonsmappe");
        return Path.Combine(Store,id);
    }
    static void Write()
    {
        string temp=Pointer+"."+Guid.NewGuid().ToString("N")+".tmp";
        using (var dest=new FileStream(temp,FileMode.CreateNew,FileAccess.Write,FileShare.None))
        {
            byte[] data=Encoding.UTF8.GetBytes(Json.Serialize(state));
            dest.Write(data,0,data.Length);
            dest.Flush(true);
        }
        if (File.Exists(Pointer)) File.Replace(temp,Pointer,Pointer+".bak");
        else File.Move(temp,Pointer);
    }
    static Selection Read(string path)
    {
        var selected=Json.Deserialize<Selection>(File.ReadAllText(path));
        Slot(selected.slot);
        if(selected.previous!=null) Slot(selected.previous);
        if(new Version(selected.installed)<new Version(Release.Version) ||
           new Version(selected.highest)<new Version(selected.installed))
            throw new InvalidDataException("Ugyldig versjon");
        return selected;
    }
    static bool recovering;
    static void Load()
    {
        if (File.Exists(Pointer) || File.Exists(Pointer+".bak"))
        {
            try { state=Read(Pointer); return; }
            catch
            {
                // A damaged pointer cannot establish the highest accepted
                // release. Recover locally without trusting a network downgrade.
                recovering=true;
                status="Lokal gjenoppretting · reparer installasjonen";
                try { state=Read(Pointer+".bak"); return; }
                catch { if(!Valid("U4",Release.Version,true)) throw; }
            }
        }
        state=new Selection {slot="U4",installed=Release.Version,highest=Release.Version};
    }

    static bool Running()
    {
        foreach(string name in new[]{"Launcher","DrivOslo-Win64-Shipping","Service"})
            foreach(var p in Process.GetProcessesByName(name))
                using(p)
                {
                    try
                    {
                        if(p.MainModule.FileName.StartsWith(Store+"\\",StringComparison.OrdinalIgnoreCase)) return true;
                    }
                    catch (InvalidOperationException) { }
                    catch (System.ComponentModel.Win32Exception)
                    {
                        if(name=="DrivOslo-Win64-Shipping" && !p.HasExited) return true;
                    }
                }
        return false;
    }

    static Manifest Signed(string slot){
        if(slot!="U4"){
            var document=Path.Combine(Slot(slot),".release");
            return Manifest.Read(File.ReadAllBytes(document),File.ReadAllText(document+".sig"));
        }
        // A clean installation has no active-u4 pointer. The launcher and
        // runtime are checked against the release embedded in the bootstrap.
        var assembly=typeof(Bootstrap).Assembly;
        using(var data=assembly.GetManifestResourceStream("Brostein.Base"))
        using(var sig=assembly.GetManifestResourceStream("Brostein.Base.sig")){
            if(data==null && sig==null && new Version(Release.Version)<new Version(0,5,0,0))return null;
            if(data==null||sig==null||data.Length>2097152||sig.Length>4096)
                throw new InvalidDataException("Grunnversjonen mangler signatur.");
            using(var bytes=new MemoryStream())
            using(var text=new StreamReader(sig,Encoding.ASCII)){
                data.CopyTo(bytes);
                var manifest=Manifest.Read(bytes.ToArray(),text.ReadToEnd());
                manifest.CheckTarget(Release.DefaultChannel,Release.Version);
                return manifest;
            }
        }
    }

    static bool Valid(string slot,string version,bool full)
    {
        try
        {
            string path=Slot(slot);
            if(Manifest.Required.Any(name=>!File.Exists(Path.Combine(path,name)))) return false;
            if(slot=="U4" && version!=Release.Version)return false;
            var manifest=Signed(slot);
            if(manifest!=null)
            {
                if(manifest.version!=version) return false;
                foreach(var item in manifest.files)
                {
                    if(!full && !item.path.EndsWith(".exe",StringComparison.OrdinalIgnoreCase)
                        && !item.path.EndsWith(".dll",StringComparison.OrdinalIgnoreCase)
                        && !item.path.EndsWith(".mjs",StringComparison.OrdinalIgnoreCase)
                        && !item.path.EndsWith(".json",StringComparison.OrdinalIgnoreCase)
                        && !item.path.EndsWith(".ini",StringComparison.OrdinalIgnoreCase)
                        && item.path!="routes.txt") continue;
                    if(!item.Matches(Path.Combine(path,item.path))) return false;
                }
            }
            else if(version!=Release.Version) return false;
            return Trust.Verify(File.ReadAllBytes(Path.Combine(path,"catalog.json")),
                                File.ReadAllText(Path.Combine(path,"catalog.json.sig")),Release.Anchor);
        }
        catch { return false; }
    }

    static bool Back()
    {
        if (Running()) return false;
        if (state.previous!=null && Valid(state.previous,state.prior,true))
        {
            state.slot=state.previous;
            state.installed=state.prior;
        }
        else if (state.slot!="U4" && Valid("U4",Release.Version,true))
        {
            state.slot="U4";
            state.installed=Release.Version;
        }
        else return false;
        state.previous=state.prior=null;
        state.pending=false;
        Write();
        status="Gjenopprettet forrige versjon";
        return true;
    }

    static string Setting(string key,string fallback)
    {
        string value=Environment.GetEnvironmentVariable("DRIV_UPDATE_"+key);
        if (!String.IsNullOrWhiteSpace(value)) return value.Trim();
        return fallback;
    }

    static bool Update(bool repair)
    {
        string channel=Setting("CHANNEL",Release.DefaultChannel);
        if (channel!="stable" && channel!="beta" && channel!="development") throw new InvalidDataException("Ukjent kanal");
        string feed=Setting("FEED",Encoding.UTF8.GetString(Convert.FromBase64String(Release.DefaultFeed)));
        if (String.IsNullOrEmpty(feed))
        {
            status=repair ? "Start installasjonsfilen for å reparere" : "Lokal versjon";
            return false;
        }
        using(var http=new Download(feed,Store,quiet))
        {
            byte[] data=http.Fetch(channel+".json",2*1024*1024);
            string sig=Encoding.ASCII.GetString(http.Fetch(channel+".json.sig",4096)).Trim();
            Manifest next=Manifest.Read(data,sig);
            next.CheckTarget(channel,state.installed);
            var version=new Version(next.version);
            int compare=version.CompareTo(new Version(state.highest));
            if(compare<0 || (compare==0 && state.installed!=next.version && !repair))
            {
                status="Eldre eller avvist utgave";
                return false;
            }
            if(compare==0 && !repair)
            {
                status="Oppdatert";
                return true;
            }

            // A deterministic stage permits reuse after an interrupted install.
            // Never use an unlisted file left in a previous stage.
            string tag;
            using(var sha=System.Security.Cryptography.SHA256.Create())
                tag=BitConverter.ToString(sha.ComputeHash(data)).Replace("-","").ToLowerInvariant();
            string stage=Path.Combine(Store,".stage-"+tag.Substring(0,24));
            Directory.CreateDirectory(stage);
            http.Stage(next,Slot(state.slot),stage);
            File.WriteAllBytes(Path.Combine(stage,".release"),data);
            File.WriteAllText(Path.Combine(stage,".release.sig"),sig);
            if(Directory.GetFiles(stage,"*",SearchOption.AllDirectories).Length!=next.files.Length+2)
                throw new InvalidDataException("Ukjent fil i mellomlageret");
            if(Running()) throw new InvalidDataException("Avslutt spillet før oppdatering");
            string id="U4-"+Guid.NewGuid().ToString("N");
            Directory.Move(stage,Slot(id));
            if(!Valid(id,next.version,false)) throw new InvalidDataException("Kontrollen av startfilene mislyktes");
            var old=state;
            state=new Selection { slot=id, installed=next.version, previous=old.slot, prior=old.installed,
                                  highest=next.version, pending=true };
            try { Write(); }
            catch { state=old; throw; }
            status=repair ? "Spillfiler reparert" : "Ny versjon installert";
            return true;
        }
    }

    static int Start(string options)
    {
        string path=Slot(state.slot);
        var info=new ProcessStartInfo(Path.Combine(path,"Launcher.exe"),options) { WorkingDirectory=path,UseShellExecute=false };
        string ready=Path.Combine(Store,".ready-"+Guid.NewGuid().ToString("N"));
        string failed=ready+".failed";
        info.EnvironmentVariables["DRIV_BAD_GAME_FILE"]=failed;
        info.EnvironmentVariables["DRIV_READY_FILE"]=ready;
        info.EnvironmentVariables["DRIV_UPDATE_STATUS"]=status;
        info.EnvironmentVariables["DRIV_RELEASE_VERSION"]=state.installed;
        info.EnvironmentVariables.Remove("BROSTEIN_RELEASE_NOTES");
        var current=Signed(state.slot);
        if(current!=null && !String.IsNullOrWhiteSpace(current.notes)){
            string note=Regex.Replace(current.notes,@"[\p{Cc}\s]+"," ").Trim();
            info.EnvironmentVariables["BROSTEIN_RELEASE_NOTES"]=note.Substring(0,Math.Min(512,note.Length));
        }
        bool accepted=state.slot=="U4";
        int result=1;
        try
        {
            using(var proc=Process.Start(info))
            {
                if(!accepted)
                {
                    // A delayed start never causes a live launcher or ride to be killed.
                    // Unconfirmed launches recover on exit or next invocation.
                    while(!File.Exists(ready) && !proc.WaitForExit(250)) { }
                    if(File.Exists(ready))
                    {
                        if(state.pending)
                        {
                            state.pending=false;
                            Write();
                        }
                        accepted=true;
                    }
                }
                proc.WaitForExit();
                result=proc.ExitCode;
            }
        }
        catch (System.ComponentModel.Win32Exception)
        {
            if(accepted) throw;
        }
        finally { try{File.Delete(ready);}catch(IOException){} }
        bool gameFailed=File.Exists(failed);
        if(gameFailed) try {File.Delete(failed);} catch(IOException) { }
        if(!accepted || gameFailed)
        {
            if(Back()) return Start(options);
            return result==0 ? 1 : result;
        }
        return result;
    }
    static bool Consume(string name)
    {
        string file=Path.Combine(Store,name+".request");
        if(!File.Exists(file)) return false;
        File.Delete(file);
        return true;
    }

    [STAThread]
    static int Main(string[] args)
    {
        bool check=args.Contains("--check");
        bool repair=args.Contains("--repair");
        bool back=args.Contains("--rollback");
        quiet=check || args.Contains("-RenderOffscreen") || args.Contains("--silent");
        try
        {
            ServicePointManager.SecurityProtocol=SecurityProtocolType.Tls12;
            Application.EnableVisualStyles();
            using(var gate=new Mutex(false,Trust.GateName(Root)))
            {
                bool locked;
                try{locked=gate.WaitOne(0);}catch(AbandonedMutexException){locked=true;}
                if(!locked) return 23;
                try
                {
                    if(Running()) return 23;
                    if(File.ReadAllText(Path.Combine(Root,"DRIV-Release.pub")).Trim()!=Release.Anchor)
                        throw new InvalidDataException("Signeringsnøkkelen er endret. Installer Brostein på nytt.");
                    Load();
                    if(check) return !recovering && !state.pending && Valid(state.slot,state.installed,true) ? 0 : 3;
                    back=back||Consume("rollback");
                    repair=repair||Consume("repair");
                    if(state.pending || back)
                    {
                        if(!Back()) throw new InvalidDataException("Ingen gyldig reserveversjon. Prøv å reparere fra installasjonsfilen.");
                    }
                    else if(!recovering)
                    {
                        try { Update(repair); }
                        catch(OperationCanceledException) { status="Oppdatering avbrutt"; }
                        catch(InvalidDataException e) { status=e.Message; }
                        catch(Exception) { status="Frakoblet · bruker lokal versjon"; }
                    }
                    if(!Valid(state.slot,state.installed,false) && !Back())
                        throw new InvalidDataException("Spillfiler mangler. Start installasjonsprogrammet for Brostein på nytt.");
                    // Preserve the original quoting of Unreal and QA paths.
                    string cmd=Environment.CommandLine.TrimStart();
                    int end=cmd.StartsWith("\"") ? cmd.IndexOf('"',1)+1 : cmd.IndexOf(' ');
                    string options=end>0 ? cmd.Substring(end).TrimStart() : "";
                    if(repair||back) options=Regex.Replace(options,@"(?<!\S)--(repair|rollback)(?!\S)","").Trim();
                    return Start(options);
                }
                finally {gate.ReleaseMutex();}
            }
        }
        catch(Exception e)
        {
            if(!quiet) MessageBox.Show(e.Message,"Brostein",MessageBoxButtons.OK,MessageBoxIcon.Warning);
            return 1;
        }
    }
}
