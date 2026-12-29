@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0"
if not exist "DRIV-Unreal.exe" goto missing
if /i "%~1"=="--check" (
    if exist "Start-DRIV.cmd" call "%~dp0Start-DRIV.cmd" --check
    exit /b
)
start "" "%~dp0DRIV-Unreal.exe" -DrivOslo3Kings
exit /b %errorlevel%
:missing
echo Legg Start-Oslo-3-kings.cmd i samme mappe som DRIV-Unreal.exe og DRIV-Spill.
pause
exit /b 1
