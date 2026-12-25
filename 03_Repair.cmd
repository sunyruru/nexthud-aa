@echo off
rem NEXTHUD-AA: takes our line out of the head unit's start file, when its screen does not start (tools\install.ps1 -Action restore).
chcp 65001 > nul
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\install.ps1" -Action restore
pause
