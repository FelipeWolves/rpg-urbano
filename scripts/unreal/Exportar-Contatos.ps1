param(
    [string]$Engine = (& "$PSScriptRoot/Localizar.ps1")
)

$ErrorActionPreference = 'Stop'
$project = (Resolve-Path (Join-Path $PSScriptRoot '../../experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject')).Path
$script = (Join-Path $PSScriptRoot 'exportar-contatos.py').Replace([char]92,[char]47)
$editor = Join-Path $Engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$log = Join-Path (Split-Path $project) 'Saved/Logs/Exportar-Contatos.log'
$argsLine = '"{0}" -run=pythonscript -EnablePlugins=EditorScriptingUtilities,SkeletalMeshModelingTools -script="{1}" -abslog="{2}" -nullrhi -unattended -nop4 -nosplash' -f $project, $script, $log
$process = Start-Process -FilePath $editor -ArgumentList $argsLine -WindowStyle Hidden -Wait -PassThru
if (Test-Path -LiteralPath $log) {
    Select-String -LiteralPath $log -Pattern 'CONTATOS|LogPython: Error' | ForEach-Object { $_.Line }
}
if ($process.ExitCode -ne 0 -or !(Test-Path -LiteralPath $log) -or !(Select-String -LiteralPath $log -Pattern 'CONTATOS_OK' -Quiet)) {
    throw "Leitura de rigs incompleta. Consulte $log"
}