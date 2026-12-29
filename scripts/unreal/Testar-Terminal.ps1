#requires -Version 7.3
param([string]$Engine=(& "$PSScriptRoot/Localizar.ps1"))
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$project="$root/experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject"
foreach($size in '450x800','1024x576'){
    $x,$y=$size.Split('x')
    $dir="$root/build/qa-p2/terminal/$size-"+[guid]::NewGuid().ToString('N')
    [void][IO.Directory]::CreateDirectory($dir)
    $log="$dir/ensaio.log"
    $cmd='"{0}" -game -Hub -SkipStartupIntro -GameAuthoringSmoke -TerminalFlowSmoke -UserDir="{1}" -abslog="{2}" -ResX={3} -ResY={4} -ForceRes -Windowed -RenderOffscreen -unattended -nop4 -NoSound -nosplash -NoLiveCoding' -f $project,$dir,$log,$x,$y
    $process=Start-Process "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $cmd -PassThru -WindowStyle Hidden
    if(!$process.WaitForExit(300000)){throw "Tempo excedido no processo $($process.Id). Consulte $log"}
    if($process.ExitCode -ne 0 -or !(Select-String -LiteralPath $log -SimpleMatch "TERMINAL_FLOW_OK w=$x h=$y" -Quiet)){
        throw "Falha no Terminal em $size. Consulte $log"
    }
    Write-Output "Terminal $size OK | $log"
}
