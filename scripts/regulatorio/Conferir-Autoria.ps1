#requires -Version 7.3
param([switch]$Gravar)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$root=(Get-Item "$PSScriptRoot/../..").FullName
$art='entregas/07-cenarios3d-personagens-animacoes'
$base='entregas/11-distribuicao-servicos-e-direitos'
$dir="$base/privado/autoria"
function Digest([string]$value){
    [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($value))).Substring(0,16)
}
function Check-PathLocal($path){
    $p=$root
    foreach($part in $path.Split('/')){
        $p=Join-Path $p $part
        if((Test-Path -LiteralPath $p) -and ((Get-Item -Force -LiteralPath $p).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Redirecionamento recusado.'}
    }
}
function Valid-Date($date){
    $d=[datetime]::MinValue
    [datetime]::TryParseExact($date,'yyyy-MM-dd',[cultureinfo]::InvariantCulture,'None',[ref]$d) -and $d -le [datetime]::Today
}
function Get-Review($record,$draft){
    foreach($field in $draft.Keys){
        if(!$record.Contains($field) -or $record[$field] -isnot [string]){return 'Ficha inválida'}
    }
    foreach($field in 'Chave','Arquivo','SHA256','GeracaoLocal'){
        if($record[$field] -cne $draft[$field]){return 'Vínculo divergente'}
    }
    if($record.Decisao -eq 'Revisar'){return 'Revisar'}
    foreach($field in 'Origem','Automacao','DecisoesCriativas','AlteracoesManuais','Responsavel','Evidencia','Revisor'){
        if(!$record[$field].Trim()){return 'Incompleta'}
    }
    if($record.AnteriorSHA256 -and ($record.AnteriorSHA256 -notmatch '^[a-f0-9]{64}$' -or $record.AnteriorSHA256 -eq $draft.SHA256)){return 'Anterior inválido'}
    if(!(Valid-Date $record.DataIntervencao) -or !(Valid-Date $record.DataRevisao) -or $record.DataRevisao -lt $record.DataIntervencao){return 'Datas inválidas'}
    if($record.Decisao -ceq 'Documentada'){return 'Documentada'}
    return 'Revisar'
}
Check-PathLocal $art
Check-PathLocal $dir
Check-PathLocal 'build/regulatorio'
$tracked=git -C $root ls-files -- "$base/privado" build/regulatorio
if($LASTEXITCODE -or $tracked){throw 'Diretório privado no índice ou Git indisponível.'}
foreach($probe in "$dir/AUT-0000000000000000.json",'build/regulatorio/controle.csv'){
    git -C $root check-ignore -q -- $probe
    if($LASTEXITCODE){throw 'Falta exclusão Git.'}
}
$refs=Import-Csv -LiteralPath "$root/$base/geracoes-referencia.csv"
$files=@(Get-ChildItem -LiteralPath "$root/$art" -Recurse -Force | ForEach-Object {
    if($_.Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Link na origem.'}
    if(!$_.PSIsContainer -and $_.Extension -in '.blend','.glb','.fbx'){$_}
})
if(!$files.Count){throw 'Sem modelos para conferir.'}
$old=@{}
if(Test-Path -LiteralPath "$root/$dir"){
    foreach($f in Get-ChildItem -LiteralPath "$root/$dir" -Force -Filter 'AUT-*.json'){
        if($f.Attributes -band [IO.FileAttributes]::ReparsePoint -or $f.PSIsContainer){throw 'Ficha irregular.'}
        $old[$f.BaseName]=$true
    }
}
if($Gravar){[void][IO.Directory]::CreateDirectory("$root/$dir")}
$created=0
$rows=@(foreach($file in $files|Sort-Object FullName){
    $rel=[IO.Path]::GetRelativePath($root,$file.FullName).Replace('\','/')
    $sha=(Get-FileHash -LiteralPath $file.FullName).Hash
    $key='AUT-'+(Digest "$rel|$sha")
    $gen=''
    if($file.Name -eq 'model.glb' -and (Test-Path -LiteralPath "$($file.DirectoryName)/task.json")){
        $task=Get-Content -LiteralPath "$($file.DirectoryName)/task.json" -Raw|ConvertFrom-Json
        $gen='GEN-'+(Digest $task.task_id)
        if(@($refs|Where-Object {$_.Chave -ceq $gen -and $_.Ativo -ceq $file.Directory.Name}).Count -ne 1){$gen='Verificar REG-IA-03'}
    }
    $last=git -C $root log -1 --format=%h -- ":(literal)$rel"
    if($LASTEXITCODE){throw 'Falha ao consultar histórico.'}
    $draft=[ordered]@{Chave=$key;Arquivo=$rel;SHA256=$sha;GeracaoLocal=$gen;AnteriorSHA256='';Origem='';Automacao='';DecisoesCriativas='';AlteracoesManuais='';Responsavel='';DataIntervencao='';Evidencia='';Revisor='';DataRevisao='';Decisao='Revisar'}
    $path="$root/$dir/$key.json"
    if($Gravar -and !(Test-Path -LiteralPath $path)){
        $draft|ConvertTo-Json|Out-File -LiteralPath $path -Encoding utf8 -NoClobber
        $created++
    }
    $state='Sem ficha'
    if(Test-Path -LiteralPath $path){
        $old.Remove($key)
        try{
            $record=Get-Content -LiteralPath $path -Raw|ConvertFrom-Json -AsHashtable
            $state=Get-Review $record $draft
        }catch{$state='Ficha inválida'}
    }
    if($gen -eq 'Verificar REG-IA-03'){$state=$gen}
    [pscustomobject]@{Chave=$key;Arquivo=$rel;SHA256=$sha;GeracaoLocal=$gen;UltimoCommitCaminho=$last;Estado=$state}
})
$pending=@($rows|Where-Object Estado -ne Documentada).Count
$linked=@($rows|Where-Object GeracaoLocal -like 'GEN-*').Count
$history=$old.Count
if($Gravar){
    $out="build/regulatorio/REG-IA-06-$(Get-Date -Format yyyyMMdd-HHmmss-fff)"
    [void][IO.Directory]::CreateDirectory("$root/$out")
    $rows|Export-Csv -LiteralPath "$root/$out/autoria.csv" -NoClobber
    if($history){$old.Keys|Sort-Object|Out-File -LiteralPath "$root/$out/sem-correspondencia.txt" -NoClobber}
    $out
}
"$($rows.Count) versões | $linked vínculos GEN | $created fichas novas | $pending pendências | $history fichas sem versão atual"
if($pending -or $history){exit 2}
exit 0
