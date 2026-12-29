#requires -Version 7.3
[CmdletBinding()]
param(
    [string]$Engine=(& "$PSScriptRoot/Localizar.ps1"),
    [string]$Blender='D:/Games_Steam/steamapps/common/Blender/blender.exe',
    [switch]$Capturas,
    [string]$Referencia
)
$ErrorActionPreference='Stop'
if($Referencia -and !$Capturas){throw 'Use -Capturas com -Referencia.'}
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$proj="$root/experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject"
$work="$root/build/qa-p1"
[void][IO.Directory]::CreateDirectory($work)
$lock=[IO.File]::Open("$work/atlas.lock",'OpenOrCreate','ReadWrite','None')
function Invoke-LoboAtlasEditor($name,$flags){
    $file="$PSScriptRoot/$name.py".Replace('\','/')
    $log="$work/$name.log"
    $argsLine='"{0}" -run=pythonscript -EnablePlugins=EditorScriptingUtilities,SkeletalMeshModelingTools -script="{1}" -abslog="{2}" -unattended -culture=en -nop4 -nosplash {3}' -f $proj,$file,$log,$flags
    $p=Start-Process "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $argsLine -WindowStyle Hidden -PassThru
    if(!$p.WaitForExit(300000)){throw "Tempo excedido PID $($p.Id) em $log"}
    if($p.ExitCode -or !(Select-String -LiteralPath $log -Pattern 'QA concluido' -Quiet)){throw "Falha em $log"}
}
try{
    & "$PSScriptRoot/Conferir-Atlas.ps1" -Engine $Engine
    Invoke-LoboAtlasEditor 'exportar-malhas-atlas' '-nullrhi'
    $start=Get-Date
    $p=Start-Process $Blender -ArgumentList ('-b --factory-startup --disable-autoexec --python-exit-code 1 --python "'+$PSScriptRoot+'/validar-malhas-atlas.py"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$work/validacao.log"
    if(!(Test-Path "$work/malha.json") -or (Get-Item "$work/malha.json").LastWriteTime -lt $start){throw 'Blender sem relatório atualizado'}
    $result=Get-Content "$work/malha.json" -Raw|ConvertFrom-Json -AsHashtable
    foreach($key in $result.Keys){
        $entry=$result[$key]
        Write-Host ("{0} | {1} poses | pico {2:N2} cm | {3} alertas" -f $key,$entry.frames,$entry.peak,$entry.warnings.Count)
    }
    $review=$p.ExitCode -ne 0
    if($Capturas){
        $start=Get-Date
        Invoke-LoboAtlasEditor 'capturar-atlas' '-AllowCommandletRendering -RenderOffscreen -NoSound -NoTextureStreaming'
        Add-Type -AssemblyName System.Drawing
        foreach($id in 'JackkySmart','GibV02','IgorMestico','LoboJovem'){
            foreach($mode in 'cor','luz'){
                $name="$id-$mode.png"
                $path="$work/capturas/$name"
                if((Get-Item $path).LastWriteTime -lt $start){throw "Captura antiga $name"}
                if(!$Referencia){continue}
                $approved=(Resolve-Path -LiteralPath (Join-Path $Referencia $name)).Path
                if($approved -eq (Resolve-Path $path).Path){throw 'Use uma referência independente'}
                $img=[Drawing.Bitmap]::new($path)
                $ref=[Drawing.Bitmap]::new($approved)
                try{
                    if($img.Size -ne $ref.Size -or $img.Width -ne 512){throw "Resolução divergente $name"}
                    $bad=0
                    for($x=0;$x -lt 512;$x+=4){
                        for($y=0;$y -lt 512;$y+=4){
                            $a=$img.GetPixel($x,$y)
                            $b=$ref.GetPixel($x,$y)
                            if(([Math]::Abs($a.R-$b.R)+[Math]::Abs($a.G-$b.G)+[Math]::Abs($a.B-$b.B)) -gt 60){$bad++}
                        }
                    }
                    Write-Host "$name | $bad de 16384 amostras divergentes"
                    if($bad -gt 164){$review=$true}
                }finally{$img.Dispose();$ref.Dispose()}
            }
        }
        if(!$Referencia){Write-Host 'Capturas sem referência aprovada. Revisão visual pendente.';$review=$true}
    }
    if($review){exit 2}
}finally{$lock.Dispose()}
exit 0
