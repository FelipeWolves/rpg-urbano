#requires -Version 7.3
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path.Replace('\','/')
$editor=Join-Path (& "$PSScriptRoot/Localizar.ps1") 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$project="$root/experiments/unreal/RpgEngineProbe"
$dir=New-Item -ItemType Directory -Force "$root/build/qa-p2/edificios"
$log=Join-Path $dir.FullName "bib-$(Get-Date -Format yyyyMMdd-HHmmss).log"
$arg='"{0}/RpgEngineProbe.uproject" -run=pythonscript -EnablePlugins=EditorScriptingUtilities -script="{1}/scripts/unreal/bib-hd.py" -abslog="{2}" -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0 -unattended -AllowCommandletRendering -RenderOffscreen -nop4 -nosplash -NoLiveCoding -culture=en' -f $project,$root,$log
$p=Start-Process $editor -ArgumentList $arg -WindowStyle Hidden -PassThru -Wait
if($p.ExitCode -or !(Select-String -LiteralPath $log -Pattern 'BIB_HD_READY' -Quiet)){throw "Rever importação em $log"}
"Biblioteca HD pronta para teste interno no Editor. Registro em $log"
