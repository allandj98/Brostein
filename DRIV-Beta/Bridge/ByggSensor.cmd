@echo off
setlocal EnableExtensions
pushd "%~dp0" || exit /b 1
set "CSC=%SystemRoot%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
set "GAC=%SystemRoot%\Microsoft.NET\assembly\GAC_MSIL"
set "META="
set "RUNTIME="
set "WINRT="
set "INTEROP="
for /d %%D in ("%ProgramFiles(x86)%\Windows Kits\10\UnionMetadata\10.*") do if exist "%%~fD\Windows.winmd" set "META=%%~fD\Windows.winmd"
for /d %%D in ("%GAC%\System.Runtime\v4.0_4.0.0.0_*") do set "RUNTIME=%%~fD\System.Runtime.dll"
for /d %%D in ("%GAC%\System.Runtime.WindowsRuntime\v4.0_4.0.0.0_*") do set "WINRT=%%~fD\System.Runtime.WindowsRuntime.dll"
for /d %%D in ("%GAC%\System.Runtime.InteropServices.WindowsRuntime\v4.0_4.0.0.0_*") do set "INTEROP=%%~fD\System.Runtime.InteropServices.WindowsRuntime.dll"
for %%D in ("%CSC%" "%RUNTIME%" "%WINRT%" "%INTEROP%" "%META%") do if not exist "%%~D" goto missing
"%CSC%" /nologo /optimize+ /out:DrivSensor.exe /r:"%RUNTIME%" /r:"%INTEROP%" /r:"%WINRT%" /r:"%META%" DrivSensor.cs
if errorlevel 1 goto failed
"%~dp0DrivSensor.exe" --self-test
if errorlevel 1 goto failed
popd
exit /b 0
:missing
echo Bygging krever 64-bit .NET Framework og Windows 10- eller 11-SDK.
:failed
popd
exit /b 1
