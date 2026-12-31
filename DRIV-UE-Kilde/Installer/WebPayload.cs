using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Net;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;

// A web installer pins one approved release. Network input supplies bytes
// only, never a list of executable paths or the release verification key.
internal static class WebPayload
{
    const string Base=@"DRIV-Spill\U4";
    static void Require(bool valid,string message){if(!valid)throw new InvalidDataException(message);}
    static void Regular(string path){
        if(File.Exists(path)||Directory.Exists(path))
            Require((File.GetAttributes(path)&FileAttributes.ReparsePoint)==0,"Uventet lenke i nedlastingen.");
    }
    static void Inspect(string root,HashSet<string> expected,bool partial){
        Regular(root);
        if(!Directory.Exists(root))return;
        // Do not recurse into any symlink or junction in an interrupted stage.
        var queue=new Queue<string>();queue.Enqueue(root);
        while(queue.Count!=0){
            foreach(string item in Directory.GetFileSystemEntries(queue.Dequeue())){
                Regular(item);
                string relative=item.Substring(root.Length+1);
                if(Directory.Exists(item)){
                    Require(!partial && expected.Any(x=>x.StartsWith(relative+"\\",StringComparison.OrdinalIgnoreCase)),"Ukjent nedlastingsmappe.");
                    queue.Enqueue(item);
                }else{
                    Require(partial?Regex.IsMatch(relative,@"\A[a-f0-9]{64}\.part\z"):expected.Contains(relative),"Ukjent nedlastingsfil.");
                }
            }
        }
    }
    internal static long Materialize(string stage,HashSet<string> required){
        var assembly=typeof(WebPayload).Assembly;
        Manifest manifest;
        string token;
        using(var data=assembly.GetManifestResourceStream("Brostein.Manifest"))
        using(var sig=assembly.GetManifestResourceStream("Brostein.Signature"))
        using(var text=new StreamReader(sig,Encoding.ASCII))
        using(var bytes=new MemoryStream()){
            data.CopyTo(bytes);
            manifest=Manifest.Read(bytes.ToArray(),text.ReadToEnd());
            using(var sha=SHA256.Create())token=BitConverter.ToString(sha.ComputeHash(bytes.ToArray())).Replace("-","").Substring(0,16);
        }
        Require(manifest.version==assembly.GetName().Version.ToString() && manifest.channel==Build.Channel,"Utgaven samsvarer ikke med installasjonsprogrammet.");
        manifest.CheckTarget(Build.Channel,manifest.version);
        var names=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach(var item in manifest.files){
            var rel=item.path.Replace('/','\\');
            Require(required.Remove(Path.Combine(Base,rel))&&names.Add(rel),"Ukjent fil i utgaven.");
        }
        Require(required.Count==0,"Utgaven mangler spillfiler.");
        string root=Path.GetDirectoryName(stage);
        string cache=Path.Combine(root,".web-"+token);
        string payload=Path.Combine(cache,"Data");
        string previous=Path.Combine(root,"App",Base);
        Regular(cache);Regular(Path.Combine(root,"App","DRIV-Spill"));Regular(previous);
        Inspect(payload,names,false);
        Inspect(Path.Combine(cache,".parts"),names,true);
        Directory.CreateDirectory(payload);
        string feed=Environment.GetEnvironmentVariable("DRIV_UPDATE_FEED");
        if(String.IsNullOrWhiteSpace(feed))feed=Encoding.UTF8.GetString(Convert.FromBase64String(Build.Origin));
        try{
            if((int)ServicePointManager.SecurityProtocol!=0)ServicePointManager.SecurityProtocol|=SecurityProtocolType.Tls12;
            using(var downloader=new Download(feed,cache,Environment.GetCommandLineArgs().Contains("--silent")))
                downloader.Stage(manifest,previous,payload);
        }catch(OperationCanceledException){throw;}
        catch(Exception ex){
            throw new IOException("Kunne ikke laste ned og kontrollere Brostein. Kontroller tilkoblingen og ledig plass, og åpne installasjonsprogrammet på nytt for å fortsette.",ex);
        }
        Inspect(payload,names,false);
        Directory.CreateDirectory(Path.Combine(stage,"DRIV-Spill"));
        Directory.Move(payload,Path.Combine(stage,Base));
        foreach(string folder in new[]{Path.Combine(cache,".parts"),cache}){
            try{if(Directory.Exists(folder) && !Directory.EnumerateFileSystemEntries(folder).Any())Directory.Delete(folder);}
            catch(IOException){}catch(UnauthorizedAccessException){}
        }
        return manifest.size;
    }
}
