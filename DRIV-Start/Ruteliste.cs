using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;

// The catalog contains route cards only. Executable payloads always go through
// EnsureAsync and its independently signed, ID-bound package manifest.
internal static partial class Rutepakker
{
    const int MaxCatalog=4*1024*1024;
    internal sealed class Card
    {
        public string id {get;set;}
        public string title {get;set;}
        public string world {get;set;}
        public string type {get;set;}
        public string description {get;set;}
        public int length {get;set;}
        public int ascent {get;set;}
        public int solara {get;set;}
        public long expires {get;set;}
        public double[][] xyz {get;set;}
    }
    internal sealed class Catalog
    {
        public int format {get;set;}
        public string kind {get;set;}
        public long issued {get;set;}
        public long expires {get;set;}
        public Card[] routes {get;set;}
        internal string Revision;
    }
    static bool Caption(string value,int limit)
    {
        return !string.IsNullOrWhiteSpace(value) && value.Length<=limit && !value.Any(char.IsControl);
    }
    static Catalog ReadCatalog(byte[] raw)
    {
        const string invalid="Ugyldig rutekatalog.";
        var json=new JavaScriptSerializer{MaxJsonLength=MaxCatalog,RecursionLimit=12};
        byte[] body=VerifyEnvelope(raw,json);
        var m=json.Deserialize<Catalog>(Encoding.UTF8.GetString(body));
        long now=DateTimeOffset.UtcNow.ToUnixTimeMilliseconds();
        Require(m!=null && m.kind=="driv-routes" && m.format==1 && m.issued>0 && m.issued<=now+300000 &&
                m.expires>now && m.expires>m.issued && m.expires-m.issued<=91L*86400000 &&
                m.routes!=null && m.routes.Length<=100,invalid);
        var ids=new HashSet<string>();
        foreach (var r in m.routes)
        {
            Require(r!=null && IsExtraRoute(r.id) && ids.Add(r.id) && Caption(r.title,40) && Caption(r.type,16) &&
                    Caption(r.description,120) && (r.world=="Norge" || r.world=="Oslo" || r.world=="Solara") &&
                    r.solara>=0 && r.solara<=999 && (r.solara==0 || r.world=="Solara") &&
                    r.length>=10 && r.length<=1000000 && r.ascent>=0 && r.ascent<=r.length &&
                    r.expires>m.issued && r.expires<=m.expires &&
                    r.xyz!=null && r.xyz.Length>=2 && r.xyz.Length<=620,invalid);
            foreach (var p in r.xyz)
                Require(p!=null && p.Length==3 && p.All(x=>Math.Abs(x)<=10000000),invalid);
        }
        m.routes=m.routes.Where(r=>r.expires>now).ToArray();
        m.Revision=Hash(body,body.Length);
        return m;
    }
    internal static Catalog CachedCatalog()
    {
        try
        {
            string path=Path.Combine(Cache(),"catalog.json");
            if(!File.Exists(path) || new FileInfo(path).Length>MaxCatalog)return null;
            NoLink(Cache());NoLink(path);
            return ReadCatalog(File.ReadAllBytes(path));
        }
        catch(Exception error)
        {
            // An expired list, wrong publisher key or torn file must never
            // make startup depend on a successful network call.
            if(error is IOException || error is UnauthorizedAccessException || error is InvalidDataException ||
               error is ArgumentException || error is FormatException || error is InvalidOperationException ||
               error is System.Security.Cryptography.CryptographicException || error is OverflowException)return null;
            throw;
        }
    }
    internal static Catalog UpdateCatalog(string server,CancellationToken ct)
    {
        var raw=Fetch(PackUrl(server)+"catalog.json",MaxCatalog,ct);
        var next=ReadCatalog(raw);
        ct.ThrowIfCancellationRequested();
        string root=Cache(),path=Path.Combine(root,"catalog.json");
        Directory.CreateDirectory(root);NoLink(root);
        var previous=CachedCatalog();
        if(previous!=null)
        {
            if(previous.Revision==next.Revision)return null;
            Require(next.issued>previous.issued,"Serveren tilbyr en eldre rutekatalog.");
        }
        if(File.Exists(path))NoLink(path);
        Remember(path,raw);
        return next;
    }
}
