@echo off
pwsh -NoProfile -File "%~dp0scripts\unreal\Iniciar.ps1" -game -culture=en -Presentation=Mobile -windowed -ResX=450 -ResY=800 %*
if errorlevel 1 pause
