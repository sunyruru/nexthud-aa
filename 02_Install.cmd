@echo off
rem NEXTHUD-AA: install, status, HUD on/off, uninstall from Windows (tools\install.ps1). Double-click it.
chcp 65001 > nul
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\install.ps1"
pause
