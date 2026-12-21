#requires -Version 7.3
[CmdletBinding()]
param()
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
    if($delta.Count){
        $pending++
        $sample=($delta|Select-Object -First 3|ForEach-Object {Split-Path $_ -Leaf}) -join ', '
        "$id | $($case.ref) | arquivos alterados $($delta.Count) ($sample) | $($case.review)"
    }else{"$id | $($case.ref) | sem mudança nos caminhos monitorados"}
}
"$pending de $($cases.Count) grupos para triagem. Nenhum teste executado ou aceite alterado."
if($pending){exit 2}
exit 0
