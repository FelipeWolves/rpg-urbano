@echo off
setlocal
set "LOBO_REG_SCRIPT=%~dp0Auditar-Ativos.ps1"
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $pwsh=(Get-Command pwsh.exe -ErrorAction SilentlyContinue).Source; if(!$pwsh){$cfg=Join-Path (Split-Path $env:LOBO_REG_SCRIPT) '../builds/versao.json'; if(Test-Path -LiteralPath $cfg){$pwsh=(Get-Content -LiteralPath $cfg -Raw -Encoding UTF8|ConvertFrom-Json).PowerShell}}; if(!$pwsh -or !(Test-Path -LiteralPath $pwsh -PathType Leaf)){throw 'PowerShell 7.2+ necessario. Confira o PATH ou versao.json.'}; & $pwsh -NoProfile -File $env:LOBO_REG_SCRIPT; exit $LASTEXITCODE"
set "LOBO_REG_EXIT=%errorlevel%"
if /I not "%~1"=="--sem-pausa" pause
exit /b %LOBO_REG_EXIT%
