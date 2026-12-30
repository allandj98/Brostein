using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;

// .stream is written at one-second boundaries, lap boundaries and on exit.
// Values describe the interval *ending* at Seconds. A missing channel is
// independent of the others. Measured zero power and coasting both count.
public sealed class RideStats {
    const double Missing = double.NaN;
    public struct Point {
        public double Seconds, Duration, Meters, Climb, Kcal, Watts, Cadence, HR, Speed, Altitude, Grade, BodyKg;
        public int Lap, Interval, Block, Kind;
        public double Target, Progress, Ftp;
        public double Paused;
        public bool Finished;
    }
    public sealed class Split {
        public int Lap, Interval, Kind;
        public double MaxHR, MaxCadence, Target, Work, Wkg;
        public string Phase {get{
            switch(Kind){
                case 0:return "Oppvarming";case 1:return "Drag";case 2:return "Pause";
                case 3:return "Seriepause";case 4:return "Nedkjøring";case 5:return "Fri sykling";
                default:return "Runde";
            }
        }}
        public int FitIntensity {get{
            switch(Kind){
                case 0:return 2;case 1:return 5;case 2:return 4;
                case 3:return 1;case 4:return 3;default:return 0;
            }
        }}
        public bool Finished;
        public double Seconds, Paused, Meters, Climb, Kcal, AvgWatts, AvgHR, AvgCadence, AvgSpeed, MaxWatts;
    }
    public Point[] Points = new Point[0];
    public Split[] Laps = new Split[0];
    public double AvgWatts=Missing, MaxWatts=Missing, AvgCadence=Missing, MaxCadence=Missing;
    public double AvgHR=Missing, MaxHR=Missing, AvgSpeed=Missing, MaxSpeed=Missing;
    public double Peak5=Missing, Peak60=Missing, Peak300=Missing, Peak1200=Missing;
    public double NP=Missing, WorkKJ=Missing, Wkg=Missing, BodyKg=Missing;
    public double MinAltitude=Missing, MaxAltitude=Missing, AvgGrade=Missing, MinGrade=Missing, MaxGrade=Missing;
    public double Seconds, Paused, PowerSeconds, CadenceSeconds, HRSeconds;
    public static readonly int[] Durations={1,5,15,30,60,120,180,300,600,1200,1800,3600};
    public readonly double[] Peaks=Array.ConvertAll(Durations,delegate(int d){return Missing;});
    public int[] PowerLimits,HeartLimits;
    static int[] ReadLimits(string[] parts,int offset,int count,int max){
        var limits=new int[count];
        for(int j=0;j<count;j++){
            int limit;
            if(!int.TryParse(parts[offset+j],out limit)||limit<=0||limit>max||(j>0&&limit<=limits[j-1]))return null;
            limits[j]=limit;
        }
        return limits;
    }
    public bool Structured;
    public double Progress=Missing,Ftp=Missing;
    public double Intensity {get{return Ftp>0?NP/Ftp:Missing;}}
    public double Stress {get{return Intensity*Intensity*PowerSeconds/36;}}
    public bool HasPower { get { return PowerSeconds>0; } }
    public bool HasCadence { get { return CadenceSeconds>0; } }
    public bool HasHR { get { return HRSeconds>0; } }
    public bool HasData { get { return Points.Length!=0; } }

    struct Metric {
        public double Sum, Time, Low, High;
        public double Avg { get { return Time>0 ? Sum/Time : Missing; } }
        public double Max { get { return Time>0 ? High : Missing; } }
        public double Min { get { return Time>0 ? Low : Missing; } }
        public void Add(double value,double dt) {
            if(double.IsNaN(value)||dt<=0)return;
            if(Time==0||value>High)High=value;
            if(Time==0||value<Low)Low=value;
            Sum+=dt*value;Time+=dt;
        }
    }
    struct Averages {
        public Metric Power, Heart, Rpm, Speed, Goal, Relative;
        public void Add(Point p) {
            Power.Add(p.Watts,p.Duration);Heart.Add(p.HR,p.Duration);
            Goal.Add(p.Target,p.Duration);
            if(p.BodyKg>0)Relative.Add(p.Watts/p.BodyKg,p.Duration);
            Rpm.Add(p.Cadence,p.Duration);Speed.Add(p.Speed,p.Duration);
        }
        public Split Finish(Point start,Point end) {
            return new Split { Lap=end.Lap, Interval=end.Interval, Finished=end.Finished, Kind=end.Kind,
                MaxHR=Heart.Max,MaxCadence=Rpm.Max,Target=Goal.Avg,Work=Power.Time>0?Power.Sum:Missing,Wkg=Relative.Avg,
                Seconds=end.Seconds-start.Seconds, Paused=end.Paused-start.Paused, Meters=end.Meters-start.Meters,
                Climb=end.Climb-start.Climb, Kcal=end.Kcal-start.Kcal, AvgWatts=Power.Avg,
                MaxWatts=Power.Max, AvgCadence=Rpm.Avg, AvgSpeed=Speed.Avg, AvgHR=Heart.Avg };
        }
    }
    static double Field(string text,double min,double max) {
        double v;
        return double.TryParse(text,NumberStyles.Float,CultureInfo.InvariantCulture,out v)
            && v>=min && v<=max ? v : Missing;
    }
    static bool Parse(string raw,Point last,double limit,out Point p) {
        p=new Point{Kind=-1,Target=Missing,Progress=Missing,Ftp=Missing};
        if(raw.Length>1024)return false;
        string[] f=raw.Split('|');
        if(f.Length<11)return false;
        p.Seconds=Field(f[0],0,limit+.00001);
        p.Meters=Field(f[1],last.Meters,25000000);
        p.Climb=Field(f[2],last.Climb,25000000);
        p.Kcal=Field(f[3],last.Kcal,3000000);
        if(!(p.Seconds>last.Seconds)||double.IsNaN(p.Meters+p.Climb+p.Kcal)
            ||!int.TryParse(f[10],NumberStyles.None,CultureInfo.InvariantCulture,out p.Lap)
            ||p.Lap<last.Lap||p.Lap>65534)return false;
        // A truncated row or a lost second must not extend the next measurement
        // backwards over a gap, or create an artificial sustained power record.
        p.Duration=Math.Min(1,p.Seconds-last.Seconds);
        p.Watts=Field(f[4],0,5000);
        p.Cadence=Field(f[5],0,300);
        p.HR=Field(f[6],1,255);
        p.Speed=Field(f[7],0,200);
        p.Altitude=Field(f[8],-1000,10000);
        p.Grade=Field(f[9],-100,100);
        p.BodyKg=f.Length>11 ? Field(f[11],35,200) : Missing;
        // The optional suffix is absent in pre-update diaries. Active time
        // remains continuous across pauses, but effort records must not.
        if(f.Length>12) {
            if(f.Length<15 ||
               !int.TryParse(f[12],NumberStyles.None,CultureInfo.InvariantCulture,out p.Interval) ||
               !int.TryParse(f[13],NumberStyles.None,CultureInfo.InvariantCulture,out p.Block) ||
               p.Block<last.Block || p.Interval>65534)return false;
            p.Paused=Field(f[14],last.Paused,30*86400);
            if(double.IsNaN(p.Paused))return false;
            p.Finished=f.Length>15 && f[15]=="1";
            if(f.Length>=20){
                int kind;
                if(int.TryParse(f[16],NumberStyles.None,CultureInfo.InvariantCulture,out kind)&&kind>=0&&kind<=5&&p.Interval>0){
                    p.Kind=kind;
                    p.Target=Field(f[17],1,5000);
                    p.Progress=Field(f[18],0,100);
                }
                p.Ftp=Field(f[19],50,700);
            }
        }
        return true;
    }
    public static RideStats Read(string path,double totalSeconds,double bodyKg) {
        RideStats result=new RideStats();
        if(!(totalSeconds>0 && totalSeconds<=604800)||!File.Exists(path))return result;
        List<Point> points=new List<Point>();
        List<Split> legs=new List<Split>();
        Averages all=new Averages(),leg=new Averages();
        Metric height=new Metric(),slope=new Metric(),mass=new Metric(),relative=new Metric();
        Point last=new Point(),start=new Point();
        try {
            using(FileStream file=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite)) {
                if(file.Length>96L*1024*1024)return result;
                using(StreamReader reader=new StreamReader(file)) {
                    string raw;
                    while(points.Count<totalSeconds*2+512 && (raw=reader.ReadLine())!=null) {
                        Point p;
                        if(!Parse(raw,last,totalSeconds,out p))continue;
                        if(points.Count==0 && raw.Length<1024){
                            string[] parts=raw.Split('|');
                            if(parts.Length>=30){
                                result.PowerLimits=ReadLimits(parts,20,6,4999);
                                result.HeartLimits=ReadLimits(parts,26,4,250);
                            }
                        }
                        if(p.Kind>=0){
                            result.Structured=true;
                            if(!double.IsNaN(p.Progress))result.Progress=p.Progress;
                        }
                        if(double.IsNaN(result.Ftp)&&p.Ftp>0)result.Ftp=p.Ftp;
                        // A programmed step can continue across the finish line.
                        // The first free lap after the plan remains a distinct lap.
                        bool nextStep=p.Kind!=last.Kind || p.Interval!=last.Interval;
                        if(points.Count>0 && (nextStep || (p.Kind<0 && (p.Lap!=last.Lap || last.Finished)))) {
                            if(last.Kind>=0)last.Finished=true;
                            legs.Add(leg.Finish(start,last));leg=new Averages();start=last;
                        }
                        if(double.IsNaN(p.BodyKg) && bodyKg>=35 && bodyKg<=200)p.BodyKg=bodyKg;
                        leg.Add(p);all.Add(p);
                        height.Add(p.Altitude,p.Duration);slope.Add(p.Grade,p.Duration);
                        mass.Add(p.BodyKg,p.Duration);relative.Add(p.Watts/p.BodyKg,p.Duration);
                        points.Add(p);last=p;
                    }
                }
            }
        } catch(IOException) { return result; }
          catch(UnauthorizedAccessException) { return result; }
        if(points.Count==0)return result;
        if(last.Kind>=0 && last.Progress>=99.999)last.Finished=true;
        legs.Add(leg.Finish(start,last));
        result.Points=points.ToArray();result.Laps=legs.ToArray();
        result.Seconds=last.Seconds;result.Paused=last.Paused;
        result.PowerSeconds=all.Power.Time;result.CadenceSeconds=all.Rpm.Time;result.HRSeconds=all.Heart.Time;
        result.AvgWatts=all.Power.Avg;result.MaxWatts=all.Power.Max;
        result.AvgCadence=all.Rpm.Avg;result.MaxCadence=all.Rpm.Max;
        result.AvgHR=all.Heart.Avg;result.MaxHR=all.Heart.Max;
        result.AvgSpeed=all.Speed.Avg;result.MaxSpeed=all.Speed.Max;
        result.MinAltitude=height.Min;result.MaxAltitude=height.Max;result.BodyKg=mass.Avg;
        result.MinGrade=slope.Min;result.MaxGrade=slope.Max;result.AvgGrade=slope.Avg;
        if(result.HasPower) {
            result.WorkKJ=all.Power.Sum/1000;
            result.Wkg=relative.Avg;
            result.PowerCurve();
        }
        return result;
    }

    // The exact maximum of a piecewise-constant signal's window mean has
    // either its left or right edge on a sample boundary. Sweep both ways.
    double Peak(double width) {
        double best=-1;
        if(PowerSeconds+1e-6<width)return Missing;
        for(int step=1;step>=-1;step-=2) {
            int first=step>0?0:Points.Length-1,old=first;
            double span=0,energy=0;
            for(int i=first;i>=0 && i<Points.Length;i+=step) {
                Point p=Points[i];
                int k=step>0?i:i+1;
                if(k>0 && k<Points.Length && Gap(k)) { old=i;span=energy=0; }
                if(double.IsNaN(p.Watts)) { old=i+step;span=energy=0;continue; }
                span+=p.Duration;energy+=p.Watts*p.Duration;
                if(span+1e-6<width)continue;
                while(span-Points[old].Duration>=width) {
                    span-=Points[old].Duration;energy-=Points[old].Watts*Points[old].Duration;old+=step;
                }
                best=Math.Max(best,(energy-Points[old].Watts*Math.Max(0,span-width))/width);
            }
        }
        return best<0 ? Missing : best;
    }
    bool Gap(int index) {
        var here=Points[index];var prev=Points[index-1];
        return here.Block!=prev.Block || here.Paused>prev.Paused ||
            here.Seconds-here.Duration-prev.Seconds>1e-6;
    }
    // Use the same adjustable FTP for all rides viewed, including old files.
    // Zero power belongs to recovery. Missing data has no zone.
    public static readonly int[] ZoneLimits={55,75,90,105,120,150};
    public double[] ZoneTimes(int ftp) {
        if(ftp<=0)throw new ArgumentOutOfRangeException("ftp");
        var times=new double[ZoneLimits.Length+1];
        foreach(var p in Points) {
            if(double.IsNaN(p.Watts))continue;
            int zone=0;
            while(zone<ZoneLimits.Length && 100*p.Watts>ftp*ZoneLimits[zone])zone++;
            times[zone]+=p.Duration;
        }
        return times;
    }
    public double[] ProfileZones(int[] limits,bool pulse) {
        var times=new double[limits.Length+1];
        foreach(var p in Points) {
            double reading=pulse?p.HR:p.Watts;
            if(double.IsNaN(reading))continue;
            int zone=0;
            while(zone<limits.Length && reading>limits[zone])zone++;
            times[zone]+=p.Duration;
        }
        return times;
    }
    void PowerCurve() {
        for(int k=0;k<Durations.Length;k++)Peaks[k]=Peak(Durations[k]);
        Peak5=Peaks[1];Peak60=Peaks[4];Peak300=Peaks[7];Peak1200=Peaks[9];
        // Match the UE HUD: one result per complete second, beginning at
        // second 30. Never pad the beginning or the final fraction with zero.
        double[] ring=new double[30];
        double fourth=0,rolling=0,seconds=0,joules=0;
        int used=0,n=0;
        for(int i=0;i<Points.Length;i++) {
            Point p=Points[i];
            if(double.IsNaN(p.Watts)||(i>0 && Gap(i))) {
                used=0;rolling=seconds=joules=0;
                if(double.IsNaN(p.Watts))continue;
            }
            double left=p.Duration;
            while(left>1e-10) {
                double dt=Math.Min(left,1-seconds);
                joules+=dt*p.Watts;seconds+=dt;left-=dt;
                if(seconds<1-1e-9)continue;
                int index=used%30;
                if(used>=30)rolling-=ring[index];
                ring[index]=joules;rolling+=joules;
                seconds=joules=0;
                if(++used>=30) {
                    double v=rolling/30;
                    fourth+=v*v*v*v;n++;
                }
            }
        }
        if(n>0)NP=Math.Sqrt(Math.Sqrt(fourth/n));
    }
}
