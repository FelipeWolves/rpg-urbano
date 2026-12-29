@echo off
pwsh -NoProfile -File "%~dp0scripts\unreal\Iniciar.ps1" /Game/EditableHub -culture=en %*
if errorlevel 1 pause
