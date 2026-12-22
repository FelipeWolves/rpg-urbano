#requires -Version 7.3
$ErrorActionPreference='Stop'
$temp=Join-Path ([IO.Path]::GetTempPath()) ("lobo-"+[guid]::NewGuid())
$chars="$temp/Livros/Personagens"
$items="$temp/Jogo/Itens"
[void][IO.Directory]::CreateDirectory($chars)
[void][IO.Directory]::CreateDirectory($items)
function Assert-Note([string]$note,[int]$expected){
    Set-Content -LiteralPath "$items/a.md" -Value $note
    $log=pwsh -NoProfile -File "$PSScriptRoot/Itens-Obsidian.ps1" -Cofre $temp 2>&1
    if($LASTEXITCODE -ne $expected){throw "$log"}
}
try{
    Set-Content "$chars/Teste.md" '## 4. Vestimentas e acessórios'
    $base="---`nid_item: EQ_CLS_WPN_01`nportador: '[[Teste]]'`nmodo_alvo: classico`norigem_canonica: Laboratório`n---"
    Assert-Note $base 0
    Assert-Note ($base.Replace('classico','padrao')) 1
    Assert-Note ($base.Replace('Teste','Ausente')) 1
    Assert-Note ($base.Replace('EQ_CLS_WPN_01','SET_STD_4P_WIND').Replace('classico','padrao')) 0
    Assert-Note ($base.Replace('EQ_CLS_WPN_01','PIN_01').Replace('classico','cosmetico_ponte')) 0
    Assert-Note ($base.Replace('origem_canonica','dano')) 1
    Set-Content "$items/b.md" $base
    Assert-Note $base 1
    Write-Host '7 casos OK'
}finally{
    foreach($path in "$items/a.md","$items/b.md","$chars/Teste.md"){if(Test-Path -LiteralPath $path){Remove-Item -LiteralPath $path}}
    foreach($path in $items,$chars,"$temp/Jogo","$temp/Livros",$temp){[IO.Directory]::Delete($path)}
}
