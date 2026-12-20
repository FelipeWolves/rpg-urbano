#requires -Version 7.3
param([switch]$Gravar)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$root=(Get-Item "$PSScriptRoot/../..").FullName
$art='entregas/07-cenarios3d-personagens-animacoes'
$private='entregas/11-distribuicao-servicos-e-direitos/privado'
$ue='experiments/unreal/RpgEngineProbe'
$run='recebidos/fontes-atlas/LoboJovem-CorridaNoLugar.fbx'
$gib='Personagens/Filhote/Filhote - gib_02'
$igor='Personagens/Igor/Mestico-integracao'
$jack='Personagens/Jackky/Smart-integracao'
$src=[ordered]@{
    'GibV02/AN_GibV02_Run'=$run
    'GibV02/SK_GibV02'="$gib/Integracao/SK_GibV02.fbx"
    'GibV02/T_GibV02_Mobile_Cor'="$gib/filhote-v02/Gib-V2.jpg"
    'IgorMestico/SK_IgorLivre'="$igor/SK_IgorLivre.fbx"
    'IgorMestico/AN_Igor_Saudacao'="$igor/SK_IgorLivre.fbx"
    'IgorMestico/SK_IgorMestico'="$igor/SK_IgorMestico.fbx"
    'IgorMestico/T_IgorMestico_Cor'="$igor/IgorMestico_BaseColor.jpg"
    'JackkySmart/SK_JackkySmart'="$jack/SK_JackkySmart.fbx"
    'JackkySmart/T_JackkySmart_Cor'="$jack/JackkySmart_BaseColor.jpg"
    'Movimentos/AN_Jackky_Agree'='Personagens/Movimentos/AN_Jackky_Agree.fbx'
    'Movimentos/AN_Jackky_Bow'='Personagens/Movimentos/AN_Jackky_Bow.fbx'
    'Movimentos/AN_Jovem_Lobo_Corrida'=$run
    'UI/T_Atlas_Jackky_HD'='recebidos/fontes-atlas/hd-frente.png'
    'UI/T_Atlas_Jackky'='Personagens/Jackky/jackky/Retrato Neon do bode jackky Confiante.png'
}
# Materiais apontam para a textura. Para os esqueletos, conferir a referência inversa da malha.
$links=[ordered]@{
    'GibV02/M_GibV02_Mobile'='GibV02/T_GibV02_Mobile_Cor'
    'IgorMestico/M_IgorMestico'='IgorMestico/T_IgorMestico_Cor'
    'JackkySmart/M_JackkySmart'='JackkySmart/T_JackkySmart_Cor'
    'IgorMestico/SK_IgorLivre_Skeleton'='IgorMestico/SK_IgorLivre'
    'IgorMestico/SK_IgorMestico_Skeleton'='IgorMestico/SK_IgorMestico'
    'JackkySmart/SK_JackkySmart_Skeleton'='JackkySmart/SK_JackkySmart'
}
function Read-Asset($name){
    $folder=if($name.StartsWith('UI/')){$name}else{"Characters/Elenco/$name"}
    $path="Content/$folder.uasset"
    $bytes=[IO.File]::ReadAllBytes("$root/$ue/$path")
    @{File=$path;Ref="/Game/$folder";Text=[Text.Encoding]::ASCII.GetString($bytes);Hash=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes))}
}
$verified=@{}
$rows=@(foreach($name in @($src.Keys)+@($links.Keys)){
    $asset=Read-Asset $name
    $origin=if($src.Contains($name)){$name}else{$links[$name]}
    $file="$art/$($src[$origin])"
    $sha=(Get-FileHash -LiteralPath "$root/$file").Hash
    $via=''
    if($name -eq $origin){
        $md5=(Get-FileHash -LiteralPath "$root/$file" -Algorithm MD5).Hash
        $ok=$asset.Text -match ('"FileMD5"\s*:\s*"'+$md5+'"')
        $mode='Importação'
    }else{
        $other=Read-Asset $origin
        $via=$other.File
        $from,$to=if($name.EndsWith('_Skeleton')){$other,$asset}else{$asset,$other}
        $ok=$verified[$origin] -and ($from.Text -cmatch ([regex]::Escape($to.Ref)+'(?=[.\x00])'))
        $mode='Referência Unreal'
    }
    $verified[$name]=$ok
    $key=''
    if($file.EndsWith('.fbx')){
        $key='AUT-'+[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes("$file|$sha"))).Substring(0,16)
        if(!(Test-Path -LiteralPath "$root/$private/autoria/$key.json")){$ok=$false}
        else{
            $draft=Get-Content -LiteralPath "$root/$private/autoria/$key.json" -Raw|ConvertFrom-Json
            $ok=$ok -and $draft.Arquivo -ceq $file -and $draft.SHA256 -ceq $sha -and $draft.Chave -ceq $key
        }
    }
    $verified[$name]=$ok
    [pscustomobject]@{Arquivo=$asset.File;SHA256=$asset.Hash;Tipo=$mode;Via=$via;Fonte=$file;FonteSHA256=$sha;Ficha=$key;VinculoTecnico=$ok}
})
$bad=@($rows|Where-Object {!$_.VinculoTecnico})
if($Gravar){
    $out='build/regulatorio/REG-IA-09T-'+(Get-Date -Format yyyyMMdd-HHmmss-fff)
    foreach($p in 'build','build/regulatorio',$out){
        if((Test-Path "$root/$p") -and ((Get-Item "$root/$p" -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Redirecionamento recusado'}
    }
    git -C $root check-ignore -q -- "$out/vinculos.csv"
    if($LASTEXITCODE){throw 'Exclusão Git ausente'}
    [void][IO.Directory]::CreateDirectory("$root/$out")
    $rows|Export-Csv -LiteralPath "$root/$out/vinculos.csv" -NoClobber
    $out
}
$bad|Select-Object -ExpandProperty Arquivo
"$($src.Count) importações | $($links.Count) referências | $($bad.Count) divergências | sem decisão de autoria"
if($bad.Count){exit 2}
exit 0
