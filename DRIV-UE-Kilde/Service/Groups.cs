using System;
using System.IO;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;

partial class Driv {
    Nett.Event[] groups=new Nett.Event[0];
    Feltbro bridge;
    object[] GroupState(){
        return groups.Select(e=>(object)new{id=e.id,title=e.title,route=e.route,count=e.joined,online=e.online,
            capacity=e.capacity,joined=e.joinedByMe,start=Nett.Epoch.AddMilliseconds(e.start).ToLocalTime().ToString("dd.MM HH:mm",nb)}).ToArray();
    }
    async Task RefreshGroups(){
        var res=await net.Call("GET","events");
        groups=(res.events??new Nett.Event[0]).Where(e=>e.route=="tryvann"||e.route=="kongsveien").ToArray();
    }
    static string GroupRoute(string value){
        if(value!="tryvann"&&value!="kongsveien")throw new InvalidDataException("Velg Tryvann eller Kongsveien.");
        return value;
    }
    async Task<bool> GroupAction(string action,string value){
        if(!new[]{"groups","create","signup","cancel","leave","join","open","sync"}.Contains(action))return false;
        await konto.Check();
        if(action=="sync"){
            int skipped;
            var tours=DiaryIndex(out skipped);
            if(skipped!=0)throw new IOException("Kunne ikke lese hele dagboka. Ingen tall ble sendt.");
            var snapshot=new{rides=tours.Count,metres=(long)Math.Round(tours.Sum(t=>t.Meters)),seconds=(long)Math.Round(tours.Sum(t=>t.Seconds))};
            var result=await net.Call("POST","totals",snapshot);
            Notify(result.rides==snapshot.rides?"Nøkkeltall oppdatert på testserveren.":"Testserveren beholdt tidligere tall.");
            return true;
        }
        if(action=="groups"){await RefreshGroups();return true;}
        if(action=="create"){
            var parts=value.Split('|');
            string route=GroupRoute(parts[0]);
            int minutes=2,capacity=30;
            string title=parts.Length>1&&parts[1].Trim()!=""?parts[1].Trim():"Fellestur på "+routes.Single(c=>c.Id==route).Title;
            if(parts.Length>2&&(!int.TryParse(parts[2],out minutes)||minutes<1||minutes>525599))
                throw new InvalidDataException("Velg en starttid innen ett år.");
            if(parts.Length>3&&(!int.TryParse(parts[3],out capacity)||capacity<2||capacity>100))
                throw new InvalidDataException("Velg fra 2 til 100 plasser.");
            long start=DateTimeOffset.UtcNow.ToUnixTimeMilliseconds()+60000L*minutes;
            await net.Call("POST","events",new{route,title,start,capacity},organizer);
            await RefreshGroups();Notify("Fellesturen er opprettet.");return true;
        }
        Nett.Event ev=action=="open" ? new Nett.Event{id="open-"+GroupRoute(value),route=value,title="Fri sykling"}
            : groups.FirstOrDefault(e=>e.id==value);
        if(ev==null)throw new InvalidOperationException("Fant ikke fellesturen. Oppdater listen.");
        if(action=="join"||action=="open")CheckMode();
        if(action=="cancel")await net.Call("DELETE",ev.Path,null,organizer);
        else if(action=="leave")await net.Call("DELETE",ev.Path+"/join");
        else{
            var reply=await net.Join(ev,konto.Name,CancellationToken.None);
            if(reply.@event==null||reply.@event.id!=ev.id||reply.@event.route!=ev.route)
                throw new InvalidDataException("Fellesturen er endret. Oppdater listen.");
            if(action!="signup"){
                StartGame(ev.route,false,ev,false);return true;
            }
        }
        await RefreshGroups();return true;
    }
}
