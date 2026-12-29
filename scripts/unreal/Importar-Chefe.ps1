#requires -Version 7.3
# Apenas para reconstruir o ensaio autorizado em um projeto sem a importação.
param([string]$Engine=(& "$PSScriptRoot/Localizar.ps1"),
      [string]$Blender='D:/Games_Steam/steamapps/common/Blender/blender.exe',
      [switch]$Gravar)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path.Replace('\','/')
$project="$root/experiments/unreal/RpgEngineProbe"
$dest="$project/Content/Characters/Ensaios/Kouryshuu"
if((Test-Path $dest) -and (Get-ChildItem -LiteralPath $dest -Force)){
    throw 'Importação existente. Preserve as versões registradas.'
}
if(!$Gravar){Write-Output "Destino livre: $dest. Use -Gravar após a conferência de origem.";return}
& $Blender -b --factory-startup --disable-autoexec --offline-mode --python-exit-code 1 --python "$root/scripts/unreal/exportar-chefe.py"
if($LASTEXITCODE){throw 'Falha de exportação'}
$log="$root/build/qa-p2/rig/ue.log"
$arg='"{0}/RpgEngineProbe.uproject" -run=pythonscript -script="{1}/scripts/unreal/importar-chefe.py" -abslog="{2}" -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0 -unattended -nullrhi -nop4 -nosplash -NoLiveCoding' -f $project,$root,$log
$proc=Start-Process "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $arg -WindowStyle Hidden -PassThru
if(!$proc.WaitForExit(180000) -or $proc.ExitCode -or !(Select-String -Path $log -SimpleMatch 'DRAGON OK' -Quiet)){throw "Rever importação em $log"}
Get-FileHash "$dest/*.uasset" | Select-Object Hash,Path
Write-Output 'Registrar as seis versões na REG-IA-09 antes de testar.'
