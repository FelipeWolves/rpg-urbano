param(
    [string]$Engine = (& "$PSScriptRoot/Localizar.ps1")
)

$ErrorActionPreference = 'Stop'
$project = (Resolve-Path (Join-Path $PSScriptRoot '../../experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject')).Path
$script = (Join-Path $PSScriptRoot 'conferir-atlas.py').Replace([char]92,[char]47)
$editor = Join-Path $Engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$log = Join-Path (Split-Path $project) 'Saved/Logs/Conferir-Atlas.log'
$argsLine = '"{0}" -run=pythonscript -EnablePlugins=EditorScriptingUtilities -script="{1}" -abslog="{2}" -nullrhi -unattended -culture=en -nop4 -nosplash' -f $project, $script, $log
$process = Start-Process -FilePath $editor -ArgumentList $argsLine -WindowStyle Hidden -PassThru
if(!$process.WaitForExit(300000)){throw "Tempo excedido PID $($process.Id) em $log"}
if (Test-Path -LiteralPath $log) {
    Select-String -LiteralPath $log -Pattern 'ATLAS_QA|LogPython: Error' | ForEach-Object { $_.Line }
}
if ($process.ExitCode -ne 0 -or !(Test-Path -LiteralPath $log) -or !(Select-String -LiteralPath $log -Pattern 'ATLAS_QA_OK' -Quiet)) {
    throw "Validação do Atlas incompleta. Consulte $log"
}