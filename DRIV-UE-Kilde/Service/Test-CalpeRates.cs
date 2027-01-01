using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Security.Cryptography;

// Compile separately with CalpeRates.cs, no STANDALONE define or game binary.
// Every value generated here is synthetic. The random test folder is isolated.
static class TestCalpeRates {
    static int index; static void Check(bool v){index++; if(!v)throw new Exception("Rates validation failed "+index);}
    static void Main(){try{Test();}catch(Exception e){Console.WriteLine(e);Environment.ExitCode=1;}} static void Test(){
        var root=Path.Combine(Path.GetTempPath(),"Driv-TestRates-"+Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(root);
        try {
            const string key="calperates_0123456789abcdef0123456789abcdef";
            string note="calperates-1|"+key+"|29726|36226|3720.500000|1300000|5020.500000|6500.000000";
            string trace=Path.Combine(root,"synthetic.stream"),board=Path.Combine(root,"test.dat");
            var lines=Enumerable.Range(0,1301).Select(i=>String.Format(CultureInfo.InvariantCulture,
                "{0:F6}|{1:F6}|0|0|247|95|130|18|300|5|0|90|1|0|0|0",3720.5+i,29726+5*i)).ToArray();
            File.WriteAllLines(trace,lines);
            Func<int> read=()=>RatesResults.Validate(note,key,trace,6000,true);
            Check(read()==1300000);
            Check(RatesResults.Validate(note,key,trace,6000,false)==0);
            Check(RatesResults.Validate(note,key,trace,4500,true)==0);
            Check(RatesResults.Validate(note.Replace("29726","29725"),key,trace,6000,true)==0);
            Check(RatesResults.Validate(note.Replace("1300000","1225000"),key,trace,6000,true)==0);
            Check(RatesResults.Validate(note.Replace("1300000","500"),key,trace,6000,true)==0);
            Check(RatesResults.Validate(note.Replace("6500.000000","6499.000000"),key,trace,6000,true)==0);
            Check(RatesResults.Validate(note,key.Replace("abcdef","eeeeee"),trace,6000,true)==0);
            File.WriteAllLines(trace,lines.Take(1100));Check(read()==0);
            File.WriteAllLines(trace,lines.Where((_,i)=>i!=97));Check(read()==0);
            File.WriteAllLines(trace,lines.Select(s=>s.Replace("|247|","|0|")));Check(read()==0);
            File.WriteAllLines(trace,lines.Select((s,i)=>i==50?s.Replace("|1|0|0|0","|1|0|12|0"):s));Check(read()==0);
            const string tryId="tryvann_0123456789abcdef0123456789abcdef";
            string gate="tryvann-1|"+tryId+"|18|5558|3|1108000|1111|5540";
            var climb=Enumerable.Range(1,1111).Select(i=>String.Format(CultureInfo.InvariantCulture,
                "{0}|{1}|0|0|300|95|130|18|300|5|0|90|1|0|0|0",i,i<=3?6*i:18+5*(i-3))).ToArray();
            Func<int> timed=()=>RatesResults.ValidateSegment("tryvann",gate,tryId,trace,1111,true);
            File.WriteAllLines(trace,climb);Check(timed()==1108000);
            Check(RatesResults.ValidateSegment("tryvann",gate,tryId,trace,1111,false)==0);
            Check(RatesResults.ValidateSegment("tryvann",gate.Replace("|18|","|17|"),tryId,trace,1111,true)==0);
            Check(RatesResults.ValidateSegment("tryvann",gate.Replace("tryvann-1","tryvann-2"),tryId,trace,1111,true)==0);
            Check(RatesResults.ValidateSegment("tryvann",gate.Replace("1108000","1109000"),tryId,trace,1111,true)==0);
            Check(RatesResults.ValidateSegment("tryvann",gate,tryId,trace,1000,true)==0);
            File.WriteAllLines(trace,climb.Where((_,i)=>i!=2));Check(timed()==0);
            File.WriteAllLines(trace,climb.Take(1110));Check(timed()==0);
            File.WriteAllLines(trace,climb.Where((_,i)=>i!=55));Check(timed()==0);
            File.WriteAllLines(trace,climb.Select((s,i)=>i==100?s.Replace("|508|","|2500|"):s));Check(timed()==0);
            foreach(string bad in new[]{"NaN","-1","3501","Infinity",""})
            {
                File.WriteAllLines(trace,climb.Select((s,i)=>i==100?s.Replace("|300|95|","|"+bad+"|95|"):s));Check(timed()==0);
            }
            File.WriteAllLines(trace,climb.Select((s,i)=>i==100?s.Replace("|1|0|0|0","|1|0|10|0"):s));Check(timed()==0);
            File.WriteAllLines(trace,climb.Select(s=>s.Replace("|300|95|","|0|95|")));Check(timed()==0);
            Console.WriteLine("PASS - Tryvann and Rates full gate checks, missing samples, jumps, pauses, invalid power and manual exclusion");
            var rows=RatesResults.Load(board);Check(rows.Count==0);
            string a=new string('a',64),b=new string('b',64);
            File.WriteAllText(board,RatesResults.Update(rows,a,1300000));
            rows=RatesResults.Load(board);
            Check(RatesResults.PublicRows(rows,a)=="1|1300000|1");
            Check(RatesResults.Update(rows,a,1450000)==null);
            File.WriteAllText(board,RatesResults.Update(rows,b,1200000));
            rows=RatesResults.Load(board);
            Check(RatesResults.PublicRows(rows,a)=="2|1200000|0~1|1300000|1");
            File.WriteAllText(board,RatesResults.Update(rows,a,1150000));
            Check(RatesResults.PublicRows(RatesResults.Load(board),b)=="1|1150000|0~2|1200000|1");
            var date=new DateTime(2027,1,1); // Friday, Monday was in the previous year
            var calendar=new SegmentCalendar();
            Check(calendar.Add("tryvann",date.AddDays(-5),1090000));
            Check(calendar.Add("tryvann",date.AddDays(-4),1108000));
            Check(calendar.Add("tryvann",date,1120000));
            Check(!calendar.Add("tryvann",date,1150000));
            Check(calendar.Add("calperates",date,1300000));
            string archive=Path.Combine(root,"segments-v1.dat");
            File.WriteAllText(archive,calendar.Encode(a));
            var recovered=SegmentCalendar.Read(archive,a);
            Check(recovered.Best("tryvann",date)==1090000 && recovered.Best("tryvann",date,1)==1120000);
            Check(recovered.Best("tryvann",date,5)==1108000 && recovered.Best("calperates",date,5)==1300000);
            Check(recovered.Best("tryvann",date.AddDays(3),1)==0);
            bool denied=false;
            try{SegmentCalendar.Read(archive,b);}catch(CryptographicException){denied=true;}
            Check(denied);
            Console.WriteLine("PASS - encrypted local records, own day/week/overall PBs and profile isolation");
        }finally{
            foreach(string p in Directory.EnumerateFiles(root))File.Delete(p);
            Directory.Delete(root,false);
        }
    }
}
