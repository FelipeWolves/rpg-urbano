#requires -Version 7.3
param([Parameter(Mandatory)][ValidatePattern('^lab-\d{8}-\d{6}$')][string]$Lab,[switch]$Integrar)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
Push-Location $root
try{
$u='experiments/unreal/RpgEngineProbe'
$base='build/qa-p2/pve08'
$labPath="$base/$Lab"
$report=Get-Content "$labPath/retorno.json" -Raw|ConvertFrom-Json
if($report.failed.Count -or $report.scope -ne 'Somente teste interno' -or $report.sha256 -ne '300443fe64fb2fac8cfcb01d436735780dcd2e77fa601d49d0cbcf3991b7a847' -or
    (Get-FileHash "$base/jackky-clipes/clipes.json").Hash -ne $report.sha256){throw 'Rever fontes e ensaio N'}
if(!$Integrar){Write-Output 'P2-08N. -Integrar prepara cópia e registra versões privadas para teste interno.';return}
$path='Content/Characters/Elenco/JackkyP208'
if(Test-Path "$u/$path"){throw 'Destino já instalado. Preservar a cópia local.'}
git check-ignore -q -- "$u/$path/SK_Jackky_Ensaio.uasset"
if($LASTEXITCODE){throw 'Falta exclusão Git para a prévia interna.'}
$dst="$base/integrar-"+(Get-Date -Format yyyyMMdd-HHmmss)
$dir=(New-Item -ItemType Directory $dst).FullName.Replace('\','/')
$dir
Copy-Item "$labPath/JackkyLab.uproject" $dir
Copy-Item "$labPath/Content" $dir -Recurse
$editor=Join-Path (& ./scripts/unreal/Localizar.ps1) 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$py=(Resolve-Path scripts/unreal/preparar-jackky.py).Path.Replace('\','/')
foreach($phase in 'preparar','verificar'){
$log="$dir/$phase.log"
$argsLine='"{0}/JackkyLab.uproject" -run=pythonscript -EnablePlugins=EditorScriptingUtilities -script="{1}" -abslog="{2}" -nullrhi -culture=en -unattended -nop4 -nosplash -nosound -{3}' -f $dir,$py,$log,$phase
$proc=Start-Process $editor -ArgumentList $argsLine -WindowStyle Hidden -Wait -PassThru
if($proc.ExitCode -or !(Select-String -Path $log -Pattern "P208_OK" -Quiet)){Select-String -Path $log -Pattern 'LogPython: Error|LogPython: P208'|Select-Object -Last 6|ForEach-Object {$_.Line};throw $phase}
}
. "$root/scripts/regulatorio/Controle-Entradas.ps1"
$p='entregas/11-distribuicao-servicos-e-direitos/privado'
$csv="$p/testes-personagens.csv"
git check-ignore -q -- $csv
if($LASTEXITCODE -or (git ls-files -- $p)){throw 'Proteção privada ausente'}
$rows=Import-Csv $csv
# As fontes e o destino já foram separados antes de iniciar o Editor.
if(Test-Path "$u/$path"){throw 'Destino existente. Preservar e revisar antes de reimportar.'}
$items=Get-ChildItem "$dir/$path" -Filter *.uasset -File
if($items.Count -ne 10){throw 'Lote incompleto'}
$proof="$p/evidencias/jackky-$([IO.Path]::GetFileName($dir)).md"
$records=foreach($file in $items){
    $parent=switch -Wildcard ($file.Name){
        'M_*' {'M_JackkySmart'}
        '*Skeleton*' {'SK_JackkySmart_Skeleton'}
        'AN_*' {'AN_Jackky_Agree-Palma-D9F691F4'}
        default {'SK_JackkySmart-Palma-4DF4E05B'}
    }
    $r=($rows|Where-Object ID -ceq $parent).PSObject.Copy()
    if((Get-LoboEstadoTeste $root $r $r.Arquivo (Get-FileHash "$u/$($r.Arquivo)").Hash) -ne 'EmTeste'){throw "Rever $parent"}
    $r.SHA256=(Get-FileHash $file.FullName).Hash
    $r.Origem="P2-08N, derivado local do Jackky Smart e referência de repouso. Origem $parent. Clipes próprios do ensaio."
    $r.Ferramenta='Tripo Studio / Blender / scripts com Codex / UE 5.9'
    $r.Arquivo="$path/$($file.Name)"
    $r.ID="$($file.BaseName)-P208-$($r.SHA256.Substring(0,8))"
    $r.Prova=$proof
    $r.Data=Get-Date -Format yyyy-MM-dd
    $r.Objetivo='Avaliar Marcha no Atlas e passo no Clássico antes do aceite, somente interno'
    $r
}
$info=@("# Ensaio P2-08N | $Lab","Referência interna aprovada para ensaio pelo responsável do LOBO. Não distribuir. Mesmos insumos e permissões do Jackky Smart e Agree, sem nova geração externa. Registro base em personagens-20261215.md. Alterações técnicas automatizadas, sem atribuir intervenção humana. Clipes $($report.sha256). Preparação e releitura na cópia $dir.")
$info+=@($records|ForEach-Object {"$($_.Arquivo) $($_.SHA256) $($_.Origem)"})
New-Item -ItemType File -Path $proof -Value ($info -join [Environment]::NewLine)|Out-Null
$hash=(Get-FileHash $proof).Hash
foreach($row in $records){
    $row.ProvaSHA256=$hash
    if((Get-LoboEstadoTeste $root $row $row.Arquivo $row.SHA256) -ne 'EmTeste'){throw $row.ID}
    if($rows|Where-Object {$_.Arquivo -eq $row.Arquivo -and $_.SHA256 -eq $row.SHA256}){throw 'Registro já existente'}
}
Copy-Item $csv "$proof.csv"
$records|Export-Csv $csv -Append
Copy-Item "$dir/$path" "$u/$path" -Recurse
foreach($row in $records){if((Get-FileHash "$u/$($row.Arquivo)").Hash -ne $row.SHA256){throw $row.Arquivo}}
'P208 | 10 derivados privados de teste interno registrados e instalados'
}finally{Pop-Location}
