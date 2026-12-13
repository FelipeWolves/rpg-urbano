@echo off
setlocal
set "LOBO_BUILD_FOLDER=%~dp0"
set "LOBO_BUILD_TARGET=%~1"
set "LOBO_BUILD_PREVIEW=%~2"
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $base=$env:LOBO_BUILD_FOLDER; $core=Get-Command pwsh.exe -ErrorAction SilentlyContinue; if($core){$exe=$core.Source}else{$exe=(Get-Content -LiteralPath (Join-Path $base 'versao.json') -Raw -Encoding UTF8 | ConvertFrom-Json).PowerShell}; if(!$exe -or !(Test-Path -LiteralPath $exe -PathType Leaf)){throw 'PowerShell 7 indisponivel. Confira o campo PowerShell em versao.json.'}; $flags=@('-NoProfile','-File',(Join-Path $base 'Gerar-Versao.ps1'),'-Plataforma',$env:LOBO_BUILD_TARGET); if($env:LOBO_BUILD_PREVIEW -eq 'simular'){$flags+='-Simular'}; & $exe @flags; exit $LASTEXITCODE"
set "LOBO_BUILD_EXIT=%errorlevel%"
pause
exit /b %LOBO_BUILD_EXIT%
