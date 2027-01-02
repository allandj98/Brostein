"""Adapt a disposable copy of the Mac seed for an external route library."""
from pathlib import Path
import re
import shutil
import sys

src, dest = (Path(p).resolve() for p in sys.argv[1:])
if dest.is_relative_to(src) or dest.exists():
    raise ValueError("Choose a new build directory outside the input project")
dest.mkdir()
shutil.copyfile(src / "DrivOslo.uproject", dest / "DrivOslo.uproject")
for name in ("Source", "Config", "Content/DrivMaterials"):
    shutil.copytree(src / name, dest / name)
for ini in (dest / "Config").glob("*.ini"):
    text = re.sub(r"(?im)^.*SecurityToken.*$", "", ini.read_text())
    text = text.replace("GlobalDefaultGameMode=/Script/DrivOslo.KongDrivGameMode",
                        "GlobalDefaultGameMode=/Script/DrivOslo.DrivGameMode")
    text = re.sub(r'(?m)^\+DirectoriesToAlwaysStageAsNonUFS=\(Path="(?:Rides|DrivData)"\)$', "", text)
    ini.write_text(text)
if "GlobalDefaultGameMode=/Script/DrivOslo.DrivGameMode" not in (dest/"Config/DefaultEngine.ini").read_text():
    raise ValueError("Missing default game mode")
# The seed reads its loose assets from ProjectContentDir. Cooked Unreal assets
# still use /Game and /Engine. Keep the editor and Windows sources untouched.
for path in (dest / "Source/DrivOslo").rglob("*"):
    if path.suffix in {".cpp", ".h", ".inl"}:
        text = path.read_text()
        # The music belongs to the signed helper, not the mutable route cache.
        if path.name != "HubAudio.inl" and "FPaths::ProjectContentDir()" in text:
            path.write_text(text.replace("FPaths::ProjectContentDir()",
                'FPlatformMisc::GetEnvironmentVariable(TEXT("BROSTEIN_CONTENT"))'))

# macOS replaces TMPDIR when starting a sandboxed helper. Keep the canonical
# parent, owner, mode and no-follow checks in the seed's bridge.
bridge = dest / "Source/DrivOslo/DrivMacBridge.h"
# The release seed predates the atomic replacement fix. Use the tested
# bridge from this checkout for the packaged game.
text = (Path(__file__).resolve().parents[1] / "Bridge/DrivMacBridge.h").read_text()
old_root = 'const char* Root = std::getenv("TMPDIR");'
fallback = 'if (!Root || !*Root) Root = "/tmp";'
if text.count(old_root) != 1 or text.count(fallback) != 1:
    raise ValueError("Unexpected Mac sensor directory check")
bridge.write_text(text.replace(old_root, 'const char* Root = std::getenv("BROSTEIN_SENSOR_ROOT");')
                  .replace(fallback, 'if (!Root || !*Root) return -1;'))

# Swift owns the route menu. The packaged helper never opens SDrivLobby,
# so its PumpShutdown cannot process an exit queued by either world.
hub = bridge.parent / "DrivHub.cpp"
source = hub.read_text()
# Swift replaces the Windows lobby, including its process-wide audio ticker.
audio = '#include "HubAudio.inl"'
if source.count(audio) != 1:
    raise ValueError("Missing shared audio implementation")
source = source.replace('#include "DrivHub.h"', '#include "DrivHub.h"\n#include "RideAudio.h"', 1)
source = source.replace(audio, audio + """
bool MacTrackPlaying(){
    return MusicOn && !MasterOff && IsValid(TrackVoice.Get()) && TrackVoice->IsPlaying();
}
void MacRideAudio(){
    static bool Started=false;
    if(!Started){
        Started=true;
        // Swift owns the foreground window. The offscreen UE process would
        // otherwise mute its mixer when AppKit activates the ride window.
        FApp::SetUnfocusedVolumeMultiplier(1.f);
        FApp::SetVolumeMultiplier(1.f);
        AudioInit();
        FCoreDelegates::OnEnginePreExit.AddStatic(&AudioEnd);
    }
    AudioPump();
}
""")
hub.write_text(source)
if "PumpShutdown" in source:
    queued = "if(PendingShutdown==0)PendingShutdown=1;"
    if source.count(queued) != 1:
        raise ValueError("Unexpected Mac helper shutdown path")
    hub.write_text(source.replace(queued, "FPlatformMisc::RequestExit(false);"))

# The signed Swift front end owns language selection. Retain the old file
# fallback for direct launches and older seeds without the language include.
language = bridge.parent / "HubLanguage.inl"
if language.is_file():
    source = language.read_text()
    preference = "static bool Active=Read(LanguagePath())"
    if source.count(preference) != 1:
        raise ValueError("Review language preference in the Mac helper")
    language.write_text(source.replace(preference, """
    static bool Active=FParse::Param(DrivHub::Args(),TEXT("BrosteinEnglish")) ? true :
        FParse::Param(DrivHub::Args(),TEXT("BrosteinNorwegian")) ? false : Read(LanguagePath())"""))

# Both packaged worlds use Swift's diary, without a Windows service session.
here = Path(__file__).resolve().parent
dock = (here.parents[1] / "DRIV-Beta/Source/DrivOslo/DrivDock.h").read_text()
ui = (here / "Finish.inl").read_text()
for prefix in ("", "Kong"):
    folder = bridge.parent / prefix
    for filename, source in (("DrivDock.h", dock), ("DrivDockUI.inl", ui)):
        output = folder / (prefix + filename)
        if not output.is_file():
            raise ValueError(f"Missing player controls: {filename}")
        output.write_text(re.sub(r"([AF]?)Driv(Dock|Pawn|Marine)", rf"\g<1>{prefix}Driv\2", source))
    mode = folder / (prefix + "DrivGameMode.cpp")
    code = mode.read_text()
    if code.count("Session.Init(Mass);") != 1:
        raise ValueError("Review native training receipt setup")
    # Only generate a Windows-compatible receipt when the signed-in rider
    # explicitly requests a private backup before launching a sensor ride.
    code = code.replace("Session.Init(Mass);", """Session.Init(Mass);
    if (FParse::Param(DrivHub::Args(),TEXT("BrosteinSync")) &&
        FParse::Param(DrivHub::Args(),TEXT("BrosteinDiary")) && Session.bTrainer)
    {
        const char* Root = std::getenv("DRIV_MAC_BRIDGE");
        auto* Input = DrivMacInput::Current();
        if (Input && Input->Valid() && Root && *Root)
            Session.File=FString(UTF8_TO_TCHAR(Root)) / TEXT("ride");
    }""")
    mode.write_text(code)
    sound = folder / (prefix + "DrivSound.cpp")
    mixer = sound.read_text()
    volumes = "for(int32 J=0;J<9;++J)C.Bus[J]=FU3Mix::Unit(Settings.Volume[J]);"
    if mixer.count(volumes) != 1:
        raise ValueError(f"Review Mac ride audio levels in {sound.name}")
    mixer = mixer.replace(volumes, volumes + "\n    RideAudio::Balance(C.Bus,DrivHub::MacTrackPlaying());")
    sound.write_text(mixer.replace('#include "U3Mix.h"', '#include "U3Mix.h"\n#include "RideAudio.h"', 1))

    ride = folder / (prefix + "DrivRide.cpp")
    original = ride.read_text()
    gate = "Escape && Action!=EDock::Cancel && Session.IsOpen()"
    if original.count(gate) != 1:
        raise ValueError("Unexpected exit shortcut")
    ride.write_text(original.replace(gate, f"Escape && Action!=EDock::Cancel && {prefix}DrivWindow::InRide(*this)"))

# Render to the existing Swift window. Ordinary test launches without the
# private surface continue to use native Unreal input and rendering.
for name in ("BrosteinView.cpp", "BrosteinView.h", "RideAudio.h"):
    shutil.copyfile(here / name, bridge.parent / name)
rules = bridge.parent / "DrivOslo.Build.cs"
rules.write_text(rules.read_text().replace('"ApplicationCore"', '"ApplicationCore","RHI","RenderCore"'))
for prefix in ("", "Kong"):
    folder = bridge.parent / prefix
    for part in ("Ride.cpp", "Window.h", "HUD.cpp", "DockUI.inl", "PausePanel.inl"):
        target = folder / (prefix + "Driv" + part)
        source = target.read_text()
        if part == "Window.h":
            source = source.replace('#pragma once', '#pragma once\n#include "BrosteinView.h"')
            source = source.replace("if (Button==EButton::Display)", "if (Button==EButton::Display && !BrosteinView::Fullscreen())")
        if part == "Ride.cpp":
            source = source.replace("Super::Tick(DeltaTime);", "Super::Tick(DeltaTime);\n    BrosteinView::Tick(Seconds,Distance,Work,Climbing);")
            # Swift sends the chord in a single frame. The offscreen helper
            # never receives the physical Shift key through its controller.
            zoom = 'TestKey==TEXT("Shift+Tab")'
            if source.count(zoom) != 1:
                raise ValueError("Review overview map shortcut")
            source = source.replace(zoom, '(' + zoom + ' || BrosteinView::Pressed(PC,FKey(FName(TEXT("Shift+Tab")))))')
        if part == "PausePanel.inl":
            source = source.replace("Bike->Session.bAssisted ? Bike->Distance : Bike->Session.MetresEarned", "Bike->Distance")
            source = source.replace("Avslutt og lagre turen.", "Avslutt turen.")
        source = source.replace("PC->GetMousePosition(", "BrosteinView::Mouse(PC,")
        source = source.replace("PC->WasInputKeyJustPressed(", "BrosteinView::Pressed(PC,")
        target.write_text(source)


# Keep the common game logic for readiness, countdown, position, assistance,
# peer expiry and drafting. Only adapt its last metre of transport. The app
# owns authenticated connections, the UE process has no network entitlement.
def splice(text, begin, after, body):
    if text.count(begin) != 1 or text.count(after) != 1:
        raise ValueError(f"Review private group adapter near {begin}")
    start = text.index(begin)
    return text[:start] + body + text[text.index(after, start):]


for prefix in ("", "Kong"):
    group = bridge.parent / prefix / (prefix + "DrivGroupRide")
    header = group.with_suffix(".h")
    source = group.with_suffix(".cpp")
    api = header.read_text()
    impl = source.read_text()
    if "Bridge!=nullptr" not in api or "FSocket* Bridge=nullptr;" not in api:
        raise ValueError("Unexpected Unreal group class")
    api = api.replace("Bridge!=nullptr", "bMapped").replace("FSocket* Bridge=nullptr;", "bool bMapped=false;")
    impl = impl.replace('#include "Common/UdpSocketBuilder.h"', '#include "BrosteinView.h"\n#include <cstdlib>')
    impl = splice(impl, "    Bridge=FUdpSocketBuilder(", "    return Active();",
                  '    bMapped=std::getenv("BROSTEIN_VIEW")!=nullptr;\n')
    impl = splice(impl, "    if (!Bridge) return;\n    Bridge->Close();",
                  "\n}\n\nvoid F" + prefix + "DrivGroupRide::Clear()", "    bMapped=false;")
    impl = impl.replace("if (!Bridge) return;", "if (!bMapped) return;")
    impl = impl.replace("    if (ISocketSubsystem* Net=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))\n", "")
    impl = splice(impl, "            FTCHARToUTF8 Bytes(*Out);", "    if (Now-LastRx>",
                  """            BrosteinView::SendRide(Out);
        }
        FString FrameText;
        if(BrosteinView::ReadRide(FrameText)) Receive(FrameText,Now,End);
    }
""")
    if any(word in impl for word in ["Bridge->", "Net->", "if (!Bridge)", "if(!Bridge)"]):
        raise ValueError("Unexpected loopback transport in Mac game")
    header.write_text(api)
    source.write_text(impl)
