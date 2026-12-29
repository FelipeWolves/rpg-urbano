# Evidências complementares. Não substituem editável, parecer ou aprovação.
function Test-LoboFontes59($Raiz,$Arquivo,$Hash,$Fontes){
    $dir='entregas/11-distribuicao-servicos-e-direitos/privado/evidencias'
    $expected=@(switch -CaseSensitive ($Arquivo){
        'Content/Hub/SceneArt/M_HubArvoreCasca.uasset' {"$dir/vento-cee2a4f.py.txt"}
        'Content/Hub/SceneArt/M_HubArvoreFolhas.uasset' {"$dir/vento-cee2a4f.py.txt"}
        'Content/Presentation/assets/runtime/hub/logo-lobo.png' {
            foreach($n in 'lobo-original.png','icone-serpentario.webp','icone-cao-maior.webp','icone-glifos.png'){"$dir/$n"}
            'entregas/05-hub-identidade-e-arte2d/recebidos/Icone - Jogo.png'
        }
        'Content/Presentation/data/presentation/catalogo_equipamentos_padrao.json' {'data/presentation/catalogo_equipamentos_padrao.json'}
    })
    if(!$expected.Count){return $true}
    $entries=@($Fontes | Where-Object {$_.Arquivo -ceq $Arquivo -and $_.SHA256 -eq $Hash})
    if($entries.Count -ne $expected.Count){return $false}
    foreach($path in $expected){
        $source=@($entries | Where-Object Fonte -CEQ $path)
        if($source.Count -ne 1){return $false}
        if($path.StartsWith('data/')){
            if($source[0].FonteSHA256 -ne $Hash -or !(Test-Path -LiteralPath "$Raiz/$path" -PathType Leaf) -or
                (Get-FileHash -LiteralPath "$Raiz/$path").Hash -ne $Hash){return $false}
        }elseif(!(Test-LoboProva $Raiz $path $source[0].FonteSHA256)){return $false}
        if($path.EndsWith('.py.txt')){
            $asset="$Raiz/experiments/unreal/RpgEngineProbe/$Arquivo"
            if(!(Test-Path -LiteralPath $asset -PathType Leaf) -or (Get-FileHash -LiteralPath $asset).Hash -ne $Hash){return $false}
            $code=(Get-Content -LiteralPath "$Raiz/$path" -Raw) -replace "\r",""
            $binary=[Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($asset)).Replace([string][char]13,'')
            if($code -cnotmatch '(?s)float bend = .*?return float3\(.*?;' -or !$binary.Contains($Matches[0])){return $false}
        }
    }
    return $true
}
