@echo off
setlocal
cd /d "%~dp0..\.."
set "DST=build\empires-battle"
if not exist "%DST%" mkdir "%DST%" || exit /b 1
if not defined VCToolsInstallDir if not defined VSROOT (
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
)
if not defined VSROOT set "VSROOT=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools"
if not defined VCToolsInstallDir set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
if not defined VCToolsInstallDir call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
python tools\sculta\pack.py art\roster.bin %DST%\roster.bin || exit /b 1
python empires\battle\renderer.py || exit /b 1
rc /nologo /fo%DST%\theater.res empires\battle\theater.rc || exit /b 1
set "SIM=src\game.cpp src\orders.cpp src\forecast.cpp src\ai.cpp src\terrain.cpp src\landscape.cpp src\templates.cpp src\access.cpp src\waves.cpp src\tiers.cpp src\profiles.cpp src\opening.cpp src\campaign.cpp src\career.cpp src\commander.cpp src\dominion.cpp src\checkpoint.cpp src\resources.cpp src\crew.cpp src\space.cpp src\facilities.cpp"
set "SIM=%SIM% src\academy.cpp src\unit_drills.cpp src\support_drills.cpp src\supply_pods.cpp src\specialists.cpp src\recovery.cpp src\battle_economy.cpp"
cl /nologo /MP4 /std:c++17 /EHsc /O2 /MT /utf-8 /W4 /I%DST% /Isrc /Fo%DST%\ %SIM% %DST%\render.cpp empires\battle\theater.cpp %DST%\theater.res /Fe%DST%\Theater.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib d3d11.lib d2d1.lib dwrite.lib d3dcompiler.lib dxgi.lib ole32.lib shell32.lib
exit /b %errorlevel%
