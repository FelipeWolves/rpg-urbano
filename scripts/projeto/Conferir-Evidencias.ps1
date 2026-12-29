#requires -Version 7.3
[CmdletBinding()]
param([ValidateSet('Atlas','Lab')][string]$Ensaiar)
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath("$PSScriptRoot/../..")
$ue='experiments/unreal/RpgEngineProbe'
$src="$ue/Source/RpgEngineProbe"
$art="$ue/Content/Characters"
$shared=@("$ue/Config","$ue/RpgEngineProbe.uproject","$src/ProbeArena.h","$src/ProbeArena.cpp")
$atlas=@("$src/ProbeAtlas.cpp","$src/ProbeCastModels.h","$src/ProbeGalleryConfig.h",
    'scripts/unreal/Conferir-Atlas-P1.ps1','scripts/unreal/conferir-atlas.py',
    'scripts/unreal/validar-malhas-atlas.py','scripts/unreal/exportar-malhas-atlas.py')
# A referência é a revisão do ensaio, nunca o último commit por conveniência.
$cases=@(
    @{id='P1-01';ref='4768f17';paths=@("$src/ProbeCastModels.h","$src/ProbeHub.cpp","$art/Elenco","$art/Lobo",'scripts/unreal/Testar-Lab-P1.ps1');review='Comparar elenco e projeção antes de repetir Lab -Visoes -RetratoAlto'}
    @{id='P1-02';ref='18f97a5';paths=$atlas+@("$art/Elenco/JackkySmart","$art/Elenco/Movimentos/AN_Jackky_Agree.uasset","$art/Elenco/Movimentos/AN_Jackky_Bow.uasset");review='Revisar gestos e repouso do Jackky'}
    @{id='P1-03';ref='8e4f239';paths=$atlas+@("$art/Elenco/IgorMestico");review='Revisar saudação e mãos do Igor'}
    @{id='P1-04';ref='be0590f';paths=$atlas+@("$art/Lobo/Jovem");review='Revisar enquadramento do Jovem'}
    @{id='P1-05';ref='c09b9d0';paths=$atlas+@("$art/Elenco/GibV02");review='Revisar passada e braços do Gib'}
    @{id='P1-06';ref='cee2a4f';paths=@("$src/ProbeHub3D.cpp","$src/ProbeHub.cpp","$src/ProbePlazaWeather.cpp","$src/ProbePlazaWeather.h",
        "$ue/Content/EditableHub.umap","$ue/Content/Hub/SceneArt/M_HubArvoreCasca.uasset","$ue/Content/Hub/SceneArt/M_HubArvoreFolhas.uasset",
        "$ue/Content/Hub/SceneArt/SM_HubPracaArvore.uasset");review='Revisar vento em Foco, Panorama e Movimento Reduzido'}
)
# A evidência local complementa o histórico. Apenas o ensaio correspondente pode gravá-la.
$qa="$root/build/qa-p1"
function Get-InputDigest($case){
    $paths=$case.paths+$shared+@("$ue/Binaries/Win64/UnrealEditor-RpgEngineProbe.dll","$src/ProbeInventory.h","$src/ProbeHub.cpp","$src/ProbeGameAuthoring.cpp","$ue/Content/EditableHub.umap","scripts/projeto/Conferir-Evidencias.ps1")
    if($case.id -in 'P1-02','P1-03','P1-04','P1-05'){
        $paths+=@('scripts/unreal/Conferir-Atlas.ps1','scripts/unreal/exportar_poses.py','scripts/unreal/Conferir-Atlas-P1.ps1')
    }
    if($case.id -eq 'P1-06'){$paths+=@('scripts/unreal/Testar-Lab-P1.ps1',"$src/ProbePlazaWeather.h")}
    $files=foreach($path in $paths){
        if(Test-Path -LiteralPath "$root/$path"){Get-ChildItem -LiteralPath "$root/$path" -Recurse -File}
    }
    $list=foreach($file in ($files|Sort-Object FullName -Unique)){
        "$([IO.Path]::GetRelativePath($root,$file.FullName))|$((Get-FileHash -LiteralPath $file.FullName).Hash)"
    }
    [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes(($list -join "`n"))))
}
if($Ensaiar){
    $ids=if($Ensaiar -eq 'Atlas'){'P1-02','P1-03','P1-04','P1-05'}else{'P1-01','P1-06'}
    $before=@{}
    foreach($case in $cases){if($case.id -in $ids){$before[$case.id]=Get-InputDigest $case}}
    [void][IO.Directory]::CreateDirectory($qa)
    $log="$qa/$Ensaiar-$(Get-Date -Format yyyyMMdd-HHmmss-fff).txt"
    if($Ensaiar -eq 'Atlas'){
        & pwsh -NoProfile -File "$root/scripts/unreal/Conferir-Atlas-P1.ps1" *> $log
    }else{
        & pwsh -NoProfile -File "$root/scripts/unreal/Testar-Lab-P1.ps1" -Visoes -RetratoAlto *> $log
    }
    $code=$LASTEXITCODE
    Get-Content $log -Tail 6
    if($code){throw "Ensaio incompleto. Ver $log"}
    $output=Get-Content -LiteralPath $log -Raw
    if($Ensaiar -eq 'Atlas'){
        foreach($part in 'ATLAS_QA_OK','AN_LoboJovem_Run_Ombro','AN_GibV02_Run','AN_Jackky_Agree','AN_Jackky_Bow'){
            if(!$output.Contains($part)){throw "Falta evidência de $part em $log"}
        }
    }else{
        foreach($size in '450x800','1024x576','360x772'){
            if(!$output.Contains("teste-$size-")){throw "Falta evidência de $size em $log"}
        }
    }
    foreach($case in $cases){
        if($case.id -notin $ids){continue}
        if((Get-InputDigest $case) -ne $before[$case.id]){throw "Insumos mudaram durante o ensaio $($case.id)"}
        @{Id=$case.id;Inputs=$before[$case.id];Log=(Split-Path $log -Leaf);Hash=(Get-FileHash $log).Hash} |
            ConvertTo-Json | Set-Content "$qa/$($case.id)-ensaio.json"
    }
    exit 0
}
$pending=0
foreach($case in $cases){
    $paths=$case.paths+$shared
    $id=$case.id
    git -C $root cat-file -e "$($case.ref)^{commit}" 2>$null
    if($LASTEXITCODE){"$id | revisão $($case.ref) indisponível | conferir histórico";$pending++;continue}
    $delta=@(git -C $root diff --name-only $case.ref -- @paths)
    if($LASTEXITCODE){throw "Falha na comparação de $id"}
    $delta+=@(git -C $root ls-files --others --exclude-standard -- @paths)
    if($LASTEXITCODE){throw "Falha na lista de arquivos de $id"}
    $proof="$qa/$id-ensaio.json"
    if($delta.Count -and (Test-Path $proof)){
        $record=Get-Content $proof -Raw | ConvertFrom-Json
        if($record.Id -eq $id -and $record.Log -match '^(Lab|Atlas)-[0-9-]+\.txt$' -and
            (Test-Path -LiteralPath "$qa/$($record.Log)") -and (Get-FileHash -LiteralPath "$qa/$($record.Log)").Hash -eq $record.Hash -and
            (Get-InputDigest $case) -eq $record.Inputs){
            "$id | ensaio técnico atualizado $($record.Log) | aceite visual independente"
            continue
        }
    }
    if($delta.Count){
        $pending++
        $sample=($delta|Select-Object -First 3|ForEach-Object {Split-Path $_ -Leaf}) -join ', '
        "$id | $($case.ref) | arquivos alterados $($delta.Count) ($sample) | $($case.review)"
    }else{"$id | $($case.ref) | sem mudança nos caminhos monitorados"}
}
"$pending de $($cases.Count) grupos para triagem. Nenhum teste executado ou aceite alterado."
if($pending){exit 2}
exit 0
