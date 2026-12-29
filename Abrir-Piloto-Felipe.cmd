@echo off
pwsh -NoProfile -File "%~dp0scripts\unreal\Iniciar.ps1" -game -culture=en -windowed -ResX=1280 -ResY=720 -Arena -FelipePilot %*
if errorlevel 1 pause
