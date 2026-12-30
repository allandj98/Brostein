using System;
using System.Threading.Tasks;
using Windows.Devices.Bluetooth;
using Windows.Devices.Bluetooth.GenericAttributeProfile;
using Windows.Storage.Streams;

partial class DrivSensor {
    // FTMS 1.0.1 sections 4.3 and 4.16. Each control point procedure
    // requires both an ATT write response and a matching FTMS indication.
    sealed class FitnessPort {
        readonly object gate=new object();
        readonly Func<byte[],Task<bool>> write;
        readonly int timeout;
        TaskCompletionSource<int> pending;
        byte opcode;
        internal volatile bool Lost,Uncertain,Releasing;
        internal FitnessPort(Func<byte[],Task<bool>> send,int timeoutMs=1800){write=send;timeout=timeoutMs;}
        internal void Revoke(){
            lock(gate){
                Lost=true;
                if(pending!=null)pending.TrySetResult(5);
            }
        }
        internal void Status(byte[] b){
            if(b==null || b.Length==0)return;
            // 03 = safety stop, FF = control permission lost. A deliberate
            // reset can itself emit 01 and FF before its response arrives.
            if(b[0]==3 || (!Releasing && (b[0]==1 || b[0]==2 || b[0]==255)))Revoke();
        }
        internal void Indication(byte[] b){
            lock(gate){
                if(pending==null || b==null || b.Length!=3 || b[0]!=128 || b[1]!=opcode)return;
                pending.TrySetResult(b[2]);
            }
        }
        internal async Task<int> Command(params byte[] msg){
            var response=new TaskCompletionSource<int>(TaskCreationOptions.RunContinuationsAsynchronously);
            lock(gate){
                if(pending!=null || Lost || Uncertain)throw new InvalidOperationException("FTMS mangler kontroll.");
                opcode=msg[0];pending=response;
            }
            try{
                var limit=Task.Delay(timeout);
                var sending=write(msg);
                if(await Task.WhenAny(sending,limit)!=sending || !await sending ||
                   await Task.WhenAny(response.Task,limit)!=response.Task)
                    throw new TimeoutException("Ubekreftet motstand.");
                int result=await response.Task;
                if(result==5)Lost=true;
                return result;
            }catch{
                // A late 0x11 response cannot be attributed to a new request.
                // No more writes on this connection, even after another ride.
                Uncertain=true;throw;
            }finally{lock(gate){pending=null;}}
        }
    }

    // The trainer, not the route, specifies the representable power grid.
    sealed class PowerGrid {
        readonly int first,last,step;
        PowerGrid(int lo,int hi,int increment){first=lo;last=hi;step=increment;}
        internal static PowerGrid Decode(byte[] b){
            if(b==null || b.Length!=6)return null;
            int lo=BitConverter.ToInt16(b,0),hi=Math.Min((int)BitConverter.ToInt16(b,2),1800);
            int step=BitConverter.ToUInt16(b,4);
            if(step<1 || step>50 || hi<lo)return null;
            if(lo<1)lo+=((1-lo+step-1)/step)*step;
            // Reject a range that cannot accommodate a gentle restart.
            return lo>70 || hi<lo ? null:new PowerGrid(lo,hi,step);
        }
        internal int Above(int watt){return Limit(watt+step);}
        internal int Limit(int watt){
            int bounded=Math.Max(first,Math.Min(last,watt));
            return first+(bounded-first)/step*step;
        }
    }
    sealed class FitnessLink : IDisposable {
        internal bool Sim;
        internal PowerGrid Grid;
        internal static bool SupportsPower(byte[] b){return b!=null && b.Length>=8 && (b[4]&8)!=0;}
        readonly BluetoothLEDevice device;
        readonly GattDeviceService service;
        GattCharacteristic control,status;
        internal readonly FitnessPort Port;
        internal bool Enabled;
        bool listening;
        internal FitnessLink(BluetoothLEDevice device,GattDeviceService service){
            this.device=device;this.service=service;Port=new FitnessPort(Write);
        }
        static Guid Sig(string id){return new Guid("0000"+id+"-0000-1000-8000-00805f9b34fb");}
        static byte[] Bytes(IBuffer value){
            if(value==null || value.Length>512)return new byte[0];
            using(var reader=DataReader.FromBuffer(value)){
                var b=new byte[reader.UnconsumedBufferLength];reader.ReadBytes(b);return b;
            }
        }
        internal static bool SupportsSimulation(byte[] b){
            return b!=null && b.Length>=8 && (b[5]&0x20)!=0;
        }
        internal async Task<bool> Discover(){
            var chars=await service.GetCharacteristicsAsync(BluetoothCacheMode.Uncached);
            if(chars.Status!=GattCommunicationStatus.Success)return false;
            GattCharacteristic feature=null,range=null;
            foreach(var c in chars.Characteristics){
                if(c.Uuid==Sig("2acc"))feature=c;
                if(c.Uuid==Sig("2ad8"))range=c;
                if(c.Uuid==Sig("2ad9"))control=c;
                if(c.Uuid==Sig("2ada"))status=c;
            }
            const GattCharacteristicProperties need=GattCharacteristicProperties.Write|GattCharacteristicProperties.Indicate;
            if(feature==null || control==null || status==null ||
               (control.CharacteristicProperties&need)!=need ||
               (status.CharacteristicProperties&GattCharacteristicProperties.Notify)==0)return false;
            var read=await feature.ReadValueAsync(BluetoothCacheMode.Uncached);
            if(read.Status!=GattCommunicationStatus.Success)return false;
            var features=Bytes(read.Value);
            Sim=SupportsSimulation(features);
            if(SupportsPower(features) && range!=null){
                try{
                    var raw=await range.ReadValueAsync(BluetoothCacheMode.Uncached);
                    if(raw.Status==GattCommunicationStatus.Success)Grid=PowerGrid.Decode(Bytes(raw.Value));
                }catch(System.Runtime.InteropServices.COMException){Grid=null;}
            }
            return Sim || Grid!=null;
        }
        void Reply(GattCharacteristic c,GattValueChangedEventArgs e){
            try{Port.Indication(Bytes(e.CharacteristicValue));}catch(Exception){Port.Revoke();}
        }
        void ChangedStatus(GattCharacteristic c,GattValueChangedEventArgs e){
            try{Port.Status(Bytes(e.CharacteristicValue));}catch(Exception){Port.Revoke();}
        }
        void Connection(BluetoothLEDevice d,object e){
            try{if(d.ConnectionStatus!=BluetoothConnectionStatus.Connected)Port.Revoke();}
            catch(Exception){Port.Revoke();}
        }
        internal async Task Enable(){
            listening=true;
            device.ConnectionStatusChanged+=Connection;
            status.ValueChanged+=ChangedStatus;
            control.ValueChanged+=Reply;
            if(await status.WriteClientCharacteristicConfigurationDescriptorAsync(
                    GattClientCharacteristicConfigurationDescriptorValue.Notify)!=GattCommunicationStatus.Success ||
               await control.WriteClientCharacteristicConfigurationDescriptorAsync(
                    GattClientCharacteristicConfigurationDescriptorValue.Indicate)!=GattCommunicationStatus.Success)
                throw new InvalidOperationException("FTMS kan ikke bekrefte styring.");
            Enabled=true;
        }
        async Task<bool> Write(byte[] raw){
            if(!Enabled || Port.Lost || device.ConnectionStatus!=BluetoothConnectionStatus.Connected)return false;
            using(var writer=new DataWriter()){
                writer.WriteBytes(raw);
                return await control.WriteValueAsync(writer.DetachBuffer(),GattWriteOption.WriteWithResponse)
                    ==GattCommunicationStatus.Success;
            }
        }
        public void Dispose(){
            if(!listening)return;
            try{control.ValueChanged-=Reply;}catch(Exception){}
            try{status.ValueChanged-=ChangedStatus;}catch(Exception){}
            try{device.ConnectionStatusChanged-=Connection;}catch(Exception){}
        }
    }

    sealed class GradeMotor {
        readonly FitnessPort port;
        readonly Func<GradeDemand?> demand;
        readonly Func<long> now;
        bool owns,started,neutralSent;
        internal bool CanSim=true;
        internal PowerGrid Grid;
        internal volatile int Applied;
        internal volatile bool Relief;
        bool spinup;
        // ERG state changes only after a matching positive FTMS indication.
        async Task SetWatts(int requested){
            int w=Grid.Limit(requested);
            if(await port.Command(5,(byte)(w&255),(byte)(w>>8))!=1)
                throw new InvalidOperationException("FTMS avviste wattmålet.");
            Applied=w;lastChange=now();neutralSent=false;
        }
        async Task StartMode(GradeDemand current){
            gear=current.Gear;shiftTarget=0;grade=0;
            Relief=false;spinup=true;
            if(current.Watts>0){
                Relief=current.Slow(true);
                await SetWatts(Math.Min(Relief?45:70,current.Watts));
            }else{
                await Set(0,NeutralRolling,NeutralWind);Applied=0;
            }
        }
        async Task UpdatePower(GradeDemand current,long elapsed){
            bool slow=current.Slow(Relief);
            if(slow)spinup=true;
            int goal=Grid.Limit(slow?Math.Min(current.Watts,45):current.Watts);
            Relief=slow;
            if(goal==Applied){if(!slow)spinup=false;return;}
            // A drop in cadence takes precedence over smoothing or ramp limits.
            if(!slow && elapsed<200)return;
            int next=goal;
            if(!slow && (spinup || current.Smooth)){
                int delta=Math.Max(10,(int)Math.Min(25,elapsed/10));
                next=Applied+Math.Max(-delta,Math.Min(delta,goal-Applied));
                if(goal>Applied && Grid.Limit(next)==Applied)
                    next=Grid.Above(Applied);
            }
            await SetWatts(next);
            if(!slow && Applied==goal)spinup=false;
        }
        bool Supported(GradeDemand current){return current.Watts>0?Grid!=null:CanSim;}
        int grade,gear,shiftTarget;
        const byte NeutralRolling=40,NeutralWind=32;
        byte rolling=NeutralRolling,wind=NeutralWind;
        long lastChange;
        const int TerrainMs=500,ShiftMs=100,MaxStep=50;
        internal GradeMotor(FitnessPort port,Func<GradeDemand?> demand,Func<long> clock){
            this.port=port;this.demand=demand;now=clock;
        }
        internal static byte[] Simulation(int hundredths,byte crr=NeutralRolling,byte cw=NeutralWind){
            // FTMS 0x11. Zero wind speed, Crr in 0.0001, Cw in 0.01 kg/m.
            int n=Math.Max(-200,Math.Min(1600,hundredths));
            return new byte[]{0x11,0,0,(byte)(n&255),(byte)((n>>8)&255),crr,cw};
        }
        async Task Set(int next,byte crr,byte cw){
            if(await port.Command(Simulation(next,crr,cw))!=1)throw new InvalidOperationException("FTMS avviste stigningen.");
            grade=next;rolling=crr;wind=cw;lastChange=now();
            neutralSent=next==0&&rolling==NeutralRolling&&wind==NeutralWind;
        }
        internal async Task Step(){
            var sample=demand();
            if(!sample.HasValue || !Supported(sample.Value)){await Release();return;}
            if(!owns){
                port.Releasing=false;
                if(await port.Command(0)!=1)throw new InvalidOperationException("FTMS avviste styring. Lukk andre treningsapper.");
                owns=true;
                if(!demand().HasValue){await Release();return;}
                // Some trainers are already running or lack a dedicated Start.
                // In either case require a successful neutral simulation first.
                int result=await port.Command(7);
                started=result==1;
                if(!started && result!=2 && result!=4)throw new InvalidOperationException("FTMS kunne ikke starte.");
                var initial=demand();
                if(!initial.HasValue || !Supported(initial.Value)){await Release();return;}
                // Any gear selected in the lobby or on pause is part of the
                // initial load and must follow the ordinary ramp from neutral.
                await StartMode(initial.Value);
                return;
            }
            var elapsed=now()-lastChange;
            var current=sample.Value;
            if((current.Watts>0)!=(Applied>0)){await StartMode(current);return;}
            if(current.Watts>0){await UpdatePower(current,elapsed);return;}
            if(elapsed<ShiftMs)return;
            if(gear==current.Gear && grade==shiftTarget && elapsed<TerrainMs)return;
            int wanted=current.Grade;
            if(gear!=current.Gear){
                // One latest gear, never a FIFO of clicks. Apply only the
                // difference at constant road/speed to the fast target.
                shiftTarget+=wanted-current.AtGear(gear);
                gear=current.Gear;
            }
            // If the rider reversed a shift, or the road has changed since
            // the last acknowledgement, never overshoot the current demand.
            shiftTarget=Math.Max(Math.Min(grade,wanted),Math.Min(Math.Max(grade,wanted),shiftTarget));
            bool shifting=shiftTarget!=grade;
            if(!shifting && (elapsed<TerrainMs || (wanted==grade && current.Crr==rolling && current.Wind==wind)))return;
            // The Crr and grade units give equivalent increments of wheel
            // force. Share one ramp budget, even when the surface changes
            // mid-climb. Quick shifts cannot accelerate a terrain update.
            int change=shifting?0:Math.Max(-MaxStep,Math.Min(MaxStep,current.Crr-rolling));
            int budget=MaxStep-Math.Abs(change);
            int next=Math.Max(grade-budget,Math.Min(grade+budget,shifting?shiftTarget:wanted));
            if(!shifting)shiftTarget=next;
            await Set(next,(byte)(rolling+change),shifting?wind:current.Wind);
        }
        internal async Task Release(){
            if(!owns)return;
            owns=false;port.Releasing=true;
            if(port.Lost || port.Uncertain)throw new InvalidOperationException("Ubekreftet nullstilling");
            // Pause, exit, stale input and process failure all leave simulation
            // through the same path. Try Reset even after a negative response.
            if(!neutralSent){
                if(CanSim)await port.Command(Simulation(0));
                else if(Grid!=null){
                    int w=Grid.Limit(1);
                    await port.Command(5,(byte)w,(byte)(w>>8));
                }
            }
            if(started)await port.Command(8,1);
            if(await port.Command(1)!=1)throw new InvalidOperationException("Ubekreftet nullstilling");
            started=false;neutralSent=false;grade=0;rolling=NeutralRolling;wind=NeutralWind;Applied=0;Relief=false;
        }
    }
}
