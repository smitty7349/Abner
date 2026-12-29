@echo off
setlocal
cd /d "%~dp0"
choice /C YN /N /M "Stop this Abner host and end all its rooms? [Y/N] "
if errorlevel 2 exit /b 0
powershell.exe -NoProfile -Command "$entry = [char]34 + (Join-Path (Get-Location) 'server.mjs') + [char]34 + ' --lan'; $targets = @(Get-CimInstance Win32_Process -Filter \"Name='node.exe'\" | Where-Object { $_.CommandLine -and ($_.CommandLine.TrimEnd().EndsWith($entry) -or $_.CommandLine.TrimEnd().EndsWith($entry + ' --open')) }); foreach ($server in $targets) { Stop-Process -Id $server.ProcessId -ErrorAction Stop }; Write-Output ('Stopped hosts in this folder: ' + $targets.Count)"
if errorlevel 1 pause
