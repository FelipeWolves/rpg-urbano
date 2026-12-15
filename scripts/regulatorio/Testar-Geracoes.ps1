#requires -Version 7.3
$ErrorActionPreference='Stop'
$dir=Join-Path ([IO.Path]::GetTempPath()) ('lobo-gen-'+[guid]::NewGuid().ToString('N'))
$area='entregas/11-distribuicao-servicos-e-direitos'
$source="$dir/assets/tripo-out/teste"
$script="$dir/scripts/regulatorio/Conferir-Geracoes.ps1"
function Check-Generation([int]$code,[string]$expected,[switch]$WriteReport){
    $flags=@(if($WriteReport){'-Gravar'})
    $result=& "$PSHOME/pwsh" -NoProfile -File $script @flags 2>&1
    if($LASTEXITCODE -ne $code -or ($result -join ' ') -notmatch $expected){throw "Falha no cenário $expected | $result"}
}
try{
    foreach($sub in 'assets/tripo-out/teste','data','experiments/unreal/RpgEngineProbe/Content','scripts/regulatorio',$area){
        [void][IO.Directory]::CreateDirectory("$dir/$sub")
    }
    git init -q $dir
    if($LASTEXITCODE){throw 'Git indisponível'}
    @('/build/',"/$area/privado/")|Set-Content "$dir/.gitignore"
    Copy-Item "$PSScriptRoot/Conferir-Geracoes.ps1" $script
    $json='{"task_id":"00000000-0000-0000-0000-000000000001","type":"text_to_model","created_at":"2026-12-03T12:00:00Z","input":{"model_version":"v1","prompt":"teste"},"files":["model.glb"],"status":"success"}'
    Set-Content "$source/task.json" $json
    Set-Content "$source/model.glb" 'original'
    Check-Generation 2 'sem referência' -WriteReport
    Copy-Item "$dir/build/regulatorio/*/referencia-candidata.csv" "$dir/$area/geracoes-referencia.csv"
    $file=Get-Item "$dir/$area/privado/geracoes/*.json"
    $proof=Get-Content -Raw $file|ConvertFrom-Json
    foreach($field in 'PlanoNaData','TermosNaData','RefComprovante','RefPermissaoEntradas','Responsavel'){$proof.$field='teste'}
    $proof|ConvertTo-Json|Set-Content $file
    $hash=(Get-FileHash $file).Hash
    Check-Generation 0 '0 alertas técnicos' -WriteReport
    if((Get-FileHash $file).Hash -ne $hash){throw 'Ficha sobrescrita'}
    Set-Content "$source/model.glb" 'alterado'
    Check-Generation 2 'mudou SaidasSHA256'
    Rename-Item "$source/model.glb" 'outro.glb'
    Check-Generation 2 'saída ausente'
    Rename-Item "$source/task.json" 'fora.json'
    Check-Generation 2 'tarefa ausente'
    'OK | nova, preenchida, preservada, alterada, saída ausente e tarefa ausente'
}finally{
    $resolved=[IO.Path]::GetFullPath($dir)
    if((Split-Path $resolved -Leaf) -match '^lobo-gen-[a-f0-9]{32}$' -and
        (Split-Path $resolved -Parent) -eq [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath([IO.Path]::GetTempPath()))){
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}
