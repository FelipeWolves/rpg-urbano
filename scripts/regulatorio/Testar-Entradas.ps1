#requires -Version 7.3
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Controle-Entradas.ps1"
$dir=Join-Path ([IO.Path]::GetTempPath()) ('lobo-09-'+[guid]::NewGuid().ToString('N'))
$private='entregas/11-distribuicao-servicos-e-direitos/privado'
$prefix='experiments/unreal/RpgEngineProbe/'
function Verify-Count([int]$n){
    $result=Get-LoboEntradas $dir $files
    if($result.Pendentes -ne $n -or $result.DistribuicaoPermitida){throw "Resultado indevido. Esperado $n"}
}
function Expect-Block([scriptblock]$Action,[string]$Reason){
    try{& $Action}catch{if($_.Exception.Message -like "*$Reason*"){return};throw}
    throw "Bloqueio ausente $Reason"
}
try{
    foreach($path in "$private/evidencias","$prefix/Source/RpgEngineProbe","$prefix/Content/Notices/Common",'entregas/07'){
        [void][IO.Directory]::CreateDirectory("$dir/$path")
    }
    git -C $dir init -q
    if($LASTEXITCODE){throw 'Git não disponível'}
    "/$private/"|Set-Content "$dir/.gitignore"
    $notice='Content/Notices/Common/teste.txt'
    'TEXT("Common/teste.txt")'|Set-Content "$dir/$prefix/Source/RpgEngineProbe/ProbeCredits.cpp"
    'aviso'|Set-Content "$dir/$prefix$notice"
    $old=Import-Csv "$PSScriptRoot/referencia-r18/entradas.csv"|Select-Object -First 1
    $files=@(@{Path=$prefix+$notice;SHA256=(Get-FileHash "$dir/$prefix$notice").Hash},@{Path=$prefix+$old.Path;SHA256=$old.SHA256})
    Verify-Count 0
    $asset='Content/teste.uasset'
    $files+=@{Path=$prefix+$asset;SHA256='A'*64}
    Verify-Count 1
    $row=(Get-LoboEntradas $dir $files).Entradas[0]
    $row.Prova="$private/evidencias/registro.txt"
    # Notas sintéticas, sem acesso ao cofre real.
    New-Item -ItemType Directory "$dir/data/presentation" | Out-Null
    $cat="$dir/data/presentation/catalogo_equipamentos_padrao.json"
    '{"sets4Piece":[{"setId":"SET_STD_A"}],"sets2Piece":[{"setId":"SET_STD_B"}]}' | Set-Content $cat
    "$private/" | Set-Content "$dir/.gitignore"
    $catalogPath='Content/Presentation/data/presentation/catalogo_equipamentos_padrao.json'
    $catalogHash=(Get-FileHash $cat).Hash
    $link=[pscustomobject]@{Arquivo=$catalogPath;SHA256=$catalogHash;Fonte='data/presentation/catalogo_equipamentos_padrao.json';FonteSHA256=$catalogHash}
    if(!(Test-LoboFontes59 $dir $catalogPath $catalogHash @($link))){throw 'JSON de trabalho recusado'}
    if((Test-LoboFontes59 $dir $catalogPath $catalogHash @()) -or
       (Test-LoboFontes59 $dir $catalogPath $catalogHash @($link,$link)) -or
       (Test-LoboFontes59 $dir $catalogPath ('0'*64) @($link))){throw 'Vínculo ausente, repetido ou de outra versão aceito'}
    if(Test-LoboFontes59 $dir 'Content/Presentation/assets/runtime/hub/logo-lobo.png' $catalogHash @($link)){throw 'Ícone sem fontes aceito'}
    $link.FonteSHA256='0'*64
    if(Test-LoboFontes59 $dir $catalogPath $catalogHash @($link)){throw 'Fonte divergente aceita'}
    $notes=@(foreach($id in 'SET_STD_A','SET_STD_B'){
        @('---',"id_item: $id",'modo: ambos','---','Texto de teste') | Set-Content "$dir/$id.md"
        @{arquivo="$id.md";id_item=$id;modo='ambos';catalogado=$true;sha256=(Get-FileHash "$dir/$id.md").Hash}
    })
    Expect-Block {Export-LoboFontePadrao $dir $dir @($notes[0])} 'sem vínculo'
    Export-LoboFontePadrao $dir $dir $notes
    $source=Get-ChildItem "$dir/$private/evidencias/notas-*.md"
    $sample=[pscustomobject]@{Arquivo='Content/Presentation/data/presentation/catalogo_equipamentos_padrao.json';SHA256=(Get-FileHash $cat).Hash;Editavel="$private/evidencias/$($source.Name)";EditavelSHA256=(Get-FileHash $source.FullName).Hash}
    if(!(Test-LoboEditavel $dir $sample)){throw 'Fonte textual recusada'}
    $sample.Arquivo='Content/logo.png'
    if(Test-LoboEditavel $dir $sample){throw 'Nota aceita para imagem'}
    $sample.Arquivo='Content/Presentation/data/presentation/catalogo_equipamentos_padrao.json'
    Add-Content $source.FullName 'mudança'
    if(Test-LoboEditavel $dir $sample){throw 'Nota alterada aceita'}
    $sample.EditavelSHA256=(Get-FileHash $source.FullName).Hash
    if(Test-LoboEditavel $dir $sample){throw 'Hash interno divergente aceito'}
    $row.Editavel='entregas/07/teste.blend'
    $row.IA='Sim'
    $row.Revisor='Teste'
    $row.Data='2026-01-01'
    $row.Origem='Exemplo'
    $row.Decisao='TesteInterno'
    $row.Intervencao='Exemplo de alteração manual'
    $row.Substancial='Sim'
    'registro de teste'|Set-Content "$dir/$($row.Prova)"
    $row.ProvaSHA256=(Get-FileHash "$dir/$($row.Prova)").Hash
    $row|Export-Csv "$dir/$private/entradas.csv"
    Verify-Count 1
    'editável fictício'|Set-Content "$dir/$($row.Editavel)"
    $row.EditavelSHA256=(Get-FileHash "$dir/$($row.Editavel)").Hash
    $row|Export-Csv "$dir/$private/entradas.csv"
    Verify-Count 0
    $row.Decisao='Revisar'
    $row.Motivo='nota privada de exemplo'
    $row|Export-Csv "$dir/$private/entradas.csv"
    Verify-Count 1
    $draft=(Get-LoboEntradas $dir $files).Entradas[0]
    if($draft.Motivo -ne 'Rever campos e decisão humana' -or $draft.Prova){throw 'Registro pendente exposto ou classificado incorretamente'}
    $row.Decisao='TesteInterno'
    $row|Export-Csv "$dir/$private/entradas.csv"
    $files[-1].SHA256='B'*64
    Verify-Count 1
    $files[-1].SHA256=$row.SHA256
    'alterada'|Set-Content "$dir/$($row.Prova)"
    Verify-Count 1
    # O ensaio pode começar antes da intervenção. A permissão precisa existir.
    $testPath="$dir/$private/testes-personagens.csv"
    $person='Content/Characters/Elenco/Teste/SK_Teste.uasset'
    $files[-1].Path=$prefix+$person
    $trial=[pscustomobject]@{
        ID='personagem-1';Arquivo=$person;SHA256=$files[-1].SHA256;Origem='Exemplo controlado'
        Ferramenta='Ferramenta de teste';Responsavel='Equipe teste';Objetivo='Rig';Data='2026-01-01'
        Fonte=$row.Editavel;FonteSHA256=$row.EditavelSHA256;Prova=$row.Prova
        ProvaSHA256=(Get-FileHash "$dir/$($row.Prova)").Hash;Permissao='Verificada'
        Uso='Somente teste interno';Estado='EmTeste';Resultado='';DataResultado=''
    }
    function Check-Trial([int]$count){
        $trial|Export-Csv -LiteralPath $testPath
        Verify-Count $count
    }
    Check-Trial 0
    $guard=Get-LoboEntradas $dir $files
    if($guard.Experimentais.Count -ne 1 -or $guard.Experimentais[0].Uso -cne 'Somente teste interno'){throw 'Etiqueta ausente'}
    foreach($field in 'ID','Origem','Ferramenta','Responsavel','Objetivo','Data','Fonte','FonteSHA256','Prova','ProvaSHA256','Permissao','Uso'){
        $value=$trial.$field
        $trial.$field=''
        Check-Trial 1
        $trial.$field=$value
    }
    $files[-1].SHA256='D'*64
    Check-Trial 1
    $files[-1].SHA256=$trial.SHA256
    $trial.Arquivo='Content/Hub/Mapa.uasset'
    $files[-1].Path=$prefix+$trial.Arquivo
    Check-Trial 1
    $trial.Arquivo=$person
    $files[-1].Path=$prefix+$person
    $trial.Resultado='Inspecionado'
    $trial.DataResultado='2026-01-02'
    Check-Trial 1
    foreach($status in 'Descartar','ReferenciaInterna','Acabamento'){
        $trial.Estado=$status
        Check-Trial 1
        if((Get-LoboEstadoTeste $dir $trial $person $trial.SHA256) -cne "Teste encerrado ($status)"){throw 'Encerramento inválido'}
    }
    $trial.DataResultado='2025-01-01'
    if((Get-LoboEstadoTeste $dir $trial $person $trial.SHA256) -notlike 'Resultado*'){throw 'Data invertida aceita'}
    $trial.Estado='EmTeste'
    $trial.DataResultado=''
    $trial.Resultado=''
    'nova prova'|Set-Content "$dir/$($trial.Prova)"
    Check-Trial 1
    $trial.ProvaSHA256=(Get-FileHash "$dir/$($trial.Prova)").Hash
    Check-Trial 0
    'fonte modificada'|Set-Content "$dir/$($trial.Fonte)"
    Check-Trial 1
    'OK | ensaio interno, dados obrigatórios, escopo, identidade, fontes, prova e encerramento'
    $files[0].SHA256='C'*64
    Expect-Block {Get-LoboEntradas $dir $files} 'Aviso diferente'
    Assert-LoboDestino ([pscustomobject]@{Maturidade='alfa-candidata'})
    Assert-LoboDestino ([pscustomobject]@{Maturidade='beta-fechado';Destino='Interno'})
    foreach($target in 'Loja','Publico','Internoo'){
        Expect-Block {Assert-LoboDestino ([pscustomobject]@{Maturidade='alfa';Destino=$target})} 'distribuição bloqueada'
    }
    foreach($level in 'beta-aberto','producao'){
        Expect-Block {Assert-LoboDestino ([pscustomobject]@{Maturidade=$level;Destino='Interno'})} 'distribuição bloqueada'
    }
    'OK | referência, prova, editável, hash, avisos, uso interno e bloqueio de distribuição'
}finally{
    $path=[IO.Path]::GetFullPath($dir)
    if((Split-Path $path -Leaf) -match '^lobo-09-[a-f0-9]{32}$' -and (Split-Path $path -Parent) -eq [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath([IO.Path]::GetTempPath()))){
        Remove-Item -LiteralPath $path -Recurse -Force
    }
}
