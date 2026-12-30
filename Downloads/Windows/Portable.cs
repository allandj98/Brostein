using Microsoft.Win32;
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows.Forms;

// Manifest.Read uses this key only after its bytes match the pinned U4 public key.
internal static class Release { internal static string Anchor; }

internal static class Portable {
    const string BootstrapHash = "4a9be60260e86e28e047306052272aebb6bf3cd5c3fde66ffb8a7a388e3f5af6";
    const string PublicKeyHash = "f20e987a3cef4e8cac3dda83923da6fcd1d6dfed093f99d8769fd41bf50af543";
    // Original U4 has a signed catalog but no separate .release. Pin its executable and pak set.
    const string BaseHash = "3dba06e2da5ae47182acd405585a9dc8fa683272409f47b8c70adcff2eee1063";
    static readonly string Local = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
    static readonly string Saved = Path.Combine(Local,"DRIV-Unreal","Portable","installation.txt");
    static readonly Version Synced = new Version(0,4,3,0);

    sealed class Choice {
        public string slot { get; set; }
        public string installed { get; set; }
        public string highest { get; set; }
        public bool pending { get; set; }
    }
    sealed class Installation {
        public string Root, Folder, Exe;
        public Version Version;
        public bool Native {get{return Version >= Synced;}}
    }
    static void Need(bool condition) {
        if (!condition) throw new InvalidDataException("Finner ingen godkjent DRIV 0.4-installasjon i denne mappen.");
    }
    static bool ValidSlot(string name) {
        return name=="U4" || (name!=null && Regex.IsMatch(name,@"\AU4-[0-9a-f]{32}\z"));
    }
    static bool IsCode(string path) {
        return Regex.IsMatch(path,@"\.(exe|dll|pak|ucas|utoc|mjs)\z",RegexOptions.IgnoreCase|RegexOptions.CultureInvariant);
    }
    static string Relative(string folder,string path) {
        return path.Substring(folder.Length+1).Replace('\\','/').ToLowerInvariant();
    }
    static void CheckPayload(Installation app, bool original) {
        string folder=app.Folder;
        var actual=Directory.EnumerateFiles(folder,"*",SearchOption.AllDirectories)
            .Where(IsCode).ToDictionary(f=>Relative(folder,f),f=>f,StringComparer.Ordinal);
        foreach(var required in Manifest.Required) Need(File.Exists(Path.Combine(folder,required)));
        if(original) {
            Need(app.Version.Equals(new Version(0,4,0,0)));
            var lines=actual.Keys.OrderBy(k=>k,StringComparer.Ordinal).Select(k=>k+" "+Trust.Hash(actual[k]));
            Need(SharedFeed.Hash(Encoding.UTF8.GetBytes(String.Join("\n",lines)))==BaseHash);
        } else {
            string file=Path.Combine(folder,".release");
            var m=Manifest.Read(File.ReadAllBytes(file),File.ReadAllText(file+".sig"));
            Need(m.version==app.Version.ToString());
            foreach (var f in m.files) {
                if(IsCode(f.path)) Need(actual.Remove(f.path.ToLowerInvariant()));
                Need(f.Matches(Path.Combine(folder,f.path)));
            }
            Need(actual.Count==0);
        }
        string catalog=Path.Combine(folder,"catalog.json");
        Environment.SetEnvironmentVariable("DRIV_RELEASE_VERSION",app.Version.ToString());
        Catalog.Read(File.ReadAllBytes(catalog),File.ReadAllText(catalog+".sig"),Release.Anchor);
    }
    static Installation Inspect(string root) {
        root=Path.GetFullPath(root).TrimEnd('\\');
        Need(Regex.IsMatch(root,@"\A[A-Za-z]:\\") && Directory.Exists(root));
        var app=new Installation {Root=root, Exe=Path.Combine(root,"DRIV-Unreal.exe")};
        Need(Trust.Hash(app.Exe)==BootstrapHash);
        var key=File.ReadAllBytes(Path.Combine(root,"DRIV-Release.pub"));
        Need(SharedFeed.Hash(key)==PublicKeyHash);
        Release.Anchor=Encoding.UTF8.GetString(key).TrimStart('\uFEFF').Trim();
        string game=Path.Combine(root,"DRIV-Spill"), pointer=Path.Combine(game,"active-u4.json");
        var c=new Choice {slot="U4",installed="0.4.0.0",highest="0.4.0.0"};
        if(File.Exists(pointer)) c=Store.Json().Deserialize<Choice>(File.ReadAllText(pointer));
        else Need(!File.Exists(pointer+".bak"));
        Need(c!=null && ValidSlot(c.slot) && !c.pending);
        app.Version=new Version(c.installed);
        Need(app.Version.Major==0 && app.Version.Minor==4 && app.Version.Revision>=0 &&
            new Version(c.highest)>=app.Version);
        app.Folder=Path.Combine(game,c.slot);
        CheckPayload(app,c.slot=="U4");
        return app;
    }

    static string Locate() {
        if(File.Exists(Saved)) return File.ReadAllText(Saved);
        const string key=@"HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Uninstall\DRIVUnreal";
        string folder=Registry.GetValue(key,"InstallLocation",null) as string;
        return Path.Combine(folder??Path.Combine(Local,"Programs","DRIV Unreal"),"App");
    }
    static string Browse() {
        using(var picker=new FolderBrowserDialog {
            Description="Velg mappen som inneholder DRIV-Unreal.exe og DRIV-Spill. Du trenger DRIV 0.4 for Windows.",
            ShowNewFolderButton=false
        }) {
            if(picker.ShowDialog()!=DialogResult.OK)return null;
            string dir=picker.SelectedPath;
            if(!File.Exists(Path.Combine(dir,"DRIV-Unreal.exe")) &&
                File.Exists(Path.Combine(dir,"App","DRIV-Unreal.exe"))) dir=Path.Combine(dir,"App");
            return dir;
        }
    }
    static int RunLegacy(Installation app) {
        // Keep both the installation and launcher locks while playing, just like Bootstrap and Program.
        if(File.Exists(Path.Combine(app.Root,@"DRIV-Spill\repair.request")) ||
           File.Exists(Path.Combine(app.Root,@"DRIV-Spill\rollback.request")))
            throw new IOException("Start DRIV-Unreal.exe for å fullføre reparasjon eller tilbakestilling.");
        bool owner;
        using(var gate=new Mutex(true,@"Local\DRIV.Windows.Launcher.4",out owner)) {
            if(!owner || Process.GetProcessesByName("DrivOslo-Win64-Shipping").Length!=0)
                throw new IOException("Avslutt DRIV før du starter på nytt.");
            Program.args=new string[0];
            Program.qa=false;
            Environment.SetEnvironmentVariable("DRIV_READY_FILE",null);
            Environment.SetEnvironmentVariable("DRIV_BAD_GAME_FILE",null);
            Environment.SetEnvironmentVariable("DRIV_QA_HOME",null);
            Environment.SetEnvironmentVariable("DRIV_CLOUD_CONFIG",Path.Combine(app.Folder,"cloud.json"));
            Environment.SetEnvironmentVariable("DRIV_UPDATE_STATUS","DRIV Live");
            Directory.SetCurrentDirectory(app.Folder);
            var store=new Store(app.Folder,Path.Combine(Local,"DRIV-Unreal","Launcher"));
            store.Unmount();
            Application.Run(new Window(store,Program.Route(store)));
            return 0;
        }
    }
    static int Run() {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        string root=(Control.ModifierKeys & Keys.Shift)==0 ? Locate() : null;
        if(String.IsNullOrEmpty(root) || !Directory.Exists(root))root=Browse();
        while(root!=null) {
            Installation app=null;
            using(var gate=new Mutex(false,Trust.GateName(root))) {
                bool held;
                try {held=gate.WaitOne(0);}catch(AbandonedMutexException){held=true;}
                if(!held)throw new IOException("DRIV kjører eller oppdateres allerede.");
                try {
                    try {app=Inspect(root);}
                    catch(Exception) {
                        if(MessageBox.Show("DRIV trenger et komplett Windows-spill i versjon 0.4. Velg riktig mappe eller start DRIV-Unreal.exe for å kontrollere installasjonen.\n\nVil du velge en annen mappe?",
                            "DRIV",MessageBoxButtons.YesNo,MessageBoxIcon.Warning)!=DialogResult.Yes)return 3;
                    }
                    if(app!=null) {
                        Directory.CreateDirectory(Path.GetDirectoryName(Saved));
                        Store.Atomic(Saved,Encoding.UTF8.GetBytes(app.Root));
                        if(!app.Native)return RunLegacy(app);
                    }
                } finally {gate.ReleaseMutex();}
            }
            if(app!=null) {
                // Let the signed installation keep control of activation, rollback and updates.
                using(var process=Process.Start(new ProcessStartInfo(app.Exe) {
                    UseShellExecute=false,WorkingDirectory=app.Root
                })) {process.WaitForExit();return process.ExitCode;}
            }
            root=Browse();
        }
        return 0;
    }
    [STAThread]
    static int Main(string[] args) {
        if(args.Length!=0) {
            try {
                if(args.Length==1 && args[0]=="--self-test") {
                    Need(ValidSlot("U4") && ValidSlot("U4-"+new string('a',32)) && !ValidSlot(@"..\U4"));
                    Need(!ValidSlot(null) && IsCode("Service/Service.exe") && IsCode("beta/DX.DLL"));
                    Need(new Version("0.4.2.0")<Synced && new Version("0.4.3.0")>=Synced);
                    return 0;
                }
                if(args.Length!=2 || args[0]!="--check")return 2;
                Inspect(args[1]);return 0;
            } catch(Exception) {return 3;}
        }
        try {return Run();}
        catch(Exception e){MessageBox.Show(e.Message,"DRIV",MessageBoxButtons.OK,MessageBoxIcon.Warning);return 1;}
    }
}

public sealed partial class Store {
    // The original installer ships one seed. Fetch public route data lazily, preserving local-only content.
    bool FetchPublicRoute(Part part,string target) {
        if(Feed!="" || signedBase==null || !Regex.IsMatch(part.path,@"\.(csv|bin|dmap|base|dhd)\z"))return false;
        if(!signedBase.packages.Any(p=>p.path==part.path && p.sha256==part.sha256 && p.size==part.size))return false;
        CheckFree(Free(),part.size);
        var data=SharedFeed.Asset(part.sha256,checked((int)part.size));
        if(data.LongLength!=part.size || SharedFeed.Hash(data)!=part.sha256)
            throw new InvalidDataException("Rutefilen stemmer ikke med den signerte katalogen.");
        Check();
        Atomic(target,data);
        Interlocked.Add(ref downloaded,part.size);
        return true;
    }
}
