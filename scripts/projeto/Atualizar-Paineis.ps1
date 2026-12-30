#requires -Version 7.3
[CmdletBinding()]
param([switch]$Gravar,[switch]$ParaCommit,[string]$Mensagem='')
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$root=[IO.Path]::GetFullPath("$PSScriptRoot/../..")
$project='docs/projeto'
$reports='docs/relatorios/atuais'
$locale=[Globalization.CultureInfo]::GetCultureInfo('pt-BR')
$changes=[ordered]@{}
$outside=@{}
if($ParaCommit){
    $paths=@(& git -C $root diff --name-only --no-renames)
    if($LASTEXITCODE){throw 'Falha ao conferir edições fora do índice.'}
    foreach($path in $paths){$outside[$path]=$true}
}

function Read-LoboFile([string]$relative) {
    if($ParaCommit -and $outside.ContainsKey($relative)){
        # Ler a parte selecionada sem incorporar rascunhos da árvore de trabalho.
        $lines=@(& git -C $root show ":$relative")
        if($LASTEXITCODE){throw "Falha ao ler $relative no índice."}
        return ($lines -join "`n")+"`n"
    }
    $file=Join-Path $root $relative
    $item=Get-Item -Force -LiteralPath $file
    while($item.FullName -ne $root){
        if($item.Attributes -band [IO.FileAttributes]::ReparsePoint){throw "Redirecionamento em $relative"}
        $item=Get-Item -Force -LiteralPath (Split-Path $item.FullName -Parent)
    }
    [IO.File]::ReadAllText($file).Replace("`r`n","`n")
}
function Set-LoboOutput([string]$relative,[string]$content) {
    $value=$content.Replace("`r`n","`n").TrimEnd()+"`n"
    if((Read-LoboFile $relative) -cne $value){$changes[$relative]=$value}
}
function Get-LoboTable([string]$name,[string]$header,[int]$width) {
    $lines=(Read-LoboFile "$project/$name.md").Split("`n")
    $index=[array]::IndexOf($lines,$header)
    if($index -lt 0 -or $lines[$index+1] -notmatch '^\|---'){throw "Cabeçalho inválido em $name"}
    for($i=$index+2; $i -lt $lines.Count -and $lines[$i].StartsWith('|'); $i++){
        $cells=$lines[$i].Trim('|').Split('|').Trim()
        if($cells.Count -ne $width -or $cells -contains ''){throw "Linha $($i+1) inválida em $name"}
        ,$cells
    }
}
function Format-LoboNumber([decimal]$number){$number.ToString('0.00',$locale)}
function Set-LoboSection($file,$key,$text) {
    # Preserve earlier sections updated in this same pass.
    $source=if($changes.Contains($file)){$changes[$file]}else{Read-LoboFile $file}
    $open="<!-- LOBO:$key -->"
    $close="<!-- /LOBO:$key -->"
    if($source.IndexOf($open) -lt 0 -or $source.IndexOf($close) -lt $source.IndexOf($open) -or
        $source.IndexOf($open) -ne $source.LastIndexOf($open) -or $source.IndexOf($close) -ne $source.LastIndexOf($close)){
        throw "Marcadores $key ausentes ou duplicados em $file"
    }
    $value=$source.Substring(0,$source.IndexOf($open)+$open.Length)+"`n"+$text+"`n"+$source.Substring($source.IndexOf($close))
    Set-LoboOutput $file $value
}

# A nota é editorial. Nem commits, nem contagem de tarefas ou testes atribuem pontos.
$cycle=(Read-LoboFile "$project/ciclo.json") | ConvertFrom-Json
$date=[datetime]::ParseExact($cycle.data,'yyyy-MM-dd',[Globalization.CultureInfo]::InvariantCulture).ToString('dd/MM/yyyy')
$ref=$cycle.revisao
if($ref -cnotmatch '^[a-f0-9]{7,40}$' -or $cycle.pacote -notmatch '^r\d+$'){throw 'Identificação do ciclo inválida'}
$rows=@((Read-LoboFile "$project/medicao.csv") | ConvertFrom-Csv -Delimiter ';')
$weights=20,10,10,7,5,10,12,5,5,5,5,4,1,1
if($rows.Count -ne 14 -or ($rows.Area|Sort-Object -Unique).Count -ne 14){throw 'Esperadas 14 áreas distintas'}
$base=0
$total=0
$detail=for($i=0;$i -lt $rows.Count;$i++){
    $a=$rows[$i]
    foreach($v in $a.Peso,$a.R13,$a.Progresso){
        if($v -cnotmatch '^(100|[1-9]?[0-9])$'){throw "Nota ou peso inválido na linha $($i+2)"}
    }
    if([int]$a.Peso -ne $weights[$i] -or !$a.Area -or !$a.Base -or "$($a.Area)$($a.Base)" -match '\|'){throw "Revisar área $($i+1)"}
    $base+=[int]$a.R13*$weights[$i]
    $total+=[int]$a.Progresso*$weights[$i]
    $delta=([int]$a.Progresso-[int]$a.R13)*$weights[$i]/100
    "| $($a.Area) | $($a.Peso)% | $($a.R13)% | $($a.Progresso)% | $(Format-LoboNumber $delta) pp | $($a.Base) |"
}
if($base -ne 5572 -or ($weights|Measure-Object -Sum).Sum -ne 100){throw 'A base da r13 ou os pesos mudaram'}
$percent="$(Format-LoboNumber ($total/100))%"
$change="$(Format-LoboNumber (($total-$base)/100)) pp"
$rounded=[Math]::Round($total/100,0,[MidpointRounding]::AwayFromZero)
$p1=@(Get-LoboTable 'PRIORIDADE-1' '| ID | Frente da P1 | Entrega local | Evidência técnica | Aceite do jogador | Ainda verificar |' 6)
$p2=@(Get-LoboTable 'PRIORIDADE-2' '| ID | Bloco | Entrega | Estado | Esforço | Dependência ou limite | Critério de aceite | Evidência da P2 |' 8)
$families=@(Get-LoboTable 'MAPA-FAMILIAS-E-PRIORIDADES' '| Sigla | Família | Entregue ou preservado | Próxima conferência ou entrega |' 4)
if($p1.Count -ne 6 -or $p2.Count -ne 13 -or $families.Count -ne 20){throw 'Revisar cobertura das filas e famílias'}
foreach($i in 0..5){
    if($p1[$i][0] -cne ('P1-{0:00}' -f ($i+1)) -or $p1[$i][2] -ne 'Concluída' -or $p1[$i][3] -eq '—'){throw "Revisar entrega P1 na posição $($i+1)"}
}
$queue=for($i=0;$i -lt $p2.Count;$i++){
    $row=$p2[$i]
    if($row[0] -cne ('P2-{0:00}' -f ($i+1)) -or $row[3] -notin 'Planejado','Em curso','Em validação','Bloqueado','Concluído'){throw "Revisar ID ou estado da posição $($i+1)"}
    if($row[3] -in 'Em validação','Concluído' -and $row[7] -in '—','-'){throw "Falta evidência para $($row[0])"}
    [ordered]@{id=$row[0];bloco=$row[1];entrega=$row[2];estado=$row[3];esforco=$row[4];dependencia=$row[5];aceite=$row[6];evidencia=$row[7]}
}
$done=@($queue|Where-Object estado -eq 'Concluído').Count
$active=@($queue|Where-Object estado -eq 'Em curso')
if($active.Count -gt 1){throw 'Há mais de uma frente em curso na P2'}
$validating=@($queue|Where-Object estado -eq 'Em validação')
$next=($active + $validating + @($queue|Where-Object estado -eq 'Planejado')) | Select-Object -First 1
$focus=if(!$active.Count -and $validating.Count -gt 1){
    "Em validação · "+(($validating | ForEach-Object {$_.id}) -join ', ')
}elseif($next){
    $suffix=if($next.estado -eq 'Planejado'){''}else{" ($($next.estado))"}
    "$($next.id) · $($next.entrega)$suffix"
}else{'Conferir validações e bloqueios'}
# A revisão documental segue as entregas. A medição continua no ciclo.json.
$history=Read-LoboFile 'CHANGELOG.md'
$anchor='<!-- LOBO:entregas -->'
if($history.Split($anchor,[StringSplitOptions]::None).Count -ne 2){throw 'Marcador de entregas ausente ou duplicado no histórico'}
if($ParaCommit -and $Gravar){
    $title=($Mensagem -split '[\r\n]')[0].Trim()
    if(!$title -or $title -match '<!--'){throw 'Informe um título de entrega em uma linha.'}
    $head=git -C $root rev-parse HEAD
    if($LASTEXITCODE){throw 'Falha ao identificar a revisão anterior'}
    $today=Get-Date -Format yyyy-MM-dd
    $entry="- **$today** · $title <!-- base $head -->"
    # Uma tentativa interrompida pode ter preparado a linha deste mesmo pai.
    if($history.Contains("<!-- base $head -->")){
        $existing=@($history.Split("`n")|Where-Object {$_.EndsWith("<!-- base $head -->")})
        if($existing.Count -ne 1){throw 'Entrega duplicada para a revisão anterior'}
        $history=$history.Replace($existing[0],$entry)
    }else{
        $history=$history.Replace($anchor,"$anchor`n$entry")
    }
    Set-LoboOutput 'CHANGELOG.md' $history
}
if($history -notmatch '(?m)^- \*\*(\d{4}-\d{2}-\d{2})\*\* · '){throw 'Histórico de entregas sem data'}
$review=[datetime]::ParseExact($Matches[1],'yyyy-MM-dd',$locale)
if($review -lt [datetime]$cycle.data){throw 'A medição é posterior à revisão documental'}
$reviewDate=$review.ToString('dd/MM/yyyy',$locale)
# O resumo usa a fila planejada calculada abaixo.
$blocked=@($queue|Where-Object estado -eq 'Bloqueado').Count
# Derive open checks from the device lists without changing acceptance marks.
$checksPath="$project/VALIDACOES-P1-P2.md"
$topics=[ordered]@{}
$devices='PC','Pixel','S23'
$totals=@(0,0,0)
$topic=$null
foreach($line in (Read-LoboFile $checksPath).Split("`n")){
    if($line -match '^## Como conferir cada ponto'){break}
    if($line -match '^#'){ $topic=$null }
    if($line -match '^#### (PC|Pixel|S23) · (.+)$'){
        $device=$Matches[1]
        $topic=$Matches[2]
        $index=[array]::IndexOf($devices,$device)
        if(!$topics.Contains($topic)){$topics[$topic]=@($null,$null,$null)}
        if($null -ne $topics[$topic][$index]){throw "Assunto duplicado em $device / $topic"}
        $topics[$topic][$index]=0
    }
    if($line -match '^- \[ \] '){
        if(!$topic){throw "Verificação sem tópico em $checksPath"}
        $topics[$topic][$index]++
        $totals[$index]++
    }
}
if(!$topics.Count){throw 'Lista de validações sem tópicos'}
$matrix=@('| Tópico | Windows | Android virtual | S23 Ultra |','|---|---:|---:|---:|')
foreach($name in $topics.Keys){
    $cells=for($i=0;$i -lt 3;$i++){
        $value=$topics[$name][$i]
        if($null -eq $value){'—';continue}
        $anchor=($devices[$i]+' · '+$name).ToLowerInvariant().Replace('·','').Replace(' ','-')
        "[$value](#$anchor)"
    }
    $matrix+="| $name | $($cells -join ' | ') |"
}
$matrix+="| **Total em aberto** | **$($totals[0])** | **$($totals[1])** | **$($totals[2])** |"
$openChecks=($totals | Measure-Object -Sum).Sum
$matrix+="`n**$openChecks verificações pendentes** nos três ambientes."
Set-LoboSection $checksPath 'validacoes' ($matrix -join "`n")

$planned=@($queue | Where-Object estado -eq 'Planejado')
$summaryLines=@("**P2** · $($planned.Count) planejadas, $($active.Count) em curso, $($validating.Count) em validação, $(@($queue | Where-Object estado -eq 'Bloqueado').Count) bloqueadas e $done concluídas.")
if($planned.Count){
    $summaryLines+="`n**Próxima implementação planejada** · $($planned[0].id) · $($planned[0].entrega) ($($planned[0].esforco))."
    $summaryLines+="`n| Esforço das frentes planejadas | Quantidade | Entregas |"
    $summaryLines+='|---|---:|---|'
    foreach($size in 'Médio','Grande','Muito grande','Por cena'){
        $group=@($planned | Where-Object esforco -eq $size)
        if($group.Count){$summaryLines+="| $size | $($group.Count) | $(($group | ForEach-Object {"$($_.id) · $($_.entrega)"}) -join ' / ') |"}
    }
    if(@($planned | Where-Object esforco -notin @('Médio','Grande','Muito grande','Por cena')).Count){throw 'Revisar categorias de esforço da P2'}
}
Set-LoboSection "$project/PLANO-PRIORIDADES.md" 'esforco' ($summaryLines -join "`n")
$sections=@('README.md','docs/README.md',"$project/ESTADO.md","$project/PRIORIDADE-1.md","$project/PRIORIDADE-2.md",
    "$project/TAREFAS.md","$project/PENDENCIAS.md","$project/2026-11-29_fila-tecnica-por-blocos_v01.md",
    "$project/MAPA-FAMILIAS-E-PRIORIDADES.md","$project/PLANO-PRIORIDADES.md","$project/FILA-DESENVOLVIMENTO-INDEPENDENTE.md",
    'docs/batalhas/PAINEL-BLOCOS.md','entregas/NECESSIDADES-ATUAIS.md')
foreach($file in $sections){
    $dir=switch($file){
        'README.md' {'docs/projeto/'}
        'docs/README.md' {'projeto/'}
        'docs/batalhas/PAINEL-BLOCOS.md' {'../projeto/'}
        'entregas/NECESSIDADES-ATUAIS.md' {'../docs/projeto/'}
        default {''}
    }
    $lines=@(
        "> Revisão documental $reviewDate · Medição de $date · **Demo estimada em [$percent]($($dir)PROGRESSO-GERAL.md)** · $($cycle.pacote) $($cycle.maturidade)."
        "> [P1]($($dir)PRIORIDADE-1.md) com 6/6 ajustes locais entregues e retestes pendentes. [P2]($($dir)PRIORIDADE-2.md) com $done/13 concluídas. **$focus**."
    )
    if($file -in "$project/ESTADO.md","$project/PRIORIDADE-1.md","$project/PRIORIDADE-2.md"){
        $lines+="> P2 · $($validating.Count) em validação, $($active.Count) em curso, $($planned.Count) planejadas e $blocked bloqueadas. [Verificações abertas](VALIDACOES-P1-P2.md) · Windows $($totals[0]), Pixel $($totals[1]), S23 $($totals[2]). [Entregas](../../CHANGELOG.md)"
    }
    if($file.EndsWith('/TAREFAS.md')){
        $lines+="`n## Acompanhamento da P2`n"
        $lines+='| ID | Bloco | Entrega | Estado | Esforço |'
        $lines+='|---|---|---|---|---|'
        $lines+=@($queue|ForEach-Object {"| $($_.id) | $($_.bloco) | $($_.entrega) | $($_.estado) | $($_.esforco) |"})
    }
    if(($lines -join ' ') -match 'System\.Collections'){throw "Contagem inválida em $file"}
    Set-LoboSection $file 'resumo' ($lines -join "`n")
}
$summary=@(
    "**$date · $percent da primeira demo integrada** (cerca de $rounded%). Variação de **$change** desde os 55,72% da r13. Revisão técnica de referência ``$ref``."
    ''
    '| Área | Peso | r13 | Atual | Variação ponderada | Evidência ou limite |'
    '|---|---:|---:|---:|---:|---|'
)+$detail+@(
    "| **Demo** | **100%** | **55,72%** | **$percent** | **$change** | Estimativa de maturidade. |"
    ''
    "A [P1](PRIORIDADE-1.md) entregou os ajustes locais. A [P2](PRIORIDADE-2.md) tem $done/13 frentes concluídas. O pacote $($cycle.pacote) mantém sua identificação original."
)
Set-LoboSection "$project/PROGRESSO-GERAL.md" 'medicao' ($summary -join "`n")

$areas=@($rows|ForEach-Object {[ordered]@{Area=$_.Area;Peso=[int]$_.Peso;Progresso=[int]$_.Progresso;Base=$_.Base}})
$status=@($families|ForEach-Object {[ordered]@{sigla=$_[0];nome=$_[1];agora=$_[2];ajustes=$_[3]}})
if(($status.sigla|Sort-Object -Unique).Count -ne 20){throw 'Famílias repetidas'}
$progress=[ordered]@{date=$cycle.data;scope='Primeira demo integrada';source_commit=$ref;package=$cycle.pacote;stage=$cycle.maturidade
    weighted_percent=$total/100;rounded_percent=$rounded;baseline_r13=$base/100;delta_pp=($total-$base)/100;areas=$areas}
$map=[ordered]@{date=$cycle.data;global_demo_estimate=$total/100;family_estimates_not_additive=$true;families=$status;p2=$queue}
Set-LoboOutput "$reports/PROGRESSO-GERAL.json" ($progress|ConvertTo-Json -Depth 6)
Set-LoboOutput "$reports/MAPA-FAMILIAS.json" ($map|ConvertTo-Json -Depth 6)
Set-LoboOutput "$reports/PROGRESSO-AREAS.csv" (($areas|ForEach-Object {[pscustomobject]$_}|ConvertTo-Csv) -join "`n")

# Validar todos os documentos antes de escrever. Nenhum caminho vem dos dados.
if($ParaCommit){
    foreach($file in $changes.Keys){
        if($outside.ContainsKey($file)){throw "Painel com edição não selecionada: $file. Preserve a seleção e revise."}
    }
    if($Gravar -and $changes.Count){
        $outputs=@($changes.Keys)
        & git -C $root diff --quiet -- @outputs
        if($LASTEXITCODE){throw 'Saídas alteradas durante a revisão.'}
    }
}
if($Gravar){
    foreach($file in $changes.Keys){
        [IO.File]::WriteAllText((Join-Path $root $file),$changes[$file],[Text.UTF8Encoding]::new($false))
    }
}
if($ParaCommit -and $Gravar){
    ConvertTo-Json -InputObject @($changes.Keys) -Compress
    exit 0
}
"Demo $percent ($change) | 14 áreas | 20 famílias | P1 6/6 local | P2 $done/13 | $focus"
if($changes.Count -gt 0 -and !$Gravar){
    "$($changes.Count) divergências. Revise as fontes e use -Gravar se apropriado."
    $changes.Keys
    exit 2
}
"$($changes.Count) arquivos atualizados."
exit 0
