@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
if not exist out mkdir out
if not defined VCToolsInstallDir if not defined VSROOT (
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
)
if not defined VSROOT set "VSROOT=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools"
if not defined VCToolsInstallDir set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
if not defined VCToolsInstallDir call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
set "CXX=cl /nologo /std:c++17 /EHsc /O2 /MT /utf-8 /W4 /Isrc /Fobuild\"
set "GAME=src\game.cpp src\orders.cpp src\forecast.cpp src\ai.cpp src\terrain.cpp src\landscape.cpp"
if "%1"=="test" goto test
if "%1"=="matches" goto matches
if "%1"=="frontier" goto frontier
if "%1"=="quick" goto exe
if "%1"=="" goto sculta
if "%1"=="sculta" goto sculta
if not "%1"=="blender" (
  echo Usage: build.cmd [sculta^|blender^|quick^|test^|matches^|frontier]
  exit /b 1
)
if not defined BLENDER set "BLENDER=%ProgramFiles%\Blender Foundation\Blender 5.3\blender.exe"
"%BLENDER%" --background --factory-startup --disable-autoexec art\Riven.blend --python-exit-code 1 --python tools\export.py -- build\abner.bin || exit /b 1
goto exe
:sculta
python tools\sculta\pack.py art\roster.bin build\abner.bin || exit /b 1
:exe
rc /nologo /fobuild\riven.res src\embed.rc || exit /b 1
%CXX% %GAME% src\main.cpp src\render.cpp src\hud.cpp tests\client.cpp build\riven.res /Feout\Abner.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib d3d11.lib d2d1.lib dwrite.lib d3dcompiler.lib dxgi.lib winmm.lib ole32.lib || exit /b 1
exit /b 0
:test
%CXX% %GAME% tests\scenarios.cpp /Febuild\scenarios.exe || exit /b 1
build\scenarios.exe
exit /b %errorlevel%
:matches
%CXX% %GAME% tests\matches.cpp /Febuild\matches.exe || exit /b 1
build\matches.exe %2
exit /b %errorlevel%
:frontier
%CXX% %GAME% tests\frontier.cpp /Febuild\frontier.exe || exit /b 1
build\frontier.exe %2
exit /b %errorlevel%
