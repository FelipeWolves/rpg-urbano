#requires -Version 7.3
param([ValidatePattern('^[0-9][a-z0-9._-]+$')][string]$Versao='0.5.56-alfa-candidata-panorama-horizontal-e-noites-do-hub',[switch]$Gravar)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$root=(Get-Item "$PSScriptRoot/../..").FullName
$b="$root/build/versoes/LOBO-$Versao"
$ue='experiments/unreal/RpgEngineProbe'
$prefix='Content/Presentation/assets/runtime/'
$art="$root/$ue/$prefix"
$meta=Get-Content -LiteralPath "$b/build.json" -Raw|ConvertFrom-Json
$snap=Get-Content -LiteralPath "$b/snapshot.json" -Raw|ConvertFrom-Json
if($meta.Version -cne $Versao -or $snap.Revision.Version -cne $Versao -or $meta.State -ne 'gerado'){throw 'Versão incompatível'}
$apk=@($meta.Artifacts|Where-Object Path -match '\.apk$')
if($apk.Count -ne 1 -or $apk[0].Path -notmatch '^[\w.-]+\.apk$'){throw 'APK ausente ou ambíguo'}
$path="$b/$($apk[0].Path)"
if((Get-FileHash -LiteralPath $path).Hash -ne $apk[0].SHA256){throw 'APK divergente'}
$hashes=@{}
foreach($f in $snap.Files){$hashes[$f.Path.Replace('\','/')]=$f.SHA256}
$catalog=(Get-Content "$root/data/presentation/hub-resources.json" -Raw|ConvertFrom-Json).Resources
$expected=@{}
foreach($entry in $catalog){$expected[$entry.Path]=$entry.SHA256}
$names=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
function Include-Visual([string]$name){
    if($name -cmatch '^(fonts/[^/]+|hub/(bg[-_]|logo-|panorama|terminal-)[^/]+|ui/[^/]+/logo-[^/]+|pub/[^/]+|battle/(generic-|bola-)[^/]+|story/biblioteca-[^/]+|story/bola-perdida/(campo-|ceu-|mapa-)[^/]+)$'){
        [void]$names.Add($name)
    }
}
foreach($name in $hashes.Keys){
    if($name.StartsWith("$ue/$prefix")){Include-Visual $name.Substring("$ue/$prefix".Length)}
}
foreach($name in $expected.Keys){Include-Visual $name.Substring('assets/runtime/'.Length)}
$win="$b/Windows/RpgEngineProbe/$prefix"
foreach($dir in $art,$win){
    Get-ChildItem -LiteralPath $dir -Recurse -File|ForEach-Object {Include-Visual ([IO.Path]::GetRelativePath($dir,$_.FullName).Replace('\','/'))}
}
$source=@{}
foreach($dir in 'assets/sources','assets/runtime','entregas/05-hub-identidade-e-arte2d','entregas/07-cenarios3d-personagens-animacoes','entregas/10-universo-conteudo-textos'){
    Get-ChildItem -LiteralPath "$root/$dir" -Recurse -File|Where-Object Extension -in '.png','.jpg','.jpeg','.webp','.ttf','.otf','.txt'|ForEach-Object {
        $hash=(Get-FileHash -LiteralPath $_.FullName).Hash
        $rel=[IO.Path]::GetRelativePath($root,$_.FullName).Replace('\','/')
        $source[$hash]=@($source[$hash])+$rel
    }
}
function Local-Hash($file){
    if(Test-Path -LiteralPath $file -PathType Leaf){return (Get-FileHash -LiteralPath $file).Hash}
    return ''
}
$previous='entregas/05-hub-identidade-e-arte2d/recebidos/logo-lobo-v01.png'
foreach($manifest in 'ui-assets-2026-11-22','ui-runtime'){
    $items=(Get-Content "$root/data/presentation/$manifest.json" -Raw|ConvertFrom-Json).Resources
    $logos=@($items|Where-Object Id -eq 'logo-lobo-v01')
    if($logos.Count -ne 1){throw "Logo ambíguo em $manifest"}
    $logo=$logos[0]
    if($logo.Source -cne $previous -or $logo.Path -cnotmatch '^assets/runtime/ui/[a-z0-9-]+/logo-lobo-v01\.png$' -or
        (Local-Hash "$root/$previous") -cne $logo.SourceSHA256 -or (Local-Hash "$root/$($logo.Path)") -cne $logo.SHA256){throw "Origem divergente em $manifest"}
    $previous=$logo.Path
}
if((Local-Hash "$root/$previous") -ne (Local-Hash "$root/$ue/Content/Presentation/$previous")){throw 'Logo de interface divergente'}
if(((Get-Content "$root/data/presentation/hub-resources.json" -Raw | ConvertFrom-Json).Resources | Where-Object Path -eq "assets/runtime/hub/logo-lobo.png").SHA256 -ne (Local-Hash "$art/hub/logo-lobo.png")){throw 'Logo do Hub divergente'}
if($catalog.Count -lt 6){throw 'Catálogo do Hub incompleto'}
$zip=[IO.Compression.ZipFile]::OpenRead($path)
$obb=$null
try{
    $obb=[IO.Compression.ZipArchive]::new($zip.GetEntry('assets/main.obb.png').Open())
    $base="RpgEngineProbe/$prefix"
    foreach($file in $obb.Entries){
        if($file.FullName.StartsWith($base)){Include-Visual $file.FullName.Substring($base.Length)}
    }
    $rows=@(foreach($name in $names|Sort-Object){
        $hash=Local-Hash "$art$name"
        $wh=Local-Hash "$win$name"
        $ah=''
        $item=$obb.GetEntry("$base$name")
        if($item){
            $stream=$item.Open()
            try{$ah=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($stream))}finally{$stream.Dispose()}
        }
        $sh=$hashes["$ue/$prefix$name"]
        $key="assets/runtime/$name"
        $cat=if($expected.ContainsKey($key)){
            [bool]($hash -and $expected[$key] -eq $hash -and (Local-Hash "$root/$key") -eq $hash)
        }else{$null}
        $kind=if($name.StartsWith('fonts/')){'Fonte'}elseif($name -match '/logo-'){'Logo'}else{'Fundo'}
        [pscustomobject]@{Tipo=$kind;Arquivo=$name;SHA256=$hash;Copias=(@($source[$hash]|Where-Object {$_}) -join '|');Catalogo=$cat;AtualIgualSnapshot=[bool]($sh -and $hash -eq $sh);Windows=[bool]($sh -and $wh -eq $sh);Android=[bool]($sh -and $ah -eq $sh)}
    })
}finally{if($obb){$obb.Dispose()};$zip.Dispose()}
$alerts=@($rows|Where-Object {!$_.Windows -or !$_.Android -or !$_.AtualIgualSnapshot -or !$_.Copias -or $_.Catalogo -eq $false})
$notices=@($hashes.Keys|Where-Object {$_ -like "$ue/Content/Notices/*.txt"}).Count
if($Gravar){
    $out='build/regulatorio/REG-IA-08-'+(Get-Date -Format yyyyMMdd-HHmmss-fff)
    foreach($dir in 'build','build/regulatorio',$out){
        if((Test-Path "$root/$dir") -and ((Get-Item "$root/$dir" -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Diretório redirecionado'}
    }
    git -C $root check-ignore -q -- "$out/visual.csv"
    if($LASTEXITCODE){throw 'Falta exclusão Git'}
    [void][IO.Directory]::CreateDirectory("$root/$out")
    $rows|Export-Csv -LiteralPath "$root/$out/visual.csv" -NoClobber
    "$Versao | APK $($apk[0].SHA256) | $notices avisos no snapshot"|Out-File "$root/$out/versao.txt" -NoClobber
    $out
}
$rows|Group-Object Tipo|ForEach-Object {"$($_.Name) $($_.Count)"}
$alerts|Select-Object -First 5 Arquivo,Windows,Android,AtualIgualSnapshot,Catalogo
"$($rows.Count) arquivos | $($alerts.Count) divergências ou origens sem cópia | $notices avisos no snapshot | direitos e PAK exigem revisão"
# A identidade de bytes não autoriza distribuição.
exit 2
