using System;
using System.IO;
using System.Text;
using System.Globalization;

partial class Driv {
    // Older diaries have just active time. New streams also store cumulative
    // paused time. Neither contains a measured GPS track.
    static void SaveFit(string file,Tour ride,RideStats readings){
        string temp=file+"."+Guid.NewGuid().ToString("N")+".tmp";
        try{
            using(var stream=new FileStream(temp,FileMode.CreateNew,FileAccess.ReadWrite,FileShare.None,65536))
            using(var writer=new BinaryWriter(stream,Encoding.UTF8)){
                new FitActivity(writer,ride,readings).Encode();
                stream.Flush(true);
            }
            if(File.Exists(file))File.Replace(temp,file,null);else File.Move(temp,file);
        }finally{try{if(File.Exists(temp))File.Delete(temp);}catch(IOException){}}
    }

    // FIT 2.0 activity, little-endian definitions. A value outside the field
    // range is unavailable (FIT invalid sentinel), never a fabricated reading.
    sealed class FitActivity {
        const byte Enum=0,U8=2,U16=0x84,S16=0x83,U32=0x86,Z32=0x8C,Str=7;
        const byte Cycling=2,Virtual=58;
        const ushort Development=255;
        const double NA=double.NaN;
        static readonly DateTime Epoch=new DateTime(1989,12,31,0,0,0,DateTimeKind.Utc);
        readonly BinaryWriter w;
        readonly Tour tour;
        readonly RideStats stats;
        readonly uint start,end,serial;
        readonly string label;
        static double Round(double n){return Math.Round(n,MidpointRounding.AwayFromZero);}
        internal FitActivity(BinaryWriter writer,Tour t,RideStats a){
            w=writer;tour=t;stats=a;
            double finish=Math.Floor((t.Day.ToUniversalTime()-Epoch).TotalSeconds);
            if(finish-t.Seconds-a.Paused<0x10000000||finish>=uint.MaxValue-86400)
                throw new InvalidDataException("Tidspunktet ligger utenfor det FIT kan lagre.");
            // Round the UTC start down to a whole second, so the final
            // incomplete interval still gets its own sample. FIT timer
            // durations below retain milliseconds.
            end=(uint)finish;start=end-(uint)Math.Ceiling(t.Seconds+a.Paused);
            serial=uint.Parse(t.Id.Substring(t.Id.Length-8),NumberStyles.HexNumber,CultureInfo.InvariantCulture);
            if(serial==0)serial=1;
            label=t.Together?(t.Sensor?"Brostein Hold sammen":"Brostein Test Assisted"):
                t.Sensor?"Brostein":"Brostein Manuell test";
        }
        uint At(double seconds){return seconds<=0?start:Math.Min(end,start+(uint)Math.Ceiling(seconds));}
        static uint Value(double n,uint invalid){
            double x=Round(n);
            return x>=0&&x<invalid?(uint)x:invalid;
        }
        void Small(double v){w.Write((byte)Value(v,byte.MaxValue));}
        void Short(double v){w.Write((ushort)Value(v,ushort.MaxValue));}
        void Long(double v){w.Write(Value(v,uint.MaxValue));}
        void TextField(string text,int size){
            var bytes=new byte[size];
            int charsUsed,bytesUsed;bool completed;
            Encoding.UTF8.GetEncoder().Convert(text.ToCharArray(),0,text.Length,bytes,0,size-1,true,
                out charsUsed,out bytesUsed,out completed);
            w.Write(bytes);
        }
        void Define(byte local,ushort global,params byte[] fields){
            w.Write((byte)(0x40|local));w.Write((ushort)0);w.Write(global);
            w.Write((byte)(fields.Length/3));w.Write(fields);
        }
        void Begin(byte local){w.Write(local);}
        void Definitions(){
            Define(0,0,0,1,Enum,1,2,U16,2,2,U16,3,4,Z32,4,4,U32,8,24,Str);
            Begin(0);Small(4);Short(Development);Short(1);w.Write(serial);w.Write(start);TextField(label,24);
            Define(1,23,253,4,U32,0,1,U8,2,2,U16,3,4,Z32,4,2,U16,19,24,Str);
            Begin(1);w.Write(start);Small(0);Short(Development);w.Write(serial);Short(1);TextField(label,24);
            Define(2,21,253,4,U32,0,1,Enum,1,1,Enum,4,1,U8);
            Define(3,20,253,4,U32,5,4,U32,6,2,U16,2,2,U16,9,2,S16,7,2,U16,3,1,U8,4,1,U8);
            Define(4,19,253,4,U32,254,2,U16,0,1,Enum,1,1,Enum,2,4,U32,
                7,4,U32,8,4,U32,9,4,U32,11,2,U16,13,2,U16,15,1,U8,17,1,U8,19,2,U16,20,2,U16,
                21,2,U16,23,1,Enum,24,1,Enum,25,1,Enum,39,1,Enum,16,1,U8,18,1,U8,41,4,U32,71,2,U16);
            Define(5,18,253,4,U32,254,2,U16,0,1,Enum,1,1,Enum,2,4,U32,5,1,Enum,6,1,Enum,
                7,4,U32,8,4,U32,9,4,U32,11,2,U16,14,2,U16,15,2,U16,16,1,U8,17,1,U8,18,1,U8,19,1,U8,
                20,2,U16,21,2,U16,22,2,U16,25,2,U16,26,2,U16,34,2,U16,48,4,U32,110,96,Str,35,2,U16,36,2,U16,45,2,U16);
            Define(6,34,253,4,U32,0,4,U32,1,2,U16,2,1,Enum,3,1,Enum,4,1,Enum,5,4,U32);
        }
        // Describe the steps actually ridden. Targets for ramps and manual
        // changes are time-weighted. FIT encodes absolute watts as 1000 + W.
        void Workout(){
            if(!stats.Structured)return;
            int count=Array.FindAll(stats.Laps,l=>l.Kind>=0).Length;
            Define(7,26,4,1,Enum,11,1,Enum,6,2,U16,8,64,Str,17,72,Str);
            Begin(7);Small(Cycling);Small(Virtual);Short(count);TextField(label+" - "+tour.Route.Title,64);
            TextField(double.IsNaN(stats.Progress)?"":stats.Progress.ToString("0.0",CultureInfo.InvariantCulture)+" % gjennomført",72);
            Define(8,27,254,2,U16,0,32,Str,1,1,Enum,2,4,U32,3,1,Enum,4,4,U32,5,4,U32,6,4,U32,7,1,Enum);
            int index=0;
            foreach(var lap in stats.Laps){
                if(lap.Kind<0)continue;
                Begin(8);Short(index++);TextField(lap.Interval+" "+lap.Phase,32);
                Small(0);Long(1000*lap.Seconds);Small(lap.Target>0?4:2);Long(0);
                Long(1000+lap.Target);Long(1000+lap.Target);Small(lap.FitIntensity);
            }
        }
        void Timer(uint when,byte kind){
            Begin(2);w.Write(when);Small(0);Small(kind);Small(0);
        }
        void Record(uint time,double meters,double speed=NA,double height=NA,double grade=NA,
                    double power=NA,double heart=NA,double cadence=NA){
            Begin(3);w.Write(time);Long(meters*100);Short(speed*1000/3.6);Short((height+500)*5);
            w.Write(double.IsNaN(grade)?short.MaxValue:(short)Round(grade*100));
            Short(power);Small(heart);Small(cadence);
        }
        struct Mean {
            double sum,duration;
            public void Add(double v,double dt){if(!double.IsNaN(v)){sum+=v*dt;duration+=dt;}}
            public double Result{get{return duration>0?sum/duration:NA;}}
        }
        void Records(){
            var p=stats.Points;
            Record(start,0);
            uint last=start;
            for(int i=0;i<p.Length;){
                // Boundary fractions can share a whole FIT second. Keep the
                // cumulative endpoint and time-weight each available channel.
                last=At(p[i].Seconds+p[i].Paused);
                Mean power=new Mean(),hr=new Mean(),cad=new Mean(),speed=new Mean(),grade=new Mean();
                do{
                    double previous=i>0?p[i-1].Paused:0;
                    if(p[i].Paused>previous){
                        double stop=i>0?p[i-1].Seconds:0;
                        var stopped=At(stop+previous);var resumed=At(stop+p[i].Paused);
                        // FIT timestamps count whole seconds. Sub-second breaks
                        // remain exact in the lap and session durations below.
                        if(resumed>stopped){Timer(stopped,1);Timer(resumed,0);}
                    }
                    var s=p[i++];double dt=s.Duration;
                    power.Add(s.Watts,dt);hr.Add(s.HR,dt);cad.Add(s.Cadence,dt);
                    speed.Add(s.Speed,dt);grade.Add(s.Grade,dt);
                }while(i<p.Length&&At(p[i].Seconds+p[i].Paused)==last);
                var point=p[i-1];
                Record(last,last==end?tour.Meters:Math.Min(point.Meters,tour.Meters),speed.Result,point.Altitude,
                       grade.Result,power.Result,hr.Result,cad.Result);
            }
            if(last<end)Record(end,tour.Meters);
        }
        int Laps(){
            int count=Math.Max(1,stats.Laps.Length);
            if(count>=ushort.MaxValue)throw new InvalidDataException("For mange runder i én FIT-økt.");
            double elapsed=0,paused=0,distance=0,kcal=0,climb=0;
            bool hasIntervals=Array.Exists(stats.Laps,lap=>lap.Interval>0);
            int stepIndex=0;
            for(int i=0;i<count;i++){
                var leg=stats.Laps.Length>0?stats.Laps[i]:null;
                bool final=i==count-1;
                double next=final?tour.Seconds:Math.Min(tour.Seconds,elapsed+leg.Seconds);
                double metres=final?tour.Meters:Math.Min(tour.Meters,distance+leg.Meters);
                double energy=final?tour.Kcal:Math.Min(tour.Kcal,kcal+leg.Kcal);
                double ascent=final?tour.Climb:Math.Min(tour.Climb,climb+leg.Climb);
                double pauseEnd=final?stats.Paused:Math.Min(stats.Paused,paused+leg.Paused);
                double ms=Round(next*1000)-Round(elapsed*1000);
                Begin(4);w.Write(final?end:At(next+pauseEnd));Short(i);Small(9);Small(1);w.Write(At(elapsed+paused));
                Long(ms+Round(pauseEnd*1000)-Round(paused*1000));Long(ms);
                Long(Round(metres*100)-Round(distance*100));Short(Round(energy)-Round(kcal));
                Short((metres-distance)*1000/(next-elapsed));Small(leg==null?NA:leg.AvgHR);Small(leg==null?NA:leg.AvgCadence);
                Short(leg==null?NA:leg.AvgWatts);Short(leg==null?NA:leg.MaxWatts);
                Short(Round(ascent)-Round(climb));
                Small(stats.Structured?leg.FitIntensity:!hasIntervals?0:leg.Interval>0?5:i==0?2:final?3:4);
                Small(final?7:4);Small(Cycling);Small(Virtual);
                Small(leg==null?NA:leg.MaxHR);Small(leg==null?NA:leg.MaxCadence);Long(leg==null?NA:leg.Work);
                Short(leg!=null&&leg.Kind>=0?stepIndex++:NA);
                elapsed=next;paused=pauseEnd;distance=metres;kcal=energy;climb=ascent;
            }
            return count;
        }
        void Summaries(int laps){
            double ms=tour.Seconds*1000;
            Begin(5);w.Write(end);Short(0);Small(8);Small(1);w.Write(start);Small(Cycling);Small(Virtual);
            Long(Round(ms)+Round(stats.Paused*1000));Long(ms);Long(tour.Meters*100);Short(tour.Kcal);
            Short(tour.Meters*1000/tour.Seconds);Short(stats.MaxSpeed*1000/3.6);
            Small(stats.AvgHR);Small(stats.MaxHR);Small(stats.AvgCadence);Small(stats.MaxCadence);
            Short(stats.AvgWatts);Short(stats.MaxWatts);Short(tour.Climb);Short(0);Short(laps);
            Short(stats.NP);Long(stats.WorkKJ*1000);TextField(label+" - "+tour.Route.Title,96);
            Short(10*stats.Stress);Short(1000*stats.Intensity);Short(stats.Ftp);
            Begin(6);w.Write(end);Long(ms);Short(1);Small(0);Small(26);Small(1);
            Long(end+TimeZoneInfo.Local.GetUtcOffset(tour.Day.ToUniversalTime()).TotalSeconds);
        }
        static ushort Crc(Stream stream,long length){
            int crc=0;
            stream.Position=0;
            byte[] block=new byte[32768];
            while(length>0){
                int n=stream.Read(block,0,(int)Math.Min(length,block.Length));
                if(n<=0)throw new EndOfStreamException();
                for(int i=0;i<n;i++){
                    crc^=block[i];
                    for(int bit=0;bit<8;bit++)crc=(crc>>1)^((crc&1)==0?0:0xA001);
                }
                length-=n;
            }
            return (ushort)crc;
        }
        internal void Encode(){
            var stream=w.BaseStream;
            w.Write(new byte[14]);
            Definitions();Workout();Timer(start,0);Records();Timer(end,4);Summaries(Laps());
            w.Flush();long length=stream.Length;
            stream.Position=0;Small(14);Small(0x20);Short(21171);Long(length-14);
            w.Write(Encoding.ASCII.GetBytes(".FIT"));w.Flush();
            w.Write(Crc(stream,12));w.Flush();
            w.Write(Crc(stream,length));w.Flush();
        }
    }
}
