#requires -Version 7.3
# Reaproveita a evidência local de SEQ e PAR sem executar binários.
$ErrorActionPreference='Stop'
$root=(Get-Item "$PSScriptRoot/..").FullName
$dir="$root/build/qa-p2/pve06"
$report=Get-Item -LiteralPath "$dir/resultado.json"
$data=Get-Content -Raw -LiteralPath $report.FullName | ConvertFrom-Json
if($data.Sucesso -ne $true){throw 'A última regressão P2-06 não passou.'}
$inputs=@(Get-ChildItem "$root/src","$root/include/rpg" -File -Recurse -Include *.cpp,*.hpp,*.h)
if(!$inputs.Count){throw 'Fontes ausentes.'}
$rows=foreach($suite in 'sequential','shared'){
    $id=if($suite -eq 'sequential'){'SEQ'}else{'SHARED'}
    $name=$suite+'_visual_tests'
    $source=Get-Item "$root/tests/$name.cpp"
    $exe=Get-Item "$dir/$name.exe"
    if($exe.LastWriteTimeUtc -gt $report.LastWriteTimeUtc -or
       ($inputs+$source | Where-Object LastWriteTimeUtc -gt $exe.LastWriteTimeUtc)){
        throw "Evidência de $id desatualizada. Renovar a regressão P2-06."
    }
    $pattern="REG_${id}_VISUAL_TESTS_RESULT passed=([1-9][0-9]*) total=([1-9][0-9]*)"
    $marker=@($data.Resultados -cmatch "^$pattern$")
    if($marker.Count -ne 1 -or $marker[0] -cnotmatch $pattern -or $Matches[1] -ne $Matches[2] -or
       !(Select-String -LiteralPath $source.FullName -SimpleMatch $marker[0] -Quiet)){
        throw "Rever grupos de $id."
    }
    "$id | $($marker[0])"
}
$rows
"Relatório de $($data.Data) | sem execução ou aceite de tela"
