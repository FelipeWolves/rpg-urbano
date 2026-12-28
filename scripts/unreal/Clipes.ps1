#requires -Version 7.3
param([string]$Blender='D:/Games_Steam/steamapps/common/Blender/blender.exe')
$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot '../../build/qa-p2/pve08'
$lock=[IO.File]::Open("$dir/transfer.lock",'OpenOrCreate','ReadWrite','None')
$threads=$env:OPENBLAS_NUM_THREADS
try {
    $env:OPENBLAS_NUM_THREADS='1'
    $start=Get-Date
    $argsLine='-b --factory-startup --disable-autoexec --python-exit-code 1 --python "'+$PSScriptRoot+'/clipes.py"'
    $p=Start-Process $Blender -ArgumentList $argsLine -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$dir/clipes.log" -RedirectStandardError "$dir/clipes-err.log"
    if($p.ExitCode -or !(Select-String -Path "$dir/clipes.log" -Pattern '^CLIPES_OK' -Quiet)){
        Get-Content "$dir/clipes-err.log" -Tail 6
        throw 'Conversão incompleta. Descarte saídas anteriores.'
    }
    foreach($file in 'clipes.json','relatorio.json'){
        if((Get-Item "$dir/jackky-clipes/$file").LastWriteTime -lt $start){throw "Saída antiga em $file"}
    }
    Select-String -Path "$dir/clipes.log" -Pattern '^CLIPES_OK' | ForEach-Object {$_.Line}
} finally {
    $env:OPENBLAS_NUM_THREADS=$threads
    $lock.Dispose()
}
