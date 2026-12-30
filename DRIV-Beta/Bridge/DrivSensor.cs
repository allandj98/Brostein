// Shared FTMS measurement reader. Only the DRIV Windows menu can enable
// interactive road simulation. The stand-alone console remains read-only.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading.Tasks;
using Windows.Devices.Bluetooth;
using Windows.Devices.Bluetooth.Advertisement;
using Windows.Devices.Bluetooth.GenericAttributeProfile;
using Windows.Storage.Streams;

partial class DrivSensor {
    static readonly Guid Service = new Guid("00001826-0000-1000-8000-00805f9b34fb");
    static readonly Guid Bike = new Guid("00002ad2-0000-1000-8000-00805f9b34fb");
    static readonly Stopwatch Clock = Stopwatch.StartNew();
    static volatile bool Stop;
    static Process Parent;
    static bool Running { get { return !Stop && (Parent == null || !Parent.HasExited); } }

    // Only a new instantaneous power sample may refresh the game's watchdog.
    // FTMS can deliver speed, cadence, power and pulse in separate messages.
    // Parse into locals first so truncated messages cannot change any field.
    sealed class Measurements {
        static readonly int[] Widths={0,2,2,2,3,2,2,2,5,1,1,2,2};
        readonly object gate = new object();
        int w, r, h;
        long tw=-10000, tr=-10000, th=-10000;
        bool fresh;
        // Use the same timestamped measurements as the telemetry encoder.
        // The GUI dispatcher can lag behind the Bluetooth worker.
        public void Spin(long now,out int cadence,out int power){
            lock(gate){
                cadence=now-tr<2400?r:(tr<0?-1:-2);
                power=now-tw<1600?w:0;
            }
        }
        public long LastPower {get {lock(gate)return tw;}}
        long speedAt=-10000;
        double speed;
        public double RollerSpeed(long now){
            lock(gate){
                if(now-speedAt<2500)return speed;
                // Fixed-cog fallback when the optional speed field is absent.
                return now-tr<2400?r*.103:8.5;
            }
        }

        public bool Read(byte[] b,long now) {
            if (b==null || b.Length<2) return false;
            int f=BitConverter.ToUInt16(b,0), i=(f&1)==1 ? 2:4;
            int power=-1, cadence=-1, pulse=-1;
            if (i>b.Length) return false;
            for (int j=1;j<=12;j++) {
                if ((f&(1<<j))==0) continue;
                if (i+Widths[j]>b.Length) return false;
                if (j==2) cadence=(BitConverter.ToUInt16(b,i)+1)/2;
                if (j==6) {
                    int value=BitConverter.ToInt16(b,i);
                    if (value>=-200 && value<=3500) power=Math.Max(0,value);
                }
                if (j==9) pulse=b[i]<=250 ? b[i]:0;
                i+=Widths[j];
            }
            lock(gate) {
                if((f&1)==0 && now>=speedAt){
                    int kmh=BitConverter.ToUInt16(b,2);
                    if(kmh<=13000){speed=kmh/360.0;speedAt=now;}
                }
                if (power>=0 && now>=tw) { w=power; tw=now; fresh=true; }
                if (cadence>=0 && cadence<=260 && now>=tr) { r=cadence; tr=now; }
                if (pulse>=0 && now>=th) { h=pulse; th=now; }
            }
            return true;
        }

        public bool ReadBuffer(IBuffer buffer, long now) {
            if (buffer==null || buffer.Length>512) return false;
            using (var rd=DataReader.FromBuffer(buffer)) {
                var raw=new byte[rd.UnconsumedBufferLength];
                rd.ReadBytes(raw);
                return Read(raw,now);
            }
        }
        public void Data(GattCharacteristic sender,GattValueChangedEventArgs e) {
            try { ReadBuffer(e.CharacteristicValue,Clock.ElapsedMilliseconds); }
            catch (ObjectDisposedException) {} // In-flight final callback at exit.
            catch (System.Runtime.InteropServices.COMException) {}
        }
        string Packet(long now) {
            lock(gate) {
                if (!fresh || now-tw>=1600) return null;
                fresh=false;
#if DRIV_GUI
                return RidePacket(w,r,h,tw,tr,th,now);
#else
                return string.Format(CultureInfo.InvariantCulture,
                    "DRIV,{0},{1},{2}",w,now-tr<2400?r:0,now-th<3000?h:0);
#endif
            }
        }
        public string Send(UdpClient udp,IPEndPoint destination,long now) {
            string line=Packet(now);
            if (line!=null && udp!=null) {
                byte[] msg=Encoding.ASCII.GetBytes(line);
                udp.Send(msg,msg.Length,destination);
            }
            return line;
        }
    }

    // The service UUID often arrives in the advertising packet, while the
    // human-readable name only appears in a later active-scan response.
    sealed class Candidate {
        public ulong Address;
        public string Name="";
        public bool Ftms;
        public bool Kickr {get {return Name.IndexOf("KICKR",StringComparison.OrdinalIgnoreCase)>=0;}}
        public void Merge(BluetoothLEAdvertisement ad) {
            if (!string.IsNullOrWhiteSpace(ad.LocalName)) {
                // Keep control characters from nearby device names out of the console.
                var text=new StringBuilder();
                foreach(char c in ad.LocalName.Trim()) if(!char.IsControl(c)) text.Append(c);
                if (text.Length>0) Name=text.ToString();
            }
            Ftms=Ftms || ad.ServiceUuids.Contains(Service);
        }
    }
    static BluetoothLEAdvertisementWatcher NewWatcher() {
        var result=new BluetoothLEAdvertisementWatcher();
        result.ScanningMode=BluetoothLEScanningMode.Active;
        return result;
    }
    static async Task<ulong?> FindDevice() {
        var watch=NewWatcher();
        var units=new Dictionary<ulong,Candidate>();
        Windows.Foundation.TypedEventHandler<BluetoothLEAdvertisementWatcher,BluetoothLEAdvertisementReceivedEventArgs>
            receive=(sender,e)=>{
            lock(units) {
                Candidate device;
                if(!units.TryGetValue(e.BluetoothAddress,out device)) {
                    device=new Candidate {Address=e.BluetoothAddress};
                    units.Add(device.Address,device);
                }
                device.Merge(e.Advertisement);
            }
        };
        watch.Received+=receive;
        Console.WriteLine("Tr\u00e5kk for \u00e5 vekke rulla. S\u00f8ker i 12 sekunder...");
        try {
            watch.Start();
            for(int k=0;k<24 && Running;k++) {
                if (watch.Status==BluetoothLEAdvertisementWatcherStatus.Aborted)
                    throw new Exception("Windows avbr\u00f8t s\u00f8ket. Sjekk Bluetooth og tilgang til Bluetooth-enheter.");
                await Task.Delay(500);
            }
        } finally {
            watch.Received-=receive;
            if(watch.Status==BluetoothLEAdvertisementWatcherStatus.Started) watch.Stop();
        }
        if(!Running) return null;
        var found=new List<Candidate>();
        lock(units) foreach(var item in units.Values) {
            if(!item.Kickr && !item.Ftms) continue;
            found.Add(item);
            Console.WriteLine("{0}  {1} [{2:X4}]",found.Count,
                item.Name.Length==0 ? "FTMS uten navn":item.Name,item.Address&65535UL);
        }
        if(found.Count==0)
            throw new Exception("Ingen rulle funnet. Sjekk Bluetooth, lukk andre sykkelapper og start Koble-Rulle igjen.");
        int choice=1;
#if DRIV_GUI
        choice=await Pick(found);
        if(!Running || choice<1 || choice>found.Count) return null;
#else
        if(found.Count>1 || !found[0].Kickr) {
            Console.Write("Velg nummeret til din rulle og trykk Enter. ");
            var input=Task.Run<string>(()=>Console.ReadLine());
            while (!input.IsCompleted && Running) await Task.Delay(150);
            if(!Running || !int.TryParse(await input,out choice) || choice<1 || choice>found.Count) return null;
        }
#endif
        return found[choice-1].Address;
    }

    static async Task Run() {
        Console.WriteLine("DRIV  /  Bluetooth    FTMS");
        ulong? address=await FindDevice();
        if(!address.HasValue || !Running) return;
        using (var device=await BluetoothLEDevice.FromBluetoothAddressAsync(address.Value)) {
            if(device==null) throw new Exception("Windows fikk ikke kontakt med rulla.");
            if(!Running) return;
            var sv=await device.GetGattServicesForUuidAsync(Service,BluetoothCacheMode.Uncached);
            if(sv.Status!=GattCommunicationStatus.Success || sv.Services.Count==0)
                throw new Exception("Finner ikke FTMS. Frigj\u00f8r rulla i andre apper og pr\u00f8v igjen.");
            using (var service=sv.Services[0]) {
                if(!Running) return;
                var cs=await service.GetCharacteristicsForUuidAsync(Bike,BluetoothCacheMode.Uncached);
                if(cs.Status!=GattCommunicationStatus.Success || cs.Characteristics.Count==0)
                    throw new Exception("Ingen FTMS Indoor Bike Data.");
                var bike=cs.Characteristics[0];
                var mode=Subscription(bike.CharacteristicProperties);
                if(!Running) return;
                var data=new Measurements();
                bike.ValueChanged+=data.Data;
                try {
                    // Keep power notifications separate from optional control.
                    var status=await bike.WriteClientCharacteristicConfigurationDescriptorAsync(mode);
                    if(status!=GattCommunicationStatus.Success)
                        throw new Exception("Klarte ikke \u00e5 abonnere p\u00e5 wattdata.");
                    Console.WriteLine("Tilkoblet. Sjekk watt og RPM i DRIV. Start turen med mellomrom. Ctrl+C avslutter leseren.");
#if DRIV_GUI
                    Connected();
#endif
                    using(var udp=new UdpClient(new IPEndPoint(IPAddress.Loopback,0))) {
                        var game=new IPEndPoint(IPAddress.Loopback,47639);
#if DRIV_GUI
                        await RideBluetooth(device,service,data,udp,game);
#else
                        long last=Clock.ElapsedMilliseconds;
                        while(Running) {
                            long now=Clock.ElapsedMilliseconds;
                            string line=data.Send(udp,game,now);
                            if(line!=null) {
                                last=now;
                                Console.Write("\r{0,-38}",line);
                            } else if(now-last>12000)
                                throw new Exception("Mangler oppdaterte wattdata. Start Koble-Rulle igjen.");
                            await Task.Delay(125);
                        }
#endif
                    }
                } finally { bike.ValueChanged-=data.Data; }
            }
        }
    }
    static GattClientCharacteristicConfigurationDescriptorValue Subscription(GattCharacteristicProperties flags) {
        if((flags&GattCharacteristicProperties.Notify)!=0)
            return GattClientCharacteristicConfigurationDescriptorValue.Notify;
        if((flags&GattCharacteristicProperties.Indicate)!=0)
            return GattClientCharacteristicConfigurationDescriptorValue.Indicate;
        throw new Exception("Rulla tilbyr ingen varsler for FTMS Indoor Bike Data.");
    }

    static void Check(bool ok,string note) {
        if(!ok) throw new InvalidOperationException("FTMS FAIL "+note);
    }
    static int SelfTest() {
        // No Start(), BluetoothLEDevice or game port in this path. Verify
        // WinRT activation, event data projection, FTMS and loopback locally.
        var watcher=NewWatcher();
        Check(watcher.Status==BluetoothLEAdvertisementWatcherStatus.Created,"watcher");
        // Exercise .NET's WinRT event registration and callback type binding
        // without starting a watcher or opening a Bluetooth device.
        Windows.Foundation.TypedEventHandler<BluetoothLEAdvertisementWatcher,BluetoothLEAdvertisementReceivedEventArgs>
            sink=(s,e)=>{};
        watcher.Received+=sink;
        watcher.Received-=sink;
        Check(watcher.Status==BluetoothLEAdvertisementWatcherStatus.Created,"event binding");
        var sensor=new Candidate();
        var first=new BluetoothLEAdvertisement();
        first.ServiceUuids.Add(Service);
        sensor.Merge(first);
        sensor.Merge(new BluetoothLEAdvertisement { LocalName="Kickr test" });
        Check(sensor.Ftms && sensor.Kickr,"split advertisement");
        Check(Subscription(GattCharacteristicProperties.Notify)==GattClientCharacteristicConfigurationDescriptorValue.Notify &&
            Subscription(GattCharacteristicProperties.Indicate)==GattClientCharacteristicConfigurationDescriptorValue.Indicate,"GATT");
        var m=new Measurements();
        using(var receiver=new UdpClient(new IPEndPoint(IPAddress.Loopback,0)))
        using(var sender=new UdpClient(new IPEndPoint(IPAddress.Loopback,0))) {
            var dest=(IPEndPoint)receiver.Client.LocalEndPoint;
            var origin=new IPEndPoint(IPAddress.Loopback,0);
            receiver.Client.ReceiveTimeout=1500;
            Action<long,string> expect=(now,want)=>{
                Check(m.Send(sender,dest,now)==want,"format "+now);
                if(want==null) {Check(receiver.Available==0,"silent "+now);return;}
                byte[] actual=receiver.Receive(ref origin);
                Check(origin.Address.Equals(IPAddress.Loopback) && Encoding.ASCII.GetString(actual)==want,"UDP "+now);
            };
            expect(0,null);
            using (var writer=new DataWriter()) {
                writer.WriteBytes(new byte[]{68,2,0,0,180,0,94,1,142});
                Check(m.ReadBuffer(writer.DetachBuffer(),500),"WinRT buffer");
            }
            expect(500,"DRIV,350,90,142");
            expect(700,null);
            Check(!m.Read(new byte[]{68,2,1},710),"truncation");
            Check(m.Read(new byte[]{65,0,0,0},1700),"coasting");
            expect(1700,"DRIV,0,90,142");
            Check(m.Read(new byte[]{65,0,255,255},3000),"signed power");
#if DRIV_GUI
            expect(3000,"DRIV,0,-1,142");
#else
            expect(3000,"DRIV,0,0,142");
#endif
            m.Read(new byte[]{65,0,255,127},3400);
            expect(3400,null);
            m.Read(new byte[]{5,0,179,0},3600);
            expect(3600,null);
            m.Read(new byte[]{65,0,94,1},3700);
            expect(3700,"DRIV,350,90,0");
            m.Read(new byte[]{65,0,222,0},4100);
            expect(5700,null);
            // All FTMS fields, including 24-bit distance and 5-byte energy.
            byte[] full={254,31,0,0,0,0,185,0,0,0,1,2,3,0,0,172,13,0,0,0,0,0,0,0,167,0,0,0,0,0};
            for(int n=0;n<full.Length;n++) {
                var cut=new byte[n];Array.Copy(full,cut,n);
                Check(!m.Read(cut,5800),"truncated field "+n);
            }
            expect(5800,null);
            Check(m.Read(full,6000),"all fields");
            expect(6000,"DRIV,3500,93,167");
            // Requested gradients never modify incoming wattage or cadence.
            byte[] grade=Encoding.ASCII.GetBytes("DRIV,8.7");
            receiver.Send(grade,grade.Length,origin);
            m.Read(new byte[]{65,0,173,13},6100); // 3501 W, outside protocol limits
            expect(6100,null);
            m.Read(new byte[]{69,2,8,2,1,0,250},6300);
            m.Read(new byte[]{69,2,0,0,0,0,0},6200); // delayed callback
            expect(6300,"DRIV,1,260,250");
            m.Read(new byte[]{69,2,255,255,0,0,255},9900);
#if DRIV_GUI
            expect(9900,"DRIV,0,-1,0");
#else
            expect(9900,"DRIV,0,0,0");
#endif
        }
        Console.WriteLine("FTMS PASS  /  WinRT, split packets, limits, freshness and local UDP. No Bluetooth scan.");
        return 0;
    }
    [MTAThread]
    static int Main(string[] args) {
        try {
            if(args.Length==1 && args[0]=="--self-test") return SelfTest();
            int pid=0;
            if(args.Length>1 || (args.Length==1 && (!int.TryParse(args[0],out pid) || pid<=0))) {
                Console.Error.WriteLine("DrivSensor.exe [PID | --self-test]");
                return 2;
            }
            if(pid>0) Parent=Process.GetProcessById(pid);
            Console.CancelKeyPress+=(s,e)=>{e.Cancel=true;Stop=true;};
            if(Running) Run().GetAwaiter().GetResult();
            return 0;
        } catch(Exception ex) {
            Console.Error.WriteLine("\n"+ex.Message);
            return 1;
        } finally { if(Parent!=null) Parent.Dispose(); }
    }
}

