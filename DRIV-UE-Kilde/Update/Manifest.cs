using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;

internal sealed class PackageFile
{
    public string path { get; set; }
    public long size { get; set; }
    public string sha256 { get; set; }
    public bool Matches(string file)
    {
        var info = new FileInfo(file);
        return info.Exists && info.Length == size && Trust.Hash(file) == sha256;
    }
}

internal sealed class Manifest
{
    public int schema { get; set; }
    public string id { get; set; }
    public string platform { get; set; }
    public string channel { get; set; }
    public string version { get; set; }
    public string compatibleFrom { get; set; }
    public string compatibleTo { get; set; }
    public string[] dependencies { get; set; }
    public int bootstrap { get; set; }
    public string notes { get; set; }
    public long size { get; set; }
    public PackageFile[] files { get; set; }

    public const string Game = "Worlds/DRIV-Beta/DrivOslo/Binaries/Win64/DrivOslo-Win64-Shipping.exe";
    public static readonly string[] Required = {"Launcher.exe", "Service/Service.exe", Game, "catalog.json", "catalog.json.sig"};
    public static Manifest Read(byte[] data, string signature)
    {
        if (!Trust.Verify(data, signature, Release.Anchor)) throw new InvalidDataException("Ugyldig signatur");
        var manifest = new JavaScriptSerializer().Deserialize<Manifest>(new UTF8Encoding(false, true).GetString(data));
        if (manifest.schema != 1 || manifest.bootstrap != 1 || manifest.id != "driv.windows" ||
            manifest.platform != "win-x64" || (manifest.channel != "stable" && manifest.channel != "beta" && manifest.channel != "development") ||
            manifest.files == null || manifest.files.Length > 10000 ||
            manifest.dependencies == null || !manifest.dependencies.SequenceEqual(new []{"netfx48"}) ||
            new Version(manifest.version).Revision < 0)
            throw new InvalidDataException("Ukjent utgivelse");
        var paths = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        long total = 0;
        foreach (var f in manifest.files)
        {
            if (String.IsNullOrEmpty(f.path) || f.path.Length > 200 || !paths.Add(f.path) ||
                f.size <= 0 || !Regex.IsMatch(f.sha256, @"\A[a-f0-9]{64}\z") ||
                f.path.Split('/').Any(part => part.Length == 0 || part.Trim() != part || part.EndsWith(".") ||
                    part.StartsWith(".") || part.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0 ||
                    Regex.IsMatch(part, @"^(CON|NUL|PRN|AUX|COM\d|LPT\d)(\.|$)", RegexOptions.IgnoreCase)))
                throw new InvalidDataException("Ugyldig fil i pakken");
            total = checked(total + f.size);
        }
        if (total != manifest.size || Required.Any(p => !paths.Contains(p)))
            throw new InvalidDataException("Ufullstendig utgivelse");
        return manifest;
    }

    public void CheckTarget(string selected, string current)
    {
        var at = new Version(current);
        if (channel != selected || at < new Version(compatibleFrom) || at > new Version(compatibleTo))
            throw new InvalidDataException("Feil kanal eller spillversjon");
    }
}
