@echo off
pwsh -NoProfile -File "%~dp0scripts\unreal\Iniciar.ps1" -game -Hub -Hub3D -culture=en -windowed -ResX=1280 -ResY=720 %*
if errorlevel 1 pause
