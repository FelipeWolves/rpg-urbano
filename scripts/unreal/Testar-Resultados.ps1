#requires -Version 7.3
param([string]$Engine=(& "$PSScriptRoot/Localizar.ps1"))
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path.Replace('\','/')
$project="$root/experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject"
foreach($mode in 'Score','Survival'){
    $dir="$root/build/qa-p2/pve06/$mode-"+[guid]::NewGuid().ToString('N').Substring(0,8)
    [void][IO.Directory]::CreateDirectory($dir)
    $cmd='"{0}" -game -Arena -KouryshuuQA -PveResultQA -SkipStartupIntro -UserDir="{1}" -abslog="{1}/arena.log" -ForceRes -Windowed -RenderOffscreen -unattended -nop4 -NoSound -nosplash -NoLiveCoding -UseFixedTimeStep -FPS=30 -seconds=30' -f $project,$dir
    $cmd+=if($mode -eq 'Score'){' -ResX=960 -ResY=540'}else{' -SurvivalQA -ResX=450 -ResY=800'}
    Write-Output $dir
    $proc=Start-Process "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $cmd -PassThru -WindowStyle Hidden
    if(!$proc.WaitForExit(180000)){throw "Tempo excedido no processo $($proc.Id)"}
    $log=Get-Content "$dir/arena.log" -Raw
    if($proc.ExitCode -or !(Test-Path "$dir/Saved/resultado.png") -or [regex]::Matches($log,'PVE_RESULT visible=1 receipts=1').Count -ne 2 -or $log -notmatch 'PVE_RETURN terminal=1'){
        throw "Rever $dir/arena.log"
    }
    "OK | $mode | duas consultas, um recibo e retorno à página 2 do Terminal"
}
