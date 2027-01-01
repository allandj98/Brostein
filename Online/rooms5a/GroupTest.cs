// Test bridge launcher only. No profiles, rider generation or arbitrary hosts.
using System;
using System.Linq;
using System.Diagnostics;
using System.Threading;
class GroupTest {
    static int Main(string[] args){
        var courses=GroupWire.Courses();
        if(courses.Length!=67 || courses.Select(r=>r.id).Distinct().Count()!=67)return 1;
        var route=courses.Single(r=>r.id==args[0]);
        bool together=args.Length==4 && args[3]=="together";
        using(var wire=new GroupWire("127.0.0.1",int.Parse(args[1]),Environment.GetEnvironmentVariable("DRIV_ROOM_CODE"),
                args[2],route,"NO",90,new[]{"QA2","QA1"},(online,friends)=>Console.WriteLine("Status "+online+" "+friends),together)){
            if(together){
                wire.Hold=Environment.GetEnvironmentVariable("DRIV_ROOM_HOLD")=="1";
                bool host=String.IsNullOrEmpty(wire.Code);
                wire.Prepare();
                if(host)Console.WriteLine("Code "+wire.Code);
            }else wire.Probe();
            wire.Start();
            Console.WriteLine("Port "+wire.Port);
            if(!together)Console.ReadLine();
            else while(true){
                var line=Console.ReadLine();
                if(line=="on")wire.Hold=true;
                else if(line=="off")wire.Hold=false;
                else if(line=="close")Console.WriteLine("Closed "+wire.CloseRoom());
                else break;
            }
        }
        return 0;
    }
}
