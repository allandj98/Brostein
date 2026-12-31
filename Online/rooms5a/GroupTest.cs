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
        using(var wire=new GroupWire("127.0.0.1",int.Parse(args[1]),Environment.GetEnvironmentVariable("DRIV_ROOM_CODE"),
                args[2],route,"NO",90,new[]{"QA2","QA1"},(online,friends)=>Console.WriteLine("Status "+online+" "+friends))){
            wire.Probe();wire.Start();
            Console.WriteLine("Port "+wire.Port);
            Console.ReadLine();
        }
        return 0;
    }
}
