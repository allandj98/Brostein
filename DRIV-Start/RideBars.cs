using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Threading;
using Windows.Devices.Bluetooth;
using Windows.Devices.Bluetooth.Advertisement;
using Windows.Devices.Bluetooth.GenericAttributeProfile;
using Windows.Storage.Streams;

// Optional handlebars. This connects only to the device selected by the rider.
// The SF2 protocol supplies both levers on the left controller. Only normal,
// plain button notifications are consumed. No trainer commands on this link.
static class RideBars {
    static Guid Sf(int id){return new Guid("0000000"+id+"-19ca-4651-86e5-fa29dcdd09d1");}
    static readonly Guid Service=new Guid("0000fc82-0000-1000-8000-00805f9b34fb");
    static readonly object gearLock=new object();
    static int gear=12;
    // The Unreal lobby routes *all* SF2 actions to the game. The legacy UI
    // keeps using its original gear-only input and calibration mode.
    internal static volatile bool UnrealInput;
    static int held,edges,serial;
    static long seenAt;
    static readonly System.Diagnostics.Stopwatch ticks=System.Diagnostics.Stopwatch.StartNew();
    internal static volatile int Battery=-1;
    internal static void PublishKeys(int bits){
        lock(gearLock){
            seenAt=ticks.ElapsedMilliseconds;
            if(bits==held)return;
            edges|=bits&~held;held=bits;serial=(serial+1)&0x7fffffff;
        }
        var d=dispatcher;
        if(!DrivSensor.Forward && d!=null && !d.HasShutdownStarted)d.BeginInvoke(new Action(Notify));
    }
    internal static int ButtonRevision {get{lock(gearLock)return serial;}}
    internal static void Snapshot(out int buttons,out int taps,out int id){
        lock(gearLock){
            // Faster repeat must not multiply stale shifts after signal loss.
            // Only actual SF2 reports refresh seenAt, never a local poll.
            buttons=ticks.ElapsedMilliseconds-seenAt<(DrivSensor.Forward?800:1250)?held:0;
            taps=edges;id=serial;edges=0;
        }
    }
    internal static void ClearKeys(){
        lock(gearLock){held=edges=0;serial=(serial+1)&0x7fffffff;}
        Battery=-1;
    }
    static CancellationTokenSource current;
    static TaskCompletionSource<int> choice;
    static volatile Keypad pad;
    static Dispatcher dispatcher;
    internal static string[] Devices=new string[0];
    internal static int Offset;
    internal static ulong[] Addresses=new ulong[0];
    internal static ulong Selected;
    internal static string Name="",Problem="",Status="";
    internal static bool Busy {get{return current!=null;}}
    internal static bool Paired {get{return pad!=null;}}
    internal static int Gear {get{lock(gearLock)return gear;}}
    internal static bool Learning {get{var f=pad;return f!=null && f.Learning!=0;}}
    internal static bool DownSeen {get{var f=pad;return f!=null && f.DownSeen;}}
    internal static bool UpSeen {get{var f=pad;return f!=null && f.UpSeen;}}
    internal static void Learn(){
        var f=pad;if(f==null || DrivSensor.Forward)return;
        f.BeginLearn();Notify();
    }
    internal static void CancelLearn(){var f=pad;if(f!=null)f.Learning=0;}
    static void Notify(){if(DrivSensor.Changed!=null)DrivSensor.Changed();}
    internal static void Shift(int direction){
        if(direction!=1 && direction!=-1)return;
        lock(gearLock)gear=Math.Max(1,Math.Min(24,gear+direction));
        var d=dispatcher;
        if(d!=null && !d.HasShutdownStarted)d.BeginInvoke(new Action(Notify));
    }
    internal static void ResetGear(){lock(gearLock)gear=12;}
    internal static void Select(int index){
        if(choice==null || index<0 || index>=Devices.Length)return;
        Selected=Addresses[index];Name=Devices[index];Devices=new string[0];choice.TrySetResult(index);Notify();
    }
    internal static void Disconnect(){
        var c=current;current=null;pad=null;ClearKeys();
        var waiting=choice;choice=null;
        Devices=new string[0];Name="";Problem="";Status="";
        if(c!=null)c.Cancel();
        if(waiting!=null)waiting.TrySetCanceled();
        ResetGear();Notify();
    }
    static byte[] Bytes(IBuffer value){
        if(value==null || value.Length>512)return new byte[0];
        using(var r=DataReader.FromBuffer(value)){
            var bytes=new byte[r.UnconsumedBufferLength];r.ReadBytes(bytes);return bytes;
        }
    }
    sealed class Bars {
        public ulong Address;
        public int Type;
        bool named;
        public void Update(BluetoothLEAdvertisement ad){
            string name=ad.LocalName??"";
            if(name.StartsWith("Zwift SF2",StringComparison.OrdinalIgnoreCase) ||
               name.StartsWith("Zwift Ride",StringComparison.OrdinalIgnoreCase))named=true;
            foreach(var m in ad.ManufacturerData){
                if(m.CompanyId!=0x094a)continue;
                byte[] data=Bytes(m.Data);
                if(data.Length>0 && (data[0]==7 || data[0]==8))Type=data[0];
            }
        }
        public bool Match {get{return Type==8 || named || Type==7;}}
        public string Title {get{return "Zwift Ride"+(Type==8?"   ·   Venstre":Type==7?"   ·   Høyre":"")+"   ·   "+(Address&65535UL).ToString("X4");}}
    }
    static async Task<Bars[]> Search(CancellationToken token){
        var watch=new BluetoothLEAdvertisementWatcher{ScanningMode=BluetoothLEScanningMode.Active};
        var units=new Dictionary<ulong,Bars>();
        Windows.Foundation.TypedEventHandler<BluetoothLEAdvertisementWatcher,BluetoothLEAdvertisementReceivedEventArgs>
            receive=(sender,e)=>{
                if(token.IsCancellationRequested)return;
                try{
                    lock(units){
                        Bars item;
                        if(!units.TryGetValue(e.BluetoothAddress,out item)){
                            item=new Bars{Address=e.BluetoothAddress};units.Add(item.Address,item);
                        }
                        item.Update(e.Advertisement);
                    }
                }catch(ObjectDisposedException){}catch(System.Runtime.InteropServices.COMException){}
            };
        watch.Received+=receive;
        try{
            watch.Start();
            for(int i=0;i<18;i++){
                await Task.Delay(500,token);
                if(watch.Status==BluetoothLEAdvertisementWatcherStatus.Aborted)
                    throw new InvalidOperationException("Søket ble avbrutt. Kontroller Bluetooth.");
            }
        }finally{
            watch.Received-=receive;
            if(watch.Status==BluetoothLEAdvertisementWatcherStatus.Started)watch.Stop();
        }
        lock(units)return units.Values.Where(x=>x.Match).OrderByDescending(x=>x.Type==8)
            .ThenBy(x=>x.Type==7).ThenBy(x=>x.Title).ToArray();
    }

    // Keypad notifications are protobuf, type 0x23, with an active-low uint32
    // in field 1. Steering and brake reports are not shifts. One step per edge.
    // The upper paddles are FD/DF in the second varint byte (7 bits per byte).
    // Keep the other side buttons working for riders using the earlier layout.
    internal sealed class Keypad {
        const uint LeftSide=0x0100|0x0200|0x0400;
        const uint RightSide=0x1000|0x2000|0x4000;
        uint previous;
        internal int Pressed {get{lock(this)return (int)previous;}}
        uint down=LeftSide,up=RightSide,first;
        internal volatile bool Seen,DownSeen,UpSeen,Custom;
        internal volatile int Learning;
        internal void BeginLearn(){lock(this){Learning=Learning==0?1:0;}}
        internal string Guidance(bool rightOnly,bool waited){
            if(Learning==1)return "1 av 2   Trykk på knappen for lettere gir.";
            if(Learning==2)return "2 av 2   Slipp knappen og trykk på den for tyngre gir.";
            if(DownSeen && UpSeen)return "Begge girretninger er testet.";
            if(rightOnly && !DownSeen && !Custom)return "Høyre kontroller er valgt. Vekk begge sider og velg venstre når du kobler til.";
            if(UpSeen)return "Prøv venstre girknapp. Hvis den ikke svarer, velg Tilpass.";
            if(DownSeen)return "Prøv knappen for tyngre gir.";
            if(Custom)return "Egne knapper valgt. Test begge girretningene.";
            if(Seen)return "Trykk på en girknapp på hver side. Velg Tilpass for å bytte knapper.";
            return waited?"Ingen knappesignal ennå. Vekk begge sider av styret.":"Test venstre og høyre girknapp før start.";
        }
        static bool ReadUInt(byte[] b,ref int pos,out uint n){
            n=0;
            for(int step=0;step<35 && pos<b.Length;step+=7){
                byte a=b[pos++];
                if(step==28 && a>15)return false;
                n|=(uint)(a&127)<<step;
                if(a<128)return true;
            }
            return false;
        }
        internal bool Read(byte[] b,out int step){
            step=0;
            if(b==null || b.Length<3 || b.Length>512 || b[0]!=0x23)return false;
            uint keys=0;int p=1;bool hasKeys=false;
            while(p<b.Length){
                uint field,v;
                if(!ReadUInt(b,ref p,out field) || field<8)return false;
                if(field==8){
                    if(hasKeys || !ReadUInt(b,ref p,out keys))return false;
                    hasKeys=true;
                }else if((field&7)==2){
                    if(!ReadUInt(b,ref p,out v) || v>b.Length-p)return false;
                    p+=(int)v;
                }else if((field&7)==0){
                    if(!ReadUInt(b,ref p,out v))return false;
                }else return false;
            }
            if(!hasKeys)return false;
            // The paired SF2 presents a pair of paddles on each side.
            lock(this){
                Seen=true;
                uint pressed=(~keys)&0x3ffff;
                uint edge=pressed&~previous;previous=pressed;
                if(Learning!=0){
                    if(pressed==0 || edge!=pressed || (pressed&(pressed-1))!=0)return true;
                    if(Learning==1){first=pressed;Learning=2;}
                    else if(first!=pressed){
                        down=first;up=pressed;DownSeen=false;UpSeen=false;Custom=true;Learning=0;
                    }
                    return true;
                }
                if((edge&(up|down))!=0 && ((pressed&down)==0 || (pressed&up)==0))
                    step=(edge&down)!=0?-1:1;
                if(step<0)DownSeen=true;
                if(step>0)UpSeen=true;
            }
            return true;
        }
        internal void Data(GattCharacteristic sender,GattValueChangedEventArgs args){
            try{
                byte[] b=Bytes(args.CharacteristicValue);
                if(pad!=this)return;
                int delta;
                if(!Read(b,out delta))return;
                if(pad!=this)return;
                if(UnrealInput){if(Learning==0)PublishKeys(Pressed);}
                else if(delta!=0)Shift(delta);
            }catch(ObjectDisposedException){}catch(System.Runtime.InteropServices.COMException){}
        }
    }
    static async Task Subscribe(GattCharacteristic c,CancellationToken token){
        var flags=c.CharacteristicProperties;
        var mode=(flags&GattCharacteristicProperties.Notify)!=0?
            GattClientCharacteristicConfigurationDescriptorValue.Notify:
            GattClientCharacteristicConfigurationDescriptorValue.Indicate;
        if(await c.WriteClientCharacteristicConfigurationDescriptorAsync(mode).AsTask(token)!=GattCommunicationStatus.Success)
            throw new InvalidOperationException("Styret godtar ikke tilkoblingen. Bruk piltastene.");
    }
    static async Task ReadBattery(GattDeviceService battery,Keypad feed,CancellationToken token){
        try{
            var chars=await battery.GetCharacteristicsAsync(BluetoothCacheMode.Cached).AsTask(token);
            var level=chars.Characteristics.FirstOrDefault(x=>x.Uuid==new Guid("00002a19-0000-1000-8000-00805f9b34fb"));
            if(level==null)return;
            var raw=await level.ReadValueAsync(BluetoothCacheMode.Uncached).AsTask(token);
            var b=Bytes(raw.Value);
            if(raw.Status==GattCommunicationStatus.Success && b.Length==1 && b[0]<=100 && pad==feed && Battery!=b[0]){
                Battery=b[0];Notify();
            }
        }catch(OperationCanceledException){throw;}
        catch(Exception){/* Optional Battery Service. Do not disconnect working buttons. */}
    }
    static async Task Connect(Bars bars,CancellationTokenSource session){
        var token=session.Token;
        session.CancelAfter(20000);
        using(var device=await BluetoothLEDevice.FromBluetoothAddressAsync(bars.Address).AsTask(token)){
            if(device==null)throw new InvalidOperationException("Vekk begge sider av styret og søk igjen.");
            var result=await device.GetGattServicesAsync(BluetoothCacheMode.Uncached).AsTask(token);
            try{
                var service=result.Services.FirstOrDefault(s=>s.Uuid==Service)??result.Services.FirstOrDefault(s=>s.Uuid==Sf(1));
                if(service==null)throw new InvalidOperationException("Fant ikke knappetjenesten. Bruk piltastene.");
                var chars=await service.GetCharacteristicsAsync(BluetoothCacheMode.Uncached).AsTask(token);
                var input=chars.Characteristics.FirstOrDefault(c=>c.Uuid==Sf(2));
                var cmd=chars.Characteristics.FirstOrDefault(c=>c.Uuid==Sf(3));
                var reply=chars.Characteristics.FirstOrDefault(c=>c.Uuid==Sf(4));
                if(input==null || cmd==null)throw new InvalidOperationException("Ukjent styre. Bruk piltastene.");
                var feed=new Keypad();
                input.ValueChanged+=feed.Data;
                try{
                    await Subscribe(input,token);
                    if(reply!=null)await Subscribe(reply,token);
                    using(var writer=new DataWriter()){
                        writer.WriteBytes(Encoding.ASCII.GetBytes("RideOn"));
                        var mode=(cmd.CharacteristicProperties&GattCharacteristicProperties.Write)!=0?
                            GattWriteOption.WriteWithResponse:GattWriteOption.WriteWithoutResponse;
                        if(await cmd.WriteValueAsync(writer.DetachBuffer(),mode).AsTask(token)!=GattCommunicationStatus.Success)
                            throw new InvalidOperationException("Styret avviste tilkoblingen. Bruk piltastene.");
                    }
                    token.ThrowIfCancellationRequested();
                    session.CancelAfter(Timeout.Infinite);
                    ClearKeys();pad=feed;Status=feed.Guidance(bars.Type==7,false);Notify();
                    var battery=result.Services.FirstOrDefault(x=>x.Uuid==new Guid("0000180f-0000-1000-8000-00805f9b34fb"));
                    for(int n=0;;n++){
                        if(battery!=null && n%480==0)await ReadBattery(battery,feed,token);
                        await Task.Delay(250,token);
                        if(device.ConnectionStatus!=BluetoothConnectionStatus.Connected)
                            throw new InvalidOperationException("Mistet styret. Fortsett med piltastene.");
                        string info=feed.Guidance(bars.Type==7,n>=40);
                        if(Status!=info){Status=info;Notify();}
                    }
                }finally{
                    if(pad==feed){pad=null;ClearKeys();}
                    input.ValueChanged-=feed.Data;
                }
            }finally{foreach(var s in result.Services)s.Dispose();}
        }
    }
    internal static async void Scan(){
        if(Busy)return;
        dispatcher=Dispatcher.CurrentDispatcher;
        var session=new CancellationTokenSource();
        current=session;Problem="";Name="";Status="Trykk på en knapp på hver side av styret.";Notify();
        string error="";
        try{
            var found=await Search(session.Token);session.Token.ThrowIfCancellationRequested();
            if(found.Length==0)throw new InvalidOperationException("Ingen styrer funnet. Vekk begge sider og lukk andre apper.");
            choice=new TaskCompletionSource<int>(TaskCreationOptions.RunContinuationsAsynchronously);
            Addresses=found.Select(x=>x.Address).ToArray();
            Devices=found.Select(x=>x.Title).ToArray();Status="";Notify();
            int index=await choice.Task;
            session.Token.ThrowIfCancellationRequested();
            // Retain the exact selected peer after a transient link drop.
            // Cancellation on manual disconnect/logout always wins.
            for(int attempt=0;;attempt++){
                try{
                    await Connect(found[index],session);
                    break;
                }catch(OperationCanceledException){throw;}
                catch(Exception){
                    if(!DrivSensor.Forward || attempt>=3)throw;
                    session.Token.ThrowIfCancellationRequested();
                    session.CancelAfter(Timeout.Infinite);
                }
                await Task.Delay(1000<<attempt,session.Token);
            }
        }catch(OperationCanceledException){error="Tilkoblingen tok for lang tid. Prøv igjen.";}
        catch(InvalidOperationException e){error=e.Message;}
        catch(Exception){error="Kunne ikke koble til styret. Bruk piltastene.";}
        finally{
            if(current==session){
                current=null;choice=null;pad=null;Devices=new string[0];Name="";Status="";Problem=error;Notify();
            }
            session.Dispose();
        }
    }
}
