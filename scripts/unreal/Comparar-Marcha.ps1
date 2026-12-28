#requires -Version 7.3
param(
    [Parameter(Mandatory)][ValidatePattern('^lab-\d{8}-\d{6}$')][string]$Antes,
    [Parameter(Mandatory)][ValidatePattern('^lab-\d{8}-\d{6}$')][string]$Depois
)
$ErrorActionPreference='Stop'
if($Antes -eq $Depois){throw 'Escolha dois laboratórios distintos'}
$base=(Resolve-Path "$PSScriptRoot/../../build/qa-p2/pve08").Path
Add-Type -AssemblyName System.Drawing
$frames='Idle-0-0','Walk-3-0','Run-1-0','Stop-6-0'
$board=[Drawing.Bitmap]::new(1536,832)
$g=[Drawing.Graphics]::FromImage($board)
try{
    $g.Clear([Drawing.Color]::Black)
    foreach($row in 0..1){
        $lab=@($Antes,$Depois)[$row]
        $report=Get-Content "$base/$lab/retorno.json" -Raw | ConvertFrom-Json
        if($report.failed.Count){throw "Laboratório reprovado em $lab"}
        $y=416*$row
        $caption=@('Antes','Depois')[$row]
        $g.DrawString("$caption  |  $lab",[Drawing.SystemFonts]::CaptionFont,[Drawing.Brushes]::White,8,$y+5)
        foreach($key in $frames){
            $file=Get-Item -LiteralPath "$base/$lab/marcha/$key.png"
            if($file.LastWriteTime -lt (Get-Item "$base/$lab/retorno.json").LastWriteTime){throw "Captura antiga em $key"}
            $img=[Drawing.Bitmap]::new($file.FullName)
            try{
                if($img.Width -ne 640 -or $img.Height -ne 640){throw 'Rever o enquadramento'}
                $rect=[Drawing.Rectangle]::new(384*$frames.IndexOf($key),$y+30,384,384)
                # Região do cotovelo na câmera frontal fixa do ensaio, em 640 × 640.
                if($key -eq 'Idle-0-0'){
                    $count=0
                    foreach($x in 261..282){
                        foreach($yy in 256..276){
                            $pixel=$img.GetPixel($x,$yy)
                            if($pixel.R -gt 110 -and $pixel.G -gt 110 -and $pixel.B -gt 110){$count++}
                        }
                    }
                    if($row -eq 0){$original=$count}
                    "Manga $caption | $count pixels claros"
                    if($row -eq 1 -and $count -gt $original){Write-Warning 'Rever o reflexo da manga.'}
                }
                $g.DrawImage($img,$rect,128,70,384,384,[Drawing.GraphicsUnit]::Pixel)
            }finally{$img.Dispose()}
        }
    }
    $path="$base/$Depois/marcha/comparacao.png"
    $board.Save($path,[Drawing.Imaging.ImageFormat]::Png)
    $path
}finally{$g.Dispose();$board.Dispose()}
