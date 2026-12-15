#requires -Version 7.3
[CmdletBinding()]
param([ValidatePattern('^[a-zA-Z0-9][a-zA-Z0-9_-]{0,59}\.txt$')][string]$Rascunho,[switch]$Gravar)
$ErrorActionPreference='Stop'
$root=(Get-Item -LiteralPath "$PSScriptRoot/../..").FullName
$area='entregas/11-distribuicao-servicos-e-direitos'
$private="$root/$area/privado"
$rules=Get-Content -Raw -LiteralPath "$PSScriptRoot/regras-prevencao.json"|ConvertFrom-Json
if(!$rules.nomes -or !$rules.expressoes -or !$rules.ferramentasCodigo){throw 'Regras incompletas'}
function Get-TextHash([string]$value){
    [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($value)))
}
function Convert-ForReview([string]$value){
    $plain=$value.Normalize([Text.NormalizationForm]::FormKD).ToLowerInvariant() -replace '[\p{Mn}\p{Cf}]',''
    return ($plain -replace '[^\p{L}\p{Nd}]+',' ').Trim()
}
function Read-PrivateJson($file){
    try{Get-Content -LiteralPath $file -Raw | ConvertFrom-Json -ErrorAction Stop}
    catch{throw 'JSON de revisão inválido. Verifique localmente sem publicar seu conteúdo.'}
}
$checks=[Collections.Generic.List[object]]::new()
$issues=[Collections.Generic.List[string]]::new()
function Add-Review($id,$kind,[string]$content,[bool]$images){
    $normal=Convert-ForReview $content
    $signals=@(
        if(!$normal -and !$images){'texto ausente'}
        if($images){'conferir imagens e permissões'}
        foreach($term in $rules.nomes){
            $key=(Convert-ForReview $term).Replace(' ','')
            if($normal.Replace(' ','').Contains($key)){'nome cadastrado';break}
        }
        foreach($term in $rules.expressoes){
            if((" $normal ").Contains(" $(Convert-ForReview $term) ")){'referência de estilo ou reprodução';break}
        }
        if($content -match '(?i)https?://|www\.|@[\p{L}\d_]+|[©®™]'){'link, perfil ou marca'}
    )
    if($signals.Count){$issues.Add("$id | $($signals -join ', ')")}
    $checks.Add([pscustomobject]@{Id=$id;Origem=$kind;TextoSHA256=if($content){Get-TextHash $content}else{$null};Sinais=$signals})
}
$draftDir="$private/prompts"
$drafts=@()
if($Rascunho){
    $d=Get-Item -Force -LiteralPath "$draftDir/$Rascunho"
    if($d.PSIsContainer){throw 'Esperado um arquivo TXT'}
    $drafts=@($d)
}elseif(Test-Path -LiteralPath $draftDir){
    $drafts=@(Get-ChildItem -LiteralPath $draftDir -File -Force -Filter '*.txt'|Sort-Object Name)
}
foreach($d in $drafts){
    if($d.LinkType -or $d.Length -gt 1MB){throw 'Use um TXT local de até 1 MB'}
    $text=[IO.File]::ReadAllText($d.FullName,[Text.UTF8Encoding]::new($false,$true))
    Add-Review ('TXT-'+(Get-TextHash $d.Name).Substring(0,12)) 'rascunho' $text $false
}
$codeCount=0
$code=[Collections.Generic.List[object]]::new()
$filters=[Collections.Generic.List[object]]::new()
if(!$Rascunho){
    $known=@{}
    foreach($entry in Import-Csv -LiteralPath "$root/$area/geracoes-referencia.csv"){$known[$entry.Chave]=$false}
    if(!$known.Count){throw 'Referência de gerações vazia'}
    $project='experiments/unreal/RpgEngineProbe'
    foreach($scope in 'entregas','assets','data',"$project/Content"){
        foreach($f in Get-ChildItem -LiteralPath "$root/$scope" -Filter task.json -Recurse -Force -File){
            if($f.Directory.Parent.Name -ne 'tripo-out' -or $f.FullName.StartsWith([IO.Path]::GetFullPath("$private/"),[StringComparison]::OrdinalIgnoreCase)){continue}
            $task=Read-PrivateJson $f.FullName
            if(!$task.task_id){throw 'Tarefa sem identificação'}
            $id='GEN-'+(Get-TextHash $task.task_id).Substring(0,16)
            if(!$known.ContainsKey($id)){$issues.Add("$id | nova tarefa")}
            elseif($known[$id]){$issues.Add("$id | tarefa duplicada")}
            $known[$id]=$true
            Add-Review $id 'historico' $task.input.prompt ([bool]$task.input.files)
        }
    }
    foreach($id in $known.Keys){if(!$known[$id]){$issues.Add("$id | tarefa ausente")}}
    $patterns=[ordered]@{
        licenca='\b(?:A?GPL|LGPL)(?:[- .v]?\d+(?:\.\d+)?)?\b|GNU (?:Affero |Lesser )?General Public License|SPDX-License-Identifier|licensed under|public domain'
        origem='(?:github\.com|gitlab\.com|stackoverflow\.com|raw\.githubusercontent\.com|gist\.github\.com)/|\b(?:copied|adapted|ported|copiado|adaptado)\s+(?:from|de|do|da)\b'
    }
    foreach($scope in 'src','app','include','tools',"$project/Source","$project/Plugins"){
        if(!(Test-Path -LiteralPath "$root/$scope")){continue}
        foreach($file in Get-ChildItem -LiteralPath "$root/$scope" -Recurse -File){
            if($file.Extension -notin '.h','.hpp','.c','.cc','.cpp','.cs','.inl','.cxx','.hxx','.m','.mm','.java','.kt' -or $file.FullName -match '[/\\](Intermediate|Binaries|Saved)[/\\]'){continue}
            $codeCount++
            foreach($key in $patterns.Keys){
                foreach($hit in Select-String -LiteralPath $file.FullName -Pattern $patterns[$key]){
                    $code.Add([ordered]@{Arquivo=[IO.Path]::GetRelativePath($root,$file.FullName);Linha=$hit.LineNumber;Regra=$key})
                }
            }
        }
    }
    if(!$codeCount){throw 'Nenhum código encontrado'}
    if($code.Count){$issues.Add("Código | $($code.Count) linhas para revisão")}
    $evidence=@()
    if(Test-Path -LiteralPath "$private/filtros-codigo.json"){
        $evidence=@(Read-PrivateJson "$private/filtros-codigo.json")
    }
    foreach($tool in $rules.ferramentasCodigo){
        $rows=@($evidence|Where-Object ferramenta -eq $tool)
        $date=[datetime]::MinValue
        $ok=$rows.Count -eq 1 -and $rows[0].estado -eq 'bloqueio-ativo' -and
            $rows[0].referencia -match '^[a-zA-Z0-9_-]{3,64}$' -and
            [datetime]::TryParseExact([string]$rows[0].data,'yyyy-MM-dd',[cultureinfo]::InvariantCulture,[Globalization.DateTimeStyles]::None,[ref]$date) -and $date -le [datetime]::Today
        $filters.Add([ordered]@{Ferramenta=$tool;DeclaracaoPreenchida=$ok})
        if(!$ok){$issues.Add("$tool | confirmar filtro de código público")}
    }
}
$lines=@("REG-IA-04 | $($checks.Count) entradas, $($drafts.Count) rascunhos | $codeCount arquivos de código | $($code.Count) ocorrências no código | $($issues.Count) pendências"
    'Triagem local. Revisão humana obrigatória antes de gerar. Nenhuma ferramenta externa acionada.')
if($Gravar){
    git -C $root check-ignore -q -- build/regulatorio/controle.json
    if($LASTEXITCODE){throw 'Relatórios sem exclusão Git'}
    $out="$root/build/regulatorio/REG-IA-04-$(Get-Date -Format yyyyMMdd-HHmmss-fff)"
    New-Item -ItemType Directory -Path $out|Out-Null
    [ordered]@{Entradas=$checks;Codigo=$code;Filtros=$filters;Pendencias=$issues}|ConvertTo-Json -Depth 6|Set-Content -LiteralPath "$out/revisao.json"
    $lines|Set-Content -LiteralPath "$out/resumo.txt"
    $out
}
$lines
$issues|Select-Object -First 6
if($issues.Count){exit 2}
exit 0
