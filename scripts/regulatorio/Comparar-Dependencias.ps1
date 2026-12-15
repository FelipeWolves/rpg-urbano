#requires -Version 7.3
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^REG-IA-02-\d{8}-\d{6}-\d{3}$')][string]$Inventario,
    [switch]$Gravar
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$root=(Get-Item "$PSScriptRoot/../..").FullName
$base="$PSScriptRoot/referencia-r18"
$folder="$root/build/regulatorio"
$now="$folder/$Inventario"
$tables='android','gradle','licencas-candidatas','ligacao','manifesto-android','modulos-diretos','plugins-diretos','plugins-por-alvo','windows','triagem-codigo'
function Read-Inventory([string]$dir){
    $summary=Get-Content -LiteralPath "$dir/resumo.txt"
    if($summary[0] -notmatch '^REG-IA-02 \| ([0-9][\w.-]+) \| (.+) \| (\w+) \| Android (\d+)$'){throw 'Identificação inválida'}
    $data=@{Version=$Matches[1];Engine=$Matches[2];Config=$Matches[3];Code=$Matches[4]}
    $scan=@($summary -match '^Triagem local atual:')
    if($scan.Count -ne 1 -or $scan[0] -notmatch '(\d+) ocorrências'){throw 'Resumo de triagem incompleto'}
    $alerts=[int]$Matches[1]
    foreach($name in $tables){
        $path="$dir/$name.csv"
        if($name -eq 'triagem-codigo' -and !$alerts -and !(Test-Path -LiteralPath $path)){
            $data[$name]=@()
            continue
        }
        $rows=@(Import-Csv -LiteralPath $path)
        if(!$rows.Count -or ($name -eq 'triagem-codigo' -and $rows.Count -ne $alerts)){throw "Tabela incompleta: $name"}
        $data[$name]=$rows
    }
    return $data
}
function Get-Signatures($rows){
    foreach($row in $rows){
        # Ignore file offsets. Keep multiplicity, case, version, origin and hashes.
        $row | Select-Object -Property * -ExcludeProperty Linha | ConvertTo-Json -Compress
    }
}
$before=Read-Inventory $base
$after=Read-Inventory $now
$changes=[Collections.Generic.List[object]]::new()
function Register-Difference($table,$event,$value){
    $changes.Add([pscustomobject]@{Tabela=$table;Evento=$event;Registro=$value})
}
foreach($field in 'Engine','Config'){
    if($before[$field] -cne $after[$field]){Register-Difference $field 'alterado' @($before[$field],$after[$field])}
}
foreach($name in $tables){
    $old=$before[$name]
    $new=$after[$name]
    if($old.Count -and $new.Count -and (($old[0].PSObject.Properties.Name -join '|') -cne ($new[0].PSObject.Properties.Name -join '|'))){throw "Esquema divergente: $name"}
    $counts=[Collections.Generic.Dictionary[string,int]]::new([StringComparer]::Ordinal)
    foreach($key in (Get-Signatures $old)){if(!$counts.ContainsKey($key)){$counts[$key]=0};$counts[$key]--}
    foreach($key in (Get-Signatures $new)){if(!$counts.ContainsKey($key)){$counts[$key]=0};$counts[$key]++}
    foreach($key in ($counts.Keys|Sort-Object -CaseSensitive)){
        $delta=$counts[$key]
        if(!$delta){continue}
        $event=if($delta -gt 0){'entrada'}else{'saída'}
        for($i=0;$i -lt [math]::Abs($delta);$i++){Register-Difference $name $event ($key|ConvertFrom-Json)}
    }
}
foreach($row in $after['licencas-candidatas']){
    if($row.SHA256 -notmatch '^[A-Fa-f0-9]{64}$'){Register-Difference 'licencas-candidatas' 'texto ausente' $row.Id}
}
foreach($row in $after.android){
    if($row.Versao -and !$row.LicencaPOM){Register-Difference 'android' 'POM sem licença' $row.Arquivo}
}
$status=if($changes.Count){'REVISAR'}else{'SEM_DIFERENCAS'}
$summary="$status | $($before.Version) (Android $($before.Code)) -> $($after.Version) (Android $($after.Code)) | $($changes.Count) registros"
$groups=@($changes|Group-Object Tabela|ForEach-Object {"$($_.Name)=$($_.Count)"})
if($Gravar){
    $out="$folder/REG-IA-02D-$(Get-Date -Format yyyyMMdd-HHmmss-fff)"
    New-Item -ItemType Directory -Path $out|Out-Null
    [ordered]@{Estado=$status;Base=$before.Version;Inventario=$Inventario;Versao=$after.Version;Android=$after.Code;Alteracoes=$changes} | ConvertTo-Json -Depth 7 | Set-Content -LiteralPath "$out/diferencas.json" -Encoding utf8
    @($summary; $groups) | Set-Content -LiteralPath "$out/resumo.txt" -Encoding utf8
}
$summary
if($groups.Count){$groups -join ' | '}
if($Gravar){"$out/diferencas.json"}
if($changes.Count){exit 2}
exit 0
