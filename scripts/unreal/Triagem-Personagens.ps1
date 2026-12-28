#requires -Version 7.3
param([string]$Blender='D:/Games_Steam/steamapps/common/Blender/blender.exe')
$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot '../../build/qa-p2/pve08'
if(!(Test-Path "$dir/rigs.json")){throw 'Execute Mapear-Rigs.ps1 e exporte as malhas antes da triagem.'}
$start=Get-Date
$threads=$env:OPENBLAS_NUM_THREADS
$lock=[IO.File]::Open("$dir/triagem.lock",'OpenOrCreate','ReadWrite','None')
try{
    $env:OPENBLAS_NUM_THREADS='1'
    $argsLine='-b --factory-startup --disable-autoexec --python-exit-code 1 --python "'+$PSScriptRoot+'/triagem-personagens.py"'
    $p=Start-Process $Blender -ArgumentList $argsLine -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$dir/triagem.log" -RedirectStandardError "$dir/triagem-err.log"
    $report="$dir/triagem/relatorio.json"
    if($p.ExitCode -or !(Test-Path $report) -or (Get-Item $report).LastWriteTime -lt $start -or !(Select-String -Path "$dir/triagem.log" -Pattern '^TRIAGEM_OK' -Quiet)){
        Get-Content "$dir/triagem-err.log" -Tail 6
        throw 'Triagem incompleta. Não reutilize o relatório anterior.'
    }
    $data=Get-Content $report -Raw | ConvertFrom-Json -AsHashtable
    $clips=@($data.Values | ForEach-Object {$_.Values} | ForEach-Object {$_})
    $review=@($clips | Where-Object status -eq 'REVER')
    Select-String -Path "$dir/triagem.log" -Pattern '^TRIAGEM ' | ForEach-Object {$_.Line}
    "Relatório: $dir/triagem/relatorio.md"
    if($review.Count){exit 2}
}finally{$env:OPENBLAS_NUM_THREADS=$threads;$lock.Dispose()}
