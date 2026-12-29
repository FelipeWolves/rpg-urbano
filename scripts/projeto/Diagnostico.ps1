#requires -Version 7.3
# Diagnóstico local. Não abre a Unreal, não compila e não altera fontes.
[CmdletBinding()]
param([switch]$Gravar,[string]$Log)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$false
$root=(Get-Item "$PSScriptRoot/../..").FullName
$p="$root/experiments/unreal/RpgEngineProbe"
$results=[Collections.Generic.List[object]]::new()
function Add-Result($area,$state,$note,$action=''){
    $results.Add([pscustomobject]@{Area=$area;Estado=$state;Evidencia=$note;Acao=$action})
}
function Inspect($area,[scriptblock]$test,$action){
    try{
        $summary=& $test
        Add-Result $area OK ($summary -join ' ')
    }catch{
        Add-Result $area FALHA $_.Exception.Message $action
    }
}
function RequireFiles([string[]]$paths){
    $absent=@($paths | Where-Object {!(Test-Path -LiteralPath $_ -PathType Leaf) -or !(Get-Item -LiteralPath $_).Length})
    if($absent.Count){throw "Ausente ou vazio: $($absent -join ', ')"}
}
function ReadJson($path){Get-Content -Raw -LiteralPath $path | ConvertFrom-Json -AsHashtable}
function RunCheck($area,$arguments,$action){
    # Isola scripts que usam exit e continua o diagnóstico mesmo após uma falha.
    $output=@(& pwsh -NoProfile -NonInteractive -File @arguments 2>&1)
    $code=$LASTEXITCODE
    $state=switch($code){0{'OK'} 2{'REVISAR'} default{'FALHA'}}
    $output=@($output | Where-Object {$_ -notmatch '^warning: in the working copy of '})
    if($area -eq 'Evidencias' -and $code -eq 2){
        $output=@($output[-1]; $output | Where-Object {$_ -match '^P1-'} | ForEach-Object {($_ -split ' \| ')[0]+': '+($_ -split ' \| ')[-1]})
    }
    $text=($output -join ' ' -replace '\x1b\[[\d;]*m','' -replace '\s+',' ').Trim()
    if($text.Length -gt 800){$text=$text.Substring(0,797)+'...'}
    if(!$code){$action=''}
    Add-Result $area $state $text $action
}
$cfg=$null
$project=$null
try{$cfg=ReadJson "$root/scripts/builds/versao.json"}catch{Add-Result 'Configuração local' FALHA 'versao.json ausente ou inválido.' 'Revisar scripts/builds/versao.json com base no exemplo.'}
try{$project=ReadJson "$p/RpgEngineProbe.uproject"}catch{Add-Result 'Projeto' FALHA 'Descritor ausente ou inválido.' 'Conferir RpgEngineProbe.uproject.'}
if($cfg -and $cfg.Unreal){
    try{$engine=(& "$PSScriptRoot/../unreal/Localizar.ps1")}catch{Add-Result "Unreal" FALHA $_.Exception.Message "Conferir instalação."}
    RunCheck 'Base e ícones' @("$root/scripts/unreal/Verificar-Base.ps1",'-Engine',$engine,'-Editor') 'Conferir instalação, módulo e identidade. Ver scripts/README.md.'
    Inspect 'Android' {
        $a=$cfg.Android
        $sdk=$a.Sdk
        RequireFiles @([IO.Path]::GetFullPath($a.ApkDeReferencia,$root))
        $spec=ReadJson "$engine/Engine/Config/Android/Android_SDK.json"
        $tools="$sdk/build-tools/$($a.BuildTools)"
        $ndk="$sdk/ndk/$($a.Ndk)"
        RequireFiles @("$sdk/platforms/$($spec.platforms)/android.jar","$sdk/platform-tools/adb.exe","$tools/aapt.exe","$tools/apksigner.bat","$ndk/source.properties","$ndk/toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe","$sdk/cmake/$($spec.cmake)/bin/cmake.exe","$($a.Java)/bin/java.exe","$($a.Java)/bin/javac.exe")
        if(!(Select-String -LiteralPath "$ndk/source.properties" -Pattern "^Pkg\.Revision\s*=\s*$([regex]::Escape($a.Ndk))\s*$" -Quiet)){throw 'A revisão do NDK diverge da pasta.'}
        "Ferramentas presentes. $($spec.platforms), NDK $($a.Ndk), Build Tools $($a.BuildTools)."
    } 'Conferir os componentes Android com versao.json e Android_SDK.json da instalação.'
    $specLocal=Get-Item "$engine/Engine/Config/Android/Android_SDK.json" -ErrorAction SilentlyContinue
    if($specLocal){
        try{
            $s=ReadJson $specLocal.FullName
            if($s.ndk -ne $cfg.Android.Ndk -or $s.'build-tools' -ne $cfg.Android.BuildTools){
                Add-Result 'Versões Android' REVISAR "Referência da engine: NDK $($s.ndk), Build Tools $($s.'build-tools')." 'Confirmar a compatibilidade antes de trocar ferramentas.'
            }
        }catch{Add-Result 'Versões Android' FALHA 'Metadados ilegíveis.' 'Verificar a instalação.'}
    }
}else{Add-Result 'Base e Android' FALHA 'Sem caminho da engine.' 'Definir Unreal em versao.json.'}
Inspect 'Mapas e atalhos' {
    $ini=Get-Content "$p/Config/DefaultEngine.ini" -Raw
    $maps=@('EditableHub','BattleArena')
    foreach($key in 'GameDefaultMap','EditorStartupMap'){
        if($ini -notmatch "(?m)^$key=/Game/([\w/]+)"){throw "Falta $key"}
        $maps+=$Matches[1]
    }
    foreach($name in ($maps | Sort-Object -Unique)){
        $file="$p/Content/$name.umap"
        RequireFiles $file
        if([BitConverter]::ToString((Get-Content -LiteralPath $file -AsByteStream -TotalCount 4)) -ne 'C1-83-2A-9E'){throw "$name sem cabeçalho Unreal. Conferir Git LFS."}
    }
    $launchers=@(Get-ChildItem "$root/*.cmd" | Where-Object {Select-String -Path $_.FullName -SimpleMatch 'scripts\unreal\Iniciar.ps1' -Quiet})
    RequireFiles "$root/scripts/unreal/Iniciar.ps1"
    if($launchers.Count -lt 10){throw 'Nenhum atalho do editor encontrado.'}
    foreach($cmd in $launchers){
        $expected='%~dp0scripts\unreal\Iniciar.ps1'
        if(!(Select-String -LiteralPath $cmd.FullName -SimpleMatch $expected -Quiet)){throw "Conferir $($cmd.Name)"}
    }
    "$(($maps | Sort-Object -Unique) -join ', ') e $($launchers.Count) atalhos."
} 'Revisar caminhos dos mapas, arquivos LFS e atalhos do editor.'
Inspect 'Código e módulo' {
    $dll=Get-Item "$p/Binaries/Win64/UnrealEditor-RpgEngineProbe.dll"
    $changed=@(Get-ChildItem "$p/Source","$root/src","$root/include" -Recurse -File | Where-Object {$_.Extension -in '.cpp','.h','.hpp','.cs','.inl' -and $_.LastWriteTimeUtc -gt $dll.LastWriteTimeUtc})
    if($changed.Count){
        Add-Result 'Atualidade do módulo' REVISAR "$($changed.Count) fontes posteriores à DLL, incluindo $($changed[0].Name)." 'Verificar se é necessário recompilar o Editor. Datas são indícios.'
    }
    "DLL de $($dll.LastWriteTime.ToString('g'))."
} 'Confirmar se o módulo do Editor precisa de recompilação. Datas são indícios.'
Inspect 'Recursos do Hub' {
    $items=(ReadJson "$root/data/presentation/hub-resources.json").Resources
    if(!$items.Count){throw 'Catálogo vazio.'}
    foreach($item in $items){
        foreach($base in $root,"$p/Content/Presentation"){
            $path="$base/$($item.Path)"
            if((Get-FileHash -LiteralPath $path).Hash -ne $item.SHA256){throw "Hash divergente em $path"}
        }
    }
    "$($items.Count) recursos conferidos na origem e na apresentação."
} 'Conferir os arquivos do catálogo e a cópia usada pelo Editor.'
Inspect 'Dados e scripts' {
    $files=@(Get-ChildItem "$root/data","$p/Content/Presentation/data" -Recurse -Filter *.json -File)
    if(!$files.Count){throw 'Sem dados JSON.'}
    foreach($file in $files){
        try{[void](ReadJson $file.FullName)}catch{throw "JSON ilegível em $($file.FullName)"}
    }
    $scripts=@(Get-ChildItem "$root/scripts" -Recurse -File -Filter *.ps1)
    foreach($file in $scripts){
        $issues=$null
        [void][Management.Automation.Language.Parser]::ParseFile($file.FullName,[ref]$null,[ref]$issues)
        if($issues.Count){throw "$($file.Name) linha $($issues[0].Extent.StartLineNumber)"}
    }
    "$($files.Count) JSON e $($scripts.Count) scripts PowerShell com sintaxe legível."
} 'Corrigir a sintaxe no arquivo informado e repetir a verificação.'
function InspectLog {
    if($Log){
        $file=Get-Item -LiteralPath $Log
    }else{
        $options=@(Get-ChildItem "$root/build/ue*-abertura.log","$p/Saved/Logs/RpgEngineProbe*.log" -File -ErrorAction SilentlyContinue | Where-Object Name -NotMatch 'backup' | Sort-Object LastWriteTimeUtc -Descending)
        $file=$options | Select-Object -First 1
    }
    if(!$file){throw 'Nenhum log de abertura encontrado.'}
    $lines=Get-Content -LiteralPath $file.FullName
    $version=[regex]::Escape([string]$project.EngineAssociation)
    $source="$($file.Name) de $($file.LastWriteTime.ToString('g'))"
    if(!($lines -match 'Running engine for game: RpgEngineProbe\b') -or !$version -or !($lines -match "LogInit: Engine Version: $version\.")){throw "$source não confirma o projeto e versão atuais."}
    $mode=if($lines -match 'LogInit: Command Line: .*-nullrhi\b'){'sem renderização'}else{'sem indicação de NullRHI'}
    $errors=@($lines -match ':\s*(Error:|Fatal:)|Fatal error:|Unhandled Exception:|Assertion failed:')
    if(!($lines -match 'Engine is initialized') -or !($lines -match 'Cmd: MAP LOAD|LogLoad: LoadMap|LogWorld: Bringing World')){
        Add-Result 'Inicialização' REVISAR 'Inicialização ou carga do mapa sem confirmação.' 'Conferir o log de uma abertura completa.'
    }
    if($errors.Count){
        $types=@($errors | Group-Object {if($_ -match '(Log\w+): (Error|Fatal):'){$Matches[1]}else{'Falha'}} | ForEach-Object {"$($_.Name) $($_.Count)"})
        $vars=@($errors | ForEach-Object {if($_ -match 'console variable ([\w.]+)'){$Matches[1]}} | Sort-Object -Unique)
        Add-Result 'Abertura' REVISAR "$source, $mode. $($types -join ', '). $($vars -join ', ')" 'Investigar no log e comparar com a abertura gráfica na mesma versão. A contagem é de mensagens.'
    }else{Add-Result 'Abertura' OK "$source, $mode. Nenhum erro reconhecido."}
    $checks=@($lines -match 'MapCheck: .*(erro|error)')
    if($checks.Count -and !($checks -notmatch ':\s*0 (?:erro|error).*?,\s*0 (?:aviso|warning)')){
        Add-Result 'Verificação de mapa' OK 'O log registrou a verificação sem erros nem avisos.'
    }else{Add-Result 'Verificação de mapa' REVISAR 'Sem confirmação limpa no log.' 'Conferir MapCheck no Editor.'}
    if(!($lines -match 'LogExit: Exiting\b')){
        Add-Result 'Encerramento' REVISAR 'Log sem conclusão normal. A sessão pode estar aberta.' 'Repetir após fechar o Editor normalmente.'
    }else{Add-Result 'Encerramento' OK 'Fim de sessão registrado.'}
    $binary=Get-Item "$p/Binaries/Win64/UnrealEditor-RpgEngineProbe.dll" -ErrorAction SilentlyContinue
    if($binary -and $file.LastWriteTimeUtc -lt $binary.LastWriteTimeUtc){Add-Result 'Atualidade' REVISAR 'Log anterior ao módulo.' 'Repetir a abertura com o módulo atual.'}
}
try{InspectLog}catch{Add-Result 'Abertura' REVISAR $_.Exception.Message 'Indicar um log recente com -Log no script de diagnóstico.'}
foreach($task in 'Caminhos','Paineis','Evidencias','Avisos'){
    RunCheck $task @("$root/scripts/Central.ps1",$task) "Executar Central.ps1 $task para detalhes. Não conceder aceites automaticamente."
}
try{
    . "$root/scripts/regulatorio/Controle-Entradas.ps1"
    $reviewed=Get-LoboPrevia $root
    $pending=@($reviewed.Entradas | ForEach-Object {"$($_.Arquivo) ($($_.Motivo))"})
    $state=if($pending.Count){'REVISAR'}else{'OK'}
    Add-Result 'Entradas' $state "$($reviewed.Total) entradas, $($pending.Count) pendentes, $($reviewed.Experimentais.Count) experimentais internos. $($pending -join ' · ')" 'Revisar na REG-IA-09 antes de empacotar. Distribuição externa bloqueada.'
}catch{Add-Result 'Entradas' FALHA $_.Exception.Message 'Revisar o inventário com Central.ps1 Entradas.'}
Add-Result 'Windows' MANUAL 'Inspeção gráfica necessária.' 'Conferir miniatura, logo, renderização, posturas e vento em Foco, Panorama e Movimento Reduzido. Comparar idioma do sistema com o atalho em inglês.'
Add-Result 'Mobile' MANUAL 'Sem testes de pacote ou aparelho.' 'Na próxima versão autorizada, validar ícone, abertura, áudio, transições e save no emulador e no S23. iOS fica para validação futura.'
$review=@($results | Where-Object Estado -eq 'REVISAR').Count
$failed=@($results | Where-Object Estado -eq 'FALHA').Count
$ok=@($results | Where-Object Estado -eq 'OK').Count
$title="LOBO | $ok OK | $failed falhas | $review para revisar | validações manuais separadas"
Write-Host $title
foreach($r in $results){
    Write-Host "[$($r.Estado)] $($r.Area) - $($r.Evidencia)"
    if($r.Acao){Write-Host "  $($r.Acao)"}
}
if($Gravar){
    $dir="$root/build/diagnostico"
    foreach($folder in "$root/build",$dir){
        if(!(Test-Path -LiteralPath $folder)){[void][IO.Directory]::CreateDirectory($folder)}
        if((Get-Item -LiteralPath $folder).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Destino redirecionado.'}
    }
    $name=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
    $report=[ordered]@{Data=(Get-Date -Format o);Resumo=$title;Itens=$results}
    $report | ConvertTo-Json -Depth 5 | Out-File "$dir/$name.json" -NoClobber
    @($title;$report.Data;foreach($r in $results){"[$($r.Estado)] $($r.Area) - $($r.Evidencia) $($r.Acao)"}) | Out-File "$dir/$name.txt" -NoClobber
    Write-Host "Relatórios locais em $dir/$name.txt e .json"
}
if($failed){exit 1}
if($review){exit 2}
exit 0
