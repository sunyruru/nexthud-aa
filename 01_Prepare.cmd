@echo off
rem NEXTHUD-AA: checks this laptop and makes the desktop shortcuts (tools\prepare.ps1). Changes no Windows setting.
chcp 65001 > nul
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\prepare.ps1"
pause
