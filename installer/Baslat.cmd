@echo off
cd /d "%~dp0"
if not exist kingpinrevolutions.exe (
  echo Once Kurulum.exe dosyasini calistirin.
  pause
  exit /b 1
)
start "" kingpinrevolutions.exe +set game kingpinrevolutions %*
