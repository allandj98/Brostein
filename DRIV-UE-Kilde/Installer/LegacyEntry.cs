// Compatibility for old desktop links to DRIV-Start\DRIV.exe.
// Keep the original WPF application beside this entry point for its CLI modes.
using System;
using System.Diagnostics;
using System.IO;
using System.Windows.Forms;

internal static class LegacyEntry {
    [STAThread]
    static int Main(string[] args) {
        string here = AppDomain.CurrentDomain.BaseDirectory;
        string game = Path.GetFullPath(Path.Combine(here, "..", "DRIV-Unreal.exe"));
        bool valley = args.Length == 2 && args[0] == "--route" && args[1] == "sorkedalen";
        bool modern = File.Exists(game) && (args.Length == 0 || valley ||
            Array.IndexOf(args, "-RenderOffscreen") >= 0);
        string target = modern ? game : Path.Combine(here, "DRIV-Classic.exe");
        // Preserve quoting and Unicode paths when passing legacy and QA switches.
        string command = Environment.CommandLine.TrimStart();
        int end = command.StartsWith("\"") ? command.IndexOf('"', 1) + 1 : command.IndexOf(' ');
        string options = end > 0 ? command.Substring(end).TrimStart() : "";
        if (modern && valley) options = "-DrivSorkedalen";
        try {
            using (Process p = Process.Start(new ProcessStartInfo(target, options) {
                WorkingDirectory = Path.GetDirectoryName(target), UseShellExecute = false
            })) {
                p.WaitForExit();
                return p.ExitCode;
            }
        } catch (Exception e) {
            MessageBox.Show(e.Message, "Brostein", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return 1;
        }
    }
}
