#requires -Version 7.3
[CmdletBinding()]
param([switch]$Criar,[ValidatePattern('^REG-IA-05-\d{8}-\d{6}-\d{3}$')][string]$Copia,[switch]$Restaurar)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
if($Criar -and $Copia){throw 'Escolha criar ou usar uma cópia existente.'}
$root=(Get-Item "$PSScriptRoot/../..").FullName
$art='entregas/07-cenarios3d-personagens-animacoes'
$priv='entregas/11-distribuicao-servicos-e-direitos/privado'
$folder="$root/$priv/backup"
$stamp=Get-Date -Format yyyyMMdd-HHmmss-fff
function Check-Folder([string]$relative){
    $p=$root
    foreach($part in $relative.Split('/')){
        $p=Join-Path $p $part
        if((Test-Path -LiteralPath $p) -and ((Get-Item -Force -LiteralPath $p).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Destino com redirecionamento. Revise o caminho.'}
    }
}
function Check-Source([string]$name){
    if(($name -cnotlike "$art/*" -and $name -cnotmatch "^$priv/(geracoes/GEN|autoria/AUT)-[A-F0-9]{16}\.json$") -or
        $name -match '[<>:"\\|?*\x00-\x1f]|[. ](/|$)|(^|/)(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])([./]|$)|//'){
        throw 'Caminho fora do escopo de recuperação.'
    }
}
Check-Folder "$priv/backup"
if($Criar -or $Restaurar){
    foreach($path in "$priv/backup/controle.zip",'build/r05/controle.json'){
        git -C $root check-ignore -q -- $path
        if($LASTEXITCODE){throw 'Exclusão Git ausente'}
    }
    $tracked=git -C $root ls-files -- "$priv" 'build/r05'
    if($LASTEXITCODE -or $tracked){throw 'Dados de recuperação no índice. Revisar antes de prosseguir.'}
}
if($Criar){
    Check-Folder $art
    Check-Folder "$priv/geracoes"
    $files=@(Get-ChildItem -LiteralPath "$root/$art" -Force -Recurse | ForEach-Object {
        if($_.Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Fonte com redirecionamento'}
        if(!$_.PSIsContainer){$_}
    })
    $sheets=@(Get-ChildItem -LiteralPath "$root/$priv/geracoes" -File -Filter 'GEN-*.json' -Force)
    if(!($files.Extension -contains '.blend') -or !$sheets.Count){throw 'Faltam fontes ou fichas locais'}
    $files+=$sheets
    Check-Folder "$priv/autoria"
    if(Test-Path -LiteralPath "$root/$priv/autoria"){
        $files+=@(Get-ChildItem -LiteralPath "$root/$priv/autoria" -File -Filter 'AUT-*.json' -Force)
    }
    $Copia="REG-IA-05-$stamp"
    [void][IO.Directory]::CreateDirectory($folder)
    $archive="$folder/$Copia.zip"
    $zip=[IO.Compression.ZipFile]::Open($archive,[IO.Compression.ZipArchiveMode]::Create)
    try{
        $records=@(foreach($file in $files|Sort-Object FullName){
            if($file.Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Link de arquivo recusado'}
            $name=[IO.Path]::GetRelativePath($root,$file.FullName).Replace('\','/')
            Check-Source $name
            $hash=(Get-FileHash -LiteralPath $file.FullName).Hash
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$file.FullName,$name,[IO.Compression.CompressionLevel]::NoCompression)
            [ordered]@{Path=$name;SHA256=$hash;Size=$file.Length}
        })
        $writer=[IO.StreamWriter]::new($zip.CreateEntry('manifesto.json').Open())
        try{$writer.Write((ConvertTo-Json -InputObject $records -Depth 4 -Compress))}finally{$writer.Dispose()}
    }finally{$zip.Dispose()}
    (Get-FileHash -LiteralPath $archive).Hash|Out-File -LiteralPath "$archive.sha256" -NoClobber -Encoding ascii
}
if(!$Copia){
    $last=Get-ChildItem -LiteralPath $folder -Filter 'REG-IA-05-*.zip.sha256' -File|Sort-Object Name -Descending|Select-Object -First 1
    if(!$last -or $last.Name -notmatch '^(REG-IA-05-\d{8}-\d{6}-\d{3})\.zip\.sha256$'){throw 'Nenhuma cópia identificada'}
    $Copia=$Matches[1]
}
$archive="$folder/$Copia.zip"
$checksum=(Get-Content -Raw -LiteralPath "$archive.sha256").Trim()
if($checksum -notmatch '^[A-F0-9]{64}$' -or (Get-FileHash -LiteralPath $archive).Hash -ne $checksum){throw 'Falha de integridade do ZIP'}
$zip=[IO.Compression.ZipFile]::OpenRead($archive)
try{
    $reader=[IO.StreamReader]::new($zip.GetEntry('manifesto.json').Open())
    try{$records=@($reader.ReadToEnd()|ConvertFrom-Json)}finally{$reader.Dispose()}
    if(!$records.Count -or $zip.Entries.Count -ne $records.Count+1){throw 'Manifesto incompleto'}
    $seen=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach($r in $records){
        Check-Source $r.Path
        if(!$seen.Add($r.Path) -or $r.SHA256 -notmatch '^[A-F0-9]{64}$' -or $zip.GetEntry($r.Path).Length -ne $r.Size){throw 'Manifesto inconsistente'}
    }
    if($Restaurar){
        Check-Folder 'build/r05'
        $dest="$root/build/r05/$stamp"
        New-Item -ItemType Directory -Path $dest|Out-Null
    }
    foreach($r in $records){
        $entry=$zip.GetEntry($r.Path)
        if($Restaurar){
            $target=Join-Path $dest $r.Path
            if(![IO.Path]::GetFullPath($target).StartsWith([IO.Path]::GetFullPath("$dest/"),[StringComparison]::OrdinalIgnoreCase)){throw 'Destino inválido'}
            [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
            [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$target,$false)
            $hash=(Get-FileHash -LiteralPath $target).Hash
        }else{
            $stream=$entry.Open()
            try{$hash=(Get-FileHash -InputStream $stream).Hash}finally{$stream.Dispose()}
        }
        if($hash -ne $r.SHA256){throw 'Falha de integridade em uma entrada'}
    }
}finally{$zip.Dispose()}
$blends=@($records|Where-Object Path -like '*.blend').Count
$sheets=@($records|Where-Object Path -like "$priv/geracoes/*").Count
$authors=@($records|Where-Object Path -like "$priv/autoria/*").Count
"$Copia | $authors fichas AUT | $($records.Count) arquivos | $blends Blender | $sheets fichas | SHA-256 OK"
if($Restaurar){"Recuperação isolada em build/r05/$stamp"}

