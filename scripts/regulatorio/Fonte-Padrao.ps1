# Fonte textual privada, exclusiva do catálogo de equipamentos padrão.
function Get-LoboConjuntos($Raiz,$Hash){
    $path="$Raiz/data/presentation/catalogo_equipamentos_padrao.json"
    if((Get-FileHash -LiteralPath $path).Hash -ne $Hash){throw 'Versão do catálogo divergente'}
    $catalog=Get-Content -LiteralPath $path -Raw | ConvertFrom-Json
    $ids=@($catalog.sets4Piece.setId)+@($catalog.sets2Piece.setId)
    if(!$ids.Count -or ($ids -notmatch '^SET_STD_[A-Z0-9_]+$') -or ($ids | Sort-Object -Unique).Count -ne $ids.Count){throw 'IDs inválidos'}
    return $ids
}

function Export-LoboFontePadrao($Raiz,$Cofre,$Notas){
    $hash=(Get-FileHash "$Raiz/data/presentation/catalogo_equipamentos_padrao.json").Hash
    $ids=@(Get-LoboConjuntos $Raiz $hash)
    $text="# LOBO | $hash"
    $missing=0
    foreach($id in $ids){
        $matchesId=@($Notas | Where-Object { $_.id_item -ceq $id -and $_.modo -cin 'ambos','padrao' -and $_.catalogado })
        if($matchesId.Count -ne 1){$missing++;continue}
        $note=$matchesId[0]
        $path=$Cofre
        foreach($part in $note.arquivo.Split('/')){
            if($part -in '..','.',''){throw 'Caminho inválido'}
            $path=Join-Path $path $part
            if((Get-Item -LiteralPath $path -Force).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Link recusado'}
        }
        $bytes=[IO.File]::ReadAllBytes($path)
        if([Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes)) -ne $note.sha256){throw 'Nota alterada'}
        $body=[Text.Encoding]::UTF8.GetString($bytes)
        if($body.TrimStart([char]0xfeff) -notmatch '(?s)^---\r?\n.*?\n---\r?\n\s*\S'){throw 'Nota sem texto'}
        $text+="`n`n## LOBO | $id | $($note.sha256)`n$body"
    }
    if($missing){throw "$missing de $($ids.Count) conjuntos sem vínculo único e compatível. Nenhuma fonte gravada."}
    $dir='entregas/11-distribuicao-servicos-e-direitos/privado/evidencias'
    $digest=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($text)))
    $file="$dir/notas-$($digest.Substring(0,16)).md"
    git -C $Raiz check-ignore -q -- $file
    if($LASTEXITCODE){throw 'Destino privado sem proteção Git'}
    $parent=$Raiz
    foreach($part in $dir.Split('/')){
        $parent=Join-Path $parent $part
        if((Get-Item -LiteralPath $parent -Force).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Destino inválido'}
    }
    if(!(Test-Path -LiteralPath "$Raiz/$file")){New-Item -ItemType File -Path "$Raiz/$file" -Value $text | Out-Null}
    if((Get-FileHash -LiteralPath "$Raiz/$file").Hash -ne $digest){throw 'Fonte divergente'}
    Write-Host "Editavel=$file EditavelSHA256=$digest | revisão humana pendente"
}

function Test-LoboEditavel($Raiz,$Ficha){
    if(!(Test-LoboProva $Raiz $Ficha.Editavel $Ficha.EditavelSHA256)){return $false}
    if($Ficha.Arquivo -cne 'Content/Presentation/data/presentation/catalogo_equipamentos_padrao.json'){
        return $Ficha.Editavel -match '\.(blend|psd|kra|xcf|ora|afphoto|ai|svg|uasset|umap)$'
    }
    if($Ficha.Editavel -cnotmatch '^entregas/11-distribuicao-servicos-e-direitos/privado/evidencias/notas-[A-F0-9]{16}\.md$'){return $false}
    try{
        $ids=@(Get-LoboConjuntos $Raiz $Ficha.SHA256)
        $text=Get-Content -LiteralPath "$Raiz/$($Ficha.Editavel)" -Raw
        $parts=$text -csplit "\n\n## LOBO \| "
        if($parts.Count -ne 1+$ids.Count -or $parts[0] -cne "# LOBO | $($Ficha.SHA256)"){return $false}
        for($i=0;$i -lt $ids.Count;$i++){
            if($parts[$i+1] -cnotmatch '(?s)^([A-Z0-9_]+) \| ([A-F0-9]{64})\n(.+)$' -or $Matches[1] -cne $ids[$i]){return $false}
            $body=$Matches[3]
            $expected=$Matches[2]
            $actual=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($body)))
            $header=$body.TrimStart([char]0xfeff) -split '\r?\n---\r?\n',2
            if($header.Count -ne 2 -or !$header[1].Trim() -or $header[0] -cnotmatch ('(?m)^id_item:\s*["'']?'+$ids[$i]+'["'']?\s*$') -or
               $header[0] -cnotmatch '(?m)^modo:\s*["'']?(ambos|padrao)["'']?\s*$'){return $false}
            if($actual -ne $expected){return $false}
        }
        return $true
    }catch{return $false}
}
