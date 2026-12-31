using System;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Security.Cryptography;
using System.Text;

// Pairings are opt-in via the Bluetooth button. Never match by model name
// or by the short address suffix shown in the device picker.
partial class Driv {
    static readonly string[] Roles={"trainer","heart","bars","meter","crank"};
    readonly ulong[] pairedDevices=new ulong[5];
    string PairingPath {get{return Path.Combine(dir,"bluetooth-v1.dat");}}
    byte[] PairingScope {get{return dutf.GetBytes("Brostein/BLE1/"+Path.GetFileName(dir));}}
    internal static ulong[] DecodePairings(string encoded,byte[] scope){
        byte[] data=ProtectedData.Unprotect(Convert.FromBase64String(encoded),scope,DataProtectionScope.CurrentUser);
        if(data.Length!=40)throw new InvalidDataException();
        ulong[] roles=new ulong[5];
        Buffer.BlockCopy(data,0,roles,0,40);
        if(roles.Any(n=>n>0xffffffffffffUL))throw new InvalidDataException();
        return roles;
    }
    internal static string EncodePairings(ulong[] roles,byte[] scope){
        var data=new byte[40];
        Buffer.BlockCopy(roles,0,data,0,40);
        return Convert.ToBase64String(ProtectedData.Protect(data,scope,DataProtectionScope.CurrentUser));
    }
    void LoadPairings(){
        Array.Clear(pairedDevices,0,pairedDevices.Length);
        try{
            var info=new FileInfo(PairingPath);
            if(!info.Exists || info.Length>4096 || (info.Attributes&FileAttributes.ReparsePoint)!=0)return;
            DecodePairings(File.ReadAllText(PairingPath),PairingScope).CopyTo(pairedDevices,0);
        }catch(Exception){Notify("Kunne ikke lese lagret utstyr. Velg enhetene på nytt.");}
    }
    void RememberDevice(string key,ulong address){
        int index=Array.IndexOf(Roles,key);
        if(index<0 || pairedDevices[index]==address)return;
        pairedDevices[index]=address;
#if STANDALONE
        if(guest)return;
#endif
        try{WriteDiaryFile(PairingPath,EncodePairings(pairedDevices,PairingScope));}
        catch(Exception){Notify("Kunne ikke lagre enhetsvalget.");}
    }
    void RestoreDevice(int index,ulong[] found,string[] names,bool paired,ulong selected,Action<int> choose){
        if(paired){
            if(selected!=0)RememberDevice(Roles[index],selected);
            return;
        }
        int match=pairedDevices[index]==0?-1:Array.IndexOf(found,pairedDevices[index]);
        if(match>=0 && match<names.Length)choose(match);
    }
    void RestorePairedDevices(){
        if(Riding || !sensor)return;
        RestoreDevice(0,DrivSensor.VisibleDevices,DrivSensor.Devices,DrivSensor.Paired,DrivSensor.SelectedAddress,i=>DrivSensor.Select(i+1));
        RestoreDevice(1,Puls.Addresses,Puls.Devices,Puls.Paired,Puls.Selected,Puls.Select);
        RestoreDevice(2,RideBars.Addresses,RideBars.Devices,RideBars.Paired,RideBars.Selected,RideBars.Select);
        RestoreDevice(3,Meter.Addresses,Meter.Devices,Meter.Paired,Meter.Selected,Meter.Select);
        RestoreDevice(4,Crank.Addresses,Crank.Devices,Crank.Paired,Crank.Selected,Crank.Select);
    }
    static readonly CyclingSensor Meter=CyclingSensor.Power,Crank=CyclingSensor.Cadence;
    static bool PowerReady {
        get{
            if(Meter.Selected==0)return DrivSensor.Live;
            return Meter.Watts>=0 && (!DrivSensor.Paired || DrivSensor.Live);
        }
    }
    int previousWatts=-1,previousCadence=-1;
    bool MeterChanged(){
        int w=Meter.Watts,r= CyclingSensor.CurrentRpm(-1);
        bool changed=w!=previousWatts || previousCadence!=r;
        previousWatts=w;previousCadence=r;
        return changed;
    }
    // For independent power meters without an FTMS trainer. With a trainer,
    // use its existing socket so UE can return control to the correct peer.
    UdpClient meterOnly;
    static readonly IPEndPoint Destination=new IPEndPoint(IPAddress.Loopback,47639);
    void StartTelemetry(System.Diagnostics.ProcessStartInfo start,bool enabled,bool gravel){
        bool external=enabled && Meter.Selected!=0;
        if(external && !DrivSensor.Paired){
            // Lock the selected sources. A late FTMS connection can never start
            // applying resistance to an already running meter-only session.
            DrivSensor.Disconnect();
            meterOnly=new UdpClient(new IPEndPoint(IPAddress.Loopback,0));
        }
        DrivSensor.ExternalPower=external;
        DrivSensor.BeginForward(start,enabled && meterOnly==null,rider.Kg,rider.Bike,gravel);
    }
    void PumpMeter(){
        if(meterOnly==null)return;
        int watts=Meter.ReadNext();
        if(watts<0)return;
        var raw=Encoding.ASCII.GetBytes(string.Format(dinv,"DRIV,{0},{1},{2}",watts,CyclingSensor.CurrentRpm(-1),Puls.Bpm));
        try{meterOnly.Send(raw,raw.Length,Destination);}
        catch(SocketException){/* Unreal may still be loading the route. Never replay a sample. */}
    }
    void StopTelemetry(){
        DrivSensor.EndForward();
        DrivSensor.ExternalPower=false;
        if(meterOnly!=null){meterOnly.Close();meterOnly=null;}
    }
    internal static int CheckPairings(){
        var roles=new ulong[]{0x000100021234,0x000100031234,0,0x111122223333,0};
        byte[] a=dutf.GetBytes("test/profile-A"),b=dutf.GetBytes("test/profile-B");
        var encoded=EncodePairings(roles,a);
        if(!DecodePairings(encoded,a).SequenceEqual(roles))throw new InvalidOperationException("Pairing data");
        try{DecodePairings(encoded,b);throw new InvalidOperationException("Pairing isolation");}
        catch(CryptographicException){}
        return 0;
    }
}
partial class DrivSensor {
    internal static volatile bool ExternalPower;
    internal static void CheckExternalPower(){
        if(Busy||Forward)throw new InvalidOperationException("Test requires idle sensors.");
        try{
            ExternalPower=Forward=true;
            var data=new Measurements();
            data.Read(new byte[]{69,2,120,0,44,1,126},100);
            Check(data.Send(null,null,100)=="DRIV,384,90,126","CPS/CSC override");
            data.Read(new byte[]{69,2,120,0,44,1,126},200);
            Check(data.Send(null,null,200)==null,"no duplicate external watts");
        }finally{ExternalPower=Forward=false;}
    }
    internal static ulong[] VisibleDevices {get{return visibleAddresses;}}
}
