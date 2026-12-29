param([switch]$Gravar,[string]$Engine=(& "$PSScriptRoot/Localizar.ps1"))
$ErrorActionPreference='Stop'
$root=(Get-Item "$PSScriptRoot/../..").FullName
$p="$root/experiments/unreal/RpgEngineProbe"
$v=Get-Content "$Engine/Engine/Build/Build.version" -Raw | ConvertFrom-Json
$project=Get-Content "$p/RpgEngineProbe.uproject" -Raw | ConvertFrom-Json
if($project.EngineAssociation -ne "$($v.MajorVersion).$($v.MinorVersion)"){throw 'Versão da Unreal divergente'}
Add-Type -AssemblyName System.Drawing
$source='entregas/05-hub-identidade-e-arte2d/recebidos/Icone - Jogo.png'
$logo='assets/runtime/hub/logo-lobo.png'
$img=[Drawing.Image]::FromFile("$root/$source")
function Png([int]$n,[switch]$Opaque){
    $fmt=if($Opaque){'Format24bppRgb'}else{'Format32bppArgb'}
    $bmp=[Drawing.Bitmap]::new($n,$n,[Drawing.Imaging.PixelFormat]$fmt)
    $g=[Drawing.Graphics]::FromImage($bmp)
    $s=[IO.MemoryStream]::new()
    try{
        $g.Clear($(if($Opaque){[Drawing.Color]::MidnightBlue}else{[Drawing.Color]::Transparent}))
        $g.InterpolationMode='HighQualityBicubic'
        $g.DrawImage($img,0,0,$n,$n)
        $bmp.Save($s,[Drawing.Imaging.ImageFormat]::Png)
        return ,$s.ToArray()
    }finally{$g.Dispose();$bmp.Dispose();$s.Dispose()}
}
function CheckFile($path,[byte[]]$bytes){
    $hash=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes))
    if((Test-Path -LiteralPath $path) -and (Get-FileHash -LiteralPath $path).Hash -eq $hash){return}
    if(!$Gravar){throw "Identidade divergente em $path"}
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path))
    [IO.File]::WriteAllBytes($path,$bytes)
}
try{
    if($img.Width -ne $img.Height -or $img.Width -lt 1024){throw 'Use PNG quadrado de pelo menos 1024 px'}
    $sizes=@{drawable=48;'drawable-ldpi'=36;'drawable-mdpi'=48;'drawable-hdpi'=72;'drawable-xhdpi'=96;'drawable-xxhdpi'=144;'drawable-xxxhdpi'=192}
    foreach($k in $sizes.Keys){CheckFile "$p/Build/Android/res/$k/icon.png" (Png $sizes[$k])}
    $ios=@{Icon1024=1024;'Icon60@2x'=120;'Icon60@3x'=180;'Icon76@2x'=152;'Icon83.5@2x'=167}
    foreach($k in $ios.Keys){CheckFile "$p/Build/IOS/Resources/Graphics/$k.png" (Png $ios[$k] -Opaque)}
    CheckFile "$p/RpgEngineProbe.png" (Png 192)
    $ico=[IO.MemoryStream]::new()
    $writer=[IO.BinaryWriter]::new($ico)
    $dims=16,24,32,48,64,128,256
    $writer.Write([byte[]]@(0,0,1,0,$dims.Count,0))
    $offset=6+16*$dims.Count
    $frames=foreach($n in $dims){
        $bytes=Png $n
        $d=$n%256
        $writer.Write([byte[]]@($d,$d,0,0,1,0,32,0))
        $writer.Write([int]$bytes.Length)
        $writer.Write([int]$offset)
        $offset+=$bytes.Length
        ,$bytes
    }
    foreach($frame in $frames){$writer.Write([byte[]]$frame)}
    CheckFile "$p/Build/Windows/Application.ico" $ico.ToArray()
    $writer.Dispose()
    $data=Png 132
    foreach($base in $root,"$p/Content/Presentation"){
        CheckFile "$base/$logo" $data
        foreach($file in 'startup','hub-resources'){
            $path="$base/data/presentation/$file.json"
            if($file -eq 'hub-resources' -and $base -ne $root -and !(Test-Path $path)){continue}
            $json=Get-Content $path -Raw | ConvertFrom-Json
            if($file -eq 'startup'){
                $entry=$json.hub.visual.logo
                $expected=@{sourcePath=$source;format='PNG';origin='Icone - Jogo fornecido pelo autor do projeto'}
            }else{
                $entry=$json.Resources | Where-Object Path -eq $logo
                $expected=@{Source=$source;Bytes=$data.Length;SHA256=(Get-FileHash "$base/$logo").Hash;License='Fornecido pelo projeto. Distribuição sujeita à revisão REG-IA.'}
            }
            if(!$entry){throw "Logo ausente em $path"}
            $changed=$false
            foreach($key in $expected.Keys){
                if($entry.$key -cne $expected[$key]){
                    if(!$Gravar){throw "Confira $key em $path"}
                    $entry.$key=$expected[$key]
                    $changed=$true
                }
            }
            if($changed){$json | ConvertTo-Json -Depth 80 | Set-Content $path -Encoding utf8NoBOM}
        }
    }
}finally{$img.Dispose()}
Write-Host "Unreal $($project.EngineAssociation) e identidade conferidas."
