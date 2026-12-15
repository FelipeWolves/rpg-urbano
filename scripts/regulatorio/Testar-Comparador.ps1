#requires -Version 7.3
# Isolated fixtures. No user inventory, engine or installation required.
$ErrorActionPreference='Stop'
$work=Join-Path ([IO.Path]::GetTempPath()) ('lobo-reg-'+[guid]::NewGuid().ToString('N'))
$id='REG-IA-02-20000101-000000-000'
$tools="$work/scripts/regulatorio"
$sample="$work/build/regulatorio/$id"
function Assert-Result([int]$expected){
    $output=& "$PSHOME/pwsh" -NoProfile -File "$work/scripts/Central.ps1" Comparar -Inventario $id -Gravar 2>&1
    if($LASTEXITCODE -ne $expected){throw "Esperado $expected, recebido $LASTEXITCODE. $output"}
    if($expected -ne 1){return (Get-Content -LiteralPath $output[-1] -Raw|ConvertFrom-Json)}
}
try{
    New-Item -ItemType Directory -Path $tools,$sample -Force|Out-Null
    Copy-Item "$PSScriptRoot/../Central.ps1" "$work/scripts/"
    Copy-Item "$PSScriptRoot/Comparar-Dependencias.ps1" $tools
    Copy-Item "$PSScriptRoot/referencia-r18" $tools -Recurse
    Copy-Item "$PSScriptRoot/referencia-r18/*" $sample
    $gradle=Import-Csv "$sample/gradle.csv"
    $gradle[0].Linha=999
    [array]::Reverse($gradle)
    $gradle|Export-Csv "$sample/gradle.csv"
    if((Assert-Result 0).Estado -ne 'SEM_DIFERENCAS'){throw 'Ruído de ordem ou de linha'}
    $lic=Import-Csv "$sample/licencas-candidatas.csv"
    $lic[0].SHA256='A'*64
    $lic|Export-Csv "$sample/licencas-candidatas.csv"
    $android=Import-Csv "$sample/android.csv"
    $component=$android|Where-Object Versao|Select-Object -First 1
    $component.Versao='teste'
    $component.LicencaPOM='teste'
    $android|Export-Csv "$sample/android.csv"
    $diff=Assert-Result 2
    foreach($table in 'android','licencas-candidatas'){
        $pair=@($diff.Alteracoes|Where-Object Tabela -eq $table)
        if($pair.Count -ne 2 -or 'entrada' -notin $pair.Evento -or 'saída' -notin $pair.Evento){throw "Falha em $table"}
    }
    Set-Content "$sample/ligacao.csv" ''
    Assert-Result 1
    'OK | ordem, linha, hash, versão, licença e tabela incompleta'
}finally{
    $resolved=[IO.Path]::GetFullPath($work)
    if((Split-Path $resolved -Leaf) -match '^lobo-reg-[a-f0-9]{32}$' -and
       (Split-Path $resolved -Parent) -eq [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath([IO.Path]::GetTempPath()))){
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}
