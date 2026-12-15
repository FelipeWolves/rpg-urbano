@echo off
setlocal
echo LOBO - Central de verificacoes locais
echo 1. Ver catalogo de scripts
echo 2. Conferir arquivos de avisos
echo 3. Conferir a referencia r18 contra o inventario original local
echo 4. Conferir caminhos para Windows
echo 5. Sair
choice /c 12345 /n /m "Escolha uma opcao: "
if errorlevel 5 exit /b 0
if errorlevel 4 goto caminhos
if errorlevel 3 goto referencia
if errorlevel 2 goto avisos
if not errorlevel 1 exit /b 1
pwsh -NoProfile -File "%~dp0Central.ps1" Catalogo
goto fim
:caminhos
pwsh -NoProfile -File "%~dp0Central.ps1" Caminhos
goto fim
:avisos
pwsh -NoProfile -File "%~dp0Central.ps1" Avisos
goto fim
:referencia
echo Este controle historico nao verifica o codigo de hoje.
pwsh -NoProfile -File "%~dp0Central.ps1" Comparar -Inventario REG-IA-02-20261215-110757-887
:fim
set "result=%errorlevel%"
echo Resultado %result% - 0 OK, 2 revisar, demais codigos indicam falha.
pause
exit /b %result%
