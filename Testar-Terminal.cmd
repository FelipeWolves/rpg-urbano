@echo off
pwsh -NoProfile -File "%~dp0scripts\unreal\Terreo.ps1" -Abrir
if errorlevel 1 pause
