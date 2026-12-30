#requires -Version 7.3
[CmdletBinding()]
param([switch]$Original)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$project=(Resolve-Path "$root/experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject").Path
$editor=Join-Path (& "$PSScriptRoot/Localizar.ps1") 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$dir=(New-Item -ItemType Directory "$root/build/qa-p2/pve08/atlas-$(Get-Date -Format yyyyMMdd-HHmmss-fff)").FullName
$mode=if($Original){'-SemMarchaJackky -AtlasGalleryVariant=1 -benchmarkseconds=5'}else{'-JackkyMotionQA -AtlasGalleryVariant=3 -benchmarkseconds=20'}
$line='"{0}" -game -Hub -AtlasGalleryQA -AtlasGalleryCharacter=4 {1} -UserDir="{2}" -abslog="{2}/qa.log" -ResX=450 -ResY=800 -RenderOffscreen -windowed -ForceRes -SkipStartupIntro -nosplash -nosound -unattended -nop4 -NoLiveCoding -NoScreenMessages -benchmark -fps=40 -NoVSync' -f $project,$mode,$dir
$dir
$proc=Start-Process $editor -ArgumentList $line -WindowStyle Hidden -PassThru
if(!$proc.WaitForExit(300000)){throw "Tempo excedido. Consulte $dir/qa.log"}
$log=Get-Content "$dir/qa.log" -Raw
if($proc.ExitCode -or $log -match 'Fatal error|Assertion failed|Log\w+: Error:'){throw "Rever $dir/qa.log"}
if($Original){
    if($log -notmatch 'ATLAS_GALLERY_READY Jackky mesh=SK_JackkySmart ' -or $log -match 'JACKKY_P208_READY'){throw 'Rever Smart'}
    'Smart original OK'
}else{
    $poses=[regex]::Matches($log,'JACKKY_P208_POSE AN_Jackky_(\w+)')|ForEach-Object {$_.Groups[1].Value}
    if($log -notmatch 'ATLAS_GALLERY_READY Jackky mesh=SK_Jackky_Ensaio ' -or $log -notmatch 'JACKKY_P208_COMPLETE' -or
        ($poses -join '/') -cne 'Idle/Start/Run/Stop/Idle/WalkStart/Walk/WalkStop/Idle'){throw "Rever sequência $poses"}
    "Atlas OK | $poses"
}
