# Compiles only inspection dependencies and related native presentation tests.
param([switch]$Escudos,[switch]$Habilidades,[switch]$Formacoes,[switch]$Inventario,[switch]$Balanceamento)
if($PSBoundParameters.Keys.Where({$_ -in 'Escudos','Habilidades','Formacoes','Inventario','Balanceamento' -and $PSBoundParameters[$_]}).Count -gt 1){throw 'Selecione apenas uma frente por execução.'}
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$build=Join-Path $root 'build/arena-inspection'
if($Escudos){$build=Join-Path $root 'build/qa-p2/escudos'}
if($Habilidades){$build=Join-Path $root 'build/qa-p2/habilidades'}
if($Formacoes){$build=Join-Path $root 'build/qa-p2/formacoes'}
if($Inventario){$build=Join-Path $root 'build/qa-p2/inventario'}
if($Balanceamento){$build=Join-Path $root 'build/qa-p2/balanceamento'}
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs=@(& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -format json -utf8 | ConvertFrom-Json)
if($vs.Count -ne 1){throw 'Existing C++ tools required; nothing is installed'}
$devcmd=Join-Path $vs[0].installationPath 'Common7/Tools/VsDevCmd.bat'
foreach($p in @($root,$devcmd)){if($p -match '[%"\r\n&|<>^!]'){throw 'Unsupported batch path'}}
New-Item -ItemType Directory -Force -Path $build | Out-Null
$batch=@"
@echo off
setlocal
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "$devcmd" -no_logo -arch=x64 -host_arch=x64
if errorlevel 1 exit /b 10
set "FLAGS=/nologo /std:c++20 /permissive- /Zc:__cplusplus /EHsc /W4 /WX /utf-8 /Od /MT"
"@
$sources=@('battle','ability_profile','local_session','reference_encounter','visual_session','battle_presentation','arena_layout','startup_presentation','team_selection','save_game','stage','sequential','shared_boss','pve')
foreach($name in $sources){$batch+="`ncl.exe %FLAGS% /I`"$root/include`" /c `"$root/src/$name.cpp`" /Fo`"$build/$name.obj`"`nif errorlevel 1 exit /b 11"}
$objects=($sources | ForEach-Object {'"'+$build+'/'+$_+'.obj"'}) -join ' '
$tests=@('arena_inspection_tests','arena_layout_tests','battle_presentation_tests','ability_card_tests','screen_flow_session_tests','visual_save_tests','visual_session_tests','classic_visual_tests','screen_flow_tests')
if($Escudos){
    $tests=@('arena_inspection_tests','battle_presentation_tests','standard_shield_tests','special_shield_tests','classic_visual_tests','wide_numeric_tests','ability_card_tests')
}
if($Habilidades){
    $tests=@('ability_interaction_tests','ability_card_tests','battle_presentation_tests','visual_session_tests',
        'control_rules_tests','interaction_routing_tests','pointer_input_tests','text_panel_tests','standard_shield_tests','classic_visual_tests')
}
if($Formacoes){
    $tests=@('arena_accessibility_tests','arena_inspection_tests','arena_layout_tests','battle_presentation_tests',
        'pointer_input_tests','interaction_routing_tests','classic_visual_tests','text_panel_tests')
}
if($Inventario){$tests=@('mode_inventory_tests','visual_save_tests','classic_visual_tests')}
if($Balanceamento){$tests=@('mode_inventory_tests','visual_save_tests','classic_visual_tests','balance_simulation_tests')}
foreach($name in $tests){$batch+="`ncl.exe %FLAGS% /I`"$root/include`" `"$root/tests/$name.cpp`" $objects /Fo`"$build/$name.obj`" /Fe`"$build/$name.exe`" /link /INCREMENTAL:NO`nif errorlevel 1 exit /b 12`n`"$build/$name.exe`"`nif not errorlevel 0 exit /b 13`nif errorlevel 1 exit /b 13"}
$batch+="`nexit /b 0`n"
$batchPath=Join-Path $build 'testar.cmd';$batch | Set-Content -LiteralPath $batchPath -Encoding ascii
$output=@(& $env:ComSpec /d /c $batchPath 2>&1 | ForEach-Object {$_.ToString()});$code=$LASTEXITCODE
$output | Set-Content (Join-Path $build 'resultado.log') -Encoding utf8
if($Escudos -or $Habilidades -or $Formacoes -or $Inventario -or $Balanceamento){
    $required=if($Inventario -or $Balanceamento){'MODE_INVENTORY_TESTS_RESULT passed=15 total=15'}elseif($Formacoes){'ARENA_ACCESSIBILITY_TESTS_RESULT passed=5 total=5'}elseif($Habilidades){'ABILITY_INTERACTION_TESTS_RESULT passed=8 total=8'}else{'ARENA_INSPECTION_TESTS_RESULT passed=15 total=15 cases=17'}
    $results=@($output | Where-Object {$_ -match '_TESTS_RESULT passed=(\d+) total=\1(?: |$)'})
    $results
    if($code -ne 0 -or $results.Count -ne $tests.Count -or $results -notcontains $required){
        $output | Select-Object -Last 8
        throw "Falha nos testes da arena. Consulte $build/resultado.log"
    }
    if($Balanceamento){
        $runs=@($output | Where-Object {$_ -like 'SIM,*'})
        $phases=@($output | Where-Object {$_ -like 'PHASE,*'})
        $power=@($output | Where-Object {$_ -like 'POWER,*'})
        if($power.Count -ne 48 -or $runs.Count -ne 203 -or $phases.Count -ne 19 -or $results -notcontains 'BALANCE_TESTS_RESULT passed=10 total=10'){
            throw 'Relatório de balanceamento incompleto.'
        }
        $power | ForEach-Object {$_.Substring(6)} |
            Set-Content (Join-Path $build 'progressao.csv') -Encoding utf8
        $phases | ForEach-Object {$_.Substring(6)} |
            Set-Content (Join-Path $build 'fases.csv') -Encoding utf8
        $runs | ForEach-Object {$_.Substring(4)} |
            Set-Content (Join-Path $build 'cenarios.csv') -Encoding utf8
        Write-Output "Balanceamento OK | 202 cenários + 18 por fases + 47 de progressão | $build"
    }
    exit 0
}
$passed=$output -contains 'VIS_TESTS_RESULT passed=6 total=6' -and $output -contains 'CLASSIC_VIS_TESTS_RESULT passed=8 total=8' -and $output -contains 'SCREEN_FLOW_TESTS_RESULT passed=10 total=10' -and $output -contains 'VISUAL_SAVE_TESTS_RESULT passed=7 total=7' -and $code -eq 0 -and $output -contains 'SCREEN_SESSION_TESTS_RESULT passed=3 total=3' -and $output -contains 'ABILITY_CARD_TESTS_RESULT passed=10 total=10' -and $output -contains 'ARENA_INSPECTION_TESTS_RESULT passed=15 total=15 cases=17' -and $output -contains 'ARENA_LAYOUT_TESTS_RESULT passed=6 total=6' -and $output -contains 'PRESENTATION_TESTS_RESULT passed=6 total=6'
$cases=@($output | Where-Object {$_ -like 'CASE,*'} | ForEach-Object {$_ | ConvertFrom-Csv -Header Kind,Id,HP,Shield,Duration})
$cases | Select-Object Id,HP,Shield,Duration | Export-Csv (Join-Path $root 'docs/relatorios/atuais/AUT-05-CENARIOS.csv') -NoTypeInformation -Encoding utf8
[ordered]@{Date='2026-11-21';Passed=$passed;ExitCode=$code;NewInspectionGroups=15;RelatedLayoutGroups=6;RelatedPresentationGroups=6;Cases=$cases.Count;EngineExecuted=$false;VisualAcceptance=$false;AndroidExecuted=$false;Scope='Real executor snapshots, existing arena placement and shield display; no graphical execution'} | ConvertTo-Json | Set-Content (Join-Path $root 'docs/relatorios/atuais/AUT-05-TESTES.json') -Encoding utf8
$output | ForEach-Object {Write-Output $_}
if(!$passed){throw 'Inspection tests failed'}

[ordered]@{Date='2026-11-21';Passed=$passed;ExitCode=$code;NewAbilityGroups=10;TotalFocusedGroups=32;EngineExecuted=$false;AndroidExecuted=$false;Scope='Ability-card state mapping and reasons, existing arena inspection/layout/details regressions; not visual acceptance'} | ConvertTo-Json | Set-Content (Join-Path $root 'docs/relatorios/atuais/AUT-06-TESTES.json') -Encoding utf8
[ordered]@{Date='2026-11-22';Passed=$passed;ExitCode=$code;Groups=3;Scope='Pause/resume preserves snapshot; abandonment defers reset without rewards; returning to results does not settle twice';EngineExecuted=$false;AndroidExecuted=$false} | ConvertTo-Json | Set-Content (Join-Path $root 'docs/relatorios/atuais/AUT-08-SESSAO.json') -Encoding utf8

[ordered]@{Date='2026-11-22';Passed=$passed;ExitCode=$code;NewVisualSaveGroups=7;FocusedGroups=64;EngineExecuted=$false;SaveFileWritten=$false;VisualAcceptance=$false;AndroidExecuted=$false;Scope='Team selection 1..5, invalid data atomicity, stale commands, save codec roundtrip, profile/catalog boundaries, reward ledger preservation; related screen/session/layout regressions'} | ConvertTo-Json | Set-Content (Join-Path $root 'docs/relatorios/atuais/AUT-09-TESTES.json') -Encoding utf8
