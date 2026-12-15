#requires -Version 7.3
[CmdletBinding()]
param([switch]$Gravar)
$ErrorActionPreference='Stop'
$root=(Get-Item -LiteralPath "$PSScriptRoot/../..").FullName
$area='entregas/11-distribuicao-servicos-e-direitos'
$private="$area/privado/geracoes"
$baseline="$root/$area/geracoes-referencia.csv"
function Get-Digest([string]$text){
    [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($text)))
}
function Read-JsonLocal($path){
    try {Get-Content -Raw -LiteralPath $path|ConvertFrom-Json -ErrorAction Stop}
    catch {throw 'Registro JSON inválido. Revise a fonte local sem publicar seu conteúdo.'}
}
$expected=@{}
if(Test-Path -LiteralPath $baseline){
    foreach($row in Import-Csv -LiteralPath $baseline){
        if(!$row.Chave -or $expected.ContainsKey($row.Chave)){throw 'Referência sem chave ou duplicada'}
        $expected[$row.Chave]=$row
    }
    if(!$expected.Count){throw 'Referência vazia'}
}
if($Gravar){
    foreach($path in "$private/controle.json",'build/regulatorio/controle.json'){
        git -C $root check-ignore -q -- $path
        if($LASTEXITCODE -ne 0){throw 'Proteção Git ausente para evidências locais'}
    }
    $tracked=git -C $root ls-files -- "$area/privado" 'build/regulatorio'
    if($LASTEXITCODE -or $tracked){throw 'Confira a exclusão Git dos dados privados'}
}
$seen=@{}
$summaryRows=[Collections.Generic.List[object]]::new()
$reports=[Collections.Generic.List[object]]::new()
$failures=[Collections.Generic.List[string]]::new()
$fields='PlanoNaData','TermosNaData','RefComprovante','RefPermissaoEntradas','Responsavel'
$pending=0
$total=0
$files=@(foreach($scope in 'entregas','assets','data','experiments/unreal/RpgEngineProbe/Content'){
    Get-ChildItem -LiteralPath "$root/$scope" -Recurse -File -Filter task.json -Force |
        Where-Object {$_.Directory.Parent.Name -eq 'tripo-out' -and !$_.FullName.StartsWith([IO.Path]::GetFullPath("$root/$area/privado/"),[StringComparison]::OrdinalIgnoreCase)}
})
foreach($file in ($files|Sort-Object FullName)){
    $task=Read-JsonLocal $file.FullName
    if($task.task_id -notmatch '^[a-f0-9]{8}(-[a-f0-9]{4}){3}-[a-f0-9]{12}$'){throw 'ID de tarefa inválido'}
    $key='GEN-'+(Get-Digest $task.task_id).Substring(0,16)
    if($seen.ContainsKey($key)){throw "Tarefa duplicada $key"}
    $seen[$key]=$true
    $rel=[IO.Path]::GetRelativePath($root,$file.FullName).Replace('\','/')
    $raw=[System.Text.Json.JsonDocument]::Parse([IO.File]::ReadAllText($file.FullName),[System.Text.Json.JsonDocumentOptions]::new())
    try{$date=$raw.RootElement.GetProperty('created_at').GetString()}finally{$raw.Dispose()}
    if($date -notmatch '(Z|[+-]\d\d:\d\d)$'){throw "Fuso não informado em $key"}
    $utc=[DateTimeOffset]::Parse($date,[Globalization.CultureInfo]::InvariantCulture).UtcDateTime.ToString('o')
    $inputs=@($task.input.files|Where-Object {$_ -and $_.object.key})
    $prompt=[bool]$task.input.prompt
    if($task.status -ne 'success' -or !$task.files -or (!$inputs.Count -and !$prompt)){$failures.Add("$key registro incompleto")}
    $inHash=Get-Digest ($task.input|ConvertTo-Json -Depth 30 -Compress)
    $outputs=@(foreach($name in ($task.files|Sort-Object)){
        if($name -notmatch '^[a-zA-Z0-9_-][a-zA-Z0-9_.-]*$'){throw "Nome de saída inválido em $key"}
        $path=Join-Path $file.DirectoryName $name
        $hash=$null
        if(Test-Path -LiteralPath $path -PathType Leaf){
            $item=Get-Item -LiteralPath $path -Force
            if($item.Length -gt 0 -and !$item.LinkType){$hash=(Get-FileHash -LiteralPath $path).Hash}
        }
        if(!$hash){$failures.Add("$key saída ausente, vazia ou vinculada")}
        $total++
        [ordered]@{Arquivo=$name;SHA256=$hash}
    })
    $outHash=Get-Digest (ConvertTo-Json -InputObject $outputs -Compress)
    $model=$task.input.model_version
    if($model -notmatch '^[a-z0-9._-]+$' -or $task.type -notmatch '^[a-z0-9_]+$'){throw "Tipo ou modelo inválido em $key"}
    $spec=[pscustomobject][ordered]@{Chave=$key;Ativo=$file.Directory.Name;CriacaoUTC=$utc;Ferramenta='Tripo';Modelo=$model;Tipo=$task.type;Vistas=$inputs.Count;EntradaSHA256=$inHash;Saidas=$outputs.Count;SaidasSHA256=$outHash}
    $summaryRows.Add($spec)
    $ref=$expected[$key]
    if(!$ref){$failures.Add("$key sem referência")}
    else{
        foreach($prop in $spec.PSObject.Properties){
            if([string]$prop.Value -cne [string]$ref.($prop.Name)){$failures.Add("$key mudou $($prop.Name)")}
        }
    }
    $record="$root/$private/$key.json"
    $proof=$null
    if(Test-Path -LiteralPath $record){
        $proof=Read-JsonLocal $record
        if($proof.Chave -cne $key -or $proof.Tarefa -cne $task.task_id -or $proof.EntradaSHA256 -cne $inHash -or $proof.SaidasSHA256 -cne $outHash -or ([DateTimeOffset]$proof.CriacaoUTC).UtcDateTime.ToString("o") -cne $utc -or $proof.Modelo -cne $model -or $proof.Tipo -cne $task.type -or $proof.Ferramenta -cne "Tripo" -or $proof.Fonte -cne $rel){
            $failures.Add("$key ficha divergente")
            $proof=$null
        }
    }
    $missing=@($fields|Where-Object {[string]::IsNullOrWhiteSpace($proof.$_)})
    if($missing.Count){$pending++}
    $reports.Add([ordered]@{Chave=$key;Fonte=$rel;EntradaSHA256=$inHash;PromptPresente=$prompt;Vistas=$inputs.Count;Arquivos=$outputs;CamposPendentes=$missing})
    if($Gravar -and !(Test-Path -LiteralPath $record)){
        [void][IO.Directory]::CreateDirectory("$root/$private")
        $draft=[ordered]@{Chave=$key;Tarefa=$task.task_id;Fonte=$rel;CriacaoUTC=$utc;Ferramenta='Tripo';Modelo=$model;Tipo=$task.type;EntradaSHA256=$inHash;SaidasSHA256=$outHash}
        foreach($field in $fields){$draft[$field]=''}
        $draft|ConvertTo-Json|Out-File -LiteralPath $record -NoClobber -Encoding utf8
    }
}
foreach($key in $expected.Keys){if(!$seen.ContainsKey($key)){$failures.Add("$key tarefa ausente")}}
if(!$seen.Count){$failures.Add('Nenhuma geração local disponível')}
$lines=@("REG-IA-03 | $($seen.Count) tarefas | $total saídas declaradas | $($failures.Count) alertas técnicos | $pending fichas incompletas"
    'Revisão humana obrigatória. Sem autorização automática de uso ou distribuição.')
if($Gravar){
    $folder="$root/build/regulatorio/REG-IA-03-$(Get-Date -Format yyyyMMdd-HHmmss-fff)"
    New-Item -ItemType Directory -Path $folder|Out-Null
    $summaryRows|Export-Csv -LiteralPath "$folder/referencia-candidata.csv" -Encoding utf8
    [ordered]@{Geracoes=$reports;Alertas=$failures}|ConvertTo-Json -Depth 8|Set-Content -LiteralPath "$folder/geracoes.json"
    $lines|Set-Content -LiteralPath "$folder/resumo.txt"
    $folder
}
$lines
$failures|Select-Object -First 3
if($failures.Count -or $pending){exit 2}
exit 0
