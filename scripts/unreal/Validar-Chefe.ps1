#requires -Version 7.3
[CmdletBinding()]
param(
    [ValidatePattern('^[A-Za-z][A-Za-z0-9_]{0,39}$')][string]$Personagem='Kouryshuu',
    [string]$Blender='D:/Games_Steam/steamapps/common/Blender/blender.exe',
    [switch]$Unreal,
    [string]$Engine=(& "$PSScriptRoot/Localizar.ps1"),
    [string]$Referencia
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$profile="$PSScriptRoot/chefes/$Personagem.json"
if(!(Test-Path -LiteralPath $profile -PathType Leaf)){throw "Perfil ausente para $Personagem"}
if($Personagem -cne [IO.Path]::GetFileNameWithoutExtension((Get-Item -LiteralPath $profile).Name)){throw 'Use a grafia exata do perfil.'}
if(!(Test-Path -LiteralPath $Blender -PathType Leaf)){throw 'Informe -Blender com o executável local.'}
$folder="$root/build/qa-p2/chefes/$Personagem/"+[guid]::NewGuid().ToString('N')
[void][IO.Directory]::CreateDirectory($folder)
$referencePath=if($Referencia){(Resolve-Path -LiteralPath $Referencia).Path}else{'-'}
if($Unreal){
    $project="$root/experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject"
    $file="$PSScriptRoot/inspecionar-chefe-ue.py".Replace('\','/')
    $cmd='"{0}" -run=pythonscript -script="{1}" -ChefeOut="{2}" -abslog="{2}/unreal.log" -unattended -nop4 -nosplash -nullrhi -NoLiveCoding' -f $project,$file,$folder
    $proc=Start-Process "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $cmd -PassThru -WindowStyle Hidden
    if(!$proc.WaitForExit(240000) -or $proc.ExitCode -or !(Test-Path -LiteralPath "$folder/unreal.json")){
        throw "Falha na leitura da Unreal. Consulte $folder/unreal.log"
    }
}
$argsBlender=@('--background','--factory-startup','--disable-autoexec','--offline-mode',
    '--python-exit-code','1','--python',"$PSScriptRoot/validar-chefe.py",'--',$profile,$folder,$referencePath)
& $Blender @argsBlender > "$folder/blender.log" 2>&1
if($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath "$folder/relatorio.json")){
    Get-Content "$folder/blender.log" -Tail 10
    throw "Falha no diagnóstico em $folder"
}
$r=Get-Content "$folder/relatorio.json" -Raw | ConvertFrom-Json
Get-Content "$folder/resumo.txt" -Encoding utf8
Write-Output "Relatório | $folder/relatorio.json"
if($r.erros.Count){exit 1}
if($r.revisar.Count){exit 2}
exit 0
