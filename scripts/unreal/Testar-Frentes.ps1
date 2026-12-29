#requires -Version 7.3
param([string]$Engine=(& "$PSScriptRoot/Localizar.ps1"))
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path.Replace('\','/')
$project="$root/experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject"
foreach($mode in 'Local','Global'){
    $dir="$root/build/qa-p2/pve07/$mode-"+[guid]::NewGuid().ToString('N').Substring(0,8)
    [void][IO.Directory]::CreateDirectory($dir)
    $cmd='"{0}" -game -Arena -FrontsQA -SkipStartupIntro -UserDir="{1}" -abslog="{1}/arena.log" -ForceRes -Windowed -RenderOffscreen -unattended -nop4 -NoSound -nosplash -NoLiveCoding -UseFixedTimeStep -FPS=30 -seconds=30' -f $project,$dir
    $cmd+=if($mode -eq 'Local'){' -ResX=960 -ResY=540'}else{' -GlobalPulseQA -ResX=450 -ResY=800'}
    Write-Output $dir
    $proc=Start-Process "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $cmd -PassThru -WindowStyle Hidden
    if(!$proc.WaitForExit(180000)){throw "Tempo excedido no processo $($proc.Id)"}
    $log=Get-Content "$dir/arena.log" -Raw
    if($proc.ExitCode -or $log -notmatch 'PAR_RETURN ok=1' -or !(Test-Path "$dir/Saved/final.png")){
        throw "Rever retorno e resultado em $dir"
    }
    $rows=[regex]::Matches($log,'PAR_CHECK boss=(\d+) pulses=(\d+) global=(\d+) next=(\S+) local=(\S+) total=(\d+) hp=(\d+) fronts=(\d+),(\d+),(\d+) won=(\d+)')
    if($rows.Count -lt 4){throw "Faltam pulsos ou resultado em $dir"}
    $cursor=1
    $last='-'
    $globals=0
    foreach($i in 0..($rows.Count-1)){
        $row=$rows[$i].Groups
        $end=$i -eq $rows.Count-1
        $boss=if($end){$i-1}else{$i}
        if(!$end -and $i){
            if($row[3].Value -eq '1'){
                $globals++
            }else{
                $last="frente-$cursor"
                $cursor=$cursor%3+1
            }
        }
        $sum=$boss+[int]$row[8].Value+[int]$row[9].Value+[int]$row[10].Value
        if([int]$row[1].Value -ne $boss -or [int]$row[2].Value -ne $globals -or
            $row[5].Value -ne $last -or $sum -ne [int]$row[6].Value -or
            (!$end -and $row[4].Value -ne "frente-$cursor") -or
            ($end -and ($row[11].Value -ne '1' -or $row[7].Value -ne '0'))){
            throw "Rever rotação, total ou vitória: $($row[0].Value)"
        }
        if($i -le 2 -and !(Test-Path "$dir/Saved/par-$i.png")){throw "Falta captura $i"}
        $row[0].Value
    }
    if(($mode -eq 'Global') -ne ($globals -gt 0) -or $last -eq '-'){throw "Escopos inesperados em $dir"}
    "OK | $mode | três frentes e retorno ao Terminal"
}
