@echo off
cd /d "%~dp0"
if not exist kingpinrevolutions.exe (
  echo Please run Setup.exe first.
  pause
  exit /b 1
)
start "" kingpinrevolutions.exe +set game kingpinrevolutions %*
