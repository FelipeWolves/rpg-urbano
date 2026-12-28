#requires -Version 7.3
param([switch]$Postura,[switch]$Repouso,[string]$Blender='D:/Games_Steam/steamapps/common/Blender/blender.exe')
$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot '../../build/qa-p2/pve08'
if(!(Test-Path "$dir/rigs.json")){throw 'Exporte as poses da P1 e execute Mapear-Rigs.ps1 antes do ensaio.'}
$job='transferir-corrida'
$dest='gib-jovem'
if($Repouso){$job='repouso'; $dest='jackky-repouso'}
if($Postura){$job='postura'; $dest='jackky-passos'}
$lock=[IO.File]::Open("$dir/transfer.lock",'OpenOrCreate','ReadWrite','None')
$threads=$env:OPENBLAS_NUM_THREADS
try {
    $env:OPENBLAS_NUM_THREADS='1'
    $start=Get-Date
    $line='-b --factory-startup --disable-autoexec --python-exit-code 1 --python "'+$PSScriptRoot+'/'+$job+'.py"'
    $p=Start-Process $Blender -ArgumentList $line -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$dir/transfer.log" -RedirectStandardError "$dir/transfer-err.log"
    if($p.ExitCode -or !(Select-String -Path "$dir/transfer.log" -Pattern '^TRANSFERENCIA_OK' -Quiet)){
        Get-Content "$dir/transfer-err.log" -Tail 6
        throw 'Ensaio incompleto. Descarte saídas anteriores.'
    }
    foreach($file in 'poses.png','poses.json','relatorio.json'){
        if((Get-Item "$dir/$dest/$file").LastWriteTime -lt $start){throw "Saída antiga em $file"}
    }
    $r=Get-Content "$dir/$dest/relatorio.json" -Raw | ConvertFrom-Json -AsHashtable
    if($Postura){"Jackky | $($r.frames) poses | $($r.status)"}
    elseif($Repouso){"Jackky | $($r.transition) poses de parada | $($r.status)"}
    else {"Gib V2 -> Jovem Lobo | $($r.movement.samples) poses + $($r.between_samples) intermediárias para contatos | margem $([Math]::Round($r.atlas.margin_px,2)) px | $($r.status)"}
    if($r.status -eq 'REVER'){exit 2}
    if($Postura){
        & pwsh -NoProfile -File "$PSScriptRoot/Conferir-Postura.ps1" -Blender $Blender
        if($LASTEXITCODE){throw 'Falha ao conferir a prévia.'}
    }
} finally {
    $env:OPENBLAS_NUM_THREADS=$threads
    $lock.Dispose()
}
