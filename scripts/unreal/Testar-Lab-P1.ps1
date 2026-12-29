#requires -Version 7.3
param([string]$Engine=(& "$PSScriptRoot/Localizar.ps1"),[switch]$Visoes,[switch]$RetratoAlto,[switch]$Acessibilidade)
if($Acessibilidade -and !$Visoes){throw 'Use -Acessibilidade com -Visoes.'}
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
    $cmd='"{0}" -game -Hub -SkipStartupIntro -GameAuthoringSmoke -PriorityOneSmoke -UserDir="{1}" -abslog="{2}" -ResX={3} -ResY={4} -ForceRes -Windowed -RenderOffscreen -unattended -culture=en -nop4 -NoSound -nosplash' -f $proj,$folder,$log,$x,$y
    if($Visoes){$cmd+=' -ClassicLabViews -ClassicCamera=Diagonal -MeasureFormations -UseFixedTimeStep -FPS=60'}
    if($Acessibilidade){$cmd+=' -ReducedMotion -ArenaContrastQA -SafeTop=28 -SafeBottom=20 -SafeLeft=8 -SafeRight=8'}
    $p=Start-Process "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $cmd -PassThru -WindowStyle Hidden
    if(!$p.WaitForExit(900000)){throw "Tempo excedido no processo $($p.Id). Consulte $log"}
    if($Visoes){
        if(!(Select-String -LiteralPath $log -SimpleMatch 'LOBO_HUB_WIND trees=6 leafSources=6 phases=6' -Quiet)){throw "Conferir árvores em $log"}
        Write-Host "Vento $size | 6 árvores e 6 fases inicializadas. Gesto e intensidade exigem inspeção visual."
        $expectedItems=if($Acessibilidade){'CLASSIC_ITEMS opened=1 reduced=1 contrast=1'}else{'CLASSIC_ITEMS opened=1'}
        if(!(Select-String -LiteralPath $log -SimpleMatch $expectedItems -Quiet)){throw "Rever Itens e preferências em $log"}
        $measurements=@(Select-String -LiteralPath $log -Pattern 'LAB_PROJECTION shot=(\S+) count=(\d+) tilt=([\d.]+) overlap=([\d.]+) clipped=(\d+)')
        $seen=@{}
        foreach($line in $measurements){
            $g=$line.Matches[0].Groups
            $shot=$g[1].Value.Replace('.png','')
            $expected=switch($shot.Split('-')[0]){
                Duelo {2}
                Quatro {8}
                Cinco {10}
                Chefe {4}
                default {6}
            }
            $seen[$shot]=$true
            if([int]$g[2].Value -ne $expected -or [double]$g[3].Value -gt 4.0 -or
               [double]$g[4].Value -gt 0.15 -or [int]$g[5].Value -ne 0){
                throw "Rever projeção em $folder/$shot.png — $($line.Matches[0].Value)"
            }
        }
        foreach($shot in 'Lateral','Frente','Noroeste','Nordeste','Alvo','Avanco','Retorno','Duelo','Quatro','Cinco','Chefe','Duelo-NO','Quatro-NO','Cinco-NO','Chefe-NO'){
            if(!$seen.ContainsKey($shot) -or !(Test-Path "$folder/$shot.png")){throw "Falta medição de $shot em $folder"}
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
