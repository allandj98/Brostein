using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;
using Windows.Devices.Bluetooth;
using Windows.Devices.Bluetooth.Advertisement;
using Windows.Devices.Bluetooth.GenericAttributeProfile;
using Windows.Storage.Streams;

// Optional Bluetooth LE Heart Rate Service. Only an explicit click starts
// discovery. This class never opens a socket or requests trainer control.
static class Puls {
    static readonly Guid Service=new Guid("0000180d-0000-1000-8000-00805f9b34fb");
    static readonly Guid Measurement=new Guid("00002a37-0000-1000-8000-00805f9b34fb");
    static readonly Stopwatch Clock=Stopwatch.StartNew();
    sealed class Signal {
        readonly object sync=new object();
        int rate;
        long stamp=-10000;
        // HRS v1.0, 3.1.1. Decode both widths, contact, optional energy and RR.
        public bool Read(byte[] raw,long now){
            if(raw==null || raw.Length<2 || raw.Length>512)return false;
            int flags=raw[0],width=(flags&1)==0?1:2;
            int used=1+width+((flags&8)!=0?2:0);
            if((flags&16)!=0){
                if(raw.Length<used+2 || (raw.Length-used)%2!=0)return false;
            }else if(raw.Length!=used)return false;
            int v=width==1?raw[1]:raw[1]+(raw[2]<<8);
            if((flags&6)==4 || v>250)v=0;
            lock(sync){if(now>=stamp){stamp=now;rate=v;}}
            return true;
        }
        public int Value(long now){lock(sync){return now-stamp<3000?rate:0;}}
        public void OnValue(GattCharacteristic sender,GattValueChangedEventArgs args){
            try{
                long now=Clock.ElapsedMilliseconds;
                var buffer=args.CharacteristicValue;
                if(buffer==null || buffer.Length>512)return;
                using(var r=DataReader.FromBuffer(buffer)){
                    var bytes=new byte[r.UnconsumedBufferLength];
                    r.ReadBytes(bytes);Read(bytes,now);
                }
            }catch(ObjectDisposedException){}
             catch(System.Runtime.InteropServices.COMException){}
        }
    }
    sealed class Device {
        public ulong Address;
        public string Label="";
        public bool Heart;
        public void Merge(BluetoothLEAdvertisement ad){
            if(!string.IsNullOrWhiteSpace(ad.LocalName))
                Label=new string(ad.LocalName.Where(c=>!char.IsControl(c)).Take(34).ToArray()).Trim();
            Heart=Heart || ad.ServiceUuids.Contains(Service);
        }
        public string Title {get{return (Label.Length>0?Label:"Pulsbelte")+"  ·  "+(Address&65535UL).ToString("X4");}}
    }
    static volatile Signal source;
    static CancellationTokenSource current;
    static TaskCompletionSource<int> choice;
    internal static string[] Devices=new string[0];
    internal static int Offset;
    internal static ulong[] Addresses=new ulong[0];
    internal static ulong Selected;
    internal static string Name="",Problem="";
    internal static bool Busy {get{return current!=null;}}
    internal static bool Paired {get{return source!=null;}}
    internal static int Bpm {get{var s=source;return s!=null?s.Value(Clock.ElapsedMilliseconds):0;}}
    internal static bool Live {get{return Bpm>0;}}
    static void Notify(){if(DrivSensor.Changed!=null)DrivSensor.Changed();}
    internal static void Select(int id){
        if(choice==null || id<0 || id>=Devices.Length)return;
        Selected=Addresses[id];Name=Devices[id];Devices=new string[0];choice.TrySetResult(id);Notify();
    }
    internal static void Disconnect(){
        source=null;Name="";Devices=new string[0];Problem="";
        var cancel=current;current=null;
        var pending=choice;choice=null;
        if(cancel!=null)cancel.Cancel();
        if(pending!=null)pending.TrySetCanceled();
        Notify();
    }
    static async Task<Device[]> Discover(CancellationToken token){
        var watcher=new BluetoothLEAdvertisementWatcher{ScanningMode=BluetoothLEScanningMode.Active};
        var units=new Dictionary<ulong,Device>();
        Windows.Foundation.TypedEventHandler<BluetoothLEAdvertisementWatcher,BluetoothLEAdvertisementReceivedEventArgs>
            receive=(sender,args)=>{
                if(token.IsCancellationRequested)return;
                lock(units){
                    Device item;
                    if(!units.TryGetValue(args.BluetoothAddress,out item)){
                        item=new Device{Address=args.BluetoothAddress};units.Add(item.Address,item);
                    }
                    item.Merge(args.Advertisement);
                }
            };
        watcher.Received+=receive;
        try{
            watcher.Start();
            for(int i=0;i<24;i++){
                await Task.Delay(500,token);
                if(watcher.Status==BluetoothLEAdvertisementWatcherStatus.Aborted)
                    throw new InvalidOperationException("Windows avbrøt søket. Sjekk Bluetooth og tilgang til enheter.");
            }
        }finally{
            watcher.Received-=receive;
            if(watcher.Status==BluetoothLEAdvertisementWatcherStatus.Started)watcher.Stop();
        }
        lock(units)return units.Values.Where(x=>x.Heart).OrderBy(x=>x.Title).ToArray();
    }
    static async Task Listen(ulong address,CancellationTokenSource session){
        CancellationToken token=session.Token;
        session.CancelAfter(25000);
        using(var belt=await BluetoothLEDevice.FromBluetoothAddressAsync(address).AsTask(token)){
            token.ThrowIfCancellationRequested();
            if(belt==null)throw new InvalidOperationException("Windows fikk ikke kontakt med pulsbeltet.");
            var got=await belt.GetGattServicesForUuidAsync(Service,BluetoothCacheMode.Uncached).AsTask(token);
            try{
                if(got.Status!=GattCommunicationStatus.Success || got.Services.Count==0)
                    throw new InvalidOperationException("Pulstjenesten er utilgjengelig. Koble fra andre apper og prøv igjen.");
                var list=await got.Services[0].GetCharacteristicsForUuidAsync(Measurement,BluetoothCacheMode.Uncached).AsTask(token);
                if(list.Status!=GattCommunicationStatus.Success || list.Characteristics.Count==0)
                    throw new InvalidOperationException("Beltet tilbyr ikke standard pulsmåling.");
                var value=list.Characteristics[0];
                var flags=value.CharacteristicProperties;
                var mode=(flags&GattCharacteristicProperties.Notify)!=0?GattClientCharacteristicConfigurationDescriptorValue.Notify:
                    (flags&GattCharacteristicProperties.Indicate)!=0?GattClientCharacteristicConfigurationDescriptorValue.Indicate:
                    GattClientCharacteristicConfigurationDescriptorValue.None;
                if(mode==GattClientCharacteristicConfigurationDescriptorValue.None)
                    throw new InvalidOperationException("Beltet kan ikke sende løpende puls.");
                var feed=new Signal();
                value.ValueChanged+=feed.OnValue;
                try{
                    var status=await value.WriteClientCharacteristicConfigurationDescriptorAsync(mode).AsTask(token);
                    token.ThrowIfCancellationRequested();
                    if(status!=GattCommunicationStatus.Success)
                        throw new InvalidOperationException("Kunne ikke starte pulsmålingen.");
                    session.CancelAfter(Timeout.Infinite);
                    source=feed;Notify();
                    while(true){
                        await Task.Delay(250,token);
                        if(belt.ConnectionStatus==BluetoothConnectionStatus.Disconnected)
                            throw new InvalidOperationException("Mistet kontakt med pulsbeltet. Søk på nytt.");
                    }
                }finally{
                    if(source==feed)source=null;
                    value.ValueChanged-=feed.OnValue;
                }
            }finally{foreach(var service in got.Services)service.Dispose();}
        }
    }
    internal static async void Scan(){
        if(Busy)return;
        var session=new CancellationTokenSource();
        current=session;Problem="";Name="";Notify();
        string error="";
        try{
            var found=await Discover(session.Token);
            session.Token.ThrowIfCancellationRequested();
            if(found.Length==0)throw new InvalidOperationException("Fant ingen pulsbelter. Ta på beltet og prøv igjen.");
            choice=new TaskCompletionSource<int>(TaskCreationOptions.RunContinuationsAsynchronously);
            Addresses=found.Select(x=>x.Address).ToArray();
            Devices=found.Select(x=>x.Title).ToArray();Notify();
            int index=await choice.Task;
            session.Token.ThrowIfCancellationRequested();
            // Retain the exact selected peer after a transient link drop.
            // Cancellation on manual disconnect/logout always wins.
            for(int attempt=0;;attempt++){
                try{
                    await Listen(found[index].Address,session);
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
         catch(Exception){error="Kunne ikke koble til. Sjekk Bluetooth og lukk andre apper som bruker beltet.";}
        finally{
            if(current==session){
                current=null;choice=null;source=null;Devices=new string[0];Name="";Problem=error;Notify();
            }
            session.Dispose();
        }
    }
    // Offline only. Synthetic characteristic payloads, no watcher, GATT or UDP.
    internal static int SelfTest(){
        if(Busy || DrivSensor.Busy || DrivSensor.Forward)throw new InvalidOperationException("Readers already running");
        Action<bool> test=value=>{if(!value)throw new InvalidOperationException("BLE HR self-test");};
        var f=new Signal();
        test(f.Read(new byte[]{0,145},0) && f.Value(2999)==145 && f.Value(3000)==0);
        test(f.Read(new byte[]{7,167,0},3100) && f.Value(3100)==167);
        test(!f.Read(new byte[]{1,12},3400) && !f.Read(new byte[]{8,89},3700));
        test(!f.Read(new byte[]{16,129,20},4000) && f.Value(4000)==167);
        test(f.Read(new byte[]{30,147,10,0,41,5,22,7},4200) && f.Value(4200)==147);
        test(f.Read(new byte[]{4,150},4400) && f.Value(4400)==0);
        test(f.Read(new byte[]{6,154},4300) && f.Value(4450)==0);
        test(f.Read(new byte[]{1,8,1},4500) && f.Value(4500)==0);
        DrivSensor.CheckFreshness();
        DrivSensor.CheckPulseMerge(126);
        try{
            var now=Clock.ElapsedMilliseconds;
            source=new Signal();source.Read(new byte[]{6,152},now);
            DrivSensor.CheckPulseMerge(152);
            source=new Signal();source.Read(new byte[]{6,155},now-3001);
            DrivSensor.CheckPulseMerge(126);
        }finally{source=null;}
        Console.WriteLine("BLE HR PASS / 8-bit, 16-bit, contact, RR, truncation, expiry, fallback and power gate.");
        return 0;
    }
}
