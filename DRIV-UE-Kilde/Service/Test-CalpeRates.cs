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
            Console.WriteLine("PASS - real-time gate validation, exclusions, encrypted local records and per-profile ranking");
        }finally{
            foreach(string p in Directory.EnumerateFiles(root))File.Delete(p);
            Directory.Delete(root,false);
        }
    }
}
