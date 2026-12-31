#requires -Version 7.3
param([Parameter(Mandatory)][ValidatePattern('^(?:Antes|Depois)-\d{8}-\d{6}-\d{3}$')][string]$Antes,
      [Parameter(Mandatory)][ValidatePattern('^Depois-\d{8}-\d{6}-\d{3}$')][string]$Depois,[switch]$Edificios)
$ErrorActionPreference='Stop'
if($Antes -eq $Depois){throw 'Escolha duas séries diferentes.'}
$root=(Resolve-Path "$PSScriptRoot/../../build/qa-p2/hub09").Path
$first=Import-Csv "$root/$Antes/registro.csv"
$last=Import-Csv "$root/$Depois/registro.csv"
if($first.Count -ne 8 -or $last.Count -ne 8){throw 'Forneça duas séries completas.'}
$clima=$first[0].Clima
if($clima -notin '0','1','2' -or @(($first+$last)|Where-Object {$_.Clima -ne $clima}).Count){throw 'Compare séries do mesmo clima.'}
$tempo=@('Tempo limpo','Chuva','Tempestade')[[int]$clima]
$medidas=@()
$modo='P2-09'
if($Edificios){
    $modo='P2-10 · Praça original e conjunto HD'
    $gpu=$null
    foreach($set in $Antes,$Depois){
        foreach($camera in 'Panorama','Center'){
            $log=Get-Content -Raw -LiteralPath "$root/$set/$camera-2-$clima.log"
            if($log -notmatch 'Metadata set : gpu="([^"]+)"'){throw "GPU ausente em $set/$camera"}
            if($gpu -and $gpu -ne $Matches[1]){throw "GPU diferente em $set/$camera"}
            $gpu=$Matches[1]
            $samples=if($camera -eq 'Panorama'){2}else{6}
            if([regex]::Matches($log,'LOBO_HUB_FRAMES n=129 ').Count -ne $samples){throw "Série incompleta em $set/$camera"}
        }
    }
    $modo+=" · $([Net.WebUtility]::HtmlEncode($gpu)) · 129 intervalos por vista. O custo inclui o entorno. Uma passagem por cena, sem estimativa para celulares."
    foreach($r in ($first+$last)){
        foreach($field in 'Modulo','Materiais','Zoom','Texto','Detalhe'){
            if(!$r.$field -or $r.$field -ne $first[0].$field){throw "Condições incompatíveis em $field"}
        }
        foreach($flag in 'Maquete','Acesso','Percurso','Rotinas','Reduzido','Ombro','SemPlacas'){
            if($r.$flag -ne 'False'){throw "Use o percurso padrão sem $flag"}
        }
        foreach($field in 'MedianaMs','P95Ms'){
            if($r.$field -notmatch '^[0-9]+(\.[0-9]+)?$' -or [double]$r.$field -le 0){throw "Tempo ausente ou inválido em $field"}
        }
        if([double]$r.P95Ms -lt [double]$r.MedianaMs){throw 'p95 abaixo da mediana'}
    }
    foreach($r in $first){if($r.TerminalHD -ne 'False' -or $r.BibliotecaHD -ne 'False' -or $r.TerminalMetros){throw 'Referência deve usar a praça original'}}
    foreach($r in $last){if($r.TerminalHD -ne 'True' -or $r.BibliotecaHD -ne 'True'){throw 'Faltam os edifícios HD'}}
}
$rows=foreach($wing in 'Panorama','Left','Center','Right'){
    $title=@{Panorama='Panorama';Left='Biblioteca';Center='Praça e Terminal';Right='Arena e Pub'}[$wing]
    foreach($period in 2,4){
        $name="$wing-$period-$clima.png"
        foreach($set in $Antes,$Depois){
            if($Edificios){
                $png=[IO.File]::ReadAllBytes("$root/$set/$name")
                $width=[Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($png,16))
                $height=[Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($png,20))
                $res="${width}x${height}"
                $expected=if($wing -eq 'Panorama'){'1024x576'}else{'450x800'}
                if($res -ne $expected){throw "Resolução inesperada em $set/$name"}
            }
            $data=if($set -eq $Antes){$first}else{$last}
            $row=@($data|Where-Object {$_.Ala -eq $wing -and $_.Periodo -eq $period})
            if($row.Count -ne 1 -or $row[0].Reduzido -ne 'False' -or $row[0].Ombro -eq 'True' -or
                $row[0].SemPlacas -eq 'True' -or $row[0].Detalhe -eq '0' -or $row[0].Detalhe -eq '1' -or
                (Get-FileHash -LiteralPath "$root/$set/$name").Hash -ne $row[0].Imagem){throw "Rever $set/$name"}
        }
        $time=if($period -eq 2){'Dia'}else{'Noite'}
        $caption=''
        if($Edificios){
            $a=$first | Where-Object {$_.Ala -eq $wing -and $_.Periodo -eq $period}
            $b=$row[0]
            $delta=[math]::Round(([double]$b.P95Ms - [double]$a.P95Ms),3)
            $medidas+=[pscustomobject]@{Ala=$wing;Periodo=$period;Resolucao=$res;GPU=$gpu;OriginalMs=$a.MedianaMs;HDMs=$b.MedianaMs;OriginalP95=$a.P95Ms;HDP95=$b.P95Ms;DeltaP95Ms=$delta.ToString('F3',[cultureinfo]::InvariantCulture);Referencia=$Antes;HD=$Depois;Modulo=$b.Modulo}
            $caption="<p>Mediana $($a.MedianaMs) → $($b.MedianaMs) ms · p95 $($a.P95Ms) → $($b.P95Ms) ms · diferença $delta ms</p>"
        }
        "<section><h2>$title · $time</h2>$caption<div><a href='../$Antes/$name'><span>Antes</span><img alt='Antes' src='../$Antes/$name'></a><a href='$name'><span>Depois</span><img alt='Depois' src='$name'></a></div></section>"
    }
}
$out="$root/$Depois/comparar.html"
if($Edificios){
    $out="$root/$Depois/edificios.html"
    $medidas | Export-Csv -LiteralPath "$root/$Depois/edificios.csv"
    'Conjunto completo da praça em teste no Editor. A diferença inclui a composição do cenário e não isola cada modelo.'
}
@"
<!doctype html><html lang="pt-BR"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>LOBO · Hub 3D</title>
<style>body{background:#0c1525;color:#e5e9f0;font:16px system-ui;margin:3vw}h1,h2{text-align:center}h2{font-size:18px;margin:42px 0 10px}div{display:flex;gap:12px;justify-content:center}a{min-width:0;text-decoration:none;color:#83dfe9;text-align:center}img{max-width:100%;display:block;margin-top:8px}p{text-align:center;color:#b2bfd2}</style>
<h1>LOBO · Hub 3D</h1><p>Editor Windows · $modo · $tempo · $Antes → $Depois · Selecione uma imagem para ampliar.</p>
<p>O trem, o vento e as nuvens podem estar em fases diferentes do movimento.</p>
$($rows -join [Environment]::NewLine)
</html>
"@|Set-Content -LiteralPath $out
$out
