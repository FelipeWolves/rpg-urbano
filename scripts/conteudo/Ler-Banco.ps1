# Incluído por Itens-Obsidian.ps1. Apenas inventário editorial local.
$folders=@{'Modo Ambos'='ambos';'Modo Classico'='classico';'Modo Padrão'='padrao'}
$sets=@($standard.sets4Piece)+@($standard.sets2Piece)
$catalog=@($classic.items)+$sets
$dir="$root/build/qa-p2/obsidian"
$target="$dir/banco.json"
$before=@{}
if(Test-Path -LiteralPath $target){
    $old=Get-Content -LiteralPath $target -Raw | ConvertFrom-Json
    foreach($entry in $old.notas){$before[$entry.arquivo]=$entry.sha256}
}
$seen=@{}
$records=@(foreach($folder in ($folders.Keys | Sort-Object)){
    $base=Join-Path $bank $folder
    if(!(Test-Path -LiteralPath $base -PathType Container)){continue}
    foreach($file in Get-ChildItem -LiteralPath $base -File -Recurse -Filter *.md | Sort-Object FullName){
        $rel=[IO.Path]::GetRelativePath($Cofre,$file.FullName).Replace('\','/')
        try{
            $lines=@(Get-Content -LiteralPath $file.FullName -Encoding utf8 -TotalCount 64)
            if($lines[0] -ne '---'){throw 'Cabeçalho ausente'}
            $fields=@{};$books=@();$closed=$false;$key=''
            foreach($line in ($lines | Select-Object -Skip 1)){
                if($line -eq '---'){$closed=$true;break}
                if(!$line.Trim() -or $line -match '^\s*#'){continue}
                if($key -eq 'livros' -and $line -match '^\s*-\s+(.+)$'){
                    $books+=$Matches[1].Trim().Trim('"',"'")
                    continue
                }
                if($line -notmatch '^([\w-]+):\s*(.*)$'){throw 'Formato de cabeçalho não suportado'}
                $key=$Matches[1]
                if($fields.ContainsKey($key)){throw "Campo repetido $key"}
                $fields[$key]=$Matches[2].Trim().Trim('"',"'")
            }
            if(!$closed){throw 'Cabeçalho não fechado em 64 linhas'}
            foreach($key in 'tipo','modo','origem','personagem'){if(!$fields[$key]){throw "Falta $key"}}
            if($fields.modo -ne $folders[$folder]){throw 'Modo diferente da pasta'}
            $issues=@()
            if(!$books.Count){$issues+='Conferir livros'}
            $person=$fields.personagem
            if($person -ne 'Geral'){
                if($person -match '^\[\[(?:Livros/Personagens/)?([^/\\\[\]#|]+)(?:\|[^\]]+)?\]\]$'){$person=$Matches[1]}
                else{$issues+='Conferir formato do vínculo'}
                if(!$names.ContainsKey($person)){$issues+='Ficha não localizada'}
            }
            $id=$fields.id_item
            $found=$false
            if($id){
                if($id -cnotmatch '^[A-Za-z0-9][A-Za-z0-9._-]{0,95}$' -or $seen.ContainsKey($id)){throw 'ID inválido ou duplicado'}
                $seen[$id]=$true
                $mode=if($classic.items.itemId -ccontains $id){'classico'}elseif($sets.setId -ccontains $id){'padrao'}
                $found=[bool]$mode
                if(!$found){$issues+='ID fora dos catálogos'}
                elseif($fields.modo -notin 'ambos',$mode){$issues+='Modo incompatível com ID'}
            }else{$issues+='Sem ID técnico'}
            $suggestions=@(foreach($item in $catalog){
                if($item.displayName -eq $file.BaseName){if($item.itemId){$item.itemId}else{$item.setId}}
            })
            $hash=(Get-FileHash -LiteralPath $file.FullName).Hash
            $change=if(!$before.ContainsKey($rel)){'nova'}elseif($before[$rel] -ne $hash){'alterada'}else{'igual'}
            [void]$before.Remove($rel)
            [ordered]@{arquivo=$rel;sha256=$hash;mudanca=$change;tipo=$fields.tipo;modo=$fields.modo;origem=$fields.origem;livros=$books;personagem=$person;id_item=$id;catalogado=$found;candidatosPorNome=$suggestions;revisar=$issues}
        }catch{throw "$rel — $($_.Exception.Message)"}
    }
})
if(!$records.Count){Write-Host 'Banco sem notas. Relatório preservado.';exit 2}
$removed=@($before.Keys | Sort-Object)
$missing=@($records|Where-Object {$_.revisar -contains 'Ficha não localizada'})
$unmapped=@($sets.setId|Where-Object {$_ -cnotin $records.id_item})
if($FontePadrao){
    . "$root/scripts/regulatorio/Fonte-Padrao.ps1"
    Export-LoboFontePadrao $root $Cofre $records
    exit 0
}
$report=[ordered]@{versao=1;data=(Get-Date -Format o);notas=$records;ausentesDesdeUltimaLeitura=$removed;conjuntosPadraoSemVinculo=$unmapped}
if($Gravar){
    [void][IO.Directory]::CreateDirectory($dir)
    $tmp="$target.$([guid]::NewGuid()).tmp"
    $report|ConvertTo-Json -Depth 7 | Out-File -LiteralPath $tmp -NoClobber -Encoding utf8NoBOM
    [IO.File]::Move($tmp,$target,$true)
    Write-Host "Relatório local $target"
}
Write-Host "$($records.Count) notas | $(@($records|Where-Object mudanca -eq nova).Count) novas | $(@($records|Where-Object mudanca -eq alterada).Count) alteradas | $($removed.Count) ausentes"
Write-Host "$($missing.Count) vínculos sem ficha | $(@($records|Where-Object catalogado).Count) IDs conhecidos | $($unmapped.Count) conjuntos padrão sem vínculo"
if($removed.Count -or $unmapped.Count -or @($records | Where-Object {$_.revisar.Count}).Count){exit 2}
exit 0
