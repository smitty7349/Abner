@echo off
setlocal
cd /d "%~dp0"
node -e "if(Number(process.versions.node.split('.')[0])<22)process.exit(1)" 2>nul
if errorlevel 1 (
  echo The hosting PC needs Node.js 22 or later. Guests need only a browser.
  pause
  exit /b 1
)
title Abner and Empires - Private host
node "%~dp0server.mjs" --lan --open
if errorlevel 1 pause
