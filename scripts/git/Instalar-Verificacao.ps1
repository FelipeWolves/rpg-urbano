#requires -Version 5.1
$ErrorActionPreference='Stop'
$root=(Get-Item "$PSScriptRoot/../..").FullName
$custom=git -C $root config --get core.hooksPath
if($custom -or $LASTEXITCODE -ne 1){throw 'Confira core.hooksPath antes de instalar.'}
$hooks=git -C $root rev-parse --path-format=absolute --git-path hooks
if($LASTEXITCODE -or !$hooks){throw 'Diretorio de hooks indisponivel.'}
$path=Join-Path $hooks 'pre-commit'
$text=[IO.File]::ReadAllText("$PSScriptRoot/pre-commit.sh").TrimEnd()
$text=$text.Replace("`r",'')+"`n"
if(Test-Path -LiteralPath $path){
    if([IO.File]::ReadAllText($path) -cne $text){throw 'Hook pre-commit existente preservado. Integre manualmente.'}
}else{
    [void][IO.Directory]::CreateDirectory($hooks)
    $stream=[IO.File]::Open($path,[IO.FileMode]::CreateNew)
    try{
        $bytes=[Text.Encoding]::UTF8.GetBytes($text)
        $stream.Write($bytes,0,$bytes.Length)
    }finally{$stream.Dispose()}
}
if([IO.Path]::DirectorySeparatorChar -eq '/'){chmod +x $path}
'LOBO | pre-commit instalado neste clone. Hooks LFS preservados.'
