#requires -Version 7.3
[CmdletBinding()]
param([string]$Cofre="G:/Lobo",[switch]$FontePadrao,[switch]$Legado,[switch]$Gravar)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent | Split-Path -Parent
$chars=Join-Path $Cofre 'Livros/Personagens'
$items=Join-Path $Cofre 'Jogo/Itens'
if(!(Test-Path -LiteralPath $chars -PathType Container)){throw 'Cofre sem Livros/Personagens.'}
$names=@{}
foreach($file in Get-ChildItem -LiteralPath $chars -Filter '*.md' -File){
    $names[$file.BaseName]=[bool](Select-String -LiteralPath $file.FullName -Pattern '^##\s+(?:\d+\.\s*)?(?:Vestimentas.*acessórios|Acessórios e equipamentos)\s*$' -Quiet)
}
$classic=Get-Content "$root/data/presentation/catalogo_equipamentos_classico.json" -Raw | ConvertFrom-Json
$standard=Get-Content "$root/data/presentation/catalogo_equipamentos_padrao.json" -Raw | ConvertFrom-Json
$bank=Join-Path $Cofre 'Jogo/Banco de Itens, Habilidades e Equipamentos'
if($FontePadrao -and ($Legado -or !(Test-Path -LiteralPath $bank -PathType Container))){throw "Fonte exige banco atual."}
if(!$Legado -and (Test-Path -LiteralPath $bank -PathType Container)){
    . "$PSScriptRoot/Ler-Banco.ps1"
    exit $LASTEXITCODE
}
if(!(Test-Path -LiteralPath $items -PathType Container)){
    Write-Host "$($names.Count) fichas. Falta Jogo/Itens. Nenhuma exportação."
    exit 2
}
function Read-ItemNote($file){
    $fields=@{}
    $lines=@(Get-Content -LiteralPath $file.FullName -Encoding utf8 -TotalCount 32)
    if($lines[0] -ne '---'){throw 'Cabeçalho ausente.'}
    for($i=1;$i -lt $lines.Count;$i++){
        $line=$lines[$i].Trim()
        if($line -eq '---'){return $fields}
        if(!$line -or $line.StartsWith('#')){continue}
        if($line -cnotmatch '^(id_item|origem_canonica|modo_alvo|portador):\s*(.+)$'){throw 'Campo inválido no cabeçalho.'}
        $key=$Matches[1];$v=$Matches[2].Trim()
        if($v -match '^(["''])(.*)\1$'){$v=$Matches[2].Trim()}
        if(!$v -or $fields.ContainsKey($key)){throw "Campo vazio ou repetido: $key"}
        $fields[$key]=$v
    }
    throw 'Feche o cabeçalho em até 32 linhas.'
}
$ids=@{}
$records=@(foreach($note in Get-ChildItem -LiteralPath $items -File -Filter '*.md' | Sort-Object Name){
    try{
        $f=Read-ItemNote $note
        $id=$f.id_item
        if($id -cnotmatch '^[A-Za-z0-9][A-Za-z0-9._-]{0,95}$' -or $ids.ContainsKey($id)){throw 'ID inválido ou duplicado.'}
        $ids[$id]=$true
        if($f.modo_alvo -cnotin 'classico','padrao','cosmetico_ponte'){throw 'Modo inválido.'}
        if(!$f.origem_canonica){throw 'Origem ausente.'}
        if($f.portador -notmatch '^\[\[(?:Livros/Personagens/)?([^\[\]\\/|#]+)(?:\|[^\[\]]+)?\]\]$'){throw 'Use o vínculo [[Ficha]] no portador.'}
        $name=$Matches[1]
        if(!$names[$name]){throw 'Ficha ou seção de acessórios não encontrada.'}
        $mode=if($classic.items.itemId -ccontains $id){'classico'}elseif(($standard.sets4Piece.setId+$standard.sets2Piece.setId) -ccontains $id){'padrao'}
        if($mode -and $mode -cne $f.modo_alvo){throw 'Modo incompatível com o catálogo.'}
        [ordered]@{id_item=$id;origem_canonica=$f.origem_canonica;modo_alvo=$f.modo_alvo;portador=$name;catalogado=[bool]$mode}
    }catch{throw "$($note.Name) — $($_.Exception.Message)"}
})
if(!$records.Count){Write-Host 'Sem notas de itens. Nada exportado.';exit 2}
$json=[ordered]@{versao=1;itens=$records} | ConvertTo-Json -Depth 5
if($Gravar){
    $dir=Join-Path $root 'build/qa-p2/obsidian'
    [void][IO.Directory]::CreateDirectory($dir)
    [IO.File]::WriteAllText("$dir/itens.json",$json)
}
Write-Host "$($records.Count) notas válidas. Exportação local: $Gravar."
exit 0
