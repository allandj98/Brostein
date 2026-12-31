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

// Read-only Cycling Power (1818/2A63) and Speed & Cadence (1816/2A5B).
// No control point is opened on these subscriptions.
sealed class CyclingSensor {
    internal static readonly CyclingSensor Power=new CyclingSensor(true),Cadence=new CyclingSensor(false);
    static readonly Stopwatch Clock=Stopwatch.StartNew();
    internal sealed class Reading {
        long powerAt=-10000,crankAt=-10000,last=-10000;
        int power,rpm,counter,eventTime;
        bool seeded;
        // GATT fields in order. Bits 1, 3 and 12 of CPS are modifiers.
        static readonly int[] widths={1,0,2,0,6,4,4,4,3,2,2,2,0};
        internal bool Parse(byte[] data,bool cps,long now){
            if(data==null || data.Length<(cps?4:1))return false;
            int flags=cps?BitConverter.ToUInt16(data,0):data[0];
            if(flags>(cps?8191:3))return false;
            int start=cps?4:1,crank=-1;
            if(cps){
                for(int i=0;i<widths.Length;i++)if((flags&(1<<i))!=0){
                    if(i==5)crank=start;
                    start+=widths[i];
                }
            }else{
                if((flags&1)!=0)start+=6;
                if((flags&2)!=0){crank=start;start+=4;}
            }
            if(start!=data.Length)return false;
            int w=cps?BitConverter.ToInt16(data,2):0;
            if(w< -200 || w>3500)return false;
            lock(this){
                if(now<last)return false;
                if(now-last>12000)seeded=false;
                last=now;
                if(cps){power=Math.Max(0,w);powerAt=now;}
                if(crank<0)return true;
                int n=BitConverter.ToUInt16(data,crank),t=BitConverter.ToUInt16(data,crank+2);
                int turns=(n-counter)&65535,dt=(t-eventTime)&65535;
                if(seeded && turns==0 && dt==0)return true;
                counter=n;eventTime=t;
                if(seeded && dt>0 && turns>0){
                    double value=turns*61440d/dt;
                    if(value>=1 && value<=260){rpm=(int)Math.Round(value);crankAt=now;}
                }
                seeded=true;
                return true;
            }
        }
        internal int Watts(long now){lock(this)return now>=powerAt && now-powerAt<1600?power:-1;}
        internal int Rpm(long now){lock(this)return now>=crankAt && now-crankAt<2400?rpm:-1;}
        internal int Take(long now,ref long previous){
            lock(this){
                if(powerAt==previous)return -1;
                previous=powerAt;return Watts(now);
            }
        }
    }
    readonly bool cps;
    readonly Guid service,characteristic;
    sealed class Candidate {
        internal ulong Address;
        internal string Label="";
        internal bool Match;
    }
    CancellationTokenSource current;
    volatile Reading feed;
    internal string Name="",Error="";
    internal ulong Selected;
    internal ulong[] Addresses=new ulong[0];
    internal string[] Devices=new string[0];
    internal bool Busy {get{return current!=null;}}
    internal bool Paired {get{return feed!=null;}}
    internal int Watts {get{var f=feed;return f==null?-1:f.Watts(Clock.ElapsedMilliseconds);}}
    internal int Rpm {get{var f=feed;return f==null?-1:f.Rpm(Clock.ElapsedMilliseconds);}}
    long lastPacket=-10000;
    internal int ReadNext(){
        var f=feed;return f==null?-1:f.Take(Clock.ElapsedMilliseconds,ref lastPacket);
    }
    internal static int CurrentRpm(int ftms){
        int rate=Cadence.Rpm;
        if(rate<0)rate=Power.Rpm;
        return rate<0?ftms:rate;
    }
    static void Changed(){if(DrivSensor.Changed!=null)DrivSensor.Changed();}
    static Guid Uuid(string code){return new Guid("0000"+code+"-0000-1000-8000-00805f9b34fb");}
    CyclingSensor(bool power){
        cps=power;service=Uuid(power?"1818":"1816");characteristic=Uuid(power?"2a63":"2a5b");
    }
    internal void Disconnect(){
        var old=current;current=null;feed=null;Name=Error="";Selected=0;
        Devices=new string[0];Addresses=new ulong[0];
        if(old!=null)old.Cancel();
        Changed();
    }
    internal async void Scan(){
        if(Busy || Paired)return;
        Disconnect();
        var scan=current=new CancellationTokenSource();
        try{
            var token=scan.Token;
            var list=new Dictionary<ulong,Candidate>();
            var watcher=new BluetoothLEAdvertisementWatcher{ScanningMode=BluetoothLEScanningMode.Active};
            Windows.Foundation.TypedEventHandler<BluetoothLEAdvertisementWatcher,BluetoothLEAdvertisementReceivedEventArgs>
                receive=(sender,args)=>{
                if(token.IsCancellationRequested || args.BluetoothAddress==0)return;
                try{
                    lock(list){
                        Candidate d;
                        if(!list.TryGetValue(args.BluetoothAddress,out d)){
                            if(list.Count>=1024)return;
                            d=new Candidate{Address=args.BluetoothAddress};list.Add(d.Address,d);
                        }
                        var ad=args.Advertisement;
                        d.Match|=ad.ServiceUuids.Contains(service);
                        if(!string.IsNullOrWhiteSpace(ad.LocalName))
                            d.Label=new string(ad.LocalName.Where(c=>!char.IsControl(c)).Take(34).ToArray()).Trim();
                    }
                }catch(ObjectDisposedException){}catch(System.Runtime.InteropServices.COMException){}
            };
            watcher.Received+=receive;
            try{
                watcher.Start();
                await Task.Delay(9000,token);
                token.ThrowIfCancellationRequested();
            }finally{
                watcher.Received-=receive;
                if(watcher.Status==BluetoothLEAdvertisementWatcherStatus.Started)watcher.Stop();
            }
            lock(list){
                var found=list.Values.Where(d=>d.Match).OrderBy(d=>d.Label).Take(64).ToArray();
                Devices=found.Select(d=>(d.Label==""?(cps?"BLE CPS":"BLE CSC"):d.Label)+"  ·  "+(d.Address&65535UL).ToString("X4")).ToArray();
                Addresses=found.Select(d=>d.Address).ToArray();
            }
        }catch(Exception){if(current==scan)Error="Kontroller Bluetooth og søk på nytt.";}
        finally{if(current==scan){current=null;Changed();}scan.Dispose();}
    }
    internal void Select(int index){
        if(index<0 || index>=Devices.Length || Busy)return;
        Name=Devices[index];Selected=Addresses[index];
        Devices=new string[0];Addresses=new ulong[0];Connect();
    }
    async void Connect(){
        var run=current=new CancellationTokenSource();
        var token=run.Token;
        try{
            for(int attempt=0;;attempt++){
                try{
                    run.CancelAfter(20000);
                    using(var device=await BluetoothLEDevice.FromBluetoothAddressAsync(Selected).AsTask(token)){
                        token.ThrowIfCancellationRequested();
                        if(device==null)throw new InvalidOperationException();
                        var result=await device.GetGattServicesForUuidAsync(service,BluetoothCacheMode.Uncached).AsTask(token);
                        try{
                            if(result.Status!=GattCommunicationStatus.Success || result.Services.Count==0)
                                throw new InvalidOperationException();
                            var chars=await result.Services[0].GetCharacteristicsForUuidAsync(characteristic,BluetoothCacheMode.Uncached).AsTask(token);
                            if(chars.Status!=GattCommunicationStatus.Success || chars.Characteristics.Count==0)
                                throw new InvalidOperationException();
                            var item=chars.Characteristics[0];
                            var data=new Reading();
                            Windows.Foundation.TypedEventHandler<GattCharacteristic,GattValueChangedEventArgs> receive=(sender,e)=>{
                                try{
                                    long time=Clock.ElapsedMilliseconds;
                                    var value=e.CharacteristicValue;
                                    if(value==null || value.Length>512)return;
                                    using(var reader=DataReader.FromBuffer(value)){
                                        byte[] raw=new byte[reader.UnconsumedBufferLength];
                                        reader.ReadBytes(raw);data.Parse(raw,cps,time);
                                    }
                                }catch(ObjectDisposedException){}catch(System.Runtime.InteropServices.COMException){}
                            };
                            item.ValueChanged+=receive;
                            try{
                                if(await item.WriteClientCharacteristicConfigurationDescriptorAsync(
                                   GattClientCharacteristicConfigurationDescriptorValue.Notify).AsTask(token)!=GattCommunicationStatus.Success)
                                    throw new InvalidOperationException();
                                token.ThrowIfCancellationRequested();run.CancelAfter(Timeout.Infinite);
                                feed=data;attempt=0;Changed();
                                do{await Task.Delay(500,token);}while(device.ConnectionStatus==BluetoothConnectionStatus.Connected);
                            }finally{if(feed==data)feed=null;item.ValueChanged-=receive;}
                        }finally{foreach(var g in result.Services)g.Dispose();}
                    }
                }catch(OperationCanceledException){throw;}
                catch(Exception){if(attempt>=3)throw;}
                token.ThrowIfCancellationRequested();
                Changed();
                await Task.Delay(1000<<Math.Min(attempt,3),token);
            }
        }catch(Exception){
            if(current==run){Error="Koblingen ble brutt. Vekk sensoren og søk på nytt.";}
        }finally{
            if(current==run){current=null;feed=null;Selected=0;Name="";Changed();}
            run.Dispose();
        }
    }
    internal static int SelfTest(){
        var p=new Reading();var c=new Reading();
        Action<bool> check=ok=>{if(!ok)throw new InvalidOperationException("Cycling sensor self-test");};
        byte[] raw={53,0,94,1,30,0,0, 1,2,3,4,5,6, 255,255,0,254};
        for(int i=0;i<raw.Length;i++)check(!p.Parse(raw.Take(i).ToArray(),true,0));
        check(p.Watts(0)==-1 && p.Parse(raw,true,100) && p.Watts(100)==350 && p.Rpm(100)==-1);
        check(p.Parse(new byte[]{32,0,244,1,0,0,0,2},true,1100) && p.Rpm(1100)==60);
        check(!p.Parse(raw,true,1030) && !p.Parse(new byte[]{0,0,255,127},true,1400));
        long last=-1;
        check(p.Take(1100,ref last)==500 && p.Take(1200,ref last)==-1);
        check(p.Watts(2700)==-1 && p.Rpm(3499)==60 && p.Rpm(3500)==-1);
        check(p.Parse(new byte[]{0,0,255,255},true,4000) && p.Watts(4000)==0);
        check(c.Parse(new byte[]{2,3,0,0,0},false,1100) && c.Rpm(1100)<0);
        byte[] both={3,1,2,3,4,5,6,6,0,0,8};
        check(c.Parse(both,false,3100) && c.Rpm(3100)==90 && c.Watts(3100)==-1);
        check(c.Parse(both,false,5500) && c.Rpm(5500)==-1);
        check(!c.Parse(new byte[]{3,1,2,3,4},false,6000));
        // Exercise the actual outgoing FTMS merge using synthetic CPS/CSC.
        // Neither a stale device nor a new trainer packet can replay power.
        try{
            long now=Clock.ElapsedMilliseconds;
            var meter=new Reading();var crank=new Reading();
            meter.Parse(new byte[]{0,0,128,1},true,now);
            crank.Parse(new byte[]{2,3,0,0,0},false,now-2000);
            crank.Parse(both,false,now);
            Power.feed=meter;Cadence.feed=crank;
            check(CurrentRpm(62)==90);
            DrivSensor.CheckExternalPower();
        }finally{Power.feed=Cadence.feed=null;Power.lastPacket=-10000;}
        return 0;
    }
}
