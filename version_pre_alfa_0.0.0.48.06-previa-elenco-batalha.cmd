@echo off
pwsh -NoProfile -File "%~dp0scripts\unreal\Iniciar.ps1" -game -Arena -Hub3D -CastBattleQA -culture=en -windowed -ResX=1280 -ResY=720 %*
if errorlevel 1 pause
