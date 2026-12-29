param([string]$Preferida)
$ErrorActionPreference='Stop'
$root=(Get-Item "$PSScriptRoot/../..").FullName
$v=(Get-Content "$root/experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject" -Raw | ConvertFrom-Json).EngineAssociation
if($v -notmatch '^\d+\.\d+$'){throw 'Associação da Unreal inválida.'}
if(!$Preferida -and (Test-Path "$root/scripts/builds/versao.json")){
    $Preferida=(Get-Content "$root/scripts/builds/versao.json" -Raw | ConvertFrom-Json).Unreal
}
$candidates=if($env:LOBO_UNREAL){$env:LOBO_UNREAL}
elseif($Preferida -and $Preferida -ne 'Auto'){$Preferida}
else{
    $db="$env:USERPROFILE/AppData/Local/com.epicgames.eglv2/installations.jsonl"
    if(Test-Path $db){
        foreach($line in Get-Content $db){
            try{$row=$line|ConvertFrom-Json}catch{continue}
            if($row.complete -and $row.namespace -eq 'ue' -and $row.dir -and $row.version -like "$v.*"){$row.dir}
        }
    }
    $base=(Get-Item "$root/../..").FullName
    "$base/UE_$v/UE_$v"
    "$base/UE_$v"
    "$env:ProgramFiles/Epic Games/UE_$v"
}
foreach($candidate in ($candidates|Select-Object -Unique)){
    if(!(Test-Path -LiteralPath "$candidate/Engine/Binaries/Win64/UnrealEditor.exe" -PathType Leaf)){continue}
    $build=Get-Content -LiteralPath "$candidate/Engine/Build/Build.version" -Raw | ConvertFrom-Json
    if("$($build.MajorVersion).$($build.MinorVersion)" -eq $v){return [IO.Path]::GetFullPath($candidate).Replace('\','/')}
}
throw "Unreal $v não encontrada. Confira LOBO_UNREAL ou Unreal em scripts/builds/versao.json."
