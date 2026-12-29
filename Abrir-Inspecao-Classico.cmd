@echo off
pwsh -NoProfile -File "%~dp0scripts\unreal\Iniciar.ps1" -game -Arena -Inspection -ArenaLayout=Classic -CombatProfile=Classic -culture=en -windowed -ResX=1280 -ResY=720 %*
if errorlevel 1 pause
