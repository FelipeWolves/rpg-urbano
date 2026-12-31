#requires -Version 7.3
[CmdletBinding()]
param([ValidateSet('terminal','pub','library')][string]$Entrada,[switch]$Teclado,[switch]$Vistas,[switch]$Seguir,[switch]$AcessoTerminal,[switch]$TerminalHD,[switch]$BlocoTerminal,[switch]$Maquete,[switch]$Compacto,[ValidateRange(10,300)][int]$Largura=250,[ValidateRange(10,300)][int]$Profundidade=110,[ValidateRange(15,300)][int]$Altura=35,
    [ValidateSet('Antes','Depois')][string]$Etapa='Depois',
    [ValidateSet('Panorama','Center','Left','Right')][string[]]$Alas=@('Panorama','Center','Left','Right'),
    [ValidateSet(2,4)][int[]]$Periodos=@(2,4),
    [ValidateSet(0,1,2)][int]$Clima=0,[switch]$Reduzido,[switch]$ExigirHD,[switch]$BibliotecaAntiga,[switch]$SemPlacas,[switch]$Ombro,[switch]$Rotinas,[switch]$Percurso,[ValidateRange(100,135)][int]$Zoom=100,[ValidateSet(100,125,150)][int]$Texto=100,[ValidateRange(0,2)][int]$Detalhe=2)
$ErrorActionPreference='Stop'
if($Entrada){
    if($Seguir -or $Teclado -or $Compacto -or $BlocoTerminal -or $BibliotecaAntiga){throw 'Use Entrada apenas na praça HD, sem outros roteiros.'}
    $Entrada=$Entrada.ToLowerInvariant()
    $ExigirHD=[switch]$true
}
if($Vistas -and ($Entrada -or $Seguir -or $Teclado -or $TerminalHD -or $BlocoTerminal -or $Compacto -or $BibliotecaAntiga)){
    throw 'Use Vistas na praça HD sem outro roteiro.'
}
if($Teclado -and $Seguir){throw 'Escolha apenas um roteiro de exploração.'}
if(($Vistas -or $Seguir -or $Teclado -or $Entrada) -and ($Maquete -or $Ombro -or $AcessoTerminal -or $Rotinas -or $Percurso -or $SemPlacas -or
    $Etapa -ne 'Depois' -or $Alas.Count -ne 1 -or $Alas[0] -notin 'Panorama','Center' -or $Periodos.Count -ne 1)){
    throw 'Entrada, Vistas, Seguir ou Teclado requer Depois, uma vista Panorama ou Center e um período, sem outros roteiros.'
}
if($Maquete){
    if($BibliotecaAntiga -or $Ombro -or $Percurso -or $Rotinas -or $Etapa -ne 'Depois'){throw 'A maquete exige a Biblioteca HD e as câmeras de escala sem percurso.'}
    if($Compacto){throw 'Escolha maquete ou compacto.'}

    $SemPlacas=[switch]$true
}
if($AcessoTerminal){
    if($Rotinas -or $Percurso -or $SemPlacas -or $Ombro -or $Alas.Count -ne 1 -or $Alas[0] -notin 'Panorama','Center' -or $Periodos.Count -ne 1){
        throw 'Acesso ao Terminal exige uma vista Panorama ou Center, um período e placas visíveis.'
    }
    $TerminalHD=[switch]$true
}
if(($TerminalHD -or $BlocoTerminal) -and ($Maquete -or $Compacto -or $BibliotecaAntiga -or $Etapa -ne 'Depois' -or ($TerminalHD -and $BlocoTerminal))){
    throw 'Escolha o Terminal HD ou o volume de estudo no Hub urbano.'
}
$via=[Math]::Min(2500,100*$Altura-1000)
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$project=(Resolve-Path "$root/experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject").Path
$editor=Join-Path (& "$PSScriptRoot/Localizar.ps1") 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$dir=(New-Item -ItemType Directory "$root/build/qa-p2/hub09/$Etapa-$(Get-Date -Format yyyyMMdd-HHmmss-fff)").FullName
$dir
if($Etapa -eq 'Antes' -and ($SemPlacas -or $Ombro -or $Detalhe -ne 2)){throw 'A referência inicial usa a vista normal.'}
$module=Join-Path (Split-Path $project) 'Binaries/Win64/UnrealEditor-RpgEngineProbe.dll'
$hash=(Get-FileHash $module).Hash
$art=Join-Path (Split-Path $project) 'Content/Hub/SceneArt'
function Get-HubMaterialHashes {
    $paths=@("$art/M_HubPedraPraca.uasset","$art/M_HubFountain_Water.uasset")
    if($Etapa -eq 'Depois'){$paths+="$art/M_HubPoca.uasset"}
    (Get-FileHash -LiteralPath $paths).Hash -join '/'
}
$materials=Get-HubMaterialHashes
if($Percurso){
    if($Etapa -ne 'Depois' -or $SemPlacas -or $Ombro -or $Alas.Count -ne 1 -or $Alas[0] -notin 'Panorama','Center' -or $Periodos.Count -ne 1){
        throw 'Percurso requer Depois, uma vista Panorama ou Center, um período e placas visíveis.'
    }
    $Rotinas=$true
}
if($Rotinas -and ($Etapa -ne 'Depois' -or $Alas.Count -ne 1 -or $Periodos.Count -ne 1)){throw 'Rotinas requer uma ala e um período da etapa Depois.'}
$tour=$Etapa -eq 'Depois' -and !$PSBoundParameters.ContainsKey('Periodos') -and !$PSBoundParameters.ContainsKey('Alas')
if($tour){$Periodos=@(2);$Alas=@('Panorama','Center')}
foreach($period in $Periodos){
    foreach($wing in $Alas){
        if((Get-FileHash $module).Hash -ne $hash){throw 'Módulo alterado durante a captura'}
        $pano=$wing -eq 'Panorama'
        $view=if($pano){'-HubCapturePanorama -ResX=1024 -ResY=576'}else{"-HubCaptureArea=$wing -ResX=450 -ResY=800"}
        if($Etapa -eq 'Depois'){$view+=" -HubDetail=$Detalhe"}
        if($Etapa -eq 'Depois'){$view+=" -HubCaptureText=$Texto -HubCaptureZoom=$Zoom"}elseif($Texto -ne 100 -or $Zoom -ne 100){throw "Texto ampliado e zoom requerem a etapa Depois"}
        if($Entrada){$view+=" -HubDoorQA=$Entrada"}
        if($Teclado){$view+=" -HubKeysQA"}
        if($Vistas){$view+=" -HubViewsQA"}
        if($Seguir){$view+=" -HubFollowQA"}
        if($Percurso){$view+=" -HubWalkQA"}
        if($TerminalHD){$view+=' -HubRailQA'}
        if($BlocoTerminal){$view+=' -HubBlockout'}
        if($Compacto){$view+=' -HubCompact'}
        if($Maquete){$view+=' -HubScaleStudy'}
        $view+=" -HubTerminalWidth=$Largura -HubTerminalDepth=$Profundidade -HubTerminalHeight=$Altura"
        if($BibliotecaAntiga){$view+=' -HubLibraryLegacy'}
        if($SemPlacas){$view+=' -HubHideSigns'}
        if($Ombro){$view+=' -HubShoulderQA'}
        if($Reduzido){$view+=' -ReducedMotion'}
        $base="$dir/$wing-$period-$Clima"
        $line='"{0}" -game -stdout -FullStdOutLogOutput -Hub -Hub3D -SkipStartupIntro -HubCapturePeriod={1} -HubCaptureWeather={2} {3} -HubCapture="{4}.png" -UserDir="{5}" -abslog="{4}.log" -ForceRes -Windowed -RenderOffscreen -unattended -culture=en -nop4 -NoSound -nosplash -NoScreenMessages -NoLiveCoding -benchmark -fps=40 -benchmarkseconds=5 -NoVSync' -f $project,$period,$Clima,$view,$base,$dir
        $shots=@("$wing-$period")
        if($Vistas){$line=$line.Replace('-benchmarkseconds=5','-benchmarkseconds=7')}
        if($Entrada){
            $tempo=@{pub=15;terminal=24;library=43}[$Entrada]
            $line=$line.Replace('-benchmarkseconds=5',"-benchmarkseconds=$tempo")
            if($Entrada -eq 'terminal'){$line+=' -HubTicketsQA -HubTicketsShot="'+$base+'-bilhetes.png"'}
        }
        if($AcessoTerminal){$line=$line.Replace('-benchmarkseconds=5','-benchmarkseconds=11')+' -HubTicketsQA -HubTicketsShot="'+$base+'-bilhetes.png"'}
        if($Rotinas){$line=$line.Replace('-benchmarkseconds=5','-benchmarkseconds=7')+' -HubCaptureLater="'+$base+'-depois.png"'}
        if($tour){
            $shots=if($pano){'Panorama-2','Panorama-4'}else{'Center-2','Left-2','Right-2','Center-4','Left-4','Right-4'}
            $line=$line.Replace('-HubCapturePeriod=2','-HubTour').Replace("$base.png",$dir).Replace('-benchmarkseconds=5',$(if($pano){'-benchmarkseconds=10'}else{'-benchmarkseconds=29'}))
        }
        $watch=[Diagnostics.Stopwatch]::StartNew()
        $p=Start-Process -RedirectStandardOutput "$base.out" -RedirectStandardError "$base.err" $editor -ArgumentList $line -WindowStyle Hidden -PassThru
        if(!$p.WaitForExit(900000)){throw "Tempo excedido. Consulte $base.log"}
        if($p.ExitCode -or !(Test-Path "$base.png") -or (Select-String -LiteralPath "$base.log" -Pattern 'Fatal error|Assertion failed|Ensure condition failed|Log\w+: Error:' -Quiet)){throw "Rever $base.log saída $($p.ExitCode)"}
        if((Get-HubMaterialHashes) -ne $materials){throw 'Materiais alterados durante a captura'}
        $log=Get-Content "$base.log" -Raw
        if($AcessoTerminal -and (!(Test-Path "$base-bilhetes.png") -or $log -notmatch '(?s)LOBO_TER_QA sign=terminal.*LOBO_TER_QA tickets=2D.*LOBO_TER_QA back=hub')){
            throw "Rever placa do Terminal, bilhetes e retorno em $base"
        }
        if($Entrada){
            $floor=if($Entrada -eq 'pub'){'-150'}else{'0'}
            $marker=if($Entrada -eq 'terminal'){'LOBO_TER_QA tickets=2D'}else{"LOBO_DOOR interior=$Entrada"}
            if($log -notmatch "(?s)LOBO_DOOR routes=1.*LOBO_DOOR arrived=$Entrada floor=$floor.*$marker.*LOBO_DOOR returned=1" -or
               ($Entrada -eq 'terminal' -and !(Test-Path -LiteralPath "$base-bilhetes.png"))){
                throw "Conferir percurso, entrada e retorno em $base.log"
            }
        }
        $cidade=$log -match 'LOBO_STATION '
        $estacao=$log -match 'LOBO_TER_HD width=17000 mono=2500 rail=1900'
        if($BlocoTerminal -and (!$cidade -or $estacao)){throw "Rever volume do Terminal em $base"}
        if($estacao -and ($cidade -or $Compacto -or $Maquete -or $BibliotecaAntiga)){throw "Duas estações em $base"}
        if($TerminalHD){
            if(!$estacao -or $log -notmatch 'LOBO_HUB_TRAINS mono=2500 regional=1900 gauge=208'){throw "Terminal ou veículos ausentes em $base"}
            $posicoes=@{}
            foreach($frame in 90,170){
                if($log -notmatch "LOBO_RAIL_QA frame=$frame mono=X=9600\.000 Y=(-[\d.]+) Z=2500\.000 regional=X=9020\.000 Y=([\d.]+) Z=1900\.000"){
                    throw "Eixo ou altura das vias no quadro $frame de $base"
                }
                $posicoes[$frame]=@([double]$Matches[1],[double]$Matches[2])
                if($posicoes[$frame][0] -lt -18100 -or $posicoes[$frame][0] -gt -4705 -or
                   $posicoes[$frame][1] -lt 8475 -or $posicoes[$frame][1] -gt 17980){throw "Trem fora da via em $base"}
            }
            foreach($v in 0,1){
                if(($posicoes[90][$v] -eq $posicoes[170][$v]) -ne $Reduzido.IsPresent){throw "Deslocamento incorreto do veículo $v em $base"}
            }
        }
        if($ExigirHD -and !$Compacto -and !$cidade -and !$estacao){throw "Escala urbana ausente em $base"}
        if($Compacto -and $cidade){throw "Esperado Hub compacto em $base"}
        if(($cidade -or $Maquete) -and $log -notmatch "LOBO_STATION rail_cm=$via upper_cm=$($via+500) roof_cm=$($Altura*100)\b"){throw "Rever penúltimo andar em $base"}
        if(($cidade -or $Maquete) -and $log -notmatch "LOBO_SCALE_STUDY .*Z=2500.000 terminal_cm=$($Largura*100)x$($Profundidade*100)x$($Altura*100)"){throw "Rever escala da maquete em $base"}
        $hd=$log -match 'LOBO_LIBRARY_HD cm='
        if(($ExigirHD -and !$hd) -or ($BibliotecaAntiga -and $hd)){throw "Biblioteca incorreta em $base"}
        if($Percurso -and ($log -notmatch 'LOBO_HUB_PATH around=1 clear=1 arrived=1 blocked=1 redirect=1 pick=1' -or
           $log -notmatch 'LOBO_HUB_BODY frame=90 placed=1 changed=[1-9][0-9]*' -or
           $log -notmatch 'LOBO_HUB_BODY frame=170 placed=1 changed=0' -or
           $log -notmatch 'LOBO_HUB_TRAVEL frame=90 moving=1 weight=[01]\.\d+ reached=0' -or
           $log -notmatch 'LOBO_HUB_TRAVEL frame=170 moving=0 weight=0\.000 reached=1')){
            throw "Rever desvio, destino e chegada em $base.log"
        }
        if($Etapa -eq 'Depois' -and $log -notmatch "LOBO_HUB_ZOOM controls=ok zoom=$Zoom "){throw "Verificar zoom em $base"}
        if($Etapa -eq 'Depois' -and $log -notmatch "LOBO_HUB_UI text=$Texto nav=UMG"){throw "Conferir escala e navegação em $base"}
        if($log -match '(?m)^(?=.*(?:M_HubPedraPraca|M_HubFountain_Water|M_HubPoca)).*Failed to compile Material' -or
            $log -match 'LogShaderCompilers: Error:'){throw "Rever materiais em $base"}
        if($Etapa -eq 'Depois' -and $log -notmatch 'LOBO_HUB_PLAZA_STONE paving=[1-9]\d* ring=1 planter=1 grate=1'){throw "Rever piso em $base"}
        if($Teclado){
            foreach($mark in 'checks=1 queued=1','tick=55 aligned=1 cancelled=1 stride=1',
                'tick=103 aligned=1 cancelled=1 stride=1','stopped=1'){
                if(!$log.Contains("LOBO_KEYS $mark")){throw "Falha no teclado da praça ($mark) em $base.log"}
            }
        }
        if($Vistas){
            if(!$estacao -or !$hd){throw "Vistas requer Terminal e Biblioteca HD em $base"}
            foreach($mark in 'eyes=1','pins=7 clear=7','restored=1'){
                if(!$log.Contains("LOBO_VIEWS $mark")){throw "Rever vistas ($mark) em $base.log"}
            }
            $hashes=foreach($file in "$base.png","$base.high.png","$base.third.png"){
                (Get-FileHash -LiteralPath $file -ErrorAction Stop).Hash
            }
            if(($hashes | Sort-Object -Unique).Count -ne 3){throw "Vistas repetidas em $base"}
        }
        if($Seguir){
            if(!(Test-Path -LiteralPath "$base.orbit.png")){throw "Falta a captura durante o giro em $base"}
            foreach($frame in 90,145,180){
                if($log -notmatch "LOBO_FOLLOW frame=$frame stable=1 arm=([0-9.]+)"){throw "Rever acompanhamento no quadro $frame de $base"}
                if($frame -eq 145 -and [double]$Matches[1] -ge 1){throw "Câmera não recolheu junto à fonte em $base"}
            }
        }
        if($log -notmatch 'LOBO_HUB_WIND trees=6 leafSources=6' -or (!$estacao -and $log -notmatch 'HUB_TERMINAL_KIT_READY') -or $log -notmatch 'HUB_SCENE_ART_READY'){throw "Rever kit urbano $base"}
        if($Etapa -eq 'Depois'){
            $people=if($Detalhe -eq 0){1}else{2}
            if($log -notmatch "LOBO_HUB_COURIERS count=$people reduced=$([int]$Reduzido.IsPresent)"){throw "Rever mensageiros em $base"}
            if($Rotinas){
                $later=(Get-FileHash -LiteralPath "$base-depois.png").Hash
                if(!$Reduzido -and $later -eq (Get-FileHash -LiteralPath "$base.png").Hash){throw 'Imagens idênticas com animação ligada'}
            }
            if($log -notmatch 'LOBO_HUB_WATER film=1 capacity=36'){throw "Rever superfície de água em $base"}
            if($Clima -gt 0 -and $log -notmatch 'LOBO_HUB_RUNOFF left=[1-9]\d*/[1-9]\d* center=[1-9]\d*/[1-9]\d* right=[1-9]\d*/[1-9]\d*'){
                throw "Acúmulo ou escoamento ausente em uma das alas em $base"
            }
        }
        $metrics=[regex]::Matches($log,'LOBO_HUB_FRAMES n=129 median_ms=([0-9.]+) p95_ms=([0-9.]+) reduced=(\d)')
        if($Etapa -eq 'Depois' -and $metrics.Count -ne $shots.Count){throw "Amostragem incompleta $base"}
        for($i=0;$i -lt $shots.Count;$i++){
        $shot=$shots[$i]
        if($TerminalHD -and !$SemPlacas -and !$Ombro -and $Zoom -eq 100){
            $ala=$shot.Split('-')[0]
            $placas=@{Center=@('terminal','games','plaza'); Left=@('library','lab-exp'); Right=@('arena-pvp','pub')}
            $esperadas=if($ala -eq 'Panorama'){$placas.Center+$placas.Left+$placas.Right}else{$placas[$ala]}
            foreach($placa in $esperadas){
                if(!$log.Contains("LOBO_TER_SIGN $ala/$placa")){throw "Placa inacessível em $ala para $placa"}
            }
        }
        $image="$dir/$shot-$Clima.png"
        $median=$p95=$null
        if($Etapa -eq 'Depois'){
            if($log -notmatch "LOBO_HUB_CITY detail=$Detalhe banners=12 horizon=\d+ glass=\d+ neon=5"){throw "Rever cidade $base"}
            $g=$metrics[$i].Groups
            $median=$g[1].Value;$p95=$g[2].Value
            if([int]$g[3].Value -ne [int]$Reduzido.IsPresent){throw "Rever movimento $base"}
        }
        [pscustomobject]@{Maquete=$Maquete.IsPresent;TerminalHD=$estacao;Acesso=$AcessoTerminal.IsPresent;TerminalMetros=$(if($estacao){'170x75.44x41.82'}elseif($cidade){"${Largura}x${Profundidade}x$Altura"});BibliotecaHD=$hd;Entrada=$Entrada;Teclado=$Teclado.IsPresent;Vistas=$Vistas.IsPresent;Seguir=$Seguir.IsPresent;Percurso=$Percurso.IsPresent;Zoom=$Zoom;Texto=$Texto;Detalhe=$Detalhe;SemPlacas=$SemPlacas.IsPresent;Ombro=$Ombro.IsPresent;MedianaMs=$median;P95Ms=$p95;Rotinas=$Rotinas.IsPresent;Posterior=$later;Modulo=$hash;Materiais=$materials;Ala=$shot.Split("-")[0];Periodo=$shot.Split("-")[1];Clima=$Clima;Reduzido=$Reduzido.IsPresent;SegundosSessao=$watch.Elapsed.TotalSeconds;Imagem=(Get-FileHash -LiteralPath $image).Hash} |Export-Csv "$dir/registro.csv" -Append
        "$shot OK $median / $p95"
        }
    }
}
