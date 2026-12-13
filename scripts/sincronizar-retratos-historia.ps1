[CmdletBinding()]
param([switch]$SomenteManifesto)

$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$catalogRelative='data/presentation/retratos-historia.json'
$catalog=Get-Content -LiteralPath (Join-Path $root $catalogRelative) -Raw -Encoding utf8 | ConvertFrom-Json
if($catalog.schemaVersion -ne 1){throw 'Versão de catálogo de retratos incompatível.'}
$folders=@(
    'entregas/07-cenarios3d-personagens-animacoes/recebidos/retratos-historia',
    'entregas/07-cenarios3d-personagens-animacoes/recebidos/Livro 1/A bola Perdida'
)
$manifest=@{Original=$catalogRelative;StagedRelative="Content/Presentation/$catalogRelative"}
$entries=@($manifest)
$images=@{}
foreach($character in $catalog.characters){
    $portraits=@($character)
    if($character.fallback){$portraits+=$character.fallback}
    if($character.expressions){
        $portraits+=@($character.expressions.PSObject.Properties | ForEach-Object Value)
    }
    foreach($portrait in $portraits){
        $name=$portrait.image
        $source=$portrait.source
        if(!$source){$source=$name}
        foreach($file in @($name,$source)){
            if($file -isnot [string] -or $file.Length -gt 96 -or
                $file -notmatch '^[A-Za-z0-9._-]+\.png$' -or $file.Contains('..')){
                throw "Nome de PNG inválido em $($character.id)."
            }
        }
        if($images.ContainsKey($name)){
            if($images[$name] -ne $source){throw "O retrato $name tem duas origens diferentes."}
            continue
        }
        $images[$name]=$source
        $candidate=$folders | ForEach-Object {"$_/$source"} |
            Where-Object {Test-Path -LiteralPath (Join-Path $root $_) -PathType Leaf} |
            Select-Object -First 1
        if(!$candidate){
            Write-Warning "Retrato ausente para $($character.id): $source"
            continue
        }
        $entries+=@{Original=$candidate;StagedRelative="Content/Presentation/assets/runtime/story/bola-perdida/$name"}
    }
}
if($SomenteManifesto){
    $entries
    return
}

# Sync the existing local preview entry points using the same manifest as packaging.
$engine=Join-Path $root 'experiments/unreal/RpgEngineProbe'
foreach($scene in @('bola-perdida-opening.json','bola-perdida-football.json')){
    $relative="data/presentation/$scene"
    $entries+=@{Original=$relative;StagedRelative="Content/Presentation/$relative"}
}
foreach($entry in $entries){
    $target=Join-Path $engine $entry.StagedRelative
    New-Item -Path (Split-Path $target -Parent) -ItemType Directory -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $root $entry.Original) -Destination $target -Force
}
Write-Output "$($entries.Count) arquivos de retratos e roteiro sincronizados."
