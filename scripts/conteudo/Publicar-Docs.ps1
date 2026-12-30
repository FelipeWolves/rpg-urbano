#requires -Version 7.3
[CmdletBinding()]
param([string]$Destino='G:/Lobo/Jogo/Documentos_Jogo')
$ErrorActionPreference='Stop'
$root=(Get-Item "$PSScriptRoot/../..").FullName
if(!(Test-Path -LiteralPath $Destino -PathType Container)){throw "Destino indisponível: $Destino"}
$target=(Get-Item -LiteralPath $Destino).FullName
if($target.StartsWith($root,[StringComparison]::OrdinalIgnoreCase)){throw 'Destino dentro do projeto'}
$files=@(git -C $root -c core.quotepath=false ls-tree -r --name-only HEAD | Where-Object {$_ -match '\.(md|pdf))
if($LASTEXITCODE){throw 'Erro ao consultar documentos'}
if(!$files.Count){throw 'Nenhum documento no commit'}
$dirty=@(git -C $root -c core.quotepath=false diff --no-renames --name-only HEAD)
if($LASTEXITCODE){throw 'Erro ao conferir alterações locais'}
$copied=0
$kept=0
foreach($file in $files){
    if($file -match '(^|/)(privado|\.obsidian|\.git|build|Intermediate|Saved|Binaries|DerivedDataCache|node_modules)(/|$)'){continue}
    if($file -match '(^"|\.\.|:)'){throw "Caminho inesperado $file"}
    $src=$root
    $dst=$target
    foreach($part in $file.Split('/')){
        $src=Join-Path $src $part
        $dst=Join-Path $dst $part
        foreach($path in $src,$dst){
            if((Test-Path -LiteralPath $path) -and ((Get-Item -Force -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw "Redirecionamento em $path"}
        }
    }
    if($dirty.Contains($file) -or !(Test-Path -LiteralPath $src -PathType Leaf)){++$kept;continue}
    $hash=(Get-FileHash -LiteralPath $src).Hash
    if(Test-Path -LiteralPath $dst){
        if($hash -eq (Get-FileHash -LiteralPath $dst).Hash){continue}
        if([IO.File]::GetLastWriteTimeUtc($dst) -ge [IO.File]::GetLastWriteTimeUtc($src)){++$kept;continue}
    }
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dst))
    [IO.File]::Copy($src,$dst,$true)
    if((Get-FileHash -LiteralPath $dst).Hash -ne $hash){throw "Cópia divergente em $file"}
    ++$copied
}
"Obsidian | $copied atualizados | $kept preservados com divergência"
if($kept){Write-Warning 'Rever notas mais recentes ou alterações locais.'}})
if($LASTEXITCODE){throw 'Erro ao consultar documentos'}
$copied=0
$kept=0
foreach($file in $files){
    if($file -match '(^|/)(privado|\.obsidian|\.git|build|Intermediate|Saved|Binaries|DerivedDataCache|node_modules)(/|$)'){continue}
    if($file -match '(^"|\.\.|:)'){throw "Caminho inesperado $file"}
    $src=$root
    $dst=$target
    foreach($part in $file.Split('/')){
        $src=Join-Path $src $part
        $dst=Join-Path $dst $part
        foreach($path in $src,$dst){
            if((Test-Path -LiteralPath $path) -and ((Get-Item -Force -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw "Redirecionamento em $path"}
        }
    }
    if($dirty.Contains($file) -or !(Test-Path -LiteralPath $src -PathType Leaf)){++$kept;continue}
    $hash=(Get-FileHash -LiteralPath $src).Hash
    if(Test-Path -LiteralPath $dst){
        if($hash -eq (Get-FileHash -LiteralPath $dst).Hash){continue}
        if([IO.File]::GetLastWriteTimeUtc($dst) -ge [IO.File]::GetLastWriteTimeUtc($src)){++$kept;continue}
    }
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dst))
    [IO.File]::Copy($src,$dst,$true)
    if((Get-FileHash -LiteralPath $dst).Hash -ne $hash){throw "Cópia divergente em $file"}
    ++$copied
}
"Obsidian | $copied atualizados | $kept preservados com divergência"
if($kept){Write-Warning 'Rever notas mais recentes ou alterações locais.'}