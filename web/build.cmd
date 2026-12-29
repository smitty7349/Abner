@echo off
setlocal
cd /d "%~dp0.."
if not exist build\web mkdir build\web
if not defined VCToolsInstallDir set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
if not defined VCToolsInstallDir if not defined VSROOT (
  "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath >build\web\vsroot.txt
  set /p VSROOT=<build\web\vsroot.txt
)
if not defined VSROOT set "VSROOT=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools"
if not defined VCToolsInstallDir call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
set "CXX=cl /nologo /std:c++17 /EHsc /O2 /MT /utf-8 /W4 /MP4"
if /I "%~1"=="abner" goto rts
if not exist build\web\turn mkdir build\web\turn
%CXX% /DUNICODE /D_UNICODE /DNOMINMAX /DEMPIRES_HEADLESS /Iempires /Fobuild\web\turn\ empires\world.cpp empires\atlas.cpp empires\rival.cpp empires\storage.cpp empires\android\native\engine.cpp web\native\empires.cpp /Febuild\web\empires.exe /link /STACK:8388608 || exit /b 1
if /I "%~1"=="empires" exit /b 0
:rts
if not exist build\web\live mkdir build\web\live
set "SIM=src\game.cpp src\orders.cpp src\forecast.cpp src\ai.cpp src\terrain.cpp src\landscape.cpp src\templates.cpp src\access.cpp src\waves.cpp src\tiers.cpp src\opening.cpp src\campaign.cpp src\career.cpp src\commander.cpp src\dominion.cpp src\resources.cpp src\crew.cpp src\space.cpp src\facilities.cpp"
set "SIM=%SIM% src\academy.cpp src\unit_drills.cpp src\support_drills.cpp src\supply_pods.cpp src\specialists.cpp src\recovery.cpp src\battle_economy.cpp"
%CXX% /Isrc /Fobuild\web\live\ %SIM% web\native\abner.cpp /Febuild\web\abner.exe /link /STACK:8388608 || exit /b 1
python tools\sculta\pack.py art\roster.bin build\web\roster.bin || exit /b 1
