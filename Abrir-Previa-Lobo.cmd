@echo off
"D:\Unreal Engine\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0experiments\unreal\RpgEngineProbe\RpgEngineProbe.uproject" /Game/Characters/Lobo/Refino06/LV_Lobo_Refino06_Preview -game -NoLiveCoding -windowed -ResX=1280 -ResY=800
if errorlevel 1 pause
