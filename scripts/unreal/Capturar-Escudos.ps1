[CmdletBinding()]
param(
    [ValidateSet('ShieldBefore','ShieldApplied','ShieldConsumed','ShieldReapplied','ShieldExhausted','ShieldExpired','ShieldDeath','ShieldLayers','ShieldSilver','ShieldRenewed','ShieldSilverExpired')]
    [string]$Caso='ShieldLayers',
    [ValidateSet('Ambos','Retrato','Paisagem')][string]$Formato='Ambos',
    [string]$Engine='D:\Unreal Engine\UE_5.8'
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$project=(Resolve-Path (Join-Path $root 'experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject')).Path
$editor=(Resolve-Path (Join-Path $Engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe')).Path
$batch=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
foreach($view in 'Retrato','Paisagem'){
    if($Formato -ne 'Ambos' -and $Formato -ne $view){continue}
    $size=if($view -eq 'Retrato'){'-ResX=450 -ResY=800'}else{'-ResX=1024 -ResY=576'}
    $expected=if($view -eq 'Retrato'){'450x800'}else{'1024x576'}
    $dir=Join-Path (Split-Path $project) "Saved/ShieldQA/$batch/$view"
    New-Item -ItemType Directory -Path $dir -Force | Out-Null
    $line='"{0}" -game -Arena -Inspection={1} -UserDir="{2}" -InspectionCaptureDir="{2}" -abslog="{2}/qa.log" {3} -RenderOffscreen -windowed -ForceRes -SkipStartupIntro -nosplash -nosound -unattended -nop4 -NoLiveCoding -NoScreenMessages -benchmark -fps=40 -benchmarkseconds=5 -NoVSync' -f $project,$Caso,$dir,$size
    $proc=Start-Process -FilePath $editor -ArgumentList $line -WindowStyle Hidden -PassThru
    $proc.WaitForExit()
    if($proc.ExitCode -ne 0){throw "Editor saiu com erro $($proc.ExitCode). Veja $dir/qa.log"}
    foreach($file in "$Caso.png","$Caso-details.png"){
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
    "$view | $Caso | 2 capturas para revisão visual em $dir"
}
