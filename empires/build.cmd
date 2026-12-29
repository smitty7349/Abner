@echo off
setlocal
cd /d "%~dp0.."
if not exist build\empires mkdir build\empires
if not defined VCToolsInstallDir if not defined VSROOT (
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
)
if not defined VSROOT set "VSROOT=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools"
if not defined VCToolsInstallDir set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
if not defined VCToolsInstallDir call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
set "CXX=cl /nologo /std:c++17 /EHsc /O2 /MP4 /MT /utf-8 /W4 /DNOMINMAX /DUNICODE /D_UNICODE /Iempires /Fobuild\empires\"
set "CORE=empires\world.cpp empires\storage.cpp empires\atlas.cpp empires\rival.cpp"
if "%1"=="test" goto test
if "%1"=="rules" goto test
if "%1"=="globe" goto test
rc /nologo /fobuild\empires\empire.res empires\empire.rc || exit /b 1
%CXX% %CORE% empires\main.cpp empires\minis.cpp build\empires\empire.res /Febuild\empires\Empires.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib d2d1.lib dwrite.lib windowscodecs.lib ole32.lib shell32.lib || exit /b 1
if "%1"=="quick" exit /b 0
call empires\battle\build.cmd || exit /b 1
copy /Y build\empires-battle\Theater.exe build\empires\ >nul || exit /b 1
exit /b 0
:test
%CXX% /DEMPIRES_HEADLESS %CORE% empires\test.cpp /Febuild\empires\check.exe || exit /b 1
build\empires\check.exe || exit /b 1
if "%1"=="rules" exit /b 0
%CXX% /DEMPIRES_HEADLESS %CORE% empires\rival_test.cpp /Febuild\empires\rivals.exe || exit /b 1
if "%1"=="globe" (
  build\empires\rivals.exe --globe
) else (
  build\empires\rivals.exe
)
exit /b %errorlevel%
