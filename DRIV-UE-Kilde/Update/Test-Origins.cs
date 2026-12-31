using System;
using System.IO;

internal static class OriginTests {
    static void Require(bool ok){if(!ok)throw new Exception("Invalid origin or asset path");}
    static void Main(){
        string sha=new string('b',64);
        var root="https://github.com/allandj98/Brostein/releases/download/brostein-windows-";
        foreach(string channel in new[]{"beta","stable","development"}){
            var origin=new Uri(root+channel+"/");
            Require(Download.ReleaseOrigin(origin));
            Require(Download.Address(origin,"objects/"+sha).AbsoluteUri==origin.AbsoluteUri+sha);
            foreach(string ext in new[]{".json",".json.sig"})
                Require(Download.Address(origin,channel+ext).AbsoluteUri==origin.AbsoluteUri+channel+ext);
            Require(!Download.ReleaseOrigin(new Uri(root+channel+"/sub/")));
            Require(!Download.ReleaseOrigin(new Uri(root.Replace("https","http")+channel+"/")));
        }
        var local=new Uri("http://127.0.0.1:4000/my-feed/");
        Require(!Download.ReleaseOrigin(local));
        Require(Download.Address(local,"objects/"+sha).AbsoluteUri==local.AbsoluteUri+"objects/"+sha);
        Require(Download.ReleaseRedirect(new Uri("https://release-assets.githubusercontent.com/file?key=some")));
        Require(Download.ReleaseRedirect(new Uri("https://objects.githubusercontent.com/download")));
        foreach(var bad in new[]{"http://release-assets.githubusercontent.com/a","https://objects.githubusercontent.com.example.com/",
            "https://user@objects.githubusercontent.com/","https://objects.githubusercontent.com:9999/","https://github.com/"}){
            Require(!Download.ReleaseRedirect(new Uri(bad)));
        }
        bool rejected=false;
        try{Download.Address(local,"objects/../file");}catch(InvalidDataException){rejected=true;}
        Require(rejected);
        Console.WriteLine("PASS flat GitHub release assets, restricted HTTPS redirects, custom HTTP object paths");
    }
}
