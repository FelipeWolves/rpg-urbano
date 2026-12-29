@echo off
pwsh -NoProfile -File "%~dp0scripts\unreal\Iniciar.ps1" /Game/Characters/Lobo/Refino06/LV_Lobo_Refino06_Preview -game -NoLiveCoding -windowed -ResX=1280 -ResY=800 %*
if errorlevel 1 pause
