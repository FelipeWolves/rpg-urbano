#requires -Version 7.3
param([switch]$Terminal,[switch]$Terreo)
if($Terreo -and $Terminal){throw 'Escolha uma importação por vez.'}
$prefix=if($Terminal){'TER'}else{'BIB'}
if($Terreo){$prefix='MOD'}
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path.Replace('\','/')
$editor=Join-Path (& "$PSScriptRoot/Localizar.ps1") 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$project="$root/experiments/unreal/RpgEngineProbe"
$dir=New-Item -ItemType Directory -Force "$root/build/qa-p2/edificios"
$log=Join-Path $dir.FullName "$prefix-$(Get-Date -Format yyyyMMdd-HHmmss).log"
$arg='"{0}/RpgEngineProbe.uproject" -run=pythonscript -EnablePlugins=EditorScriptingUtilities -script="{1}/scripts/unreal/bib-hd.py" -abslog="{2}" -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0 -unattended -AllowCommandletRendering -RenderOffscreen -nop4 -nosplash -NoLiveCoding -culture=en' -f $project,$root,$log
if($Terminal){$arg+=' -LoboTerminalHD'}
if($Terreo){$arg=$arg.Replace('bib-hd.py','importar-terreo.py')}
$p=Start-Process $editor -ArgumentList $arg -WindowStyle Hidden -PassThru -Wait
if($p.ExitCode -or !(Select-String -LiteralPath $log -Pattern "${prefix}_HD_READY" -Quiet)){throw "Rever importação em $log"}
"$prefix HD pronta para teste interno no Editor. Registro em $log"
