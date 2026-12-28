# DRIV Studio / Tryvann

This experiment uses the original DRIV source at commit `03b6710`. Keep your current checkout intact by creating a separate worktree with `git worktree add --detach ../driv-studio-base 03b6710`. Use the current experiment folder as the kit and run the integration instructions inside the **new worktree** with `Tryvann-Studio.patch`. The Kopparen and Alpine alternatives target earlier experimental copies. The shipping Sørkedalen and Tryvann routes have since changed.

This kit contains the original DRIV art and code changes for the Windows Unreal 5.9 test project. Studio is a visual interpretation of Tryvann. The shop names, building designs and addresses are fictional landmarks. The route profile and controls still come from DRIV.

## Explore the local test

Run Start-DRIV-Studio.cmd on the development computer. This uses the compiled test in C:\workspace\DrivDaylightLab and your installed UE 5.9 editor. It starts with 250 W manual input. The existing game and Alpine shortcuts remain available.

Before starting, use the top row number keys 7 for the clock lodge, 8 for the bakery, 9 for the bicycle shop or 0 for the forest. Each places the rider on the approach and leaves the ride paused. Space starts and pauses. Up and Down adjust manual power by 10 W. K switches between a shoulder view, a front three-quarter view and the usual chase camera. H toggles the HUD and C cycles the ordinary riding cameras. The close cameras are for inspection and can temporarily hide obstacles. Only the offline Studio preview enables the additional controls.

## Integrate the source

You need a matching DRIV-Beta source tree with the route files, rider clips and original materials, the existing Stylized_PBR_Nature pack for the forest and an Unreal Engine 5.9 C++ toolchain. The optional assets are not distributed here. If they are unavailable the woodland uses the previous available planting system. Use a clean copy outside your daily development tree. The ZIP holds changes and art assets. It does not contain Unreal Engine or a full executable.

1. Unpack the kit. Open PowerShell in the directory containing DRIV-Beta. Keep the kit outside that directory. Set the kit path below.
2. Choose one patch. For a clean local DRIV-Beta select Tryvann-Studio.patch. For the additional Kopparen variant select Tryvann-Studio-Kopparen.patch. To upgrade the standalone local Alpine copy select From-Alpine.patch. Patch applicability is checked before any changes. Close Unreal before building.
3. Run the following commands. They refuse to overwrite material files that differ from the kit.

```powershell
$ErrorActionPreference='Stop'
$kit='C:\DRIV-Studio-UE59'
$patch=Join-Path $kit 'Tryvann-Studio.patch'
$engine="$env:USERPROFILE\Epic Games\UE_5.9\Engine"
$project=(Resolve-Path '.\DRIV-Beta\DrivOslo.uproject').Path
$dst=(Resolve-Path '.\DRIV-Beta\Content\DrivMaterials').Path
$art=Get-ChildItem "$kit\DRIV-Beta\Content\DrivMaterials" -Filter '*.uasset' -File
if ($art.Count -ne 16) { throw 'Incomplete material kit' }
foreach ($f in $art) {
    $path=Join-Path $dst $f.Name
    if ((Test-Path $path) -and ((Get-FileHash $path).Hash -ne (Get-FileHash $f.FullName).Hash)) {
        throw "Review the existing asset before continuing, $path"
    }
}
git apply --check $patch
if ($LASTEXITCODE) { throw 'Choose the matching patch and source revision.' }
git apply $patch
if ($LASTEXITCODE) { throw 'Patch failed' }
foreach ($f in $art) {
    $path=Join-Path $dst $f.Name
    if (!(Test-Path $path)) { [IO.File]::Copy($f.FullName,$path,$false) }
}
& "$engine\Build\BatchFiles\Build.bat" DrivOsloEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE) { throw 'Build failed' }
& "$engine\Binaries\Win64\UnrealEditor.exe" $project -game -windowed -ResX=1600 -ResY=900 -DrivManualWatts=250 -DrivDay -DrivPro -DrivStreetArt -DrivAlpine -DrivStudio -DrivStudioVisit -DrivRim=55 '-ExecCmds="r.AntiAliasingMethod 1,r.ScreenPercentage 120,r.FXAA.Quality 5,r.Tonemapper.Sharpen 0.22"'
```

Remove both `-DrivStudio` and `-DrivStudioVisit` to load Alpine with the same rider and road. As with Alpine, the hero outfit uses the default local cyclist with jersey 3, helmet 1 and bibs 0. Keep custom colours off while comparing.

## Art workflow

1. Paint directly on T_DrivSolstice.png, the 2048 by 1024 sRGB jersey print. UV centre is the spine. The two edges meet at the front zipper. The bottom third covers the three pockets. Keep lettering clear of the side seam. Solstice.cs contains the original vector drawing commands. Compile with .NET Framework csc /r:System.Drawing.dll Solstice.cs in a scratch directory and run Solstice.exe to regenerate the PNG before painting. It writes a new image with that name in its working directory.
2. In Unreal, use the existing T_DrivSolstice texture's reimport with new file option, select your PNG and save. The M_DrivProJerseyStudio graph samples the artwork, converts the sRGB colour and sends the sample, UV, vertex dye, normal and camera vector to the StudioJersey custom expression. The shader controls lighting response and knit detail. Check the print in the two K views and from the chase camera. Test in sun and under the trees.
3. DrivStudioShell.inl constructs one half-shell at a time with rolled vents, then follows the animated head anchors. DrivProFace.inl controls the continuous facial surface. M_DrivProRiderStudio uses the StudioRider and StudioFinish custom expressions for skin, lens, shorts and sleeve response. The HLSL files are editable expression bodies. To change a material, paste the corresponding edited body into the graph and compile and save the asset.
4. DrivNordicQuarter.inl replaces three accepted plots with authored buildings. The shop profile has to fit the footprint and the downhill side of its own plot. The entrance, sign, terrace and roof need to read as one structure from the road. Street materials are shared with Alpine. The additional models used by DrivStudioWoods.inl are referenced in DrivForestModels.inl. Trees use stand-specific deterministic seeds. Terrain slope, road edge offsets and occupied plots limit where a stand can grow.
5. For the final daylight preset start in DrivLight.cpp. The command-line variables -StudioYaw, -StudioHeight and -StudioEV accept numeric overrides with an equals sign. Use a clear road and deep forest for each lighting test. Keep the terrain normal, canopy wind and leaf mask when editing the custom nodes StudioGround and StudioCanopy. The preview uses spatial anti-aliasing and 120 percent resolution to keep moving clothing graphics legible. Thin geometry can shimmer. To reduce GPU load try 100 percent.
6. To reproduce the scripted clip, use game mode at 1920 by 1080, omit -DrivManualWatts and -DrivStudioVisit and add `-DrivPreview -DrivFrames=192 -DrivCaptureHz=24 -DrivVillageFilm -DrivAlpineReel -KitJersey=3 -KitHelmet=1 -KitBibs=0`. The game exports frames with a camera cut from the bakery approach to the forest. Encode at 24 fps. The clip is a visual test and does not report live frame rate.

## Validation

The local standalone project is used for compilation and game captures. The full and incremental source patches are applied to a temporary copy and checked against the compiled source. The variant with the additional Kopparen route receives an applicability check only. Studio is limited to this Tryvann preview. Packaged builds, network play and smart trainers are outside the visual test.
