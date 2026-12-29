#requires -Version 7.3
param([string]$Engine=(& "$PSScriptRoot/Localizar.ps1"))
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$project="$root/experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject"
foreach($mode in 'padrao','classico'){
    $path="data/presentation/catalogo_equipamentos_$mode.json"
    $source=Get-Content -LiteralPath "$root/$path" -Raw
    $local=Get-Content -LiteralPath "$root/experiments/unreal/RpgEngineProbe/Content/Presentation/$path" -Raw
    if($source.ReplaceLineEndings() -cne $local.ReplaceLineEndings()){throw "Catálogo do editor desatualizado: $mode"}
    $data=$source | ConvertFrom-Json
    $classic=$mode -eq 'classico'
    $entries=if($classic){$data.items}else{$data.sets2Piece+$data.sets4Piece}
    if($classic){
        $known='HP','ATK','DEF','MAG','SPR','SPD','CRIT_RATE_PCT','ACC_PCT','RESIST_PCT'
        foreach($entry in $entries){
            foreach($key in $entry.stats.psobject.Properties.Name){
                if($key -and $key -cnotin $known){throw "Atributo clássico sem apresentação: $key"}
            }
        }
    }
    $ids=if($classic){$entries.itemId}else{$entries.setId}
    if(!$entries.Count -or ($ids | Sort-Object -Unique).Count -ne $entries.Count){throw "IDs inválidos em $mode"}
    if(!$classic -and $source.Contains('SPD_PCT')){throw 'Velocidade percentual no Padrão.'}
    Write-Host "$mode | $($entries.Count) registros | $($data.slots.Count) espaços | cópia conferida"
}
$dir="$root/build/qa-p2/inventario/"+[guid]::NewGuid().ToString('N')
[void][IO.Directory]::CreateDirectory($dir)
foreach($step in 'Equipar','Reabrir'){
    $log="$dir/$step.log"
    $cmd='"{0}" -game -Hub -SkipStartupIntro -BallStorySmoke -UserDir="{1}" -abslog="{2}" -RenderOffscreen -ResX=450 -ResY=800 -ForceRes -windowed -unattended -nop4 -nosound -nosplash -NoLiveCoding' -f $project,$dir,$log
    if($step -eq 'Reabrir'){$cmd+=' -BallStoryReopen -EquipmentSmoke'}
    $p=Start-Process "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $cmd -PassThru -WindowStyle Hidden
    if(!$p.WaitForExit(240000) -or $p.ExitCode -or !(Select-String -LiteralPath $log -SimpleMatch 'BALL_STORY_SMOKE passed=1' -Quiet)){throw "Falha em $log"}
    $save=@(Get-ChildItem -LiteralPath $dir -Recurse -File -Filter 'inventory-standard-v1.txt')
    if($save.Count -ne 1 -or !(Select-String -LiteralPath $save[0].FullName -Pattern '^seal=1$' -Quiet)){throw "Selo ausente em $dir"}
    if(Get-ChildItem -LiteralPath $dir -Recurse -File -Filter 'inventory-classic-v1.txt'){throw 'Gravação cruzada detectada'}
    if($step -eq 'Reabrir' -and !(Select-String -LiteralPath $log -SimpleMatch 'BALL_STORY_REOPEN stage=2 seal=1 bonus=1' -Quiet)){throw "Rever bônus em $log"}
    if($step -eq 'Reabrir' -and !(Select-String -LiteralPath $log -SimpleMatch 'EQUIPMENT_SMOKE passed=1' -Quiet)){throw "Rever catálogos em $log"}
    if($step -eq 'Reabrir' -and !(Select-String -LiteralPath $log -SimpleMatch 'ATLAS_MODES_SMOKE passed=1' -Quiet)){throw "Rever fichas por modo em $log"}
    Write-Host "$step OK | $log"
}
