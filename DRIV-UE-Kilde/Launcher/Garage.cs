using System;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows.Forms;

// The frames were rendered in the Unreal workshop. Decoding one JPEG at a
// time keeps this bootstrap independent of optional Windows media codecs.
sealed class WorkshopMovie:IDisposable {
    readonly FileStream file;
    readonly int fps;
    readonly long[] offsets;
    readonly int[] sizes;
    byte[] bytes;
    MemoryStream buffer;
    Image frame;
    int last=-1;
    public WorkshopMovie(string path){
        file=File.OpenRead(path);
        try{
            using(var input=new BinaryReader(file,System.Text.Encoding.ASCII,true)){
                if(input.ReadInt32()!=0x31565244)throw new InvalidDataException();
                fps=input.ReadInt32();int count=input.ReadInt32();
                if(fps<12||fps>60||count<2||count>1800)throw new InvalidDataException();
                offsets=new long[count];sizes=new int[count];int max=0;
                for(int i=0;i<count;i++){
                    sizes[i]=input.ReadInt32();
                    if(sizes[i]<16||sizes[i]>4194304)throw new InvalidDataException();
                    offsets[i]=file.Position;file.Position+=sizes[i];
                    max=Math.Max(max,sizes[i]);
                }
                if(file.Position!=file.Length)throw new InvalidDataException();
                bytes=new byte[max];
            }
        }catch{file.Dispose();throw;}
    }
    public int Index(double seconds){return (int)(seconds*fps)%sizes.Length;}
    public Image Get(int index){
        if(index==last && frame!=null)return frame;
        Clear();
        file.Position=offsets[index];int n=0;
        while(n<sizes[index]){
            int read=file.Read(bytes,n,sizes[index]-n);
            if(read==0)throw new EndOfStreamException();n+=read;
        }
        buffer=new MemoryStream(bytes,0,n,false);
        frame=Image.FromStream(buffer,false,false);last=index;return frame;
    }
    void Clear(){
        if(frame!=null)frame.Dispose();frame=null;
        if(buffer!=null)buffer.Dispose();buffer=null;
    }
    public void Dispose(){Clear();file.Dispose();}
}

sealed partial class Window {
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h,out uint process);
    int DesignHeight{get{return showMovie||page==0?630:708;}}
    readonly Stopwatch movieTime=new Stopwatch();
    readonly int ownId=Process.GetCurrentProcess().Id;
    WorkshopMovie movie;
    Image poster;
    bool showMovie,guestOnce;
    volatile int gameId;
    int index,totalDrawn;
    EventWaitHandle ticket;
    string ticketId;
    Rectangle restoreBounds;
    FormWindowState restoreState;
    void LoadFilm(){
        try{movie=new WorkshopMovie(Path.Combine(s.slot,"Garage.drv"));}catch{movie=null;}
        if(poster==null)try{poster=Image.FromFile(Path.Combine(s.slot,"Garage.jpg"));}catch{poster=null;}
    }
    void DisposeFilm(){
        if(movie!=null)movie.Dispose();movie=null;
        if(poster!=null)poster.Dispose();poster=null;
        if(ticket!=null)ticket.Dispose();ticket=null;
    }
    void StartMovie(){
        if(movie==null)LoadFilm();
        if(ticket!=null)ticket.Dispose();
        ticketId=Guid.NewGuid().ToString("N");
        ticket=new EventWaitHandle(false,EventResetMode.ManualReset,@"Local\DRIV.Menu."+ticketId);
        showMovie=true;gameId=0;index=totalDrawn=0;
        restoreBounds=Bounds;restoreState=WindowState;
        if(!Program.Preview){
            var area=Screen.FromControl(this).WorkingArea;
            if(WindowState==FormWindowState.Normal){
                var k=Math.Min(1f,Math.Min((area.Width-30)/1440f,(area.Height-48)/810f));
                ClientSize=new Size((int)(1440*k),(int)(810*k));
                Location=new Point(area.Left+(area.Width-Width)/2,area.Top+(area.Height-Height)/2);
            }
            if(ContainsFocus)TopMost=true;
        }
        actions.Clear();Cursor=Cursors.Default;
        movieTime.Restart();timer.Interval=16;Refresh();
        s.Trace("movie-start\t"+(movie!=null?"garage":"poster"));
        CaptureFrame("Film");
    }
    void CaptureFrame(string name){
        if(!Program.Preview)return;
        using(var pic=new Bitmap(ClientSize.Width,ClientSize.Height)){
            using(var graphics=Graphics.FromImage(pic))
                OnPaint(new PaintEventArgs(graphics,ClientRectangle));
            pic.Save(Path.Combine(s.home,name+".png"),ImageFormat.Png);
        }
    }
    void Advance(){
        if(ticket!=null && ticket.WaitOne(0)){HandOff("menu-ready");return;}
        if(!Program.Preview){
            uint pid;GetWindowThreadProcessId(GetForegroundWindow(),out pid);
            bool active=WindowState!=FormWindowState.Minimized && (pid==ownId || pid==gameId && gameId>0);
            if(TopMost!=active)TopMost=active;
        }
        int next=movie!=null?movie.Index(movieTime.Elapsed.TotalSeconds):(int)(movieTime.ElapsedMilliseconds/50);
        if(index==next)return;index=next;
        if(WindowState!=FormWindowState.Minimized)Invalidate();
    }
    void HandOff(string reason){
        if(!showMovie)return;
        s.Trace("movie-stop\t"+reason+"\t"+movieTime.ElapsedMilliseconds+"\t"+totalDrawn);
        showMovie=false;timer.Interval=250;movieTime.Stop();
        bool focused=ContainsFocus;
        TopMost=false;Hide();
        if(playing && !Program.Preview && gameId>0){
            try{
                using(var game=Process.GetProcessById(gameId)){
                    var hwnd=game.MainWindowHandle;
                    if(hwnd!=IntPtr.Zero && (focused || GetForegroundWindow()==IntPtr.Zero))
                        SetForegroundWindow(hwnd);
                }
            }catch(ArgumentException){}catch(InvalidOperationException){}
        }
        Bounds=restoreBounds;WindowState=restoreState;
        if(movie!=null){movie.Dispose();movie=null;}
    }
    [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr hwnd);
    void Cover(Image pic,int left,int top,int width,int height){
        if(pic==null)return;
        float scale=Math.Max(width/(float)pic.Width,height/(float)pic.Height);
        g.DrawImage(pic,new Rectangle(left,top,width,height),(pic.Width-width/scale)/2,(pic.Height-height/scale)/2,width/scale,height/scale,GraphicsUnit.Pixel);
    }
    void Shade(Rectangle bounds,Color from,Color to,float angle){
        using(var b=new LinearGradientBrush(bounds,from,to,angle))g.FillRectangle(b,bounds);
    }
    // Use the website's transparent wordmark at every size. The source
    // stream can close after cloning into the per-window bitmap.
    static Bitmap LoadWordmark(){
        using(var data=typeof(Window).Assembly.GetManifestResourceStream("Brostein.tempo.png"))
        using(var original=Image.FromStream(data))
            return new Bitmap(original);
    }
    readonly Bitmap wordmark=LoadWordmark();
    void Logo(int x,int y,int width){
        float ratio=ClientSize.Width*(float)DesignHeight/(1120*Math.Max(1,ClientSize.Height));
        float w=width/Math.Max(1,ratio),h=w*wordmark.Height/wordmark.Width*ratio;
        float baseH=width*wordmark.Height/(float)wordmark.Width;
        var quality=g.InterpolationMode;
        g.InterpolationMode=InterpolationMode.HighQualityBicubic;
        g.DrawImage(wordmark,new RectangleF(x,y+(baseH-h)/2,w,h));
        g.InterpolationMode=quality;
    }
    void Pill(Rectangle r,Color color,int diameter){
        using(var p=new GraphicsPath()){
            p.AddArc(r.Left,r.Top,diameter,diameter,180,90);
            p.AddArc(r.Right-diameter,r.Top,diameter,diameter,270,90);
            p.AddArc(r.Right-diameter,r.Bottom-diameter,diameter,diameter,0,90);
            p.AddArc(r.Left,r.Bottom-diameter,diameter,diameter,90,90);p.CloseFigure();
            using(var b=new SolidBrush(color))g.FillPath(b,p);
        }
    }
    void PaintMovie(){
        g.InterpolationMode=InterpolationMode.Bilinear;
        Image frame=poster;
        if(movie!=null){
            try{frame=movie.Get(index);totalDrawn++;}
            catch{movie.Dispose();movie=null;s.Trace("movie-fallback");}
        }
        Cover(frame,0,0,1120,630);
        Shade(new Rectangle(0,0,1120,135),Color.FromArgb(140,ink),Color.FromArgb(0,ink),90);
        Shade(new Rectangle(0,510,1120,120),Color.FromArgb(0,ink),Color.FromArgb(211,ink),90);
        Logo(39,32,184);
        using(var pen=new Pen(paper,3.2f)){
            pen.StartCap=pen.EndCap=LineCap.Round;
            g.DrawArc(pen,42,574,20,20,(float)(movieTime.Elapsed.TotalSeconds*280%360),249);
        }
        TextAt(playing?L("Laster Brostein","Loading Brostein"):s.paused?L("På pause","Paused"):L("Klargjør spillet","Preparing game"),76,564,340,39,17,paper,true);
        if(!playing && s.goal>0){
            long done=Math.Min(s.goal,s.downloaded+s.resumed+s.reused+s.local);
            double rate=s.downloaded/Math.Max(0.1,s.transfer.Elapsed.TotalSeconds);
            string eta=rate>0 && !s.paused?"  ·  "+Math.Ceiling((s.goal-done)/rate)+L(" s igjen"," s left"):"";
            TextAt(MB(done)+" / "+MB(s.goal)+eta,391,564,419,39,16,paper,false,2);
            Rect(41,611,1037,4,line);Rect(41,611,(int)(1037d*done/s.goal),4,positive);
        }
        if(playing && movieTime.Elapsed.TotalSeconds>45)
            Button(L("Skjul film","Hide"),925,562,153,40,()=>HandOff("dismissed"),0,14,true);
        if(!playing && movieTime.Elapsed.TotalSeconds>3){
            Button(s.paused?L("Fortsett","Resume"):"Pause",833,562,111,40,()=>TogglePause(),0,14,true);
            Button(L("Avbryt","Cancel"),954,562,124,40,()=>s.cancel=true,0,14,true);
        }
    }
}
