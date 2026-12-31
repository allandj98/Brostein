using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Net;
using System.Threading;
using System.Windows.Forms;

// Response handling limits memory even on an untrusted mirror. Only SHA-256
// object names are used in URLs. Production URLs require TLS without redirects.
internal sealed class Download : IDisposable
{
    readonly Uri source;
    readonly string cache;
    readonly bool silent;
    readonly Stopwatch timer = new Stopwatch();
    long received, resumed, total, last;
    Form window;
    ProgressBar bar;
    Label message;
    Button pause;
    bool cancelled, paused;
    public Download(string feed, string root, bool quiet)
    {
        source = new Uri(feed.TrimEnd('/') + "/", UriKind.Absolute);
        if (!(source.Scheme == "https" || (source.IsLoopback && source.Scheme == "http")) ||
            source.UserInfo.Length != 0 || source.Query.Length != 0 || source.Fragment.Length != 0)
            throw new InvalidDataException("Ugyldig oppdateringsadresse");
        cache = Path.Combine(root, ".parts");
        silent = quiet;
    }
    // The private HTTP origin uses objects/<hash>. GitHub release asset
    // names are flat. No API token or profile data are needed for either.
    internal static bool ReleaseOrigin(Uri origin)
    {
        return origin.Scheme=="https" && origin.IsDefaultPort && origin.Host=="github.com"
            && origin.UserInfo=="" && origin.Query=="" && origin.Fragment==""
            && System.Text.RegularExpressions.Regex.IsMatch(origin.AbsolutePath,
                @"\A/allandj98/Brostein/releases/download/brostein-windows-(beta|development|stable)/\z");
    }
    internal static Uri Address(Uri origin,string name)
    {
        if (!System.Text.RegularExpressions.Regex.IsMatch(name,
            @"\A(?:(?:beta|stable|development)\.json(?:\.sig)?|objects/[a-f0-9]{64})\z"))
            throw new InvalidDataException("Ugyldig oppdateringsfil");
        if(ReleaseOrigin(origin) && name.StartsWith("objects/",StringComparison.Ordinal))name=name.Substring(8);
        return new Uri(origin,name);
    }
    internal static bool ReleaseRedirect(Uri destination)
    {
        return destination.Scheme=="https" && destination.IsDefaultPort && destination.UserInfo==""
            && destination.Fragment=="" && (destination.Host=="release-assets.githubusercontent.com"
                || destination.Host=="objects.githubusercontent.com");
    }
    HttpWebResponse Open(string name, long start, int timeout)
    {
        var url=Address(source,name);
        for(int i=0;i<4;i++){
            var http=(HttpWebRequest)WebRequest.Create(url);
            http.UserAgent="Brostein-Updater/0.5.0";
            http.AllowAutoRedirect=false;
            http.Timeout=http.ReadWriteTimeout=timeout;
            if(source.IsLoopback)http.Proxy=null;
            if(start>0)http.AddRange(start);
            var response=(HttpWebResponse)http.GetResponse();
            int code=(int)response.StatusCode;
            if(code==200||code==206)return response;
            using(response){
                Uri next;
                if(!ReleaseOrigin(source) || !(code==301||code==302||code==307||code==308)
                    || !Uri.TryCreate(url,response.Headers["Location"],out next) || !ReleaseRedirect(next))
                    throw new InvalidDataException("Uventet svar fra oppdateringstjeneren");
                url=next;
            }
        }
        throw new InvalidDataException("For mange videresendinger");
    }
    public byte[] Fetch(string name, int max)
    {
        using (var response = Open(name, 0, 2500))
        using (var data = response.GetResponseStream())
        using (var result = new MemoryStream())
        {
            if (response.StatusCode != HttpStatusCode.OK || response.ContentLength > max)
                throw new InvalidDataException("Kunne ikke lese versjonslisten");
            byte[] buffer = new byte[16384];
            int n;
            while ((n = data.Read(buffer,0,buffer.Length)) > 0)
            {
                if (result.Length + n > max) throw new InvalidDataException("For stor versjonsliste");
                result.Write(buffer,0,n);
            }
            return result.ToArray();
        }
    }

    void Prepare(long amount)
    {
        total = amount;
        timer.Start();
        if (silent || amount == 0) return;
        window = new Form { Text="Brostein   /   Oppdaterer", ClientSize=new Size(490,158),
            BackColor=Color.FromArgb(23,23,23), ForeColor=Color.FromArgb(240,239,236), Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath), Font=new Font("Segoe UI",10),
            ControlBox=false, FormBorderStyle=FormBorderStyle.FixedDialog, StartPosition=FormStartPosition.CenterScreen };
        message = new Label { Left=22, Top=16, Width=450, Height=50, Text="Kontrollerer filer …" };
        bar = new ProgressBar {Left=24, Top=72, Width=439, Height=12};
        pause = new Button {Left=237, Top=102, Width=102, Height=36, Text="Pause", FlatStyle=FlatStyle.Flat};
        var stop = new Button {Left=349, Top=102, Width=114, Height=36, Text="Avbryt", FlatStyle=FlatStyle.Flat};
        pause.Click += delegate {
            paused=!paused;
            pause.Text=paused ? "Fortsett" : "Pause";
            if(paused) timer.Stop(); else timer.Start();
        };
        stop.Click += delegate {cancelled=true;};
        window.Controls.AddRange(new Control[]{message,bar,pause,stop});
        window.Show();
        Progress(true);
    }
    void Progress(bool force)
    {
        if (window == null || (!force && timer.ElapsedMilliseconds - last < 80)) return;
        last=timer.ElapsedMilliseconds;
        double speed=received/Math.Max(0.001,timer.Elapsed.TotalSeconds);
        long got=received+resumed;
        bar.Value=(int)Math.Min(100,100.0*got/total);
        message.Text=String.Format("{0:N1} av {1:N1} MB   ·   {2:N1} GB ledig\n",
            got/1000000.0,total/1000000.0,new DriveInfo(Path.GetPathRoot(cache)).AvailableFreeSpace/1e9);
        if (speed>0 && timer.ElapsedMilliseconds>250) message.Text+=String.Format("{0:N1} MB/s   ·   {1:N0} s igjen",
            speed/1000000,(total-got)/speed);
        do {
            Application.DoEvents();
            if(cancelled) throw new OperationCanceledException();
            if(paused) Thread.Sleep(50);
        } while(paused);
    }

    void FetchObject(PackageFile item, string output)
    {
        string partial=Path.Combine(cache,item.sha256+".part");
        long start=File.Exists(partial) ? new FileInfo(partial).Length : 0;
        if (start >= item.size)
        {
            if (item.Matches(partial)) {resumed+=item.size; File.Move(partial,output); return;}
            File.Delete(partial); start=0;
        }
        using (var response=Open("objects/"+item.sha256,start,12000))
        using (var data=response.GetResponseStream())
        {
            if (response.StatusCode==HttpStatusCode.OK) start=0;
            else if (response.StatusCode!=HttpStatusCode.PartialContent ||
                     response.Headers["Content-Range"]!=String.Format(CultureInfo.InvariantCulture,
                        "bytes {0}-{1}/{2}",start,item.size-1,item.size))
                throw new InvalidDataException("Ugyldig delnedlasting");
            if (response.ContentLength>=0 && response.ContentLength!=item.size-start)
                throw new InvalidDataException("Feil filstørrelse");
            resumed+=start;
            using (var dest=new FileStream(partial,start==0 ? FileMode.Create : FileMode.Append,FileAccess.Write,FileShare.None))
            {
                byte[] buffer=new byte[131072];
                int n;
                while ((n=data.Read(buffer,0,buffer.Length))>0)
                {
                    if(dest.Length+n>item.size) throw new InvalidDataException("For stor fil");
                    dest.Write(buffer,0,n);
                    received+=n;
                    Progress(false);
                }
                dest.Flush(true);
            }
        }
        if (new FileInfo(partial).Length<item.size) throw new EndOfStreamException();
        if (!item.Matches(partial))
        {
            File.Delete(partial);
            throw new InvalidDataException("Kontrollsummen stemmer ikke");
        }
        File.Move(partial,output);
        Progress(true);
    }

    // Only objects that need the network are transferred. Stage always contains
    // independent files; damaged data or later writes cannot alter the old slot.
    public void Stage(Manifest next, string current, string stage)
    {
        Directory.CreateDirectory(cache);
        var pending=new List<PackageFile>();
        long need=0;
        foreach (var item in next.files)
        {
            string target=Path.Combine(stage,item.path);
            if (item.Matches(target)) continue;
            if (File.Exists(target)) File.Delete(target);
            need=checked(need+item.size);
            pending.Add(item);
        }
        if (new DriveInfo(Path.GetPathRoot(stage)).AvailableFreeSpace < checked(need+64L*1024*1024))
            throw new InvalidDataException("For lite diskplass");
        var transfers=new List<PackageFile>();
        foreach (var item in pending)
        {
            string old=Path.Combine(current,item.path), target=Path.Combine(stage,item.path);
            Directory.CreateDirectory(Path.GetDirectoryName(target));
            if (item.Matches(old)) File.Copy(old,target);
            else transfers.Add(item);
        }
        Prepare(transfers.Sum(f=>f.size));
        foreach(var item in transfers) FetchObject(item,Path.Combine(stage,item.path));
        foreach (var item in next.files)
        {
            Progress(false);
            if (!item.Matches(Path.Combine(stage,item.path))) throw new InvalidDataException("Skadet spillfil");
        }
    }
    public void Dispose()
    {
        if(window!=null) window.Dispose();
    }
}
