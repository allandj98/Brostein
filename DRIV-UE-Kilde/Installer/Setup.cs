using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Threading;
using System.Windows.Forms;
using Microsoft.Win32;

// Install into a private App directory. Profiles are never in the payload.
internal static class Setup
{
    const string Marker = ".driv-version";
    static readonly Version Version = Assembly.GetExecutingAssembly().GetName().Version;
    static string Combine(params string[] parts) { return Path.Combine(parts); }
    static string GetDirectoryName(string path) { return Path.GetDirectoryName(path); }

    static void Check(bool ok, string error)
    {
        if (!ok) throw new InvalidDataException(error);
    }
    static void Regular(string path)
    {
        Check((File.GetAttributes(path) & FileAttributes.ReparsePoint) == 0, "Uventet lenke i installasjonsmappen.");
    }
    static Version Installed(string dir)
    {
        Regular(dir);
        var marker = Combine(dir, Marker);
        Check(File.Exists(marker), "Installasjonsmappen inneholder en ukjent versjon. Ingen filer ble erstattet.");
        Regular(marker);
        return new Version(File.ReadAllText(marker));
    }
    static void Extract(string stage, Action<int> report)
    {
        report(0);
        var assembly = Assembly.GetExecutingAssembly();
        using (var stream = assembly.GetManifestResourceStream("DRIV.zip"))
        {
            using (var sha = SHA256.Create())
                Check(BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", "") == Build.Hash,
                    "Installasjonsfilen er skadet. Last ned Brostein på nytt fra nettsiden.");
            stream.Position = 0;
            using (var archive = new ZipArchive(stream, ZipArchiveMode.Read))
            {
                var required = new HashSet<string>(Build.Files, StringComparer.OrdinalIgnoreCase);
                long written = 0;
                byte[] buffer = new byte[512 * 1024];
                foreach (var entry in archive.Entries)
                {
                    var path = entry.FullName.Replace('/', '\\');
                    Check(required.Remove(path) && entry.Length > 0, "Ukjent eller tom fil i installasjonspakken.");
                    var target = Path.GetFullPath(Combine(stage, path));
                    Check(target.StartsWith(stage + "\\",StringComparison.OrdinalIgnoreCase), "Ugyldig filsti.");
                    Directory.CreateDirectory(GetDirectoryName(target));
                    using(var input = entry.Open())
                    using(var output = new FileStream(target, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                    {
                        int count;
                        while((count=input.Read(buffer,0,buffer.Length))>0)
                        {
                            output.Write(buffer,0,count);
                            written+=count;
                            report((int)(written*100/Build.Bytes));
                        }
                        Check(output.Length==entry.Length, "En spillfil ble ikke pakket ut riktig.");
                    }
                }
#if WEB
                written+=WebPayload.Materialize(stage,required);
#endif
                Check(required.Count == 0 && written==Build.Bytes, "Installasjonen mangler filer.");
            }
        }
        using (var input = assembly.GetManifestResourceStream("Remove.exe"))
        using (var output = new FileStream(Combine(stage, "Avinstaller.exe"), FileMode.CreateNew))
            input.CopyTo(output);
        if (Release.Anchor.Length != 0)
        {
            string catalog = Combine(stage, @"DRIV-Spill\U4\catalog.json");
            Check(Trust.Verify(File.ReadAllBytes(catalog), File.ReadAllText(catalog+".sig"), Release.Anchor),
                  "Rutebiblioteket har ugyldig signatur.");
        }
        File.WriteAllText(Combine(stage, Marker), Version.ToString());
    }
    static IEnumerable<string> VersionFiles(string dir)
    {
        string store = Combine(dir, "DRIV-Spill");
        if (!Directory.Exists(store) || Release.Anchor.Length == 0) yield break;
        Regular(store);
        foreach (var slot in Directory.EnumerateDirectories(store,"U4-*"))
        {
            string name=Path.GetFileName(slot);
            if (!System.Text.RegularExpressions.Regex.IsMatch(name,@"^U4-[a-f0-9]{32}$")) continue;
            Regular(slot);
            string release=Combine(slot,".release");
            if (!File.Exists(release) || !File.Exists(release+".sig")) continue;
            Regular(release);
            Regular(release+".sig");
            Manifest signed;
            try { signed=Manifest.Read(File.ReadAllBytes(release),File.ReadAllText(release+".sig")); }
            catch { continue; }
            foreach(var item in signed.files) yield return Combine("DRIV-Spill",name,item.path.Replace('/','\\'));
            yield return Combine("DRIV-Spill",name,".release");
            yield return Combine("DRIV-Spill",name,".release.sig");
        }
        yield return @"DRIV-Spill\active-u4.json";
        yield return @"DRIV-Spill\active-u4.json.bak";
        string cache = Combine(store,".parts");
        if(Directory.Exists(cache))
        {
            Regular(cache);
            foreach(var file in Directory.EnumerateFiles(cache,"*.part"))
                if (System.Text.RegularExpressions.Regex.IsMatch(Path.GetFileName(file),@"^[a-f0-9]{64}\.part$"))
                    yield return Combine("DRIV-Spill",".parts",Path.GetFileName(file));
        }
    }
    static void CleanKnownFiles(string dir)
    {
        // Only touch known app files in the private stage or retired app.
        // Unknown files stay put. Never recurse into links or user profiles.
        try
        {
            Regular(dir);
            var folders = new HashSet<string>();
            foreach (var relative in VersionFiles(dir).Concat(Build.Files).Concat(new[] {"Avinstaller.exe",Marker}))
            {
                string folder = dir;
                var parts = relative.Split('\\');
                foreach (var part in parts.Take(parts.Length - 1))
                {
                    folder = Combine(folder, part);
                    if (Directory.Exists(folder)) { Regular(folder); folders.Add(folder); }
                }
                var file = Combine(dir, relative);
                if (File.Exists(file)) { Regular(file); File.Delete(file); }
            }
            foreach (var folder in folders.OrderByDescending(x => x.Length))
                if (!Directory.EnumerateFileSystemEntries(folder).Any()) Directory.Delete(folder);
            if (!Directory.EnumerateFileSystemEntries(dir).Any()) Directory.Delete(dir);
        }
        catch (Exception) { /* A locked or unexpected file can safely stay in the retired directory. */ }
    }
    // Windows may still hold an extracted file open briefly. A rename is
    // atomic. Retry only the same operation, never replace the destination.
    static void Rename(string source,string destination)
    {
        for(int attempt=0;;attempt++)
        {
            try { Directory.Move(source,destination); return; }
            catch(IOException ex)
            {
                int code=ex.HResult&65535;
                if(attempt>=9 || (code!=5 && code!=32 && code!=33) ||
                   !Directory.Exists(source) || Directory.Exists(destination)) throw;
                Thread.Sleep(100*(attempt+1));
            }
        }
    }
    static string Install(string root, Action<int> report = null)
    {
        Directory.CreateDirectory(root);
        Regular(root);
        var current = Combine(root, "App");
        var previous = Combine(root, "Previous");
        var stage = Combine(root, "stage-" + Guid.NewGuid().ToString("N"));
        if (Directory.Exists(previous))
        {
            Installed(previous);
            if (!Directory.Exists(current)) Rename(previous, current);
        }
        if (Directory.Exists(current))
        {
            Check(Installed(current) <= Version, "Du har allerede en nyere versjon av Brostein.");
            string active=Combine(current,@"DRIV-Spill\active-u4.json");
            if(File.Exists(active))
            {
                Regular(active);
                var pointer=new System.Web.Script.Serialization.JavaScriptSerializer()
                    .Deserialize<Dictionary<string,object>>(File.ReadAllText(active));
                Check(new Version((string)pointer["installed"]) <= Version,
                    "Du har allerede en nyere versjon av Brostein. Bruk Reparasjon i startprogrammet.");
            }
        }
        Directory.CreateDirectory(stage);
        string retired = null;
        try
        {
            Extract(stage, report ?? delegate(int n){});
            if (Directory.Exists(previous))
            {
                retired = Combine(root, "retired-" + Guid.NewGuid().ToString("N"));
                Rename(previous, retired);
            }
            if (Directory.Exists(current)) Rename(current, previous);
            try { Rename(stage, current); }
            catch
            {
                if (Directory.Exists(previous) && !Directory.Exists(current)) Rename(previous, current);
                throw;
            }
            if (retired != null) CleanKnownFiles(retired);
            return Combine(current, "DRIV-Unreal.exe");
        }
        finally { if (Directory.Exists(stage)) CleanKnownFiles(stage); }
    }
    static void Shortcut(string folder, string exe)
    {
        Directory.CreateDirectory(folder);
        string path = Combine(folder, "Brostein.lnk");
        dynamic shell = Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell", true));
        dynamic link = shell.CreateShortcut(path);
        if (File.Exists(path))
        {
            Regular(path);
            if (!String.Equals((string)link.TargetPath, exe, StringComparison.OrdinalIgnoreCase))
                throw new IOException("Det finnes allerede en annen snarvei til Brostein i denne mappen.");
        }
        link.TargetPath = exe;
        link.WorkingDirectory = GetDirectoryName(exe);
        link.Arguments = "";
        link.IconLocation = exe + ",0";
        link.Description = "Start Brostein";
        link.Save();
    }
    const string RegistryPath=@"Software\Microsoft\Windows\CurrentVersion\Uninstall\DRIVUnreal";
    static void Register(string root)
    {
        using(var key=Registry.CurrentUser.CreateSubKey(RegistryPath))
        {
            key.SetValue("DisplayName","Brostein");
            key.SetValue("DisplayVersion",Version.ToString());
            key.SetValue("Publisher","Brostein");
            key.SetValue("InstallLocation",root);
            key.SetValue("DisplayIcon",Combine(root,"App","DRIV-Unreal.exe"));
            key.SetValue("UninstallString","\""+Combine(root,"App","Avinstaller.exe")+"\"");
            key.SetValue("EstimatedSize",(int)(Build.Bytes/1024),RegistryValueKind.DWord);
        }
    }
    static void RequireStopped(string root)
    {
        foreach(string name in new[]{"DrivOslo-Win64-Shipping","Launcher","Service","DRIV-Unreal","Brostein"})
            foreach(var p in Process.GetProcessesByName(name))
                using(p)
                {
                    try
                    {
                        Check(!p.MainModule.FileName.StartsWith(root+"\\",StringComparison.OrdinalIgnoreCase),
                              "Avslutt Brostein før du fortsetter. En tur kan være satt på pause.");
                    }
                    catch(InvalidOperationException) { }
                    catch(System.ComponentModel.Win32Exception) {
                        if(name=="DrivOslo-Win64-Shipping" && !p.HasExited)
                            throw new IOException("Avslutt spillet før du fortsetter.");
                    }
                }
    }
#if REMOVE
    [STAThread] static int Main(string[] args)
    {
        bool silent=args.Contains("--silent");
        try
        {
            if(args.Length==0 || (args.Length==1 && silent))
            {
                string app=GetDirectoryName(Application.ExecutablePath);
                Check(Installed(app)==Version && Path.GetFileName(app)=="App","Ukjent installasjon.");
                if(!silent && MessageBox.Show("Vil du fjerne Brostein fra "+app+"?\n\nProfil, treningsdagbok og rutelager beholdes.",
                    "Brostein  ·  Avinstaller",MessageBoxButtons.YesNo,MessageBoxIcon.Question)!=DialogResult.Yes) return 0;
                string temp=Combine(Path.GetTempPath(),"DRIV-remove-"+Guid.NewGuid().ToString("N")+".exe");
                File.Copy(Application.ExecutablePath,temp);
                Process.Start(new ProcessStartInfo(temp,"--remove \""+app+"\""+(silent?" --silent":"")) {
                    WorkingDirectory=GetDirectoryName(temp),UseShellExecute=false,CreateNoWindow=true});
                return 0;
            }
            Check(args.Length>=2 && args[0]=="--remove","Ugyldig argument.");
            string current=Path.GetFullPath(args[1]);
            Check(Path.GetFileName(current)=="App" && Installed(current)==Version &&
                  Trust.Hash(Combine(current,"Avinstaller.exe"))==Trust.Hash(Application.ExecutablePath),
                  "Kan bare fjerne den installerte versjonen.");
            string root=GetDirectoryName(current);
            Regular(root);
            using(var gate=new Mutex(false,Trust.GateName(Combine(root,"App"))))
            {
                bool locked;
                try{locked=gate.WaitOne(0);}catch(AbandonedMutexException){locked=true;}
                Check(locked,"Avslutt Brostein før avinstallering.");
                try
                {
                    RequireStopped(root);
                    string previous=Combine(root,"Previous");
                    if(Directory.Exists(previous) && Installed(previous)<=Version) CleanKnownFiles(previous);
                    CleanKnownFiles(current);
                    Check(!File.Exists(Combine(current,"DRIV-Unreal.exe")),"Kunne ikke fjerne Brostein.");
                    if(!silent)
                    {
                        string link=Combine(Environment.GetFolderPath(Environment.SpecialFolder.Programs),"Brostein.lnk");
                        if(File.Exists(link))
                        {
                            Regular(link);
                            dynamic shell=Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell",true));
                            if(String.Equals((string)shell.CreateShortcut(link).TargetPath,Combine(current,"DRIV-Unreal.exe"),
                                             StringComparison.OrdinalIgnoreCase)) File.Delete(link);
                        }
                        string registered=(string)Registry.GetValue(@"HKEY_CURRENT_USER\"+RegistryPath,"InstallLocation","");
                        if(String.Equals(root,registered,StringComparison.OrdinalIgnoreCase)) Registry.CurrentUser.DeleteSubKey(RegistryPath,false);
                    }
                    if(!Directory.EnumerateFileSystemEntries(root).Any()) Directory.Delete(root);
                }
                finally{gate.ReleaseMutex();}
            }
            return 0;
        }
        catch(Exception ex) { if(!silent) MessageBox.Show(ex.Message,"Brostein",MessageBoxButtons.OK,MessageBoxIcon.Warning); return 1; }
    }
#elif QA
    // Local builds run only in the isolated test directory assigned at build
    // time. They never install into Windows, start Brostein or register shortcuts.
    [STAThread] static int Main()
    {
        string root = Combine(Build.QaDir, "Programs", "Brostein");
        try
        {
            Check(!Directory.Exists(root), "QA directory already exists.");
            string profile = Combine(Build.QaDir, "Brostein", "Profil");
            Directory.CreateDirectory(profile);
            string diary = Combine(profile, "test-ride");
            File.WriteAllText(diary, "intact");
            string exe = Install(root);
            Shortcut(Combine(Build.QaDir,"StartMenu"),exe);
            var marker = Combine(GetDirectoryName(exe), Marker);
            File.WriteAllText(marker,"0.0.0.0");
            bool stopped = false;
            try { Install(root, delegate(int n){if(n>=1)throw new OperationCanceledException();}); }
            catch (OperationCanceledException) { stopped=true; }
            Check(stopped && Installed(GetDirectoryName(exe)) == new Version(0,0,0,0)
                && !Directory.EnumerateDirectories(root,"stage-*").Any(), "Interrupted setup damaged existing files.");
            Install(root);
            Check(Installed(Combine(root,"Previous")) == new Version(0,0,0,0), "Missing rollback.");
            Install(root);
            Check(Installed(Combine(root,"Previous")) == Version, "Version not advanced.");
            File.WriteAllText(marker,"65535.0.0.0");
            bool blocked = false;
            try { Install(root); } catch (InvalidDataException) { blocked = true; }
            Check(blocked && File.ReadAllText(marker) == "65535.0.0.0", "Downgrade was not rejected.");
            File.WriteAllText(marker, Version.ToString());
            Check(File.ReadAllText(diary) == "intact" && File.Exists(exe) &&
                File.Exists(Combine(Build.QaDir, "StartMenu", "Brostein.lnk")), "Data preservation failed.");
            File.WriteAllText(Combine(Build.QaDir,"result.txt"),"PASS setup, isolated shortcut, cancellation, upgrade, backup, reinstall, downgrade prevention, profile preservation");
            return 0;
        }
        catch (Exception ex) { File.WriteAllText(Combine(Build.QaDir,"result.txt"),ex.ToString()); return 1; }
    }
#else
    static string Choose(string original)
    {
        using(var dialog=new Form { Text="Brostein   /   Installasjon",ClientSize=new System.Drawing.Size(560,258),
            BackColor=System.Drawing.Color.FromArgb(23,23,23),ForeColor=System.Drawing.Color.White,
            Font=new System.Drawing.Font("Segoe UI",10),StartPosition=FormStartPosition.CenterScreen,
            FormBorderStyle=FormBorderStyle.FixedDialog,MaximizeBox=false,MinimizeBox=false,
            Icon=System.Drawing.Icon.ExtractAssociatedIcon(Application.ExecutablePath) })
        {
            var title=new Label {Left=25,Top=21,Width=500,Height=32,Text="Brostein    /    "+Version.ToString(3),
                Font=new System.Drawing.Font("Segoe UI",15,System.Drawing.FontStyle.Bold),ForeColor=System.Drawing.Color.FromArgb(240,239,236)};
            var intro=new Label {Left=26,Top=65,Width=506,Height=49,
                Text="Velg hvor du vil installere Brostein.\nEksisterende profiler og treningsdagbok beholdes."};
            var path=new TextBox {Left=28,Top=117,Width=399,Text=original};
            var browse=new Button {Left=438,Top=114,Width=94,Height=31,FlatStyle=FlatStyle.Flat,Text="Bla …"};
            var space=new Label {Left=26,Top=153,Width=506,Height=31};
            var ok=new Button {Left=351,Top=192,Width=181,Height=41,Text="Installer",
                BackColor=System.Drawing.Color.FromArgb(188,245,119),ForeColor=dialog.BackColor,
                FlatStyle=FlatStyle.Flat,DialogResult=DialogResult.OK};
            var cancel=new Button {Left=223,Top=192,Width=114,Height=41,Text="Avbryt",FlatStyle=FlatStyle.Flat,DialogResult=DialogResult.Cancel};
            EventHandler changed=delegate {
                ok.Enabled=false;
                try
                {
                    if(!Path.IsPathRooted(path.Text)) throw new IOException();
                    string root=Path.GetFullPath(path.Text);
                    var drive=new DriveInfo(Path.GetPathRoot(root));
                    long free=drive.AvailableFreeSpace;
                    ok.Text=Directory.Exists(Combine(root,"App"))?"Oppdater / reparer":"Installer";
                    space.Text=String.Format("{0:N0} MB kreves    ·    {1:N1} GB ledig",Build.Bytes/1e6,free/1e9);
                    ok.Enabled=free>Build.Bytes+67108864;
                }
                catch { space.Text="Velg en mappe på en lokal disk."; }
            };
            path.TextChanged+=changed;
            browse.Click+=delegate {
                using(var picker=new FolderBrowserDialog {Description="Installer Brostein i denne mappen",SelectedPath=path.Text})
                    if(picker.ShowDialog()==DialogResult.OK) path.Text=picker.SelectedPath;
            };
            dialog.Controls.AddRange(new Control[]{title,intro,path,browse,space,ok,cancel});
            dialog.AcceptButton=ok;
            dialog.CancelButton=cancel;
            changed(null,EventArgs.Empty);
            return dialog.ShowDialog()==DialogResult.OK ? path.Text : null;
        }
    }
    [STAThread] static int Main(string[] args)
    {
        bool silent=args.Contains("--silent");
        Application.EnableVisualStyles();
        try
        {
            string root = Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"Programs","Brostein");
            if(silent) {
                int i=Array.IndexOf(args,"--dir");
                Check(i>=0 && i+1<args.Length,"Oppgi installasjonsmappe.");
                root=args[i+1];
            } else {
                string previous=Registry.GetValue(@"HKEY_CURRENT_USER\"+RegistryPath,"InstallLocation","") as string;
                root=Choose(String.IsNullOrEmpty(previous)?root:previous);
                if(root==null) return 0;
            }
            Check(Path.IsPathRooted(root),"Velg en absolutt filsti.");
            root=Path.GetFullPath(root).TrimEnd('\\');
            Check(root.Length>3 && root.Length+Build.Files.Max(x=>x.Length)+42<260,
                  "Velg en kortere installasjonssti utenfor diskroten.");
            Check(Environment.Is64BitOperatingSystem && Environment.OSVersion.Version.Major>=10,
                  "Brostein krever 64-biters Windows 10 eller nyere.");
            Check(Convert.ToInt32(Registry.GetValue(@"HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\NET Framework Setup\NDP\v4\Full","Release",0)) >= 528040,
                "Du trenger .NET Framework 4.8 eller nyere. Oppdater Windows og prøv igjen.");
            var free = new DriveInfo(Path.GetPathRoot(root)).AvailableFreeSpace;
            Check(free > Build.Bytes + 64 * 1024 * 1024, "For lite diskplass. Frigjør minst " +
                ((Build.Bytes >> 20)+65) + " MB på den valgte disken.");
            string exe;
            using (var single = new Mutex(false, Trust.GateName(Combine(root,"App"))))
            {
                bool own;
                try { own = single.WaitOne(0); } catch (AbandonedMutexException) { own = true; }
                Check(own, "Lukk Brostein før du fortsetter installasjonen.");
                try
                {
                    RequireStopped(root);
                    if(silent){Install(root);return 0;}
#if WEB
                    // The verified downloader owns its own pause, cancel and ETA window.
                    exe=Install(root);
#else
                    using(var bar=new ProgressBar { Left=22, Top=50, Width=360, Height=12 })
                    using(var cancel=new Button { Text="Avbryt", Left=290, Width=92, Top=80, Height=30 })
                    using(var label=new Label { Text="Kontrollerer spillfilene …", Left=20, Top=20, Width=365, AutoSize=false })
                    using(var dialog=new Form { Text="Brostein   /   Installasjon", ClientSize=new System.Drawing.Size(405,126),
                        StartPosition=FormStartPosition.CenterScreen, FormBorderStyle=FormBorderStyle.FixedDialog,
                        BackColor=System.Drawing.Color.FromArgb(23,23,23), ForeColor=System.Drawing.Color.FromArgb(240,239,236), ControlBox=false, AutoScaleMode=AutoScaleMode.Font, Icon=System.Drawing.Icon.ExtractAssociatedIcon(Application.ExecutablePath) })
                    {
                        bool stop=false;
                        cancel.Click+=delegate { stop=true; };
                        dialog.Controls.AddRange(new Control[]{label,bar,cancel});
                        dialog.Show();
                        var watch=Stopwatch.StartNew();
                        int last=-1;
                        exe=Install(root,delegate(int n){
                            if(n!=last){
                                last=n;bar.Value=n;
                                if(n>0)label.Text=(n==100?"Fullfører installasjonen …":"Pakker ut Brostein   "+n+" %");
                                if(n>1 && n<100 && watch.ElapsedMilliseconds>750){
                                    int eta=(int)Math.Ceiling((100-n)*watch.Elapsed.TotalSeconds/n);
                                    label.Text+="   ·   ca. "+eta+" s igjen";
                                }
                                if(n==100)cancel.Enabled=false;
                            }
                            Application.DoEvents();
                            if(stop)throw new OperationCanceledException();
                        });
                    }
#endif
                    Register(root);
                    try { Shortcut(Environment.GetFolderPath(Environment.SpecialFolder.Programs), exe); }
                    catch (Exception ex) { MessageBox.Show("Brostein er installert. Kunne ikke lage snarvei.\n"+ex.Message+"\n\nStart fra "+exe,"Brostein"); }
                }
                finally { single.ReleaseMutex(); }
            }
            Process.Start(new ProcessStartInfo(exe) { UseShellExecute=false, WorkingDirectory=GetDirectoryName(exe) });
            return 0;
        }
        catch (OperationCanceledException) { return 0; }
        catch (Exception ex) { if(!silent) MessageBox.Show(ex.Message, "Brostein", MessageBoxButtons.OK, MessageBoxIcon.Warning); return 1; }
    }
#endif
}
