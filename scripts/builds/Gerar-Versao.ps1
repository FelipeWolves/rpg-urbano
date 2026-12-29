#requires -Version 7.3
[CmdletBinding()]
param(
    [ValidateSet('Windows','Android','Ambos')][string]$Plataforma='Ambos',
    [string]$Configuracao=(Join-Path $PSScriptRoot 'versao.json'),
    [switch]$Simular,
    [switch]$Preparar
)

$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$false
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$cfg=Get-Content -LiteralPath $Configuracao -Raw -Encoding utf8 | ConvertFrom-Json
$windows=$Plataforma -ne 'Android'
$android=$Plataforma -ne 'Windows'
if($Simular -and $Preparar){throw 'Escolha -Simular ou -Preparar.'}

function Require-File([string]$Path){
    if(!(Test-Path -LiteralPath $Path -PathType Leaf)){throw "Arquivo necessário ausente: $Path"}
}
function Write-Json([string]$Path,$Value){
    $Value | ConvertTo-Json -Depth 10 | Set-Content -LiteralPath $Path -Encoding utf8
}
function File-Hash([string]$Path){
    (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash
}
function Copy-Tree([string]$Source,[string]$Destination){
    if(!(Test-Path -LiteralPath $Source -PathType Container)){throw "Pasta do snapshot ausente: $Source"}
    & robocopy.exe $Source $Destination /E /R:1 /W:1 /XJ /NFL /NDL /NJH /NJS /NC /NS /NP | Out-Null
    if($LASTEXITCODE -ge 8){throw "Falha ao copiar $Source (robocopy $LASTEXITCODE)."}
}
function Set-IniValues([string]$Path,[string]$Section,[hashtable]$Values){
    $newline=[Environment]::NewLine
    $text=[IO.File]::ReadAllText($Path)
    $pattern='(?m)^\['+[regex]::Escape($Section)+'\][^\S\r\n]*(?:\r?\n|\z)(?<body>[\s\S]*?)(?=^\[|\z)'
    $found=[regex]::Match($text,$pattern)
    $body=$found.Groups['body'].Value
    foreach($key in ($Values.Keys | Sort-Object)){
        $entry='(?m)^[ \t]*'+[regex]::Escape($key)+'[ \t]*=[^\r\n]*(?:\r?\n|\z)'
        $body=[regex]::Replace($body,$entry,'')
        $body="$key=$($Values[$key])"+$newline+$body
    }
    $updated="[$Section]"+$newline+$body
    if($found.Success){$text=$text.Remove($found.Index,$found.Length).Insert($found.Index,$updated)}
    else{$text=$text.TrimEnd()+$newline+$newline+$updated}
    [IO.File]::WriteAllText($Path,$text)
}
function Read-Apk([string]$Path){
    Require-File $Path
    $signature=& $signer verify --verbose --print-certs $Path 2>&1
    if($LASTEXITCODE -ne 0 -or ($signature -join [char]10) -notmatch 'scheme[^\r\n]*v2[^\r\n]*true'){
        throw "Assinatura Android v2 inválida: $Path"
    }
    $match=[regex]::Matches(($signature -join [char]10),'(?im)^Signer #\d+ certificate SHA-256 digest:\s*([0-9a-f]+)\s*$')
    if($match.Count -ne 1){throw "Certificado único não localizado: $Path"}
    $info=& $aapt dump badging $Path 2>&1
    if($LASTEXITCODE -ne 0){throw "Não foi possível ler os metadados de $Path"}
    $package=[regex]::Match(($info -join [char]10),"(?m)^package: name='([^']+)' versionCode='(\d+)' versionName='([^']+)'")
    if(!$package.Success){throw "Metadados Android incompletos: $Path"}
    [pscustomobject]@{Package=$package.Groups[1].Value;Code=[int]$package.Groups[2].Value;
        Version=$package.Groups[3].Value;Certificate=$match[0].Groups[1].Value}
}
function Invoke-Package([string]$Target,[string]$Folder){
    $archive=Join-Path $delivery $Folder
    $log=Join-Path $delivery "build-$Folder.log"
    $arguments=@('-WaitForUATMutex','BuildCookRun',"-project=$project",'-target=RpgEngineProbe',
        "-platform=$Target",'-clientconfig=Development','-build','-cook','-stage','-pak','-package','-archive',
        "-archivedirectory=$archive",'-map=/Game/PrototypeHub+/Game/EditableHub+/Game/BattleArena',
        '-installed','-unattended','-nop4','-nocompile','-utf8output',
        '-ubtargs=-WaitMutex -NoUBA -MaxParallelActions=5')
    if($Target -eq 'Android'){$arguments+='-cookflavor=ASTC'}
    Write-Host "Empacotando $Folder. Acompanhe no arquivo $log"
    & $uat @arguments *> $log
    $code=$LASTEXITCODE
    Get-Content -LiteralPath $log -Tail 16
    if($code -ne 0){throw "A Unreal retornou $code para $Folder. Veja $log"}
}

foreach($number in @($cfg.Principal,$cfg.Base,$cfg.Progresso)){
    if($null -eq $number -or "$number" -notmatch '^(0|[1-9][0-9]{0,2})$'){
        throw 'Principal, Base e Progresso devem ser inteiros não negativos.'
    }
}
if($cfg.Progresso -gt 99){throw 'Progresso deve estar entre 0 e 99. A transição de base é registrada explicitamente.'}
if($cfg.Maturidade -cnotmatch '^(pre-alfa|alfa-candidata|alfa|beta-fechado|beta-aberto|producao)$'){throw 'Maturidade inválida.'}
$resumo=([string]$cfg.Resumo).Trim()
if(!$resumo -or $resumo -match '[\r\n]' -or $resumo.Length -gt 120){throw 'Use um resumo de até 120 caracteres, em uma linha.'}
$slug=[regex]::Replace($resumo.Normalize([Text.NormalizationForm]::FormD),'\p{Mn}','').ToLowerInvariant()
$slug=([regex]::Replace($slug,'[^a-z0-9]+','-')).Trim('-')
if(!$slug){throw 'Use letras ou números no resumo.'}
if($slug.Length -gt 48){$slug=$slug.Substring(0,48).TrimEnd('-')}
$version="$($cfg.Principal).$($cfg.Base).$($cfg.Progresso)-$($cfg.Maturidade)-$slug"
. "$root/scripts/regulatorio/Controle-Entradas.ps1"
Assert-LoboDestino $cfg
$label="LOBO-$version"
$folderName=switch($Plataforma){'Windows'{"$label-windows"}'Android'{"$label-android"}default{$label}}
$buildRoot=Join-Path $root 'build'
$releaseRoot=Join-Path $buildRoot 'versoes'
$published=Join-Path $releaseRoot $folderName
$engine=& "$PSScriptRoot/../unreal/Localizar.ps1" -Preferida $cfg.Unreal
if($android){$cfg.Android.ApkDeReferencia=[IO.Path]::GetFullPath($cfg.Android.ApkDeReferencia,$root)}
& "$root/scripts/unreal/Verificar-Base.ps1" -Engine $engine
$uat=Join-Path $engine 'Engine/Build/BatchFiles/RunUAT.bat'
Require-File $uat
$ver=Get-Content -LiteralPath (Join-Path $engine 'Engine/Build/Build.version') -Raw | ConvertFrom-Json
$engineId="$($ver.MajorVersion).$($ver.MinorVersion).$($ver.PatchVersion) CL$($ver.Changelist)"
$projectRelative='experiments/unreal/RpgEngineProbe'
$sourceProject=Join-Path $root $projectRelative
Require-File (Join-Path $sourceProject 'RpgEngineProbe.uproject')
if($android){
    $sdk=[IO.Path]::GetFullPath($cfg.Android.Sdk)
    $ndk=Join-Path $sdk "ndk/$($cfg.Android.Ndk)"
    $java=[IO.Path]::GetFullPath($cfg.Android.Java)
    $tools=Join-Path $sdk "build-tools/$($cfg.Android.BuildTools)"
    $signer=Join-Path $tools 'apksigner.bat'
    $aapt=Join-Path $tools 'aapt2.exe'
    foreach($file in $signer,$aapt,(Join-Path $java 'bin/java.exe'),(Join-Path $ndk 'source.properties'),$cfg.Android.ApkDeReferencia){
        Require-File $file
    }
}
Write-Host "Versão: $version | Alvo: $Plataforma | Saída: $published"
if(Test-Path -LiteralPath "$root/.git"){
    & "$root/scripts/git/Conferir-Caminhos.ps1"
}
& "$root/scripts/Central.ps1" Avisos
if(!$Preparar){
    $check=Get-LoboPrevia $root
    Write-Host "REG-IA-09 | Somente teste interno | $($check.Experimentais.Count) experimentais | $($check.Pendentes) entradas para revisar antes de compilar. Distribuição bloqueada."
    if($Simular){return}
    if($check.Pendentes){throw 'REG-IA-09: revise as entradas com a Central Entradas -Gravar antes de compilar.'}
}

New-Item -Path $releaseRoot -ItemType Directory -Force | Out-Null
try{
    $lock=[IO.File]::Open((Join-Path $buildRoot 'gerar-versao.lock'),[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
}catch [IO.IOException]{throw 'Já existe uma geração de versão em andamento neste checkout.'}
$environment=@{}
$delivery=$null
$run=$null
try{
    if(!$Preparar -and (Test-Path -LiteralPath $published)){throw "A entrega já existe e será preservada: $published"}
    $runId=[Guid]::NewGuid().ToString('N').Substring(0,10)
    $snapshot=Join-Path $buildRoot "v/$runId"
    $delivery=Join-Path $releaseRoot ".em-preparo-$runId"
    $targetProject=Join-Path $snapshot $projectRelative
    New-Item -Path $targetProject,$delivery -ItemType Directory -Force | Out-Null
    Write-Host "Trabalho temporário: $delivery"
    $git=Get-Command git.exe -ErrorAction SilentlyContinue
    $gitExe=if($git){$git.Source}else{Join-Path (Split-Path $PSHOME -Parent) 'git/cmd/git.exe'}
    Require-File $gitExe
    $commit=(& $gitExe -C $root rev-parse HEAD)
    if($LASTEXITCODE -ne 0){throw 'Não foi possível identificar o commit-base.'}
    $changes=@(& $gitExe -C $root status --porcelain)
    if($LASTEXITCODE -ne 0){throw 'Não foi possível verificar o checkout.'}
    $androidCode=$null
    if($android){
        $envValues=@{ANDROID_HOME=$sdk;ANDROID_SDK_ROOT=$sdk;NDKROOT=$ndk;JAVA_HOME=$java}
        foreach($key in $envValues.Keys){
            $environment[$key]=[Environment]::GetEnvironmentVariable($key,'Process')
            [Environment]::SetEnvironmentVariable($key,$envValues[$key],'Process')
        }
        $reference=Read-Apk $cfg.Android.ApkDeReferencia
        $counter=Join-Path $buildRoot 'ultimo-codigo-android.txt'
        $last=$reference.Code
        if(Test-Path -LiteralPath $counter){
            $last=[Math]::Max($last,[int](Get-Content -LiteralPath $counter -Raw).Trim())
        }
        if($last -ge 2100000000){throw 'Faixa de versionCode Android esgotada.'}
        $androidCode=$last+1
    }

    Copy-Item -LiteralPath (Join-Path $sourceProject 'RpgEngineProbe.uproject') -Destination $targetProject
    foreach($name in 'Config','Content','Source'){Copy-Tree (Join-Path $sourceProject $name) (Join-Path $targetProject $name)}
    Copy-Tree (Join-Path $sourceProject 'Build/Windows') (Join-Path $targetProject 'Build/Windows')
    if($android){Copy-Tree (Join-Path $sourceProject 'Build/Android') (Join-Path $targetProject 'Build/Android')}
    foreach($name in 'src','include'){Copy-Tree (Join-Path $root $name) (Join-Path $snapshot $name)}
    foreach($entry in @(& (Join-Path $root 'scripts/sincronizar-retratos-historia.ps1') -SomenteManifesto)){
        $destination=Join-Path $targetProject $entry.StagedRelative
        New-Item -Path (Split-Path $destination -Parent) -ItemType Directory -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $root $entry.Original) -Destination $destination -Force
    }
    foreach($name in 'bola-perdida-opening.json','bola-perdida-football.json','bola-perdida-wind.json'){
        Copy-Item -LiteralPath (Join-Path $root "data/presentation/$name") -Destination (Join-Path $targetProject "Content/Presentation/data/presentation/$name") -Force
    }
    foreach($name in 'PrototypeHub','EditableHub','BattleArena'){Require-File (Join-Path $targetProject "Content/$name.umap")}
    foreach($orientation in 'retrato','paisagem'){
        Require-File (Join-Path $targetProject "Content/Presentation/assets/runtime/video/sonhando-abertura-$orientation.mp4")
    }
    Set-IniValues (Join-Path $targetProject 'Config/DefaultGame.ini') '/Script/EngineSettings.GeneralProjectSettings' @{ProjectVersion=$version}
    if($android){
        Set-IniValues (Join-Path $targetProject 'Config/Android/AndroidEngine.ini') '/Script/AndroidRuntimeSettings.AndroidRuntimeSettings' @{
            StoreVersion=$androidCode;VersionDisplayName=$version;bPackageDataInsideApk='True'
        }
    }
    $project=Join-Path $targetProject 'RpgEngineProbe.uproject'
    $inputFiles=@(Get-ChildItem -LiteralPath $snapshot -File -Recurse | Sort-Object FullName |
        ForEach-Object{[ordered]@{Path=[IO.Path]::GetRelativePath($snapshot,$_.FullName);SHA256=(File-Hash $_.FullName)}})
    $check=Get-LoboEntradas $root $inputFiles
    Write-Json (Join-Path $delivery 'REG-IA-09.json') $check
    $run=[ordered]@{Destino='Interno';Uso='Somente teste interno';Experimentais=$check.Experimentais.Count;DistribuicaoPermitida=$false;PendenciasREG09=$check.Pendentes;Version=$version;Target=$Plataforma;Configuration='Development';Summary=$resumo;
        BuildStarted=(Get-Date -Format o);Engine=$engineId;SourceCommit=$commit;
        IncludesUncommittedChanges=($changes.Count -gt 0);AndroidVersionCode=$androidCode;State='preparado'}
    Write-Json (Join-Path $delivery 'snapshot.json') ([ordered]@{Revision=$run;Root=$snapshot;Files=$inputFiles})
    Write-Json (Join-Path $delivery 'build.json') $run
    Write-Host "REG-IA-09 | $($check.Pendentes) entradas pendentes | distribuição bloqueada"
    if($check.Pendentes -and !$Preparar){throw 'REG-IA-09: revise as entradas antes da compilação. Consulte REG-IA-09.json e a Central Entradas -Gravar.'}
    if($Preparar){Write-Host "Snapshot conferido. Preparação concluída em $delivery";return}

    # Reserve the version before UAT. A failed or interrupted attempt may leave a gap.
    if($android){
        $pending="$counter.$runId"
        Set-Content -LiteralPath $pending -Value $androidCode -Encoding ascii
        [IO.File]::Move($pending,$counter,$true)
    }
    $run.State='empacotando'
    Write-Json (Join-Path $delivery 'build.json') $run
    $artifacts=@()
    if($windows){
        Invoke-Package Win64 Windows
        $winRoot=Join-Path $delivery 'Windows'
        $start=Join-Path $winRoot 'RpgEngineProbe.exe'
        $binary=Join-Path $winRoot 'RpgEngineProbe/Binaries/Win64/RpgEngineProbe.exe'
        $data=Join-Path $winRoot 'RpgEngineProbe/Content/Paks'
        Require-File $start
        Require-File $binary
        Require-File (Join-Path $data 'RpgEngineProbe-Windows.ucas')
        $artifacts+=@($start,$binary)
        $artifacts+=@(Get-ChildItem -LiteralPath $data -File | Where-Object Extension -in '.pak','.utoc','.ucas' | ForEach-Object FullName)
        $launcher=Join-Path $delivery "$label-Windows.cmd"
        @('@echo off','start "" "%~dp0Windows\RpgEngineProbe.exe" %*') | Set-Content -LiteralPath $launcher -Encoding ascii
        $artifacts+=$launcher
    }
    if($android){
        Invoke-Package Android Android
        $apk=Join-Path $delivery 'Android/RpgEngineProbe-arm64.apk'
        $actual=Read-Apk $apk
        if($actual.Package -cne $reference.Package -or $actual.Certificate -ne $reference.Certificate -or
            $actual.Code -ne $androidCode -or $actual.Version -cne $version){
            throw 'APK com pacote, assinatura ou versão incompatível com a entrega planejada.'
        }
        $zip=[IO.Compression.ZipFile]::OpenRead($apk)
        try{
            $data=$zip.GetEntry('assets/main.obb.png')
            if(!$data -or $data.Length -lt 10MB -or !$zip.GetEntry('lib/arm64-v8a/libUnreal.so')){
                throw 'APK sem dados internos ou sem biblioteca ARM64.'
            }
        }finally{$zip.Dispose()}
        $namedApk=Join-Path $delivery "$label-Android.apk"
        Copy-Item -LiteralPath $apk -Destination $namedApk
        $artifacts+=$namedApk
        $run.Android=$actual
    }
    foreach($entry in $inputFiles){
        # Android packaging can regenerate Java and Gradle inputs under Build/Android.
        if($entry.Path.Replace('\','/') -match '/Build/Android/'){continue}
        if((File-Hash (Join-Path $snapshot $entry.Path)) -ne $entry.SHA256){throw "Entrada alterada após o snapshot: $($entry.Path)"}
    }
    $after=@(Get-ChildItem -LiteralPath "$targetProject/Content" -Recurse -File -Force)
    if($after.Count -ne $check.Total){throw 'Conteúdo do snapshot mudou durante o empacotamento.'}
    $finalCheck=Get-LoboEntradas $root $inputFiles
    if($finalCheck.Pendentes -or (ConvertTo-Json -InputObject $finalCheck.Experimentais -Compress) -cne (ConvertTo-Json -InputObject $check.Experimentais -Compress)){
        throw 'REG-IA-09: revisão dos testes mudou durante o empacotamento.'
    }
    $run.Artifacts=@($artifacts | ForEach-Object {
        [ordered]@{Path=[IO.Path]::GetRelativePath($delivery,$_);SHA256=(File-Hash $_)}
    })
    $run.Artifacts | ForEach-Object {"$($_.SHA256)  $($_.Path)"} |
        Set-Content -LiteralPath (Join-Path $delivery 'SHA256SUMS.txt') -Encoding utf8
    $run.State='gerado'
    $run.BuildFinished=Get-Date -Format o
    Write-Json (Join-Path $delivery 'build.json') $run
    @("# $label",'',$resumo,'','## Compilação','',
      "- Somente teste interno. Distribuição bloqueada (REG-IA-09).","- Experimentais aguardando resultado $($check.Experimentais.Count). Ver REG-IA-09.json.","- Alvo $Plataforma, configuração Development.","- Unreal $engineId.","- Commit-base $commit.",
      "- Alterações locais incluídas: $($run.IncludesUncommittedChanges).",
      "- Código interno Android: $(if($android){$androidCode}else{'sem APK nesta entrega'}).",
      '', '## Arquivos','',($run.Artifacts | ForEach-Object { "- "+$_.Path }),
      '', '## Validação','', 'A execução do jogo e o teste em aparelho têm registro próprio.') |
        Set-Content -LiteralPath (Join-Path $delivery 'NOTAS-DA-VERSAO.md') -Encoding utf8
    [IO.Directory]::Move($delivery,$published)
    Write-Host "Versão pronta: $published"
}catch{
    if($delivery -and (Test-Path -LiteralPath $delivery)){
        [string]$_ | Set-Content -LiteralPath (Join-Path $delivery 'FALHA.txt') -Encoding utf8
        if($run){
            $run.State='falhou'
            $run.BuildFinished=Get-Date -Format o
            Write-Json (Join-Path $delivery 'build.json') $run
        }
        Write-Warning "O trabalho e os logs foram preservados em $delivery."
    }
    throw
}finally{
    foreach($key in $environment.Keys){[Environment]::SetEnvironmentVariable($key,$environment[$key],'Process')}
    $lock.Dispose()
}
