#requires -Version 7.3
param([switch]$Abrir,[switch]$Foco)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$dir="$root/experiments/unreal/RpgEngineProbe"
$project="$dir/RpgEngineProbe.uproject"
$exe=if($Abrir){'UnrealEditor.exe'}else{'UnrealEditor-Cmd.exe'}
$editor=Join-Path (& "$PSScriptRoot/Localizar.ps1") "Engine/Binaries/Win64/$exe"
foreach($id in 'fachada','atrio','onibus'){
    $folder="$dir/Content/Hub/TerHD/Mod01/$id"
    foreach($item in "SM_$id","M_${id}HD","T_${id}_basecolor","T_${id}_normal","T_${id}_roughness","T_${id}_metallic"){
        if(!(Test-Path -LiteralPath "$folder/$item.uasset")){throw "Falta $item. Conferir importação do térreo."}
    }
}
$view=if($Foco){'-HubCaptureArea=Center -ResX=450 -ResY=800'}else{'-HubCapturePanorama -ResX=1024 -ResY=576'}
$line='"'+$project+'" -game -Hub -Hub3D -SkipStartupIntro -TerminalModular -Windowed -nop4 -nosplash -NoLiveCoding '+$view
if($Abrir){
    Start-Process -FilePath $editor -ArgumentList $line
    return
}
$out=(New-Item -ItemType Directory "$root/build/qa-p2/ter/rota-$(Get-Date -Format yyyyMMdd-HHmmss-fff)").FullName
$out
$line+=' -TerreoQA -HubCapturePeriod=2 -HubCaptureWeather=0 -HubCapture="'+$out+'/rota.png" -UserDir="'+$out+'" -abslog="'+$out+'/teste.log" -ForceRes -RenderOffscreen -unattended -culture=en -NoSound -NoScreenMessages -benchmark -fps=40 -benchmarkseconds=39 -NoVSync'
$p=Start-Process -FilePath $editor -ArgumentList $line -WindowStyle Hidden -PassThru
if(!$p.WaitForExit(900000)){throw "Tempo excedido. Ver $out"}
$log=Get-Content "$out/teste.log" -Raw
if($p.ExitCode -or $log -match 'Fatal error|Assertion failed|Ensure condition failed|Log\w+: Error:' -or
    $log -notmatch '(?s)LOBO_MOD assembled=3.*LOBO_MOD bus=1.*LOBO_MOD returned=1'){
    throw "Rever percurso em $out/teste.log"
}
foreach($name in 'porta','sala','saida','onibus'){
    if(!(Test-Path "$out/rota.$name.png")){throw "Sem captura de $name"}
}
Get-FileHash "$dir/Binaries/Win64/UnrealEditor-RpgEngineProbe.dll" | Select-Object -ExpandProperty Hash
"Praça, átrio, rodoviária e retorno OK"
