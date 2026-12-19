#requires -Version 7.3
param([string]$Engine='D:/Unreal Engine/UE_5.8',[switch]$Visoes,[switch]$RetratoAlto)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$proj="$root/experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject"
$sizes=@('450x800','1024x576')
if($RetratoAlto){$sizes+='360x772'}
foreach($size in $sizes){
    $x,$y=$size.Split('x')
    $folder="$root/build/qa-p1/teste-$size-"+(Get-Date -Format yyyyMMdd-HHmmss-fff)
    [void][IO.Directory]::CreateDirectory($folder)
    $log="$folder/ensaio.log"
    $cmd='"{0}" -game -Hub -SkipStartupIntro -GameAuthoringSmoke -PriorityOneSmoke -UserDir="{1}" -abslog="{2}" -ResX={3} -ResY={4} -ForceRes -Windowed -RenderOffscreen -unattended -nop4 -NoSound -nosplash' -f $proj,$folder,$log,$x,$y
    if($Visoes){$cmd+=' -ClassicLabViews -ClassicCamera=Diagonal'}
    $p=Start-Process "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $cmd -PassThru -WindowStyle Hidden
    if(!$p.WaitForExit(300000)){throw "Tempo excedido no processo $($p.Id). Consulte $log"}
    if($Visoes){
        foreach($name in 'Alvo','Avanco','Retorno','Duelo','Quatro','Cinco','Chefe','Duelo-NO','Quatro-NO','Cinco-NO','Chefe-NO'){
            if(!(Test-Path "$folder/$name.png")){throw "Falta $name em $folder"}
        }
        foreach($view in 'Noroeste','Frente','Nordeste','Lateral'){
            if($p.ExitCode -or !(Test-Path "$folder/$view.png") -or
               !(Select-String -LiteralPath $log -Pattern "LAB_VIEW angle=$view placed=6" -Quiet)){throw "Rever $log"}
            Write-Host "$folder/$view.png"
        }
        continue
    }
    Select-String -LiteralPath $log -Pattern 'P1_LAB_OK|P1_GALLERY_OK|GAME_AUTHORING_SMOKE' | ForEach-Object Line
    if($p.ExitCode -or !(Select-String -LiteralPath $log -Pattern 'GAME_AUTHORING_SMOKE passed=1' -Quiet) -or
       !(Select-String -LiteralPath $log -Pattern "P1_LAB_OK w=$x h=$y" -Quiet)){throw "Rever $log"}
}
exit 0
