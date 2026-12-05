@echo off
cd /d "%~dp0"
if exist kingpinrevolutions.exe (
  start "" kingpinrevolutions.exe +set game kingpinrevolutions %*
  exit /b 0
)
if exist kingpin.exe (
  start "" kingpin.exe +set game kingpinrevolutions %*
  exit /b 0
)
echo Could not find kingpinrevolutions.exe or kingpin.exe.
echo Either run Setup.exe first, or extract this package directly into your Kingpin folder.
pause
exit /b 1
