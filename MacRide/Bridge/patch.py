"""Patch a fresh generated UE project, never change any checked-in game source."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
READ = """    if (auto* MacBridge = DrivMacInput::Current())
    {
        const double MacNow = FPlatformTime::Seconds();
        if (Session.IsOpen() && !Session.bReady) return;
        const bool StartMacRide = MacBridge->Poll(MacNow, bPausedRide);
        const auto& MacData = MacBridge->Latest();
        bSensorOnly = true;
        DemoWatts = 0.;
        if (!MacData.Live)
        {
            bDropped = bDropped || bLive;
            bPausedRide = true;
            bLive = false;
            Power = Speed = Rpm = Bpm = 0.;
        }
        else
        {
            LastPacket = MacNow;
            Power = MacData.Watts;
            Rpm = MacData.Cadence;
            Bpm = MacData.Heart;
            Session.Stream.bHasCadence = MacData.Cadence > 0;
            bLive = true;
            bDropped = false;
            if (StartMacRide && !GroupRide.Active() && bDataReady && !Dock.Asking() && !Dock.bFailed)
            {
                bPausedRide = false;
                if (Session.IsOpen()) Session.Progress.Start(Metres);
            }
        }
        MacBridge->Save(MacNow, Seconds, Distance, bPausedRide || Traffic.Stopped(),
                        false, Grade, ElevationAt(Metres), Speed, true, Session.bTogether, Mass+Session.Bike.Kg, Work);
        return;
    }
"""
FINAL = """    if (auto* MacBridge = DrivMacInput::Current())
        MacBridge->Save(FPlatformTime::Seconds(), Seconds, Distance, true, true,
                        Grade, ElevationAt(Metres), Speed, true, Session.bTogether, Mass+Session.Bike.Kg, Work);
"""


def once(text, old, new):
    if text.count(old) != 1:
        raise ValueError("Review changed UE source at " + old[:100])
    return text.replace(old, new)


def patch(project):
    project = Path(project).resolve(strict=True)
    if HERE.parents[1] == project or HERE.parents[1] in project.parents:
        raise ValueError("Generate a disposable UE project outside the repository")
    module = project / "Source" / "DrivOslo"
    if module.resolve(strict=True) != module or not (project / "DrivOslo.uproject").is_file():
        raise ValueError("Expected generated DRIV-Mac with DrivOslo.uproject")
    files = {}
    for name in ("DrivMacSample.h", "DrivMacBridge.h", "DrivMacUE.h"):
        target = module / name
        if target.exists() or target.is_symlink():
            raise ValueError("Use a fresh generated project")
        files[target] = (HERE / name).read_text(encoding="utf-8")
    for prefix in ("", "Kong"):
        folder = module / prefix
        if folder.resolve(strict=True) != folder:
            raise ValueError("Cannot patch linked module")
        mode = folder / (prefix + "DrivGameMode.cpp")
        telemetry = folder / (prefix + "DrivTelemetry.cpp")
        pawn = "A" + prefix + "DrivPawn"
        include = '#include "' + prefix + 'DrivGameMode.h"'
        expanded = include + '\n#include "' + ("../" if prefix else "") + 'DrivMacUE.h"'
        for path in (mode, telemetry):
            if path.is_symlink() or not path.is_file():
                raise ValueError("Expected generated files")
        game = once(mode.read_text(encoding="utf-8-sig"), include, expanded)
        device = once(telemetry.read_text(encoding="utf-8-sig"), include, expanded)
        normal = "if (" + prefix + "DrivManualWatts()<0)"
        game = once(game, normal, "if (DrivMacInput::Current()) bSensorOnly=true;\n        else " + normal)
        game = once(game, "Session.IsOpen() && bSensorOnly && !Socket)",
                    "Session.IsOpen() && bSensorOnly && !Socket && !DrivMacInput::Current())")
        end = "void " + pawn + "::EndPlay(const EEndPlayReason::Type Reason)\n{\n"
        game = once(game, end, end + FINAL)
        start = "void " + pawn + "::ReadDevice(int32 Shift)\n{\n"
        device = once(device, start, start + READ)
        files[mode] = game
        files[telemetry] = device
    for path, content in files.items():
        temporary = path.with_name(path.name + ".driv-mac-new")
        with temporary.open("x", encoding="utf-8", newline="\n") as stream:
            stream.write(content)
        temporary.replace(path)
    print("PASS wired 2 Unreal pawns to private Mac trainer input and ride statistics")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Usage: patch.py <fresh-generated-project-directory>")
    patch(sys.argv[1])
