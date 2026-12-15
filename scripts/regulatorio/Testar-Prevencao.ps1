#requires -Version 7.3
$ErrorActionPreference='Stop'
$dir=Join-Path ([IO.Path]::GetTempPath()) ('lobo-04-'+[guid]::NewGuid().ToString('N'))
$area="$dir/entregas/11-distribuicao-servicos-e-direitos"
$draft="$area/privado/prompts/teste.txt"
$central="$dir/scripts/Central.ps1"
function Invoke-Check([int]$code,[string]$signal,[string[]]$params){
    $out=& "$PSHOME/pwsh" -NoProfile -File $central Prevencao @params 2>&1
    if($LASTEXITCODE -ne $code -or ($out -join ' ') -notmatch $signal){throw "Falha em $signal"}
    if(($out -join ' ') -match 'MARCADOR_PRIVADO'){throw 'Exposição no console'}
}
try{
    foreach($d in "$area/privado/prompts","$dir/scripts/regulatorio","$dir/assets/tripo-out/teste","$dir/src","$dir/data","$dir/experiments/unreal/RpgEngineProbe/Content"){
        [void][IO.Directory]::CreateDirectory($d)
    }
    git init -q $dir
    if($LASTEXITCODE){throw 'Falha Git'}
    '/build/'|Set-Content "$dir/.gitignore"
    Copy-Item "$PSScriptRoot/../Central.ps1" $central
    Copy-Item "$PSScriptRoot/Conferir-Prevencao.ps1" "$dir/scripts/regulatorio/"
    '{"nomes":["Exemplo Ficticio"],"expressoes":["estilo de"],"ferramentasCodigo":["Exemplo"]}'|Set-Content "$dir/scripts/regulatorio/regras-prevencao.json"
    $argsText=@('-Rascunho','teste.txt')
    'Praça urbana de pedra'|Set-Content $draft
    Invoke-Check 0 '0 pendências' $argsText
    'MARCADOR_PRIVADO EXEMPLO-fictício'|Set-Content $draft
    Invoke-Check 2 'nome cadastrado' ($argsText+'-Gravar')
    if(Select-String -Path "$dir/build/regulatorio/*/*" -Pattern 'MARCADOR_PRIVADO'){throw 'Exposição no relatório'}
    'Estilo de artista'|Set-Content $draft
    Invoke-Check 2 'referência de estilo' $argsText
    Invoke-Check 1 'Rascunho' @('-Rascunho','../teste.txt')
    'Praça'|Set-Content $draft
    $key='GEN-'+[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes('teste'))).Substring(0,16)
    @('Chave',$key)|Set-Content "$area/geracoes-referencia.csv"
    '{"task_id":"teste","input":{"prompt":"Praça"}}'|Set-Content "$dir/assets/tripo-out/teste/task.json"
    'int PanoramaDragPlan;'|Set-Content "$dir/src/teste.cpp"
    Invoke-Check 2 'confirmar filtro' @()
    '{"ferramenta":"Exemplo","estado":"bloqueio-ativo","data":"2020-01-01","referencia":"TESTE"}'|Set-Content "$area/privado/filtros-codigo.json"
    Invoke-Check 0 '0 pendências' @()
    '// SPDX-License-Identifier: MIT'|Set-Content "$dir/src/teste.cpp"
    Invoke-Check 2 '1 ocorrências no código' @()
    'OK | texto, nome, estilo, privacidade, caminho, filtro, origem e falso positivo'
}finally{
    $path=[IO.Path]::GetFullPath($dir)
    if((Split-Path $path -Leaf) -match '^lobo-04-[a-f0-9]{32}$' -and (Split-Path $path -Parent) -eq [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath([IO.Path]::GetTempPath()))){
        Remove-Item -LiteralPath $path -Recurse -Force
    }
}
