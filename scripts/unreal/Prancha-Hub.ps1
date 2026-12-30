#requires -Version 7.3
param([Parameter(Mandatory)][ValidatePattern('^(?:Antes|Depois)-\d{8}-\d{6}-\d{3}$')][string]$Antes,
      [Parameter(Mandatory)][ValidatePattern('^Depois-\d{8}-\d{6}-\d{3}$')][string]$Depois)
$ErrorActionPreference='Stop'
if($Antes -eq $Depois){throw 'Escolha duas séries diferentes.'}
$root=(Resolve-Path "$PSScriptRoot/../../build/qa-p2/hub09").Path
$first=Import-Csv "$root/$Antes/registro.csv"
$last=Import-Csv "$root/$Depois/registro.csv"
if($first.Count -ne 8 -or $last.Count -ne 8){throw 'Forneça duas séries completas.'}
$clima=$first[0].Clima
if($clima -notin '0','1','2' -or @(($first+$last)|Where-Object {$_.Clima -ne $clima}).Count){throw 'Compare séries do mesmo clima.'}
$tempo=@('Tempo limpo','Chuva','Tempestade')[[int]$clima]
$rows=foreach($wing in 'Panorama','Left','Center','Right'){
    $title=@{Panorama='Panorama';Left='Biblioteca';Center='Praça e Terminal';Right='Arena e Pub'}[$wing]
    foreach($period in 2,4){
        $name="$wing-$period-$clima.png"
        foreach($set in $Antes,$Depois){
            $data=if($set -eq $Antes){$first}else{$last}
            $row=@($data|Where-Object {$_.Ala -eq $wing -and $_.Periodo -eq $period})
            if($row.Count -ne 1 -or $row[0].Reduzido -ne 'False' -or $row[0].Ombro -eq 'True' -or
                $row[0].SemPlacas -eq 'True' -or $row[0].Detalhe -eq '0' -or $row[0].Detalhe -eq '1' -or
                (Get-FileHash -LiteralPath "$root/$set/$name").Hash -ne $row[0].Imagem){throw "Rever $set/$name"}
        }
        $time=if($period -eq 2){'Dia'}else{'Noite'}
        "<section><h2>$title · $time</h2><div><a href='../$Antes/$name'><span>Antes</span><img alt='Antes' src='../$Antes/$name'></a><a href='$name'><span>Depois</span><img alt='Depois' src='$name'></a></div></section>"
    }
}
$out="$root/$Depois/comparar.html"
@"
<!doctype html><html lang="pt-BR"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>LOBO · Hub 3D</title>
<style>body{background:#0c1525;color:#e5e9f0;font:16px system-ui;margin:3vw}h1,h2{text-align:center}h2{font-size:18px;margin:42px 0 10px}div{display:flex;gap:12px;justify-content:center}a{min-width:0;text-decoration:none;color:#83dfe9;text-align:center}img{max-width:100%;display:block;margin-top:8px}p{text-align:center;color:#b2bfd2}</style>
<h1>LOBO · Hub 3D</h1><p>Editor Windows · P2-09 · $tempo · $Antes → $Depois · Selecione uma imagem para ampliar.</p>
<p>O trem, o vento e as nuvens podem estar em fases diferentes do movimento.</p>
$($rows -join [Environment]::NewLine)
</html>
"@|Set-Content -LiteralPath $out
$out
