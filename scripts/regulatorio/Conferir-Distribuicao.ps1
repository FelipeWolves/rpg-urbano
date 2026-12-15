#requires -Version 7.3
param([ValidatePattern('^[0-9][a-z0-9._-]+$')][string]$Versao,[switch]$Gravar)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$root=(Get-Item "$PSScriptRoot/../..").FullName
. "$PSScriptRoot/Controle-Entradas.ps1"
$private='entregas/11-distribuicao-servicos-e-direitos/privado'
$registry="$root/$private/testes-personagens.csv"
$label='Fontes atuais'
$config='Gerador interno'
$reference=''
if($Versao){
    $folder="$root/build/versoes/LOBO-$Versao"
    $meta=Get-Content -LiteralPath "$folder/build.json" -Raw|ConvertFrom-Json
    $snap=Get-Content -LiteralPath "$folder/snapshot.json" -Raw|ConvertFrom-Json
    if($meta.State -cne 'gerado' -or $meta.Version -cne $snap.Revision.Version -or
        $meta.Configuration -cne $snap.Revision.Configuration -or $meta.Target -cne $snap.Revision.Target -or
        ($Versao -cne $meta.Version -and $Versao -cne "$($meta.Version)-$($meta.Target.ToLowerInvariant())")){
        throw 'Manifestos incompatíveis com a entrega selecionada.'
    }
    $label=$Versao
    $config=$meta.Configuration
    $reference=(Get-FileHash -LiteralPath "$folder/snapshot.json").Hash
    $prefix='experiments/unreal/RpgEngineProbe/'
    $index=@{}
    foreach($f in $snap.Files){
        $path=$f.Path.Replace('\','/')
        if($path.StartsWith($prefix+'Content/')){
            if($f.SHA256 -notmatch '^[a-f0-9]{64}$'){throw 'Hash inválido no snapshot'}
            $index.Add($path.Substring($prefix.Length),$f.SHA256)
        }
    }
    if(!$index.Count){throw 'Snapshot sem Content'}
    $total=$index.Count
    $pending='histórico sem reconciliação final'
}else{
    $check=& { Set-StrictMode -Off; Get-LoboPrevia $root }
    $total=$check.Total
    $pending="$($check.Pendentes) impedimentos para ensaio interno"
}
$matchesFound=@()
$changed=0
if(Test-Path -LiteralPath $registry){
    git -C $root check-ignore -q -- "$private/testes-personagens.csv"
    if($LASTEXITCODE){throw 'Rever exclusão do registro privado'}
    $records=@(Import-Csv -LiteralPath $registry)
    if(!$records.Count){throw 'Registro privado vazio'}
    $matchesFound=@(foreach($r in $records){
        if($r.Arquivo -cnotmatch '^Content/[\p{L}\p{N}_/-]+\.uasset$' -or $r.SHA256 -notmatch '^[A-Fa-f0-9]{64}$'){throw 'Ficha inválida'}
        if($Versao){$actual=$index[$r.Arquivo]}
        else{
            $file="$root/experiments/unreal/RpgEngineProbe/$($r.Arquivo)"
            if(!(Test-Path -LiteralPath $file -PathType Leaf)){continue}
            $actual=(Get-FileHash -LiteralPath $file).Hash
        }
        if(!$actual){continue}
        if($actual -ne $r.SHA256){$changed++;continue}
        [pscustomobject]@{Arquivo=$r.Arquivo;SHA256=$actual;Acao='Excluir da distribuição'}
    })
    $status='Registro local consultado'
}else{$status='Sem registro local. Reconciliar manualmente'}
$report=[ordered]@{
    Escopo=$label;Configuracao=$config;SnapshotSHA256=$reference;Entradas=$total
    RevisaoInterna=$pending;Cadastro=$status;Experimentais=$matchesFound.Count
    CaminhosComOutroHash=$changed;Excluir=$matchesFound;DistribuicaoPermitida=$false
    Verificacao='Conferir inventário final, direitos, monetização, apoiadores, privacidade e declarações do canal.'
}
if($Gravar){
    $out='build/regulatorio/REG-IA-10-'+(Get-Date -Format yyyyMMdd-HHmmss-fff)
    foreach($dir in 'build','build/regulatorio',$out){
        if((Test-Path "$root/$dir") -and ((Get-Item "$root/$dir" -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Redirecionamento recusado'}
    }
    git -C $root check-ignore -q -- "$out/distribuicao.json"
    if($LASTEXITCODE){throw 'Falta exclusão Git'}
    [void][IO.Directory]::CreateDirectory("$root/$out")
    $report|ConvertTo-Json -Depth 5|Out-File "$root/$out/distribuicao.json" -NoClobber
    $out
}
"$label | $config | $total entradas | $pending"
"$status | $($matchesFound.Count) experimentais com hash idêntico | $changed caminhos com outra versão"
'Distribuição bloqueada. A conferência do pacote final e do canal é manual.'
exit 2
