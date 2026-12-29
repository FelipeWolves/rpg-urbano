#requires -Version 7.3
# REG-IA-09. Apenas Development interno. Os dados de revisão nunca são executados.
. "$PSScriptRoot/Fonte-Padrao.ps1"
. "$PSScriptRoot/Fontes-UE59.ps1"
function Assert-LoboDestino($Config){
    $prop=$Config.PSObject.Properties['Destino']
    if(($prop -and ($prop.Value -isnot [string] -or $prop.Value -cne 'Interno')) -or
        $Config.Maturidade -cnotin 'pre-alfa','alfa-candidata','alfa','beta-fechado'){
        throw 'REG-IA-09: distribuição bloqueada. Este gerador Development serve apenas para teste interno. Revisão REG-IA-10 e fluxo de publicação pendentes.'
    }
}

function Test-LoboProva($Raiz,$Relativo,$Hash){
    if($Hash -notmatch '^[a-f0-9]{64}$' -or $Relativo -cnotmatch '^entregas/[^/]+/.+' -or
        $Relativo -match '[:\\*?"<>|\x00-\x1f]|[. ](/|$)|//'){return $false}
    $item=$Raiz
    foreach($part in $Relativo.Split('/')){
        $item=Join-Path $item $part
        if(!(Test-Path -LiteralPath $item) -or ((Get-Item -LiteralPath $item -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){return $false}
    }
    return ((Test-Path -LiteralPath $item -PathType Leaf) -and (Get-Item -LiteralPath $item).Length -gt 0 -and
        (Get-FileHash -LiteralPath $item).Hash -eq $Hash)
}

function Test-LoboEntrada($Raiz,$Ficha,$Arquivo,$Hash){
    if(!$Ficha -or $Ficha.Arquivo -cne $Arquivo -or $Ficha.SHA256 -ne $Hash -or $Ficha.Decisao -cne 'TesteInterno'){return $false}
    $date=[datetime]::MinValue
    if(![datetime]::TryParseExact($Ficha.Data,'yyyy-MM-dd',[cultureinfo]::InvariantCulture,'None',[ref]$date) -or $date -gt [datetime]::Today){return $false}
    if(!$Ficha.Revisor.Trim() -or !$Ficha.Origem.Trim() -or $Ficha.IA -cnotin 'Sim','Nao'){return $false}
    if($Ficha.Prova -cnotlike 'entregas/11-distribuicao-servicos-e-direitos/privado/evidencias/*' -or
        !(Test-LoboProva $Raiz $Ficha.Prova $Ficha.ProvaSHA256)){return $false}
    if($Ficha.IA -ceq 'Sim'){
        if(!$Ficha.Intervencao.Trim() -or $Ficha.Substancial -cne 'Sim' -or
            !(Test-LoboEditavel $Raiz $Ficha)){return $false}
    }
    return $true
}

function Get-LoboEstadoTeste($Raiz,$Ficha,$Arquivo,$Hash){
    # O arquivo e o hash são a identidade efetiva. Somente derivados de personagem.
    if($Arquivo -cnotmatch '^Content/(Characters/[\p{L}\p{N}_/-]+|UI/T_Atlas_[\p{L}\p{N}_-]+)\.uasset$' -or
        $Arquivo -match '(?i)/S_|/SW_|/Sound|/Audio/' -or $Hash -notmatch '^[A-Fa-f0-9]{64}$' -or
        $Ficha.Arquivo -cne $Arquivo -or $Ficha.SHA256 -ne $Hash){return 'Escopo ou versão inválida'}
    foreach($field in 'ID','Origem','Ferramenta','Responsavel','Objetivo','Data','Fonte','FonteSHA256','Prova','ProvaSHA256','Permissao','Uso','Estado'){
        if([string]::IsNullOrWhiteSpace($Ficha.$field)){return "Falta $field"}
    }
    if($Ficha.Uso -cne 'Somente teste interno' -or $Ficha.Permissao -cne 'Verificada'){return 'Permissão pendente'}
    $start=[datetime]::MinValue
    if(![datetime]::TryParseExact($Ficha.Data,'yyyy-MM-dd',[cultureinfo]::InvariantCulture,'None',[ref]$start) -or $start -gt [datetime]::Today){return 'Data inválida'}
    if($Ficha.Fonte -like 'entregas/11-distribuicao-servicos-e-direitos/privado/*' -or
        !(Test-LoboProva $Raiz $Ficha.Fonte $Ficha.FonteSHA256)){return 'Fonte ausente ou alterada'}
    if($Ficha.Prova -cnotlike 'entregas/11-distribuicao-servicos-e-direitos/privado/evidencias/*' -or
        !(Test-LoboProva $Raiz $Ficha.Prova $Ficha.ProvaSHA256)){return 'Evidência ausente ou alterada'}
    if($Ficha.Estado -ceq 'EmTeste'){
        if($Ficha.Resultado -or $Ficha.DataResultado){return 'Registrar decisão após o teste'}
        return 'EmTeste'
    }
    $end=[datetime]::MinValue
    if($Ficha.Estado -cnotin 'Descartar','ReferenciaInterna','Acabamento' -or
        [string]::IsNullOrWhiteSpace($Ficha.Resultado) -or
        ![datetime]::TryParseExact($Ficha.DataResultado,'yyyy-MM-dd',[cultureinfo]::InvariantCulture,'None',[ref]$end) -or
        $end -lt $start -or $end -gt [datetime]::Today){return 'Resultado ou decisão inválida'}
    return "Teste encerrado ($($Ficha.Estado))"
}

function Get-LoboEntradas($Raiz,$Arquivos){
    $ErrorActionPreference='Stop'
    $prefix='experiments/unreal/RpgEngineProbe/'
    $ref=Get-Content -LiteralPath "$PSScriptRoot/referencia-r18/entradas.csv"
    $digest=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes(($ref -join "`n"))))
    if($digest -cne '50493F8A3EF1E69B0EFE6F887DD16A2D5F6041CB23883D97EB825B93EFF34C4B'){throw 'Referência r18 alterada'}
    $old=[hashtable]::new([StringComparer]::Ordinal)
    foreach($f in ($ref|ConvertFrom-Csv)){$old.Add($f.Path,$f.SHA256)}
    $private='entregas/11-distribuicao-servicos-e-direitos/privado'
    $table="$Raiz/$private/entradas.csv"
    $sources="$Raiz/$private/fontes-ue59.csv"
    $links=if(Test-Path -LiteralPath $sources){Import-Csv -LiteralPath $sources}
    $reviews=@{}
    $tests="$Raiz/$private/testes-personagens.csv"
    $trial=@{}
    $active=[Collections.Generic.List[object]]::new()
    $trialPaths=@{}
    if((Test-Path -LiteralPath $table) -or (Test-Path -LiteralPath $tests)){
        $tracked=git -C $Raiz ls-files -- $private
        if($LASTEXITCODE -or $tracked){throw 'Revise a proteção das evidências privadas no Git.'}
        git -C $Raiz check-ignore -q -- "$private/entradas.csv"
        if($LASTEXITCODE){throw 'Exclusão Git ausente'}
        if(Test-Path -LiteralPath $tests){
            git -C $Raiz check-ignore -q -- "$private/testes-personagens.csv"
            if($LASTEXITCODE){throw 'Falta exclusão da ficha de testes'}
            foreach($r in Import-Csv -LiteralPath $tests){
                $trial.Add("$($r.Arquivo)|$($r.SHA256)",$r)
                $trialPaths[$r.Arquivo]=$true
            }
        }
    }
    if(Test-Path -LiteralPath $table){
        foreach($r in Import-Csv -LiteralPath $table){
            $reviews.Add("$($r.Arquivo)|$($r.SHA256)",$r)
        }
    }
    $seen=@{}
    $pending=@(foreach($f in $Arquivos){
        $relative=$f.Path.Replace('\','/')
        if(!$relative.StartsWith($prefix+'Content/')){continue}
        $path=$relative.Substring($prefix.Length)
        $seen.Add($path,$f.SHA256)
        if($path -cmatch '^Content/Notices/(Common|Android|Win64)/[\w.-]+\.txt$'){continue}
        $key="$path|$($f.SHA256)"
        $reason='Revisão de entrada pendente'
        if($trial.ContainsKey($key)){
            $record=$trial[$key]
            $reason=Get-LoboEstadoTeste $Raiz $record $path $f.SHA256
            if($reason -ceq 'EmTeste'){
                $active.Add([pscustomobject]@{ID=$record.ID;Arquivo=$path;SHA256=$f.SHA256;Uso='Somente teste interno'})
                continue
            }
        }else{
            if($old[$path] -eq $f.SHA256 -and !$reviews.ContainsKey($key) -and !$trialPaths.ContainsKey($path)){continue}
            if(!(Test-LoboFontes59 $Raiz $path $f.SHA256 $links)){
                $reason="Fontes complementares ausentes ou divergentes"
            }elseif(Test-LoboEntrada $Raiz $reviews[$key] $path $f.SHA256){continue}
            # Não exportar textos ou caminhos privados das fichas para o relatório.
            $record=$reviews[$key]
            if($record -and $reason -eq "Revisão de entrada pendente"){
                if($record.Prova -cnotlike 'entregas/11-distribuicao-servicos-e-direitos/privado/evidencias/*' -or
                   !(Test-LoboProva $Raiz $record.Prova $record.ProvaSHA256)){
                    $reason='Prova ausente ou alterada'
                }elseif($record.IA -cnotin 'Sim','Nao'){
                    $reason='Confirmar classificação de uso de IA'
                }elseif($record.IA -ceq 'Sim' -and (!$record.Intervencao -or $record.Substancial -cne 'Sim')){
                    $reason='Revisar intervenção humana e fonte editável'
                }elseif($record.IA -ceq 'Sim' -and !(Test-LoboEditavel $Raiz $record)){
                    $reason='Editável ausente ou alterado'
                }else{
                    $reason='Rever campos e decisão humana'
                }
            }
        }
        [pscustomobject]@{Arquivo=$path;SHA256=$f.SHA256;Origem='';IA='';Intervencao='';Substancial='';Editavel='';EditavelSHA256='';Prova='';ProvaSHA256='';Revisor='';Data='';Decisao='Revisar';Motivo=$reason}
    })
    if(!$seen.Count){throw 'Content vazio'}
    $credits=Get-Content -LiteralPath "$Raiz/$prefix/Source/RpgEngineProbe/ProbeCredits.cpp" -Raw
    $refs=@([regex]::Matches($credits,'TEXT\("((?:Common|Win64|Android)/[\w.-]+\.txt)"\)')|ForEach-Object {"Content/Notices/"+$_.Groups[1].Value})
    $found=@($seen.Keys|Where-Object {$_ -like 'Content/Notices/*'})
    if(!$refs.Count -or !$found.Count -or (Compare-Object $refs $found -CaseSensitive)){throw 'Avisos incompletos ou divergentes dos créditos'}
    foreach($notice in $refs){
        if($seen[$notice] -ne (Get-FileHash -LiteralPath "$Raiz/$prefix$notice").Hash){throw 'Aviso diferente do snapshot'}
    }
    [pscustomobject]@{Regra='REG-IA-09';Destino='Interno';Uso='Somente teste interno';Experimentais=$active.ToArray();DistribuicaoPermitida=$false;Total=$seen.Count;Avisos=$found.Count;Pendentes=$pending.Count;Entradas=$pending}
}

function Get-LoboPrevia($Raiz){
    $ErrorActionPreference='Stop'
    $prefix='experiments/unreal/RpgEngineProbe/'
    $files=@{}
    Get-ChildItem -LiteralPath "$Raiz/$prefix/Content" -File -Force -Recurse|ForEach-Object {
        $files[[IO.Path]::GetRelativePath($Raiz,$_.FullName).Replace('\','/')]=$_.FullName
    }
    foreach($entry in & "$Raiz/scripts/sincronizar-retratos-historia.ps1" -SomenteManifesto){
        $files[$prefix+$entry.StagedRelative.Replace('\','/')]="$Raiz/$($entry.Original)"
    }
    foreach($name in 'bola-perdida-opening.json','bola-perdida-football.json','bola-perdida-wind.json'){
        $files[$prefix+"Content/Presentation/data/presentation/$name"]="$Raiz/data/presentation/$name"
    }
    $inputs=foreach($path in $files.Keys|Sort-Object){@{Path=$path;SHA256=(Get-FileHash -LiteralPath $files[$path]).Hash}}
    Get-LoboEntradas $Raiz $inputs
}
