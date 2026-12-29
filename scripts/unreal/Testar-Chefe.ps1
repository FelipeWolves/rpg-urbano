#requires -Version 7.3
param([string]$Engine=(& "$PSScriptRoot/Localizar.ps1"),[switch]$Retrato)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path.Replace('\','/')
$project="$root/experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject"
$dir="$root/build/qa-p2/rig/arena-"+[guid]::NewGuid().ToString('N').Substring(0,8)
[void][IO.Directory]::CreateDirectory($dir)
$x,$y=if($Retrato){450,800}else{960,540}
$cmd='"{0}" -game -Arena -KouryshuuQA -KouryshuuAudioQA -DragonCapture="{1}" -SkipStartupIntro -UserDir="{1}" -abslog="{1}/arena.log" -ResX={2} -ResY={3} -ForceRes -Windowed -RenderOffscreen -unattended -nop4 -NoSound -nosplash -NoLiveCoding -UseFixedTimeStep -FPS=30 -ExecCmds="t.MaxFPS 30" -seconds=22' -f $project,$dir,$x,$y
Write-Output $dir
$proc=Start-Process "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $cmd -PassThru -WindowStyle Hidden
if(!$proc.WaitForExit(150000)){throw "Tempo excedido. Processo $($proc.Id)"}
Select-String -Path "$dir/arena.log" -Pattern 'DRAGON_' | ForEach-Object {$_.Line}
if($proc.ExitCode){throw "Erro do Editor. Consulte $dir/arena.log"}
foreach($phase in 'base','preparo','impacto','retorno'){
    if(!(Test-Path "$dir/$phase.png")){throw "Faltou $phase em $dir"}
}
$log=Get-Content -LiteralPath "$dir/arena.log" -Raw
if($log -match 'M_Kouryshuu[^\r\n]*missing usage flag'){throw "Material incompatível com a animação"}
$poses=@{}
foreach($m in [regex]::Matches($log,'DRAGON_PHASE (\w+) claw=X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)')){
    $poses[$m.Groups[1].Value]=@(2..4 | ForEach-Object {[double]$m.Groups[$_].Value})
}
if($poses.Count -ne 4){throw 'Medições incompletas'}
function Get-DeslocamentoGarra([string]$Fase){
    $soma=0
    foreach($i in 0..2){$soma+=[Math]::Pow(($poses[$Fase][$i]-$poses['base'][$i]),2)}
    return [Math]::Sqrt($soma)
}
if((Get-DeslocamentoGarra 'impacto') -lt 40 -or (Get-DeslocamentoGarra 'retorno') -gt 6){
    throw 'Rever escala do esqueleto ou retorno ao repouso.'
}
