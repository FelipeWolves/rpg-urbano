#requires -Version 7.3
[CmdletBinding()]
param(
    [ValidateSet('Ajuda','Impacto','Obsidian','Diagnostico','Catalogo','Personagens','Movimento','Transferir','Repouso','Postura','Clipes','Laboratorio','Marcha','AtlasJackky','Reimportacao','Paineis','Evidencias','Caminhos','Prevencao','Autoria','Midia','Visual','Entradas','Distribuicao','Backup','Geracoes','Avisos','Comparar','Auditar')][string]$Acao='Ajuda',
    [ValidatePattern('^[\p{L}\d._ -]+$')][string]$Filtro,
    [ValidatePattern('^REG-IA-02-\d{8}-\d{6}-\d{3}$')][string]$Inventario,
    [ValidatePattern('^[0-9][a-z0-9._-]+$')][string]$Versao,
    [ValidatePattern('^[a-zA-Z0-9][a-zA-Z0-9_-]{0,59}\.txt$')][string]$Rascunho,
    [ValidatePattern('^[a-f0-9]{24}$')][string]$Referencia,
    [ValidatePattern('^lab-\d{8}-\d{6}$')][string]$Lab,
    [ValidateSet('Editor','Windows','Virtual','S23')][string]$Ambiente,
    [ValidatePattern('^[a-f0-9]{7,40}$')][string]$Base,
    [string]$Pacote,
    [ValidateRange(1,2147483647)][int]$VersionCode,
    [string]$Area,[string]$Caso,[string]$Tipo,[string]$Resultado,
    [string]$Responsavel,[string]$Evidencia,[switch]$Historico,
    [string]$Candidato,
    [switch]$Gravar
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if(($Historico -or $Area -or $Caso -or $Tipo -or $Resultado -or $Responsavel -or $Evidencia -or $Ambiente -or $Base -or $Pacote -or $VersionCode) -and $Acao -ne 'Impacto'){throw 'Use Impacto.'}
if((($Referencia -and $Acao -ne 'Impacto') -or $Candidato) -and $Acao -ne 'Reimportacao'){throw 'Use Reimportacao.'}
if(($Rascunho -and $Acao -ne 'Prevencao') -or ($Filtro -and $Acao -ne 'Catalogo') -or ($Inventario -and $Acao -ne 'Comparar') -or
    ($Versao -and $Acao -notin 'Auditar','Visual','Distribuicao','Impacto') -or ($Gravar -and $Acao -notin 'Impacto','Obsidian','Diagnostico','Reimportacao','Paineis','Comparar','Geracoes','Backup','Prevencao','Autoria','Midia','Visual','Entradas','Distribuicao')){throw 'Parâmetros incompatíveis. Consulte a ajuda.'}
switch($Acao){
    'Impacto' {
        if($Base -and $Referencia){throw 'Escolha -Base ou -Referencia.'}
        $python=Join-Path (& "$PSScriptRoot/unreal/Localizar.ps1") 'Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe'
        if(!(Test-Path -LiteralPath $python)){throw 'Python 3.13 da Unreal não encontrado.'}
        $opt=@()
        if($Historico){$opt+='--historico'}
        foreach($field in 'Area','Caso','Tipo','Resultado','Responsavel','Evidencia'){
            if($PSBoundParameters.ContainsKey($field)){$opt+="--$($field.ToLowerInvariant())=$($PSBoundParameters[$field])"}
        }
        if($Ambiente){$opt+="--ambiente=$Ambiente"}
        if($Base){$opt+="--base=$Base"}
        if($Referencia){$opt+="--referencia=$Referencia"}
        if($Pacote){$opt+="--pacote=$Pacote"}
        if($Versao){$opt+="--versao=$Versao"}
        if($VersionCode){$opt+="--codigo=$VersionCode"}
        if($Gravar){$opt+='--gravar'}
        & $python -B -X utf8 "$PSScriptRoot/projeto/impacto.py" @opt
        exit $LASTEXITCODE
    }
    'Obsidian' {
        & pwsh -NoProfile -File "$PSScriptRoot/conteudo/Itens-Obsidian.ps1" -Gravar:$Gravar
        exit $LASTEXITCODE
    }
    'Diagnostico' {
        & pwsh -NoProfile -File "$PSScriptRoot/projeto/Diagnostico.ps1" -Gravar:$Gravar
        exit $LASTEXITCODE
    }
    'Ajuda' {
        'Impacto [-Gravar]          Triagem por ambiente. Use -Base SHA ou -Referencia ID.'
        'Obsidian [-Gravar]          Compara notas do banco com o inventário local.'
        'Diagnostico [-Gravar]       Confere o projeto e opcionalmente salva o relatório local.'
        'LOBO | PowerShell 7.3+ | scripts/README.md'
        'Catalogo [-Filtro palavra]  Lista arquivos sem executá-los.'
        'Reimportacao               -Gravar antes ou -Referencia ID depois. Aceita -Candidato pasta.'
        'AtlasJackky                Verifica a marcha e o Smart original na prévia local do Editor.'
        'Marcha                     -Lab lab-AAAAMMDD-HHMMSS. Captura a prévia da Unreal.'
        'Laboratorio                Importa e confere Jackky em projeto isolado da Unreal.'
        'Clipes                     Converte e reconstrói a prévia do Jackky sem importar.'
        'Postura                    Postura, locomoção e casaco do Jackky.'
        'Repouso                    Ensaio de apoio e parada do Jackky.'
        'Transferir                 Ensaio local Gib V2 para Jovem Lobo, sem importar.'
        'Movimento                  Mede continuidade e apoio nas corridas exportadas.'
        'Personagens                Examina poses já exportadas no Blender e gera pranchas.'
        'Paineis [-Gravar]           Confere ou sincroniza progresso, filas e relatórios.'
        'Evidencias                  Compara os insumos dos ensaios da P1 sem abrir o jogo.'
        'Caminhos                    Confere caminhos do Git e das entregas locais.'
        'Prevencao [-Rascunho nome.txt] [-Gravar]  Triagem de prompts e código.'
        'Distribuicao [-Versao nome] [-Gravar]  Confere restrições para envio externo.'
        'Entradas [-Gravar]          Mostra pendências de ativos antes de compilar.'
        'Visual [-Versao nome] [-Gravar]  Compara artes, fontes e avisos com a versão local.'
        'Midia [-Gravar]             Confere áudio, vídeos e créditos ou grava relatório local.'
        'Autoria [-Gravar]           Confere intervenções por versão 3D ou cria fichas privadas.'
        'Backup [-Gravar]            Confere a última cópia ou cria e verifica outra.'
        'Geracoes [-Gravar]          Confere tarefas e fichas locais de autoria.'
        'Avisos                      Verifica referências locais da interface.'
        'Comparar -Inventario ID [-Gravar]  Compara inventário existente com r18.'
        'Auditar -Versao V           Gera inventário e relatório local em build/regulatorio.'
    }
    'Reimportacao' {
        $python=Join-Path (& "$PSScriptRoot/unreal/Localizar.ps1") 'Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe'
        if(!(Test-Path -LiteralPath $python)){$python='python'}
        if($Gravar -and !$Referencia -and !$Candidato){$opcoes=@('--gravar')}
        elseif($Referencia -and !$Gravar){
            $opcoes=@('--referencia',$Referencia)
            if($Candidato){$opcoes+=@('--candidato',(Resolve-Path -LiteralPath $Candidato).Path)}
        }else{throw 'Use -Gravar ou -Referencia ID.'}
        & $python -B -X utf8 "$PSScriptRoot/unreal/reimportacao.py" @opcoes
        exit $LASTEXITCODE
    }
    'AtlasJackky' {
        & pwsh -NoProfile -File "$PSScriptRoot/unreal/Conferir-Jackky.ps1"
        if($LASTEXITCODE){exit $LASTEXITCODE}
        & pwsh -NoProfile -File "$PSScriptRoot/unreal/Conferir-Jackky.ps1" -Original
        exit $LASTEXITCODE
    }
    'Marcha' {
        if(!$Lab){throw 'Informe -Lab lab-AAAAMMDD-HHMMSS'}
        & pwsh -NoProfile -File "$PSScriptRoot/unreal/Marcha.ps1" -Lab $Lab
        exit $LASTEXITCODE
    }
    'Laboratorio' {
        & pwsh -NoProfile -File "$PSScriptRoot/unreal/Laboratorio.ps1"
        exit $LASTEXITCODE
    }
    'Clipes' {
        & pwsh -NoProfile -File "$PSScriptRoot/unreal/Clipes.ps1"
        exit $LASTEXITCODE
    }
    'Postura' {
        & pwsh -NoProfile -File "$PSScriptRoot/unreal/Transferir.ps1" -Postura
        exit $LASTEXITCODE
    }
    'Repouso' {
        & pwsh -NoProfile -File "$PSScriptRoot/unreal/Transferir.ps1" -Repouso
        exit $LASTEXITCODE
    }
    'Transferir' {
        & pwsh -NoProfile -File "$PSScriptRoot/unreal/Transferir.ps1"
        exit $LASTEXITCODE
    }
    'Movimento' {
        & pwsh -NoProfile -File "$PSScriptRoot/unreal/Movimento.ps1"
        exit $LASTEXITCODE
    }
    'Personagens' {
        & pwsh -NoProfile -File "$PSScriptRoot/unreal/Triagem-Personagens.ps1"
        exit $LASTEXITCODE
    }
    'Catalogo' {
        $items=@(Get-ChildItem -LiteralPath $PSScriptRoot -File -Recurse
            Get-ChildItem -LiteralPath $root -File)
        foreach($item in ($items|Sort-Object FullName)){
            if($item.Extension -notin '.ps1','.psm1','.cmd','.bat','.py','.sh','.js','.mjs'){continue}
            $path=[IO.Path]::GetRelativePath($root,$item.FullName).Replace('\','/')
            if($Filtro -and !$path.Contains($Filtro,[StringComparison]::OrdinalIgnoreCase)){continue}
            $group=switch -Regex ($path){
                '^scripts/projeto/' {'Projeto';break}
                '^scripts/regulatorio/' {'Regulatório';break}
                '^scripts/builds/' {'Versões';break}
                '^scripts/unreal/' {'Unreal';break}
                '^scripts/Central\.ps1$' {'Central';break}
                '^scripts/(testar|verificar|validar|inspecionar|comparar)' {'Verificação';break}
                '^scripts/(preparar|sincronizar|empacotar)' {'Preparação';break}
                '^scripts/' {'Utilitário';break}
                default {'Atalho externo'}
            }
            "$group | $path"
        }
    }
    'Paineis' {
        & "$PSScriptRoot/projeto/Atualizar-Paineis.ps1" -Gravar:$Gravar
        exit $LASTEXITCODE
    }
    'Evidencias' {
        & "$PSScriptRoot/projeto/Conferir-Evidencias.ps1"
        exit $LASTEXITCODE
    }
    'Caminhos' {
        & "$PSScriptRoot/git/Conferir-Caminhos.ps1" -EntregasLocais
    }
    'Prevencao' {
        $options=@{Gravar=$Gravar}
        if($Rascunho){$options.Rascunho=$Rascunho}
        & "$PSScriptRoot/regulatorio/Conferir-Prevencao.ps1" @options
        exit $LASTEXITCODE
    }
    'Distribuicao' {
        $options=@{Gravar=$Gravar}
        if($Versao){$options.Versao=$Versao}
        & "$PSScriptRoot/regulatorio/Conferir-Distribuicao.ps1" @options
        exit $LASTEXITCODE
    }
    'Entradas' {
        & "$PSScriptRoot/Central.ps1" Avisos
        . "$PSScriptRoot/regulatorio/Controle-Entradas.ps1"
        $check=Get-LoboPrevia $root
        if($Gravar){
            $out='build/regulatorio/REG-IA-09-'+(Get-Date -Format yyyyMMdd-HHmmss-fff)
            foreach($dir in 'build','build/regulatorio',$out){
                if((Test-Path "$root/$dir") -and ((Get-Item "$root/$dir" -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Diretório redirecionado'}
            }
            git -C $root check-ignore -q -- "$out/entradas.csv"
            if($LASTEXITCODE){throw 'Falta exclusão Git'}
            [void][IO.Directory]::CreateDirectory("$root/$out")
            $check|ConvertTo-Json -Depth 5|Out-File "$root/$out/controle.json" -NoClobber
            if($check.Pendentes){$check.Entradas|Export-Csv "$root/$out/entradas.csv" -NoClobber}
            $out
        }
        "$($check.Total) entradas | $($check.Pendentes) pendentes | $($check.Experimentais.Count) experimentais aguardando resultado | Somente teste interno | distribuição bloqueada"
        if($check.Pendentes){$check.Entradas|Group-Object Motivo|ForEach-Object {"$($_.Count) · $($_.Name)"}}
        if($check.Pendentes){exit 2}
        exit 0
    }
    'Visual' {
        & "$PSScriptRoot/Central.ps1" Avisos
        $options=@{Gravar=$Gravar}
        if($Versao){$options.Versao=$Versao}
        & "$PSScriptRoot/regulatorio/Conferir-Visual.ps1" @options
        exit $LASTEXITCODE
    }
    'Midia' {
        & "$PSScriptRoot/regulatorio/Conferir-Midia.ps1" -Gravar:$Gravar
        exit $LASTEXITCODE
    }
    'Autoria' {
        & "$PSScriptRoot/regulatorio/Conferir-Autoria.ps1" -Gravar:$Gravar
        exit $LASTEXITCODE
    }
    'Backup' {
        & "$PSScriptRoot/regulatorio/Conferir-Backup.ps1" -Criar:$Gravar
        exit 0
    }
    'Geracoes' {
        & "$PSScriptRoot/regulatorio/Conferir-Geracoes.ps1" -Gravar:$Gravar
        exit $LASTEXITCODE
    }
    'Avisos' {
        $project="$root/experiments/unreal/RpgEngineProbe"
        $cpp=Get-Content -Raw -LiteralPath "$project/Source/RpgEngineProbe/ProbeCredits.cpp"
        $refs=@([regex]::Matches($cpp,'TEXT\("((?:Common|Win64|Android)/[\w.-]+\.txt)"\)')|ForEach-Object {$_.Groups[1].Value})
        $dir="$project/Content/Notices"
        $actual=@(Get-ChildItem -LiteralPath $dir -File -Recurse -Filter '*.txt'|ForEach-Object {[IO.Path]::GetRelativePath($dir,$_.FullName).Replace('\','/')})
        if(!$refs.Count -or !$actual.Count){throw 'Inventário de avisos vazio'}
        $diff=Compare-Object $refs $actual -CaseSensitive
        if($diff){throw "Referências e arquivos divergentes: $($diff.InputObject -join ', ')"}
        foreach($p in $refs){
            $body=[IO.File]::ReadAllText("$dir/$p",[Text.UTF8Encoding]::new($false,$true))
            if([string]::IsNullOrWhiteSpace($body) -or $body.Contains([char]0xfffd)){throw "Texto inválido: $p"}
        }
        foreach($group in 'Common','Win64','Android'){
            $n=@($refs -like "$group/*").Count
            if(!$n){throw "Grupo ausente: $group"}
            "$group | $n"
        }
        "OK | $($refs.Count) referências locais. Empacotamento e termos não avaliados."
    }
    {$_ -in 'Comparar','Auditar'} {
        if($Acao -eq 'Auditar'){
            if(!$Versao){throw 'Informe -Versao com o identificador completo da build local.'}
            $result=& "$PSScriptRoot/regulatorio/Auditar-Dependencias.ps1" -Versao $Versao
            $Inventario=Split-Path -Leaf $result[-1]
            $Gravar=$true
        }
        if(!$Inventario){throw 'Informe -Inventario com o nome da pasta REG-IA-02-...'}
        & "$PSScriptRoot/regulatorio/Comparar-Dependencias.ps1" -Inventario $Inventario -Gravar:$Gravar
        exit $LASTEXITCODE
    }
}
