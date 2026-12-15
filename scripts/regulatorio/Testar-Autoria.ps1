#requires -Version 7.3
$ErrorActionPreference='Stop'
$dir=Join-Path ([IO.Path]::GetTempPath()) ("lobo-06-"+[guid]::NewGuid().ToString('N'))
$base="$dir/entregas/11-distribuicao-servicos-e-direitos"
$art="$dir/entregas/07-cenarios3d-personagens-animacoes"
$script="$dir/scripts/regulatorio/Conferir-Autoria.ps1"
function Check-Run($expected,$text){
    $out=pwsh -NoProfile -File $script -Gravar
    if($LASTEXITCODE -ne $expected -or $out[-1] -notlike "*$text*"){throw "Resultado inesperado $LASTEXITCODE $out"}
}
try{
    foreach($p in $base,$art,(Split-Path $script)){[void][IO.Directory]::CreateDirectory($p)}
    Copy-Item "$PSScriptRoot/Conferir-Autoria.ps1" $script
    git -C $dir init -q
    if($LASTEXITCODE){throw 'Git indisponível'}
    'privado/','build/'|Set-Content "$dir/.gitignore"
    'Chave,Ativo'|Set-Content "$base/geracoes-referencia.csv"
    'v1'|Set-Content "$art/modelo.blend"
    git -C $dir add entregas
    git -C $dir -c user.name=Teste -c user.email=teste@example.invalid -c commit.gpgsign=false commit -qm base
    if($LASTEXITCODE){throw 'Falha no histórico de teste'}
    Check-Run 2 '1 fichas novas'
    $file=(Get-Item "$base/privado/autoria/*.json").FullName
    $f=Get-Content $file -Raw|ConvertFrom-Json
    foreach($key in 'Origem','Automacao','DecisoesCriativas','AlteracoesManuais','Responsavel','Evidencia','Revisor'){$f.$key='exemplo'}
    $f.Decisao='Documentada'
    $f.DataIntervencao='2024-02-29'
    $f.DataRevisao='2024-02-28'
    $f|ConvertTo-Json|Set-Content $file
    Check-Run 2 '1 pendências'
    $f.DataRevisao='2024-03-01'
    $f|ConvertTo-Json|Set-Content $file
    $hash=(Get-FileHash $file).Hash
    Check-Run 0 '0 fichas novas'
    'v2'|Set-Content "$art/modelo.blend"
    Check-Run 2 '1 fichas novas | 1 pendências | 1 fichas sem versão atual'
    if((Get-FileHash $file).Hash -ne $hash){throw 'Ficha antiga alterada'}
    'OK | datas, documentação, preservação e nova versão'
}finally{
    $path=[IO.Path]::GetFullPath($dir)
    if((Split-Path $path -Leaf) -match '^lobo-06-[a-f0-9]{32}$' -and (Split-Path $path -Parent) -eq [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath([IO.Path]::GetTempPath()))){
        Remove-Item -LiteralPath $path -Recurse -Force
    }
}
