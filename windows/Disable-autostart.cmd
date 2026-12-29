@echo off
setlocal
cd /d "%~dp0"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -MTA -ExecutionPolicy Bypass -File "%~dp0Autostart.ps1" -Remove
if errorlevel 1 echo Application error. Copy the message above.
pause
