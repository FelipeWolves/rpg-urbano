#requires -Version 7.3
# Ensaio explícito e local do Editor. Não empacota.
param([string]$Cultura='en')
$ErrorActionPreference='Stop'
if($Cultura -notmatch '^[a-z]{2}(-[a-z]{2})?$'){throw 'Use en ou pt-BR.'}
$root=(Get-Item "$PSScriptRoot/../..").FullName
$engine=(& "$PSScriptRoot/Localizar.ps1")
& "$PSScriptRoot/Verificar-Base.ps1" -Engine $engine -Editor
$proj="$root/experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject"
$log="$root/build/ue-$Cultura-$(Get-Date -Format yyyyMMdd-HHmmss-fff)-abertura.log"
[void][IO.Directory]::CreateDirectory("$root/build")
$line='"{0}" /Game/EditableHub -culture={1} -nullrhi -unattended -nop4 -nosplash -nosound -NoLiveCoding -NoShaderCompile -NoAssetRegistryCache -seconds=8 -ExecCmds="QUIT_EDITOR" -abslog="{2}"' -f $proj,$Cultura,$log
$proc=Start-Process "$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $line -WindowStyle Hidden -PassThru
Write-Host $log
if(!$proc.WaitForExit(300000)){throw "Tempo excedido, confira o PID $($proc.Id)."}
$lines=Get-Content -LiteralPath $log
if($proc.ExitCode -or !($lines -match 'Cmd: MAP LOAD .*EditableHub\.umap') -or
   !($lines -match 'MapCheck: .*:\s*0 (?:erro|error).*?,\s*0 (?:aviso|warning)') -or
   !($lines -match 'LogExit: Exiting\b') -or ($lines -match ':\s*(Error:|Fatal:)|Fatal error:|Assertion failed:|Unhandled Exception:')){
    throw "Verificar abertura, mapa e saída. Código $($proc.ExitCode). Consulte $log."
}
Write-Host "EditableHub verificado sem renderização. Saída normal. Cultura $Cultura."
