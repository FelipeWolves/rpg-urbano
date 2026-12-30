#requires -Version 7.3
param([Parameter(Mandatory)][ValidatePattern('^lab-\d{8}-\d{6}$')][string]$Lab,[switch]$Completa,
      [string]$Engine=(& "$PSScriptRoot/Localizar.ps1"))
$ErrorActionPreference='Stop'
$dir=(Resolve-Path "$PSScriptRoot/../../build/qa-p2/pve08/$Lab").Path.Replace('\','/')
$file="$PSScriptRoot/capturar-marcha.py".Replace('\','/')
if(!(Test-Path "$dir/retorno.json")){throw 'Conclua o Laboratorio antes das capturas'}
$lock=[IO.File]::Open("$dir/marcha.lock",'OpenOrCreate','ReadWrite','None')
try{
$start=Get-Date
$arg='"{0}/JackkyLab.uproject" -run=pythonscript -EnablePlugins=EditorScriptingUtilities,SkeletalMeshModelingTools -script="{1}" -abslog="{0}/marcha.log" -unattended -nop4 -nosplash -AllowCommandletRendering -RenderOffscreen -NoSound -NoTextureStreaming' -f $dir,$file
if($Completa){$arg=$arg.Replace('/marcha.log','/marcha-completa.log')+' -LoboMarchaCompleta'}
$log=if($Completa){"$dir/marcha-completa.log"}else{"$dir/marcha.log"}
$p=Start-Process "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $arg -WindowStyle Hidden -Wait -PassThru
if($p.ExitCode -or !(Select-String -Path $log -Pattern 'LogPython: MARCHA_OK' -Quiet)){
    throw "Falha em $log"
}
if($Completa){
    & "$PSScriptRoot/Previa-Marcha.ps1" -Lab $Lab -Completa -Desde $start
    return
}
Add-Type -AssemblyName System.Drawing
$out=Join-Path $dir 'marcha'
$labels='Idle','Start','Run','Stop','WalkStart','Walk','WalkStop'
foreach($view in 0..2){
    $board=[Drawing.Bitmap]::new(2160,1680)
    $g=[Drawing.Graphics]::FromImage($board)
    try{
        $g.Clear([Drawing.Color]::Black)
        $g.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        foreach($label in $labels){
            $masks=@()
            $y=240*$labels.IndexOf($label)
            foreach($i in 0..8){
                if($label -eq 'Idle' -and $i){break}
                $path="$out/$label-$i-$view.png"
                if((Get-Item -LiteralPath $path).LastWriteTime -lt $start){throw "Captura antiga em $path"}
                $img=[Drawing.Bitmap]::new($path)
                try{
                    $mask=[Collections.Generic.HashSet[int]]::new()
                    for($y0=0;$y0 -lt 640;$y0+=10){for($x0=0;$x0 -lt 640;$x0+=10){
                        if($img.GetPixel($x0,$y0).GetBrightness() -gt .035){[void]$mask.Add($y0*640+$x0)}
                    }}
                    if($mask.Count -lt 80){throw "Imagem vazia em $path"}
                    $masks+=,$mask
                    $g.DrawImage($img,240*$i,$y,240,240)}finally{$img.Dispose()}
            }
            if($label -ne 'Idle'){
                $peak=0
                foreach($mask in $masks[1..8]){
                    $mask.SymmetricExceptWith($masks[0])
                    $peak=[Math]::Max($peak,$mask.Count)
                }
                if($peak -lt 30){throw "Quadros repetidos em $label, vista $view"}
            }
            $g.DrawString($label,[Drawing.SystemFonts]::CaptionFont,[Drawing.Brushes]::White,2,$y+2)
        }
        $board.Save("$out/vista-$view.png",[Drawing.Imaging.ImageFormat]::Png)
    }finally{$g.Dispose();$board.Dispose()}
}
"Pranchas em $out"
}finally{$lock.Dispose()}
