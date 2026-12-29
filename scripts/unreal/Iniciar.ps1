$ErrorActionPreference='Stop'
$editor=Join-Path (& "$PSScriptRoot/Localizar.ps1") 'Engine/Binaries/Win64/UnrealEditor.exe'
$project=(Resolve-Path "$PSScriptRoot/../../experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject").Path
if($args -contains '-Conferir'){Write-Host "$editor | $project | $args";exit 0}
$proc=[Diagnostics.ProcessStartInfo]::new($editor)
$proc.WorkingDirectory=Split-Path $project
$proc.ArgumentList.Add($project)
foreach($arg in $args){$proc.ArgumentList.Add($arg)}
[void][Diagnostics.Process]::Start($proc)
