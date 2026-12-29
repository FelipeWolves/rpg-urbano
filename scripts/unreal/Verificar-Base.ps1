#requires -Version 7.3
param([string]$Engine=(& "$PSScriptRoot/Localizar.ps1"),[switch]$Editor)
$ErrorActionPreference='Stop'
$root=(Get-Item "$PSScriptRoot/../..").FullName
$p="$root/experiments/unreal/RpgEngineProbe"
& "$PSScriptRoot/Identidade.ps1" -Engine $Engine
$ver=(Get-Content "$p/RpgEngineProbe.uproject" -Raw | ConvertFrom-Json).EngineAssociation
foreach($path in 'Binaries/Win64/UnrealEditor.exe','Binaries/Android','Binaries/IOS','Binaries/ThirdParty/Python3/3.13/Win64/python.exe','Build/BatchFiles/Build.bat'){
    if(!(Test-Path "$Engine/Engine/$path")){throw "Componente não localizado em $path"}
}
foreach($file in Get-ChildItem "$p/Source/*.Target.cs"){
    if(!(Select-String -LiteralPath $file.FullName -SimpleMatch "Unreal$($ver.Replace('.','_'))" -Quiet)){throw "Confira $file"}
}
if($Editor){
    $id=(Get-Content "$Engine/Engine/Binaries/Win64/UnrealEditor.modules" -Raw | ConvertFrom-Json).BuildId
    $m=Get-Content "$p/Binaries/Win64/UnrealEditor.modules" -Raw | ConvertFrom-Json
    if(!$id -or $id -ne $m.BuildId -or !$m.Modules.RpgEngineProbe -or !(Test-Path "$p/Binaries/Win64/$($m.Modules.RpgEngineProbe)")){throw 'Recompile o módulo do Editor'}
}
Write-Host "Instalação e alvos C++ conferidos. Verificação de módulo = $Editor."
