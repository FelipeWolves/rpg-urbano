[CmdletBinding()]
param(
    [ValidateSet('ShieldBefore','ShieldApplied','ShieldConsumed','ShieldReapplied','ShieldExhausted','ShieldExpired','ShieldDeath','ShieldLayers','ShieldSilver','ShieldRenewed','ShieldSilverExpired','Habilidades','Formacoes')]
    [string]$Caso='ShieldLayers',
    [ValidateSet('Ambos','Retrato','Paisagem')][string]$Formato='Ambos',
    [string]$Engine=(& "$PSScriptRoot/Localizar.ps1")
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$project=(Resolve-Path (Join-Path $root 'experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject')).Path
$editor=(Resolve-Path (Join-Path $Engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe')).Path
$abilities=$Caso -eq 'Habilidades'
$formations=$Caso -eq 'Formacoes'
$qa=if($formations){'FormationQA'}elseif($abilities){'AbilityQA'}else{'ShieldQA'}
$counts=[ordered]@{Formation1v1=2;Formation2v1=3;Formation3v3=6;Formation5v5=10;Formation1v5=6;Formation5v1=6}
$files=if($formations){$counts.Keys | ForEach-Object {"$_.png"}}elseif($abilities){'passiva.png','consulta.png','invalido.png','condicao.png','alvo.png','recarga.png','silencio.png'}else{"$Caso.png","$Caso-details.png"}
$batch=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$views=if($Formato -eq 'Ambos'){@('Retrato','Paisagem')}else{@($Formato)}
if($formations -and $Formato -ne 'Paisagem'){$views=@($views)+'RetratoAlto'}
foreach($view in $views){
    $size=if($view -eq 'Retrato'){'-ResX=450 -ResY=800'}else{'-ResX=1024 -ResY=576'}
    $expected=if($view -eq 'Retrato'){'450x800'}else{'1024x576'}
    if($view -eq 'RetratoAlto'){$size='-ResX=360 -ResY=772';$expected='360x772'}
    $dir=Join-Path (Split-Path $project) "Saved/$qa/$batch/$view"
    New-Item -ItemType Directory -Path $dir -Force | Out-Null
    $mode=if($formations){
        '-Inspection=Formation1v1 -FormationCaptureDir="{0}" -MeasureFormations -ReducedMotion -ArenaContrastQA -SafeTop=28 -SafeBottom=20 -SafeLeft=8 -SafeRight=8' -f $dir
    }elseif($abilities){'-AbilityCaptureDir="{0}"' -f $dir}else{'-Inspection={0} -InspectionCaptureDir="{1}"' -f $Caso,$dir}
    $line='"{0}" -game -Arena {1} -UserDir="{2}" -abslog="{2}/qa.log" {3} -RenderOffscreen -windowed -ForceRes -SkipStartupIntro -nosplash -nosound -unattended -nop4 -NoLiveCoding -NoScreenMessages -benchmark -fps=40 -benchmarkseconds=7 -NoVSync' -f $project,$mode,$dir,$size
    $proc=Start-Process -FilePath $editor -ArgumentList $line -WindowStyle Hidden -PassThru
    if(!$proc.WaitForExit(300000)){throw "Tempo excedido. Consulte $dir/qa.log"}
    if($proc.ExitCode -ne 0){throw "Editor saiu com erro $($proc.ExitCode). Veja $dir/qa.log"}
    if($formations){
        foreach($id in $counts.Keys){
            $line=Select-String -LiteralPath "$dir/qa.log" -SimpleMatch "FORMATION_QA $id "
            if(@($line).Count -ne 1 -or $line.Line -notmatch "count=$($counts[$id]) clipped=0 missed=0 reduced=1 contrast=1 "){
                throw "Rever formação $id em $dir/qa.log. $line"
            }
        }
    }
    if($abilities -and (!(Select-String -LiteralPath "$dir/qa.log" -SimpleMatch 'ABILITY_QA_COMPLETE' -Quiet) -or
        (Select-String -LiteralPath "$dir/qa.log" -SimpleMatch 'ABILITY_QA_FAILED' -Quiet))){
        throw "Ensaio de habilidades incompleto. Veja $dir/qa.log"
    }
    foreach($file in $files){
        $capture=Join-Path $dir $file
        if(!(Test-Path -LiteralPath $capture -PathType Leaf) -or (Get-Item -LiteralPath $capture).Length -eq 0){
            throw "Faltou $file. Confira o módulo do editor e $dir/qa.log"
        }
        $stream=[IO.File]::OpenRead($capture)
        try{
            $header=[byte[]]::new(24)
            $stream.ReadExactly($header,0,24)
            $w=[Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($header,16))
            $h=[Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($header,20))
            if("${w}x$h" -ne $expected){throw "Resolução inesperada em $file. Esperado $expected"}
        }finally{$stream.Dispose()}
    }
    "$view | $Caso | $($files.Count) capturas para revisão visual em $dir"
}
