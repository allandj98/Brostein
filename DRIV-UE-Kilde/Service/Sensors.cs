using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Globalization;

partial class Driv {
    bool sensor,chosen;
    int manualWatts=250;
    bool restartTrainer;
    void DisconnectAll(){
        restartTrainer=false;
        DrivSensor.Disconnect();
        Puls.Disconnect();
        RideBars.Disconnect();
        Meter.Disconnect();Crank.Disconnect();
    }
    void ScanDevices(string channel,bool restart){
        RideBars.UnrealInput=true;
        if(!sensor)throw new InvalidOperationException("Velg Bluetooth for å koble til.");
        bool all=channel==""||channel=="all";
        if((all||channel=="meter")&&!Meter.Busy)Meter.Scan();
        if((all||channel=="crank")&&!Crank.Busy)Crank.Scan();
        if((all||channel=="trainer")&&!DrivSensor.Paired){
            if(!DrivSensor.Busy){restartTrainer=false;DrivSensor.Scan();}
            else if(restart&&DrivSensor.Devices.Length>0){restartTrainer=true;DrivSensor.Disconnect();}
        }
        if((all||channel=="heart")&&!Puls.Paired){
            if(restart&&Puls.Devices.Length>0)Puls.Disconnect();
            if(!Puls.Busy)Puls.Scan();
        }
        if((all||channel=="bars")&&!RideBars.Paired){
            if(restart&&RideBars.Devices.Length>0)RideBars.Disconnect();
            if(!RideBars.Busy)RideBars.Scan();
        }
    }
    bool SensorAction(string action,string value){
        switch(action){
        case "bluetooth":
            if(testing && File.Exists(Path.Combine(ipc,"keep-evidence.qa")))
                throw new InvalidOperationException("Bluetooth er slått av i simuleringen.");
            sensor=chosen=true;ScanDevices("",false);return true;
        case "manual":
            int watts;
            if(!int.TryParse(value,NumberStyles.None,CultureInfo.InvariantCulture,out watts)||watts<0||watts>1800)
                throw new InvalidDataException("Velg et helt tall mellom 0 og 1800 watt.");
            DisconnectAll();sensor=false;chosen=true;manualWatts=watts;return true;
        case "scan":ScanDevices(value,true);return true;
        case "connect":
            var parts=value.Split(':');
            int index;
            if(!sensor||parts.Length!=2||!int.TryParse(parts[1],out index)||index<0)
                throw new InvalidDataException("Ugyldig enhet.");
            if(parts[0]=="trainer"&&index<DrivSensor.Devices.Length)DrivSensor.Select(index+1);
            else if(parts[0]=="meter"&&index<Meter.Devices.Length)Meter.Select(index);
            else if(parts[0]=="crank"&&index<Crank.Devices.Length)Crank.Select(index);
            else if(parts[0]=="heart"&&index<Puls.Devices.Length)Puls.Select(index);
            else if(parts[0]=="bars"&&index<RideBars.Devices.Length)RideBars.Select(index);
            else throw new InvalidDataException("Enheten er ikke lenger tilgjengelig.");
            return true;
        case "disconnect":
            RememberDevice(value,0);
            if(value=="meter"){Meter.Disconnect();return true;}
            if(value=="crank"){Crank.Disconnect();return true;}
            if(value=="trainer"){restartTrainer=false;DrivSensor.Disconnect();}
            else if(value=="heart")Puls.Disconnect();
            else if(value=="bars")RideBars.Disconnect();
            else DisconnectAll();
            return true;
        case "gear":
            if(value=="1"||value=="+1"||value=="up")RideBars.Shift(1);
            if(value=="-1"||value=="down")RideBars.Shift(-1);
            return true;
        case "grade":
            int grade;
            if(!int.TryParse(value,out grade)||(grade!=0&&grade!=50&&grade!=100))
                throw new InvalidDataException("Velg 0, 50 eller 100 prosent.");
            DrivSensor.GradePercent=grade;
            return true;
        case "learn":
            if(value=="1"){
                if(!RideBars.Paired)throw new InvalidOperationException("Koble til styret først.");
                RideBars.Learn();
            }else RideBars.CancelLearn();
            return true;
        default:return false;
        }
    }
    void SensorState(Dictionary<string,object> d){
        if(sensor&&restartTrainer&&!DrivSensor.Busy){restartTrainer=false;DrivSensor.Scan();}
        RestorePairedDevices();
        d["mode"]=!chosen?"":sensor?"bluetooth":"manual";
        d["watts"]=manualWatts;d["live"]=sensor&&PowerReady;
        d["hr"]=sensor?DrivSensor.Bpm:0;
        d["power"]=sensor&&PowerReady?(Meter.Selected==0?DrivSensor.Watts:Meter.Watts):0;
        int cadence=CyclingSensor.CurrentRpm(DrivSensor.HasCadence?DrivSensor.Rpm:-1);
        d["cadence"]=sensor?Math.Max(0,cadence):0;
        d["hasCadence"]=sensor&&cadence>=0;
        d["meter"]=Meter.Name;d["crank"]=Crank.Name;
        d["meterError"]=Meter.Error;d["crankError"]=Crank.Error;
        d["meterOnly"]=Meter.Selected!=0&&!DrivSensor.Paired;
        d["trainer"]=DrivSensor.Paired?DrivSensor.Name:"";
        d["heart"]=Puls.Paired?Puls.Name:"";
        d["bars"]=RideBars.Paired?RideBars.Name:"";
        int keys=0,taps=0,revision=0;
        if(!Riding)RideBars.Snapshot(out keys,out taps,out revision);
        d["barKeys"]=keys;d["barTaps"]=taps;d["barRevision"]=revision;
        d["barBattery"]=RideBars.Battery;
        d["canErg"]=DrivSensor.Paired&&DrivSensor.CanPower&&DrivSensor.GradePercent!=0;
        d["canSim"]=DrivSensor.Paired&&DrivSensor.CanSim&&DrivSensor.GradePercent!=0;
        d["trainerError"]=DrivSensor.Problem;
        d["heartError"]=Puls.Problem;
        d["barsError"]=RideBars.Problem;
        d["gradeStatus"]=DrivSensor.GradeStatus;d["grade"]=DrivSensor.GradePercent;
        d["barsStatus"]=RideBars.Status;d["gear"]=RideBars.Gear;
        d["learning"]=RideBars.Learning;d["upSeen"]=RideBars.UpSeen;d["downSeen"]=RideBars.DownSeen;
        var devices=new List<object>();
        Action<string,string[],string> add=(type,found,connected)=>{
            for(int i=0;i<found.Length;i++)
                devices.Add(new{type,id=i.ToString(CultureInfo.InvariantCulture),name=found[i],connected=false});
            if(connected!="")devices.Add(new{type,id="connected",name=connected,connected=true});
        };
        add("trainer",DrivSensor.Devices,(string)d["trainer"]);
        add("meter",Meter.Devices,Meter.Name);
        add("crank",Crank.Devices,Crank.Name);
        add("heart",Puls.Devices,(string)d["heart"]);
        add("bars",RideBars.Devices,(string)d["bars"]);
        d["devices"]=devices;
        d["scan"]=sensor&&((Meter.Busy&&!Meter.Paired)||(Crank.Busy&&!Crank.Paired)||(DrivSensor.Busy&&!DrivSensor.Paired&&DrivSensor.Devices.Length==0)||
            (Puls.Busy&&!Puls.Paired&&Puls.Devices.Length==0)||(RideBars.Busy&&!RideBars.Paired&&RideBars.Devices.Length==0));
    }
}
