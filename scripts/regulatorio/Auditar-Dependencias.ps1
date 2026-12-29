#requires -Version 7.2
[CmdletBinding()]
param(
    [string]$Versao='0.5.56-alfa-candidata-panorama-horizontal-e-noites-do-hub',
    [string]$Unreal=(& "$PSScriptRoot/../unreal/Localizar.ps1"),
    [string]$GradleCache="$HOME/.gradle/caches/modules-2/files-2.1"
)
$ErrorActionPreference='Stop'
$root=(Get-Item -LiteralPath "$PSScriptRoot/../..").FullName
if ($Versao -notmatch '^[0-9][a-z0-9._-]+$') {throw 'Identificador de versão inválido'}
$b="$root/build/versoes/LOBO-$Versao"
$ue='experiments/unreal/RpgEngineProbe'
$engine="$Unreal/Engine"
$tp="$engine/Source/ThirdParty"
function Read-Record($path) {Get-Content -Raw -LiteralPath $path | ConvertFrom-Json}
$meta=Read-Record "$b/build.json"
$snapshot=Read-Record "$b/snapshot.json"
$version=Read-Record "$engine/Build/Build.version"
$label="$($version.MajorVersion).$($version.MinorVersion).$($version.PatchVersion) CL$($version.Changelist)"
if ($meta.Version -ne $Versao -or $snapshot.Revision.Version -ne $Versao -or $meta.Engine -ne $label -or $meta.State -ne 'gerado') {throw 'Manifesto, snapshot ou motor incompatível'}
$stage="$($snapshot.Root)/$ue"
if (!(Test-Path -LiteralPath "$stage/Intermediate/Build")) {throw 'Estágio de compilação indisponível. Não substituir pelo código atual.'}
$project=Read-Record "$stage/RpgEngineProbe.uproject"
$rule="$stage/Source/RpgEngineProbe/RpgEngineProbe.Build.cs"
$inputs=@($snapshot.Files | Where-Object Path -Match '\.(Build\.cs|Target\.cs|uproject)$')
if ($inputs.Count -lt 4) {throw 'Snapshot incompleto'}
foreach ($f in $inputs){
    if ((Get-FileHash -LiteralPath (Join-Path $snapshot.Root $f.Path)).Hash -ne $f.SHA256){throw "Entrada alterada: $($f.Path)"}
}
$apk=@($meta.Artifacts|Where-Object Path -match '\.apk$')
if ($apk.Count -ne 1) {throw 'Esperado um APK'}
$archive=Join-Path $b $apk[0].Path
if ((Get-FileHash -LiteralPath $archive).Hash -ne $apk[0].SHA256) {throw 'APK divergente'}
$out="$root/build/regulatorio/REG-IA-02-$(Get-Date -Format yyyyMMdd-HHmmss-fff)"
New-Item -ItemType Directory -Path $out | Out-Null
function Write-Table($rows,$name) {
    if (!$rows) {throw "Dados ausentes: $name"}
    $rows | Export-Csv -LiteralPath "$out/$name.csv" -Encoding utf8BOM
}
$modules=@()
$editorNext=$false
foreach ($line in Get-Content -LiteralPath $rule){
    if ($line -match 'if\s*\(target.bBuildEditor\)') {$editorNext=$true}
    if ($line -match '(Private|Public)DependencyModuleNames.AddRange'){
        $scope=if($editorNext){'Editor'}else{'Jogo'}
        $visibility=$Matches[1]
        $matchesInLine=[regex]::Matches($line,'"([^"]+)"')
        if (!$matchesInLine.Count){throw 'Revisar sintaxe de AddRange'}
        foreach ($item in $matchesInLine){
            $modules+=[pscustomobject]@{Modulo=$item.Groups[1].Value;Escopo=$scope;Visibilidade=$visibility;Origem='RpgEngineProbe.Build.cs';Motor=$label}
        }
        $editorNext=$false
    }
}
Write-Table $modules 'modulos-diretos'
$receipts=Get-ChildItem "$stage/Binaries" -Recurse -File -Filter *.target | ForEach-Object {Read-Record $_.FullName}
$plugins=@(foreach ($receipt in $receipts){
    if ($receipt.Version.Changelist -ne $version.Changelist){throw 'Recibo de outro motor'}
    foreach($name in $receipt.BuildPlugins){
        [pscustomobject]@{Plugin=$name;Alvo=$receipt.TargetType;Plataforma=$receipt.Platform;Declarado=($name -in $project.Plugins.Name);Motor=$label}
    }
})
Write-Table $plugins 'plugins-por-alvo'
$declared=@($project.Plugins | Where-Object Enabled)
Write-Table ($declared|Select-Object Name,@{n='Alvos';e={$_.TargetAllowList -join ','}},@{n='Plataformas';e={$_.PlatformAllowList -join ','}},@{n='NoRecibo';e={$_.Name -in $plugins.Plugin}}) 'plugins-diretos'
$rsp=Get-ChildItem "$stage/Intermediate/Build/*/*/RpgEngineProbe/$($meta.Configuration)/RpgEngineProbe*.rsp"|Where-Object Name -match '\.(exe|so)\.rsp$'
if (@($rsp).Count -ne 2){throw 'Esperados arquivos de ligação do Windows e Android'}
$link=@(foreach($file in $rsp){
    $platform=if($file.Name -like '*.so.rsp'){'Android'}else{'Win64'}
    $raw=[IO.File]::ReadAllText($file.FullName).Replace('\','/')
    foreach ($m in [regex]::Matches($raw,'(?i)(?:-L"(?<dir>[^"]+)"|"-l(?<lib>[^"]+)"|"(?<win>[^"\r\n]+\.lib)"|/Development/(?<mod>[^/"]+)/[^/"]+?\.(?:o|obj)")')){
        $kind=if($m.Groups['dir'].Success){'Busca'}elseif($m.Groups['mod'].Success){'Modulo'}else{'Biblioteca'}
        $value=($m.Groups['dir'].Value+$m.Groups['lib'].Value+$m.Groups['win'].Value+$m.Groups['mod'].Value) -replace '^.*?/Engine/Source/','' -replace '^.*?/ndk/','NDK/'
        [pscustomobject]@{Plataforma=$platform;Tipo=$kind;Entrada=$value;Origem=$file.Name}
    }
}) | Sort-Object Plataforma,Tipo,Entrada -Unique
Write-Table $link 'ligacao'
$windows=@(Get-ChildItem "$b/Windows" -Recurse -File -Include *.dll,*.exe,*NOTICE*,*LICENSE* | ForEach-Object {
    [pscustomobject]@{Arquivo=[IO.Path]::GetRelativePath($b,$_.FullName);Versao=$_.VersionInfo.FileVersion;SHA256=(Get-FileHash -LiteralPath $_.FullName).Hash}
})
Write-Table $windows 'windows'
$gradle="$stage/Intermediate/Android/arm64/gradle/app"
$merged=@{}
$mergers=Get-ChildItem "$gradle/build/outputs/logs/manifest-merger-*-report.txt" -File
if (@($mergers).Count -eq 1){
    foreach ($m in [regex]::Matches([IO.File]::ReadAllText($mergers.FullName),'\[([\w.-]+:[\w.-]+):(\d[\w.-]*)\]')){
        $key=$m.Groups[1].Value
        if($merged.ContainsKey($key) -and $merged[$key] -ne $m.Groups[2].Value){throw "Versões conflitantes: $key"}
        $merged[$key]=$m.Groups[2].Value
    }
}
$zip=[IO.Compression.ZipFile]::OpenRead($archive)
try {
    $android=@(foreach($entry in $zip.Entries){
        $path=$entry.FullName
        if ($path -notmatch '(^lib/.+\.so$|^classes\d*\.dex$|^META-INF/[^/]+\.version$|^play-services-.+\.properties$|license|notice)'){continue}
        $origin='';$group='';$artifact='';$ver='';$license='';$url=''
        if($path -match '\.(properties|version)$'){
            if($entry.Length -gt 4096){throw "Metadado inesperado: $path"}
            $reader=[IO.StreamReader]::new($entry.Open())
            try {$v=$reader.ReadToEnd().Trim()}finally{$reader.Dispose()}
            if($path -match '^play-services-'){
                $group='com.google.android.gms'
                $artifact=[IO.Path]::GetFileNameWithoutExtension($path)
                $ver=($v|ConvertFrom-StringData).version
            }elseif($path -match '^META-INF/(androidx\.[a-z0-9.-]+)_(.+)\.version$'){
                $group=$Matches[1];$artifact=$Matches[2];$ver=$v
            }elseif($path -match '^META-INF/kotlinx_coroutines_(\w+)\.version$'){
                $group='org.jetbrains.kotlinx';$artifact="kotlinx-coroutines-$($Matches[1])";$ver=$v
            }
            $key=$group+':'+$artifact
            if($ver -match '^\d[\w.-]*$'){
                $origin='APK'
                if($merged[$key] -and $merged[$key] -ne $ver){$origin="APK diverge do manifesto $($merged[$key])"}
            }elseif($merged[$key]){
                $origin='Manifesto Gradle'
                $ver=$merged[$key]
            }else{$origin='Revisar';$ver=''}
            if($group -and "$group$artifact$ver" -match '^[\w.-]+$' -and $ver -match '^\d[\w.-]*$'){
                $base="$GradleCache/$group/$artifact/$ver"
                if(Test-Path -LiteralPath $base){
                    $pom=Get-ChildItem -LiteralPath $base -Recurse -File -Filter "$artifact-$ver.pom"|Select-Object -First 1
                    if($pom){
                        $xml=[xml](Get-Content -LiteralPath $pom.FullName -Raw)
                        $license=$xml.project.licenses.license.name -join ' | '
                        $url=$xml.project.licenses.license.url -join ' | '
                    }
                }
            }
        }
        [pscustomobject]@{Arquivo=$path;OrigemVersao=$origin;Grupo=$group;Artefato=$artifact;Versao=$ver;LicencaPOM=$license;URL=$url}
    })
}finally{$zip.Dispose()}
Write-Table $android 'android'
if($merged.Count){
    $manifest=foreach($key in $merged.Keys|Sort-Object){
        [pscustomobject]@{Componente=$key;Versao=$merged[$key];MetadadoAPK=[bool]($android|Where-Object {($_.Grupo+':'+$_.Artefato) -eq $key})}
    }
    Write-Table $manifest 'manifesto-android'
}
$declarations=foreach($file in Get-ChildItem $gradle -File -Filter *.gradle){
    foreach($match in Select-String -LiteralPath $file.FullName -Pattern '^\s*(implementation|api)\b'){
        [pscustomobject]@{Origem=$file.Name;Linha=$match.LineNumber;Declaracao=$match.Line.Trim()}
    }
}
Write-Table $declarations 'gradle'
$code=@(Get-ChildItem -Path "$root/src","$root/app","$root/include","$root/tools","$root/$ue/Source" -Recurse -File -Include *.cpp,*.h,*.hpp,*.c,*.cs,*.inl,*.cc)
$alerts=@(Select-String -LiteralPath $code.FullName -Pattern '\b(A?GPL|LGPL)(?:[- .v]?\d+)?\b|GNU (?:Affero |Lesser )?General Public License|SPDX-License-Identifier|#pragma\s+comment\s*\(\s*lib|PublicAdditionalLibraries|AddEngineThirdParty|RuntimeDependencies\.Add'|ForEach-Object {
    [pscustomobject]@{Arquivo=[IO.Path]::GetRelativePath($root,$_.Path);Linha=$_.LineNumber;Indicador=$_.Matches[0].Value}
})
if ($alerts.Count){Write-Table $alerts 'triagem-codigo'}
# Preserve the full local evidence separately from any player-facing notices.
$map=Get-Content -LiteralPath "$PSScriptRoot/fontes-licencas.csv" | ConvertFrom-Csv -Delimiter ';'
$records=@(foreach($row in $map){
    $path=Join-Path $tp $row.Fonte
    $hash='';$flag=''
    if(Test-Path -LiteralPath $path -PathType Leaf){
        $hash=(Get-FileHash -LiteralPath $path).Hash
        $flag=([regex]::Matches([IO.File]::ReadAllText($path),'(?i)\b(?:AGPL|LGPL|GPL|GNU (?:Affero |Library |Lesser )?General Public License)\b')|ForEach-Object {$_.Value.ToUpperInvariant()}|Sort-Object -Unique) -join ', '
        $dest=New-Item -ItemType Directory -Path "$out/evidencias/$($row.Id)"
        Copy-Item -LiteralPath $path -Destination "$dest/LICENSE.txt"
        if((Get-FileHash -LiteralPath "$dest/LICENSE.txt").Hash -ne $hash){throw 'Erro de cópia'}
    }
    [pscustomobject]@{Id=$row.Id;Fonte=$row.Fonte;SHA256=$hash;TermosParaRevisao=$flag;Observacao=$row.Observacao}
})
Write-Table $records 'licencas-candidatas'
$summary=@(
    "REG-IA-02 | $Versao | $label | $($meta.Configuration) | Android $($meta.AndroidVersionCode)"
    "Metadados do snapshot verificados: $($inputs.Count). Hash do APK confere."
    "Módulos diretos: $($modules.Count). Plugins declarados ativos: $($declared.Count)."
    $plugins|Group-Object Alvo,Plataforma|ForEach-Object {"Plugins | $($_.Name): $($_.Count)"}
    $link|Group-Object Plataforma,Tipo|ForEach-Object {"Ligação | $($_.Name): $($_.Count)"}
    "Windows: $(@($windows|Where-Object Arquivo -like '*.dll').Count) DLLs."
    "Android: $(@($android|Where-Object Arquivo -like '*.so').Count) SOs, $(@($android|Where-Object Versao).Count) componentes com versão (APK e manifesto), $(@($android|Where-Object LicencaPOM).Count) com licença em POM local."
    "Triagem local atual: $($code.Count) arquivos, $($alerts.Count) ocorrências para revisão."
    "Evidências candidatas: $(@($records|Where-Object SHA256).Count) de $($map.Count)."
    'Revisão comercial pendente. Arquivos de ligação não provam uso de cada símbolo. Avisos e licenças precisam de conferência.'
)
$summary|Set-Content "$out/resumo.txt" -Encoding utf8BOM
$summary
$out
