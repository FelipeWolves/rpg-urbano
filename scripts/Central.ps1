#requires -Version 7.3
[CmdletBinding()]
param(
    [ValidateSet('Ajuda','Catalogo','Caminhos','Avisos','Comparar','Auditar')][string]$Acao='Ajuda',
    [ValidatePattern('^[\p{L}\d._ -]+$')][string]$Filtro,
    [ValidatePattern('^REG-IA-02-\d{8}-\d{6}-\d{3}$')][string]$Inventario,
    [ValidatePattern('^[0-9][a-z0-9._-]+$')][string]$Versao,
    [switch]$Gravar
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if(($Filtro -and $Acao -ne 'Catalogo') -or ($Inventario -and $Acao -ne 'Comparar') -or
    ($Versao -and $Acao -ne 'Auditar') -or ($Gravar -and $Acao -ne 'Comparar')){throw 'Parâmetros incompatíveis. Consulte a ajuda.'}
switch($Acao){
    'Ajuda' {
        'LOBO | PowerShell 7.3+ | scripts/README.md'
        'Catalogo [-Filtro palavra]  Lista arquivos sem executá-los.'
        'Caminhos                    Confere caminhos do Git e das entregas locais.'
        'Avisos                      Verifica referências locais da interface.'
        'Comparar -Inventario ID [-Gravar]  Compara inventário existente com r18.'
        'Auditar -Versao V           Gera inventário e relatório local em build/regulatorio.'
    }
    'Catalogo' {
        $items=@(Get-ChildItem -LiteralPath $PSScriptRoot -File -Recurse
            Get-ChildItem -LiteralPath $root -File)
        foreach($item in ($items|Sort-Object FullName)){
            if($item.Extension -notin '.ps1','.psm1','.cmd','.bat','.py','.sh','.js','.mjs'){continue}
            $path=[IO.Path]::GetRelativePath($root,$item.FullName).Replace('\','/')
            if($Filtro -and !$path.Contains($Filtro,[StringComparison]::OrdinalIgnoreCase)){continue}
            $group=switch -Regex ($path){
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
    'Caminhos' {
        & "$PSScriptRoot/git/Conferir-Caminhos.ps1" -EntregasLocais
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
