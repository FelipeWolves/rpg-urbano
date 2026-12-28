#requires -Version 7.3
param([string]$Blender='D:/Games_Steam/steamapps/common/Blender/blender.exe')
$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot '../../build/qa-p2/pve08/jackky-passos'
$line='-b --factory-startup --disable-autoexec --python-exit-code 1 --python "'+$PSScriptRoot+'/conferir-postura.py"'
$p=Start-Process $Blender -ArgumentList $line -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$dir/previa.log" -RedirectStandardError "$dir/previa-err.log"
if($p.ExitCode -or !(Select-String -Path "$dir/previa.log" -Pattern '^PREVIA_OK' -Quiet)){
    Get-Content "$dir/previa-err.log" -Tail 6
    throw 'Prévia inválida.'
}
'Prévia reaberta. Movimentos e retornos conferidos.'
