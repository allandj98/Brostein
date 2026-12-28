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
        public int Lap;
    }
    public sealed class Split {
        public int Lap;
        public double Seconds, Meters, Climb, Kcal, AvgWatts, AvgHR, AvgCadence, AvgSpeed, MaxWatts;
    }
    public Point[] Points = new Point[0];
    public Split[] Laps = new Split[0];
    public double AvgWatts=Missing, MaxWatts=Missing, AvgCadence=Missing, MaxCadence=Missing;
    public double AvgHR=Missing, MaxHR=Missing, AvgSpeed=Missing, MaxSpeed=Missing;
    public double Peak5=Missing, Peak60=Missing, Peak300=Missing, Peak1200=Missing;
    public double NP=Missing, WorkKJ=Missing, Wkg=Missing, BodyKg=Missing;
    public double MinAltitude=Missing, MaxAltitude=Missing, AvgGrade=Missing, MinGrade=Missing, MaxGrade=Missing;
    public double Seconds, PowerSeconds, CadenceSeconds, HRSeconds;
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
        public Metric Power, Heart, Rpm, Speed;
        public void Add(Point p) {
            Power.Add(p.Watts,p.Duration);Heart.Add(p.HR,p.Duration);
            Rpm.Add(p.Cadence,p.Duration);Speed.Add(p.Speed,p.Duration);
        }
        public Split Finish(Point start,Point end) {
            return new Split { Lap=end.Lap, Seconds=end.Seconds-start.Seconds, Meters=end.Meters-start.Meters,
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
        p=new Point();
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
                    while(points.Count<totalSeconds*1.1+512 && (raw=reader.ReadLine())!=null) {
                        Point p;
                        if(!Parse(raw,last,totalSeconds,out p))continue;
                        if(points.Count>0 && p.Lap!=last.Lap) {
                            legs.Add(leg.Finish(start,last));leg=new Averages();start=last;
                        }
                        leg.Add(p);all.Add(p);
                        height.Add(p.Altitude,p.Duration);slope.Add(p.Grade,p.Duration);
                        if(double.IsNaN(p.BodyKg) && bodyKg>=35 && bodyKg<=200)p.BodyKg=bodyKg;
                        mass.Add(p.BodyKg,p.Duration);relative.Add(p.Watts/p.BodyKg,p.Duration);
                        points.Add(p);last=p;
                    }
                }
            }
        } catch(IOException) { return result; }
          catch(UnauthorizedAccessException) { return result; }
        if(points.Count==0)return result;
        legs.Add(leg.Finish(start,last));
        result.Points=points.ToArray();result.Laps=legs.ToArray();
        result.Seconds=last.Seconds;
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
        return Points[index].Seconds-Points[index].Duration-Points[index-1].Seconds>1e-6;
    }
    void PowerCurve() {
        Peak5=Peak(5);Peak60=Peak(60);Peak300=Peak(300);Peak1200=Peak(1200);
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
