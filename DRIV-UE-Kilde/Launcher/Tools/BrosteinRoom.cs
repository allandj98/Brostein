// Optional Windows helper for a standalone loopback room. No copied runtime or server tree.
using System;
using System.Diagnostics;
using System.IO;
using System.Text.RegularExpressions;
using System.Threading;
using System.Web.Script.Serialization;

internal static class BrosteinRoom
{
    static readonly string Root = Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, ".."));
    static readonly string Store = Path.Combine(Root, "DRIV-Spill");
    sealed class Selection
    {
        public string slot { get; set; }
        public bool pending { get; set; }
    }
    static string Active()
    {
        string path = Path.Combine(Store, "active-u4.json");
        if (!File.Exists(path) && !File.Exists(path + ".bak")) return "U4";
        var s = new JavaScriptSerializer().Deserialize<Selection>(File.ReadAllText(path));
        if (s == null || s.pending || !Regex.IsMatch(s.slot ?? "", @"\AU4(-[0-9a-f]{32})?\z"))
            throw new InvalidDataException("Fullfør oppdateringen i Brostein først.");
        return s.slot;
    }

    static int Run(string action)
    {
        string name = Trust.GateName(Root) + ".LocalRoom";
        if (action == "--stop")
        {
            EventWaitHandle running;
            if (EventWaitHandle.TryOpenExisting(name, out running))
                using (running) running.Set();
            return 0;
        }
        if (action != "--start" && action != "--check" && action != "--test-room") return 2;

        string slot = Active();
        string game = Path.Combine(Root, "Brostein.exe");
        var check = new ProcessStartInfo(game, "--check") {
            UseShellExecute=false, WorkingDirectory=Root, CreateNoWindow=true
        };
        using (var validation = Process.Start(check))
        {
            validation.WaitForExit();
            if (validation.ExitCode == 23)
                throw new IOException("Brostein er i bruk. Bruk serverknappen i spillet.");
            if (validation.ExitCode != 0 || Active() != slot)
                throw new InvalidDataException("Kunne ikke bekrefte den aktive spillpakken.");
        }

        string rooms = Path.Combine(Store, slot, "Online", "rooms5a");
        string node = Path.Combine(rooms, "private", "node.exe");
        string host = Path.Combine(rooms, "private", "game-host.mjs");
        if (!File.Exists(node) || !File.Exists(host))
            throw new FileNotFoundException("Installer en Brostein-pakke med lokal server.");
        // No tunnel settings are passed. Private sharing stays in the game's consent flow.
        string args = action == "--start" ? "\"private\\game-host.mjs\"" :
            action == "--check" ? "\"start.mjs\" --check" : "\"start.mjs\"";
        var options = new ProcessStartInfo(node, args) { WorkingDirectory=rooms, UseShellExecute=false };
        foreach (string key in new[]{"NODE_OPTIONS","NODE_PATH","NODE_EXTRA_CA_CERTS","NODE_COMPILE_CACHE",
            "NODE_V8_COVERAGE","BROSTEIN_SOCIAL_PIPE","DRIV_ROOM_CODE","DRIV_READY_FILE",
            "DRIV_BAD_GAME_FILE","BROSTEIN_ROOM_HOST","BROSTEIN_ROOM_PORT"})
            options.EnvironmentVariables.Remove(key);
        if (action != "--start")
        {
            using (var test = Process.Start(options)) { test.WaitForExit(); return test.ExitCode; }
        }

        bool created;
        using (var stop = new EventWaitHandle(false, EventResetMode.ManualReset, name, out created))
        {
            if (!created) throw new IOException("Den lokale serveren kjører allerede.");
            options.CreateNoWindow = options.RedirectStandardInput = options.RedirectStandardOutput = true;
            using (var child = Process.Start(options))
            {
                ConsoleCancelEventHandler cancel = (sender,e) => { e.Cancel = true; stop.Set(); };
                Console.CancelKeyPress += cancel;
                try
                {
                    var ready = child.StandardOutput.ReadLineAsync();
                    if (!ready.Wait(15000) || ready.Result != "LOCAL")
                        throw new IOException("Lokal server kunne ikke starte. Sjekk om porten er i bruk.");
                    Console.WriteLine("Brostein {0} er startet kun på denne PC-en. Bruk Brostein-Server-Stopp eller Ctrl+C.",
                        FileVersionInfo.GetVersionInfo(Path.Combine(Store, slot, "Launcher.exe")).FileVersion);
                    while (!child.HasExited && !stop.WaitOne(250)) {}
                }
                finally
                {
                    Console.CancelKeyPress -= cancel;
                    // Closing the private pipe tells only this process to close its rooms.
                    child.StandardInput.Close();
                    if (!child.WaitForExit(8000)) throw new IOException("Serveren bekreftet ikke avslutning.");
                }
                return child.ExitCode;
            }
        }
    }
    static int Main(string[] args)
    {
        try { return Run(args.Length == 0 ? "--start" : args.Length == 1 ? args[0] : ""); }
        catch (Exception e) { Console.Error.WriteLine(e.Message); return 1; }
    }
}
