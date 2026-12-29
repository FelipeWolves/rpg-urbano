#requires -Version 7.3
param([string]$Engine=(& "$PSScriptRoot/Localizar.ps1"))
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path.Replace('\','/')
$project="$root/experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject"
foreach($mode in 'Fases','Fixo'){
    $dir="$root/build/qa-p2/pve07/$mode-"+[guid]::NewGuid().ToString('N').Substring(0,8)
    [void][IO.Directory]::CreateDirectory($dir)
    $cmd='"{0}" -game -Arena -SequenceQA -SkipStartupIntro -UserDir="{1}" -abslog="{1}/arena.log" -ForceRes -Windowed -RenderOffscreen -unattended -nop4 -NoSound -nosplash -NoLiveCoding -UseFixedTimeStep -FPS=30 -seconds=30' -f $project,$dir
    $cmd+=if($mode -eq 'Fases'){' -ResX=960 -ResY=540'}else{' -FixedKitQA -ResX=450 -ResY=800'}
    Write-Output $dir
    $proc=Start-Process "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $cmd -PassThru -WindowStyle Hidden
    if(!$proc.WaitForExit(180000)){throw "Tempo excedido no processo $($proc.Id)"}
    $log=Get-Content "$dir/arena.log" -Raw
    if($proc.ExitCode -or $log -notmatch 'SEQ_RETURN ok=1' -or !(Test-Path "$dir/Saved/final.png")){
        throw "Rever retorno e resultado em $dir"
    }
    $steps=[regex]::Matches($log,'SEQ_CHECK step=(\d+) local=(\d+) total=(\d+) hp=(\d+)')
    if($steps.Count -ne 4){throw "Esperadas três equipes e resultado em $dir"}
    foreach($step in 1..4){
        $row=$steps[$step-1].Groups
        $local=if($step -eq 4){1}else{0}
        $total=@(0,4,8,9)[$step-1]
        if([int]$row[1].Value -ne $step -or [int]$row[2].Value -ne $local -or
           [int]$row[3].Value -ne $total -or [int]$row[4].Value -ne @(12500,1500,500,0)[$step-1] -or !(Test-Path "$dir/Saved/seq-$step.png")){
            throw "Rever contadores: $($row[0].Value)"
        }
        $row[0].Value
    }
    "OK | $mode | três equipes e retorno ao Terminal"
}
