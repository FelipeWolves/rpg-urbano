@echo off
setlocal
echo LOBO - Central de verificacoes locais
echo 1. Ver catalogo de scripts
echo 2. Conferir arquivos de avisos
echo 3. Conferir a referencia r18 contra o inventario original local
echo 4. Conferir caminhos para Windows
echo 5. Conferir geracoes e fichas locais
echo 6. Conferir ultimo backup privado local
echo 7. Conferir prompts e codigo publico
echo 8. Conferir autoria 3D
echo 9. Conferir audio, videos e creditos
echo V. Conferir artes, fontes e avisos
echo E. Conferir entradas antes de compilar
echo D. Conferir distribuicao
echo P. Conferir paineis e progresso
echo T. Conferir insumos dos testes da P1
echo I. Inspecionar o projeto e salvar diagnostico local
echo O. Conferir Obsidian e salvar inventario local
echo X. Conferir impacto local desde o ultimo commit
echo 0. Sair
choice /c 123456789VEDPTIOX0 /n /m "Escolha uma opcao: "
if errorlevel 18 exit /b 0
if errorlevel 17 goto impacto
if errorlevel 16 goto obsidian
if errorlevel 15 goto diagnostico
if errorlevel 14 goto evidencias
if errorlevel 13 goto paineis
if errorlevel 12 goto distribuicao
if errorlevel 11 goto entradas
if errorlevel 10 goto visual
if errorlevel 9 goto midia
if errorlevel 8 goto autoria
if errorlevel 7 goto prevencao
if errorlevel 6 goto backup
if errorlevel 5 goto geracoes
if errorlevel 4 goto caminhos
if errorlevel 3 goto referencia
if errorlevel 2 goto avisos
if not errorlevel 1 exit /b 1
pwsh -NoProfile -File "%~dp0Central.ps1" Catalogo
goto fim
:impacto
pwsh -NoProfile -File "%~dp0Central.ps1" Impacto
goto fim
:obsidian
pwsh -NoProfile -File "%~dp0Central.ps1" Obsidian -Gravar
goto fim
:diagnostico
pwsh -NoProfile -File "%~dp0Central.ps1" Diagnostico -Gravar
goto fim
:paineis
pwsh -NoProfile -File "%~dp0Central.ps1" Paineis
goto fim
:evidencias
pwsh -NoProfile -File "%~dp0Central.ps1" Evidencias
goto fim
:distribuicao
pwsh -NoProfile -File "%~dp0Central.ps1" Distribuicao
goto fim
:entradas
pwsh -NoProfile -File "%~dp0Central.ps1" Entradas
goto fim
:visual
pwsh -NoProfile -File "%~dp0Central.ps1" Visual
goto fim
:midia
pwsh -NoProfile -File "%~dp0Central.ps1" Midia
goto fim
:autoria
pwsh -NoProfile -File "%~dp0Central.ps1" Autoria
goto fim
:prevencao
pwsh -NoProfile -File "%~dp0Central.ps1" Prevencao
goto fim
:backup
pwsh -NoProfile -File "%~dp0Central.ps1" Backup
goto fim
:geracoes
pwsh -NoProfile -File "%~dp0Central.ps1" Geracoes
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
