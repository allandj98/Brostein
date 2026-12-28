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

// All installer state is inside Programs\DRIV Unreal, independent of rider data.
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
                    "Installasjonsfilen er skadet. Last ned DRIV på nytt fra nettsiden.");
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
                Check(required.Count == 0 && written==Build.Bytes, "Installasjonen mangler filer.");
            }
        }
        File.WriteAllText(Combine(stage, Marker), Version.ToString());
    }
    static void CleanKnownFiles(string dir)
    {
        // Only touch known app files in the private stage or retired app.
        // Unknown files stay put. Never recurse into links or user profiles.
        try
        {
            Regular(dir);
            var folders = new HashSet<string>();
            foreach (var relative in Build.Files.Concat(new[] {Marker}))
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
            Check(Installed(current) <= Version, "Du har allerede en nyere versjon av DRIV.");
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
        string path = Combine(folder, "DRIV Unreal.lnk");
        dynamic shell = Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell", true));
        dynamic link = shell.CreateShortcut(path);
        if (File.Exists(path))
        {
            Regular(path);
            if (!String.Equals((string)link.TargetPath, exe, StringComparison.OrdinalIgnoreCase))
                throw new IOException("Det finnes allerede en annen snarvei til DRIV i denne mappen.");
        }
        link.TargetPath = exe;
        link.WorkingDirectory = GetDirectoryName(exe);
        link.Arguments = "";
        link.IconLocation = exe + ",0";
        link.Description = "Start DRIV";
        link.Save();
    }
#if QA
    // Local builds run only in the isolated test directory assigned at build
    // time. They never install into Windows, start DRIV or register shortcuts.
    [STAThread] static int Main()
    {
        string root = Combine(Build.QaDir, "Programs", "DRIV Unreal");
        try
        {
            Check(!Directory.Exists(root), "QA directory already exists.");
            string profile = Combine(Build.QaDir, "DRIV", "Profil");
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
                File.Exists(Combine(Build.QaDir, "StartMenu", "DRIV Unreal.lnk")), "Data preservation failed.");
            File.WriteAllText(Combine(Build.QaDir,"result.txt"),"PASS setup, isolated shortcut, cancellation, upgrade, backup, reinstall, downgrade prevention, profile preservation");
            return 0;
        }
        catch (Exception ex) { File.WriteAllText(Combine(Build.QaDir,"result.txt"),ex.ToString()); return 1; }
    }
#else
    [STAThread] static int Main()
    {
        Application.EnableVisualStyles();
        try
        {
            string root = Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"Programs","DRIV Unreal");
            bool en=!new[]{"nb","nn","no"}.Contains(System.Globalization.CultureInfo.CurrentUICulture.TwoLetterISOLanguageName);
            string action = Directory.Exists(Combine(root, "App")) ? (en?"Update":"Oppdater") : (en?"Install":"Installer");
            if (MessageBox.Show(en ? action + " DRIV " + Version + " for this Windows user?\n\nDRIV will add a Start menu shortcut and open automatically. Rides run locally and all routes are included.\n\nExisting profiles and ride history will be preserved." : action + " DRIV " + Version + " for din Windows-bruker?\n\n" +
                "DRIV legges i Start-menyen og åpnes automatisk. Spillet kjører lokalt. " +
                "Alle rutene følger med.\n\nProfil og treningsdagbok beholdes.",
                "DRIV  ·  " + action, MessageBoxButtons.OKCancel, MessageBoxIcon.Information) != DialogResult.OK) return 0;
            Check(Convert.ToInt32(Registry.GetValue(@"HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\NET Framework Setup\NDP\v4\Full","Release",0)) >= 528040,
                "Du trenger .NET Framework 4.8 eller nyere. Oppdater Windows og prøv igjen.");
            var free = new DriveInfo(Path.GetPathRoot(root)).AvailableFreeSpace;
            Check(free > Build.Bytes + 64 * 1024 * 1024, "For lite diskplass. Frigjør minst " +
                ((Build.Bytes >> 20)+65) + " MB på disken der Windows-profilen din ligger.");
            string exe;
            using (var single = new Mutex(false, @"Local\DrivUnrealInstaller"))
            {
                bool own;
                try { own = single.WaitOne(0); } catch (AbandonedMutexException) { own = true; }
                Check(own, "Lukk DRIV før du fortsetter installasjonen.");
                try
                {
                    using(var bar=new ProgressBar { Left=22, Top=50, Width=360, Height=12 })
                    using(var cancel=new Button { Text=en?"Cancel":"Avbryt", Left=290, Width=92, Top=80, Height=30 })
                    using(var label=new Label { Text=en?"Checking game files…":"Kontrollerer spillfilene …", Left=20, Top=20, Width=365, AutoSize=false })
                    using(var dialog=new Form { Text="DRIV  ·  " + action, ClientSize=new System.Drawing.Size(405,126),
                        StartPosition=FormStartPosition.CenterScreen, FormBorderStyle=FormBorderStyle.FixedDialog,
                        ControlBox=false, AutoScaleMode=AutoScaleMode.Font, Icon=System.Drawing.Icon.ExtractAssociatedIcon(Application.ExecutablePath) })
                    {
                        bool stop=false;
                        cancel.Click+=delegate { stop=true; };
                        dialog.Controls.AddRange(new Control[]{label,bar,cancel});
                        dialog.Show();
                        int last=-1;
                        exe=Install(root,delegate(int n){
                            if(n!=last){
                                last=n;bar.Value=n;
                                if(n>0)label.Text=en?(n==100?"Finishing installation…":"Installing DRIV   "+n+"%"):(n==100?"Fullfører installasjonen …":"Pakker ut DRIV   "+n+" %");
                                if(n==100)cancel.Enabled=false;
                            }
                            Application.DoEvents();
                            if(stop)throw new OperationCanceledException();
                        });
                    }
                    try { Shortcut(Environment.GetFolderPath(Environment.SpecialFolder.Programs), exe); }
                    catch (Exception ex) { MessageBox.Show("DRIV er installert. Kunne ikke lage snarvei.\n"+ex.Message+"\n\nStart fra "+exe,"DRIV"); }
                }
                finally { single.ReleaseMutex(); }
            }
            Process.Start(new ProcessStartInfo(exe) { UseShellExecute=false, WorkingDirectory=GetDirectoryName(exe) });
            return 0;
        }
        catch (OperationCanceledException) { return 0; }
        catch (Exception ex) { MessageBox.Show(ex.Message, "DRIV", MessageBoxButtons.OK, MessageBoxIcon.Warning); return 1; }
    }
#endif
}
