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
                wire.VisibleRider=Environment.GetEnvironmentVariable("BROSTEIN_TEST_LIST")=="1";
                wire.ShareMetrics=Environment.GetEnvironmentVariable("BROSTEIN_TEST_METRICS")=="1";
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
                else if(line=="browse"){
                    var row=GroupWire.Browse("127.0.0.1",int.Parse(args[1])).Single();
                    if(row.names.Length!=2 || row.stats==null || row.stats.Length!=1 ||
                       row.names[row.stats[0].index.Value]!="QA1" || row.stats[0].w!=300 ||
                       row.stats[0].ratio!=3.33 || row.stats[0].m!=1000)return 2;
                    // Normal close releases the name. A fresh instance using
                    // the same name must not wait for the reconnect timeout.
                    for(int attempt=0;attempt<2;attempt++){
                        using(var late=new GroupWire("127.0.0.1",int.Parse(args[1]),"","QA3",route,"-",0,
                                new string[0],(online,friends)=>{},true)){
                            late.Prepare(row);
                            if(late.Code!=wire.Code || late.Route.id!="tryvann")return 3;
                        }
                        Thread.Sleep(100);
                    }
                    Console.WriteLine("Directory OK");
                }
                else if(line=="close")Console.WriteLine("Closed "+wire.CloseRoom());
                else break;
            }
        }
        return 0;
    }
}
