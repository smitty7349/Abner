@echo off
setlocal
cd /d "%~dp0..\.."
if not exist build\mobile mkdir build\mobile
if not defined VCToolsInstallDir if not defined VSROOT (
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
)
if not defined VSROOT set "VSROOT=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools"
if not defined VCToolsInstallDir set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
if not defined VCToolsInstallDir call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /O2 /MP4 /MT /utf-8 /W4 /DNOMINMAX /DUNICODE /D_UNICODE /DEMPIRES_HEADLESS /Iempires /Fobuild\mobile\ empires\world.cpp empires\atlas.cpp empires\storage.cpp empires\rival.cpp empires\android\native\engine.cpp empires\android\native\smoke.cpp /Febuild\mobile\smoke.exe || exit /b 1
build\mobile\smoke.exe || exit /b 1
