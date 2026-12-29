# Opens the already built stable project; never builds, installs or downloads.
param([switch]$Editor,[switch]$Mobile,[switch]$ValidateOnly,[switch]$BattleArena,[switch]$EditableHub)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$project=Join-Path $root 'experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject'
$module=Join-Path (Split-Path $project -Parent) 'Binaries/Win64/UnrealEditor-RpgEngineProbe.dll'
$executable=Join-Path (& "$PSScriptRoot/unreal/Localizar.ps1") 'Engine/Binaries/Win64/UnrealEditor.exe'
foreach($file in @($project,$module,$executable)){if(!(Test-Path -LiteralPath $file -PathType Leaf)){throw "Missing local prerequisite: $file"}}
$arguments=@($project,'-culture=en','-NoSplash')
if($BattleArena -and $EditableHub){throw 'Selecione um mapa por vez.'}
$mapName=if($BattleArena){'BattleArena'}elseif($EditableHub){'EditableHub'}
if($mapName){
    $map=Join-Path (Split-Path $project -Parent) "Content/$mapName.umap"
    if(!(Test-Path -LiteralPath $map -PathType Leaf)){throw "Missing local map: $map"}
    $arguments+="/Game/$mapName"
}
if(!$Editor){
    $arguments+=@('-game','-windowed')
    if($Mobile){$arguments+=@('-Presentation=Mobile','-ResX=450','-ResY=800')}
    else{$arguments+=@('-ResX=1280','-ResY=720')}
}
if($ValidateOnly){Write-Output ('STABLE_PREVIEW_READY project='+$project+' mobile='+$Mobile);return}
& $executable @arguments
