#requires -Version 7.2
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$root = (Get-Item -LiteralPath "$PSScriptRoot/../..").FullName
$project = 'experiments/unreal/RpgEngineProbe/Content'
$roots = @('assets','data','entregas',$project)
$editable = '.blend','.psd','.kra','.xcf','.ora','.afphoto','.ai','.svg'
$private = 'entregas/11-distribuicao-servicos-e-direitos/privado'
function Get-LocalPath($file) {
    [IO.Path]::GetRelativePath($root,$file.FullName).Replace('\','/')
}
function Read-GitLines {
    $lines = & git -C $root -c core.quotepath=false @args
    if ($LASTEXITCODE) { throw 'Falha ao consultar o Git local.' }
    $lines
}
function Get-HeadHash([string]$oid) {
    # Read binary objects without PowerShell text conversion. Recognize LFS pointers.
    $start = [Diagnostics.ProcessStartInfo]::new('git',"cat-file blob $oid")
    $start.WorkingDirectory = $root
    $start.Environment['GIT_NO_LAZY_FETCH']='1'
    $start.RedirectStandardOutput = $true
    $start.UseShellExecute = $false
    $process = [Diagnostics.Process]::Start($start)
    try {
        $stream = $process.StandardOutput.BaseStream
        $prefix = [byte[]]::new(512)
        $size = 0
        while ($size -lt $prefix.Length) {
            $n = $stream.Read($prefix,$size,$prefix.Length-$size)
            if (!$n) { break }
            $size += $n
        }
        $sha = [Security.Cryptography.IncrementalHash]::CreateHash('SHA256')
        try {
            $sha.AppendData($prefix,0,$size)
            $buffer = [byte[]]::new(65536)
            while (($n = $stream.Read($buffer,0,$buffer.Length)) -gt 0) { $sha.AppendData($buffer,0,$n) }
            $process.WaitForExit()
            if ($process.ExitCode) { throw "Objeto Git indisponível: $oid" }
            if ([Text.Encoding]::ASCII.GetString($prefix,0,$size) -match '^version https://git-lfs.github.com/spec/v1\r?\noid sha256:([a-f0-9]{64})') {
                return $Matches[1].ToUpperInvariant()
            }
            [Convert]::ToHexString($sha.GetHashAndReset())
        } finally { $sha.Dispose() }
    } finally { $process.Dispose() }
}
$commit = Read-GitLines rev-parse HEAD
$tracked = @{}
Read-GitLines ls-files -- $roots | ForEach-Object { $tracked[$_]=$true }
$resources = @{}
(Get-Content -LiteralPath "$root/data/presentation/hub-resources.json" -Raw | ConvertFrom-Json).Resources |
    ForEach-Object { $resources[$_.Path]=$_ }
$files = foreach ($scope in $roots) {
    Get-ChildItem -LiteralPath "$root/$scope" -File -Force -Recurse | Where-Object {
        $relative = Get-LocalPath $_
        $relative -notlike "$private/*" -and $_.Extension -notin '.blend1','.tmp','.log' -and
        ($scope -eq $project -or $_.Extension -in ($editable + @('.png','.jpg','.jpeg','.webp','.tga','.exr','.tif','.tiff','.bmp','.gif','.hdr','.dds','.fbx','.glb','.gltf','.obj','.stl','.abc','.wav','.ogg','.mp3','.flac','.m4a','.mp4','.mov','.webm','.ttf','.otf','.rpgmanifest','.uasset','.umap')) -or
        ($scope -eq 'data' -and $_.Extension -eq '.json') -or $_.Name -match '^(task\.json|manifesto\.md|.*OFL\.txt|license.*\.txt|Historia inicial.*\.txt)$')
    }
}
$evidence = @{}
$tasks = @(foreach ($file in $files | Where-Object Name -eq 'task.json') {
    $path = Get-LocalPath $file
    $task = Get-Content -LiteralPath $file.FullName -Raw | ConvertFrom-Json
    if (!$task.task_id) { throw "Registro sem ID: $path" }
    $missing = @()
    foreach ($name in $task.files) {
        if ($name -ne [IO.Path]::GetFileName($name)) { throw "Revisar caminho em $path" }
        $key = $path.Substring(0,$path.LastIndexOf('/')+1)+$name
        if (!(Test-Path -LiteralPath "$root/$key" -PathType Leaf)) { $missing += $name }
        $evidence[$key] = $task.task_id
    }
    [pscustomobject]@{Registro=$path; Tarefa=$task.task_id; Tipo=$task.type; Criacao=$task.created_at
        PromptPresente=[bool]$task.input.prompt; Ausentes=$missing -join ' | '; LicencaComercial='Conferir plano e termos da geração'}
})
$assets = @(foreach ($file in $files | Sort-Object FullName) {
    $path = Get-LocalPath $file
    $hash = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
    if (!$hash) { throw "Falha ao calcular SHA-256 de $path" }
    $key = $path -replace "^$project/Presentation/",''
    $record = $resources[$key]
    $manifest = if (!$record) {'Sem vínculo nesse catálogo'} elseif ($record.SHA256 -eq $hash) {'Confere'} else {'Divergente'}
    [pscustomobject]@{Caminho=$path; Tipo=$file.Extension; Bytes=$file.Length; SHA256=$hash
        EmContent=$path.StartsWith("$project/"); Editavel=$file.Extension -in $editable
        NoIndiceGit=$tracked.ContainsKey($path); TarefaTripo=$evidence[$path]
        CatalogoHub=$manifest; LicencaDeclarada=$record.License}
})
$byHash = $assets | Group-Object SHA256 -AsHashTable -AsString
$byPath = @{}
foreach ($asset in $assets) { $byPath[$asset.Caminho]=$asset }
$history = @(foreach ($line in Read-GitLines ls-tree -r HEAD -- entregas) {
    if ($line -notmatch '^\d+ blob ([0-9a-f]+)\t(.+)$') { continue }
    $oid=$Matches[1]; $path=$Matches[2]
    if ([IO.Path]::GetExtension($path) -notin $editable -or $path -like "$private/*") { continue }
    $hash=Get-HeadHash $oid
    $same=@($byHash[$hash] | Where-Object Editavel | ForEach-Object Caminho)
    $state=if ($byPath[$path].SHA256 -eq $hash) {'Idêntico'} elseif ($byPath[$path]) {'Modificado'} elseif ($same.Count) {'Realocado idêntico'} else {'Sem cópia idêntica'}
    [pscustomobject]@{Anterior=$path; SHA256=$hash; Estado=$state; Copias=$same -join ' | '}
})
$checks = @(foreach ($key in $resources.Keys | Sort-Object) {
    foreach ($path in $key,"$project/Presentation/$key") {
        $state=if ($byPath[$path]) {$byPath[$path].CatalogoHub} else {'Ausente'}
        [pscustomobject]@{Caminho=$path; Estado=$state; Declaracao=$resources[$key].License}
    }
})
$report = Join-Path $root ('build/regulatorio/REG-IA-01-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $report | Out-Null
$assets | Export-Csv "$report/ativos.csv" -Encoding utf8BOM
$history | Export-Csv "$report/editaveis-git.csv" -Encoding utf8BOM
$tasks | Export-Csv "$report/geracoes.csv" -Encoding utf8BOM
$checks | Export-Csv "$report/catalogo-hub.csv" -Encoding utf8BOM
$extras = @($assets | Where-Object { $_.Editavel -and $_.SHA256 -notin $history.SHA256 })
$extras | Select-Object Caminho,SHA256,NoIndiceGit | Export-Csv "$report/editaveis-adicionais.csv" -Encoding utf8BOM
$summary = @(
    "Editáveis sem correspondência no HEAD de entregas: $($extras.Count)"
    "REG-IA-01 | HEAD $commit | arquivos locais, inclusive alterações sem commit"
    "Inventário: $($assets.Count) arquivos, $(@($assets | Where-Object EmContent).Count) em Content"
    "Editáveis encontrados: $(@($assets | Where-Object Editavel).Count)"
    $history | Group-Object Estado | ForEach-Object { "Editáveis do HEAD | $($_.Name): $($_.Count)" }
    "Registros de geração: $($tasks.Count), com prompt: $(@($tasks | Where-Object PromptPresente).Count)"
    "Registros com arquivos ausentes: $(@($tasks | Where-Object Ausentes).Count)"
    $checks | Group-Object Estado | ForEach-Object { "Catálogo do Hub | $($_.Name): $($_.Count)" }
    'Conferência de integridade. Autoria, licença comercial e vínculo entre fonte e recurso compilado exigem revisão.'
)
$summary | Set-Content "$report/resumo.txt" -Encoding utf8BOM
$summary
$report
