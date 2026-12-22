# Preparation only: never invokes UAT, UBT, editor, compiler or packaged game.
param([Parameter(Mandatory=$true)][string]$EngineRoot)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$engine=[IO.Path]::GetFullPath($EngineRoot)
$version=Get-Content -LiteralPath (Join-Path $engine 'Engine/Build/Build.version') -Raw | ConvertFrom-Json
if($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 8 -or $version.PatchVersion -ne 4 -or $version.Changelist -ne 58902052){throw 'Preparation targets inspected UE5.8.4 CL58902052 only'}
$dotnet=Join-Path $engine 'Engine/Binaries/ThirdParty/DotNet/10.0/win-x64/dotnet.exe'
$uat=Join-Path $engine 'Engine/Binaries/DotNET/AutomationTool/AutomationTool.dll'
foreach($component in @($dotnet,$uat,(Join-Path $engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'),(Join-Path $engine 'Engine/Content/Maps/Templates/Template_Default.umap'))){if(!(Test-Path -LiteralPath $component -PathType Leaf)){throw "Missing installed component: $component"}}
$packageRoot=Join-Path $root 'build/p'
$run=Join-Path $packageRoot ([Guid]::NewGuid().ToString('N').Substring(0,8))
$stage=Join-Path $run 'RpgEngineProbe'
$boundary=[IO.Path]::GetFullPath($packageRoot)+[IO.Path]::DirectorySeparatorChar
if(![IO.Path]::GetFullPath($stage).StartsWith($boundary,[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid package staging boundary'}
$files=@('RpgEngineProbe.uproject','Source/RpgEngineProbeEditor.Target.cs','Source/RpgEngineProbe.Target.cs','Source/RpgEngineProbe/RpgEngineProbe.Build.cs','Source/RpgEngineProbe/RpgEngineProbe.cpp','Source/RpgEngineProbe/ProbeAuthoring.cpp','Source/RpgEngineProbe/ProbeGameAuthoring.cpp','Source/RpgEngineProbe/BossGalleryWidget.h','Source/RpgEngineProbe/ProbeBattleDraft.h','Source/RpgEngineProbe/ProbeBattleDraft.cpp','Source/RpgEngineProbe/ProbeInventory.h','Source/RpgEngineProbe/ProbeArena.h','Source/RpgEngineProbe/ProbeArena.cpp','Source/RpgEngineProbe/ProbeHub.cpp','Source/RpgEngineProbe/ProbeAtlas.cpp','Source/RpgEngineProbe/ProbeStoryShelf.cpp','Source/RpgEngineProbe/ProbePub.cpp','Source/RpgEngineProbe/ProbeGames.cpp','Source/RpgEngineProbe/ProbeStoryVideo.cpp','Source/RpgEngineProbe/ProbeEquipment.cpp','Source/RpgEngineProbe/ProbeTerminal.cpp','Source/RpgEngineProbe/ProbeHub3D.cpp','Source/RpgEngineProbe/ProbePlazaWeather.h','Source/RpgEngineProbe/ProbePlazaWeather.cpp','Source/RpgEngineProbe/ProbeSceneArt.h','Source/RpgEngineProbe/ProbeCastModels.h','Source/RpgEngineProbe/ProbeTutorial.cpp','Source/RpgEngineProbe/ProbeMedia.cpp','Source/RpgEngineProbe/ProbeMarker.cpp','Source/RpgEngineProbe/CoreProbe.h','Source/RpgEngineProbe/CoreProbe.cpp','Source/RpgEngineProbe/RpgCoreProbeCommandlet.h','Source/RpgEngineProbe/RpgCoreProbeCommandlet.cpp','Config/DefaultEngine.ini','Config/Android/AndroidEngine.ini','Config/Android/AndroidDeviceProfiles.ini','Config/Android/AndroidGame.ini','Config/Android/AndroidInput.ini','Config/DefaultInput.ini','Config/DefaultEditorSettings.ini','Config/DefaultEditorPerProjectUserSettings.ini','Config/DefaultGame.ini','Content/PrototypeHub.umap')
$manifest=@()
foreach($assetContent in @('Content/Characters/Lobo/Refino06','Content/Characters/Lobo/Base','Content/Characters/Lobo/Jovem','Content/Characters/Elenco/Gib','Content/Characters/Elenco/GibV02','Content/Characters/Elenco/Igor','Content/Characters/Elenco/Michel','Content/Hub/TerminalKit','Content/Characters/Kouryshuu')){
    $assetSource=Join-Path (Join-Path $root 'experiments/unreal/RpgEngineProbe') $assetContent
    $files+=@(Get-ChildItem -LiteralPath $assetSource -Filter '*.uasset' -File | ForEach-Object { "$assetContent/$($_.Name)" })
}
$hubArtSource=Join-Path (Join-Path $root 'experiments/unreal/RpgEngineProbe') 'Content/Hub/SceneArt'
if(Test-Path -LiteralPath $hubArtSource){
    $files+=@(Get-ChildItem -LiteralPath $hubArtSource -Filter '*.uasset' -File -Recurse | ForEach-Object {
        'Content/Hub/SceneArt/'+$_.FullName.Substring($hubArtSource.Length+1).Replace('\','/')
    })
}
$hubNavigation='Content/UI/WBP_HubNavigation.uasset'
$files+=$hubNavigation
foreach($file in $files){$manifest+=@{Original=('experiments/unreal/RpgEngineProbe/'+$file);StagedRelative=$file}}
foreach($name in @('battle','ability_profile','local_session','team_selection','save_game','reference_encounter','visual_session','arena_layout','battle_presentation','startup_presentation','atlas','hub_style','stage','sequential','shared_boss','pve','pve_visual','tutorial')){
    $manifest+=@{Original="src/$name.cpp";StagedRelative="Source/RpgEngineProbe/Private/NativeCore/$name.cpp"}
    $manifest+=@{Original="include/rpg/$name.hpp";StagedRelative="Source/RpgEngineProbe/Public/NativeCore/rpg/$name.hpp"}
}
$manifest+=@{Original='include/rpg/arena_accessibility.hpp';StagedRelative='Source/RpgEngineProbe/Public/NativeCore/rpg/arena_accessibility.hpp'}
$manifest+=@{Original='include/rpg/mode_inventory.hpp';StagedRelative='Source/RpgEngineProbe/Public/NativeCore/rpg/mode_inventory.hpp'}
$manifest+=@{Original='include/rpg/hunt_qa.hpp';StagedRelative='Source/RpgEngineProbe/Public/NativeCore/rpg/hunt_qa.hpp'}
$manifest+=@{Original='include/rpg/persistence.hpp';StagedRelative='Source/RpgEngineProbe/Public/NativeCore/rpg/persistence.hpp'}
$manifest+=@{Original='include/rpg/damage_pipeline.hpp';StagedRelative='Source/RpgEngineProbe/Public/NativeCore/rpg/damage_pipeline.hpp'}
$manifest+=@{Original='include/rpg/hit_resolution.hpp';StagedRelative='Source/RpgEngineProbe/Public/NativeCore/rpg/hit_resolution.hpp'}
$manifest+=@{Original='include/rpg/status_operations.hpp';StagedRelative='Source/RpgEngineProbe/Public/NativeCore/rpg/status_operations.hpp'}
$manifest+=@{Original='include/rpg/score.hpp';StagedRelative='Source/RpgEngineProbe/Public/NativeCore/rpg/score.hpp'}
$manifest+=@{Original='include/rpg/numeric.hpp';StagedRelative='Source/RpgEngineProbe/Public/NativeCore/rpg/numeric.hpp'}
$manifest+=@{Original='include/rpg/visual_events.hpp';StagedRelative='Source/RpgEngineProbe/Public/NativeCore/rpg/visual_events.hpp'}
$manifest+=@{Original='include/rpg/encounter_manifest.hpp';StagedRelative='Source/RpgEngineProbe/Public/NativeCore/rpg/encounter_manifest.hpp'}
foreach($resource in @('data/encounters/team-reference-v1.rpgmanifest','data/encounters/classic-reference-v1.rpgmanifest')){$manifest+=@{Original=$resource;StagedRelative=('Content/Presentation/'+$resource)}}
$ui=Get-Content -LiteralPath (Join-Path $root 'data/presentation/ui-runtime.json') -Raw | ConvertFrom-Json
$manifest+=@{Original='data/presentation/ui-runtime.json';StagedRelative='Content/Presentation/data/presentation/ui-runtime.json'}
foreach($asset in $ui.Resources){if(!$asset.Path.StartsWith('assets/runtime/ui/') -or $asset.Path.Split('/') -contains '..'){throw 'Invalid UI path'};if((Get-FileHash -LiteralPath (Join-Path $root $asset.Path)).Hash -ne $asset.SHA256){throw 'UI hash mismatch'};$manifest+=@{Original=$asset.Path;StagedRelative=('Content/Presentation/'+$asset.Path)}}
# Local hub resources and the two authored intro variants; editable originals remain excluded.
& (Join-Path $PSScriptRoot 'validar-identidade-hub.ps1') | Out-Null
$hubCatalog=Get-Content -LiteralPath (Join-Path $root 'data/presentation/startup.json') -Raw | ConvertFrom-Json
$hubAssets=@($hubCatalog.assets | Where-Object role -eq 'HubPanorama')
if($hubAssets.Count -ne 1 -or $hubAssets[0].status -ne 'Ready'){throw 'One ready local hub panorama required'}
$hubPath=[string]$hubAssets[0].path
if(!$hubPath.StartsWith('assets/runtime/hub/') -or $hubPath -match '[\\:"?*<>|#]' -or $hubPath.Split('/') -contains '..'){throw 'Unsafe hub asset path'}
$assetRoot=[IO.Path]::GetFullPath((Join-Path $root 'assets/runtime/hub'))+[IO.Path]::DirectorySeparatorChar
if(![IO.Path]::GetFullPath((Join-Path $root $hubPath)).StartsWith($assetRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'Hub asset outside local hub folder'}
$manifest+=@{Original='data/presentation/startup.json';StagedRelative='Content/Presentation/data/presentation/startup.json'}
$manifest+=@{Original='data/presentation/rhythm-pilot.json';StagedRelative='Content/Presentation/data/presentation/rhythm-pilot.json'}
$manifest+=@{Original='data/presentation/story-previews.json';StagedRelative='Content/Presentation/data/presentation/story-previews.json'}
$manifest+=@{Original='data/presentation/story-phase-plan.json';StagedRelative='Content/Presentation/data/presentation/story-phase-plan.json'}
foreach($mode in @('padrao','classico')){
    $catalog="data/presentation/catalogo_equipamentos_$mode.json"
    $manifest+=@{Original=$catalog;StagedRelative=('Content/Presentation/'+$catalog)}
}
$rhythmChart=Get-Content -LiteralPath (Join-Path $root 'data/presentation/rhythm-pilot.json') -Raw | ConvertFrom-Json
if($rhythmChart.audioFile){
    if($rhythmChart.audioFile -isnot [string] -or $rhythmChart.audioFile.Length -gt 96 -or
        $rhythmChart.audioFile -cnotmatch '^[A-Za-z0-9._-]+\.(mp4|mp3)$'){throw 'Invalid rhythm audio filename'}
    $audio='assets/runtime/games/'+$rhythmChart.audioFile
    $manifest+=@{Original=$audio;StagedRelative=('Content/Presentation/'+$audio)}
}
$manifest+=@{Original=$hubPath;StagedRelative=('Content/Presentation/'+$hubPath)}
foreach($resource in @('assets/runtime/hub/logo-lobo.png','assets/runtime/fonts/CormorantGaramond.ttf','assets/runtime/fonts/CormorantGaramond-OFL.txt','assets/runtime/fonts/Lora.ttf','assets/runtime/fonts/Lora-OFL.txt')){
    $manifest+=@{Original=$resource;StagedRelative=('Content/Presentation/'+$resource)}
}
$hubAtmosphereFolder='entregas/05-hub-identidade-e-arte2d/recebidos/BG-tela-inicial-Prototipo-02'
foreach($file in @('bg_home_dawn_clear.png','bg_home_day_rain.png','bg_home_day_severe_storm.png','bg_home_night_rain_overcast.png','bg_home_night_clear_moonless.png')){
    $source="$hubAtmosphereFolder/$file"
    if(Test-Path -LiteralPath (Join-Path $root $source)){
        $manifest+=@{Original=$source;StagedRelative="Content/Presentation/assets/runtime/hub/$file"}
    }
}
foreach($scene in @('bola-perdida-opening.json','bola-perdida-football.json','bola-perdida-wind.json')){
    $relative="data/presentation/$scene"
    $manifest+=@{Original=$relative;StagedRelative="Content/Presentation/$relative"}
}
$openingSource='entregas/07-cenarios3d-personagens-animacoes/recebidos/Livro 1/A bola Perdida'
$openingArt=@{
    'ceu-inicial.png'='ceu-retrato.png'
    'Cena inicial-desk.png'='ceu-paisagem.png'
    'Mapa A Bola Perdida.png'='mapa-retrato.png'
    'Mapa A Bola Perdida-desk.png'='mapa-paisagem.png'
}
$fieldSource='entregas/07-cenarios3d-personagens-animacoes/recebidos/bg-a-bola-perdda'
foreach($entry in @(@{Input='mobile';Output='retrato'},@{Input='desktop';Output='paisagem'})){
    $asset="$fieldSource/campo-a-bola-perdida-campo-1-3-$($entry.Input).jpg"
    if(Test-Path -LiteralPath (Join-Path $root $asset)){
        $manifest+=@{Original=$asset;StagedRelative="Content/Presentation/assets/runtime/story/bola-perdida/campo-$($entry.Output).jpg"}
    }
}
foreach($name in $openingArt.Keys){
    $asset="$openingSource/$name"
    if(Test-Path -LiteralPath (Join-Path $root $asset)){
        $manifest+=@{Original=$asset;StagedRelative="Content/Presentation/assets/runtime/story/bola-perdida/$($openingArt[$name])"}
    }
}
$manifest+=@(& (Join-Path $PSScriptRoot 'sincronizar-retratos-historia.ps1') -SomenteManifesto)
$terminalArt='assets/runtime/hub/terminal-multimodal-2d.png'
foreach($texture in @('title-face.png','title-halo.png','subtitle-face.png','subtitle-halo.png')){
    $relative="assets/runtime/hub/terminal-neon/$texture"
    if(Test-Path -LiteralPath (Join-Path $root $relative)){
        $manifest+=@{Original=$relative;StagedRelative=('Content/Presentation/'+$relative)}
    }
}
if(Test-Path -LiteralPath (Join-Path $root $terminalArt)){
    $manifest+=@{Original=$terminalArt;StagedRelative=('Content/Presentation/'+$terminalArt)}
}
foreach($file in @('livro-01-autor.png','livro-02-autor.png','livro-03-autor.png','livro-04-autor.png','livro-05-autor.png','livro-01-edicao-fisica.jpg')){
    $source="entregas/10-universo-conteudo-textos/recebidos/2026-11-28_capas-dos-livros/$file"
    if(Test-Path -LiteralPath (Join-Path $root $source)){
        $manifest+=@{Original=$source;StagedRelative="Content/Presentation/assets/runtime/story/$file"}
    }
}
foreach($file in @('biblioteca-estante-desktop.png','biblioteca-estante-mobile.png','biblioteca-panorama.png')){
    $source="entregas/10-universo-conteudo-textos/recebidos/2026-11-28_biblioteca-estante-2d/$file"
    $manifest+=@{Original=$source;StagedRelative="Content/Presentation/assets/runtime/story/$file"}
}
$manifest+=@{Original="entregas/05-hub-identidade-e-arte2d/recebidos/2026-11-29_pub/pub-panorama.jpg";StagedRelative="Content/Presentation/assets/runtime/pub/pub-panorama.jpg"}
$battleArt=@{
    'generic-desktop.png'='entregas/07-cenarios3d-personagens-animacoes/recebidos/BG-generico/campo de batalha generico desktop.png'
    'generic-mobile.png'='entregas/07-cenarios3d-personagens-animacoes/recebidos/BG-generico/campo de batalha generico - mobile.png'
    'bola-1-desktop.jpg'='entregas/07-cenarios3d-personagens-animacoes/recebidos/bg-a-bola-perdda/campo-a-bola-perdida-campo-1-3-desktop.jpg'
    'bola-1-mobile.jpg'='entregas/07-cenarios3d-personagens-animacoes/recebidos/bg-a-bola-perdda/campo-a-bola-perdida-campo-1-3-mobile.jpg'
    'bola-2-desktop.jpg'='entregas/07-cenarios3d-personagens-animacoes/recebidos/bg-a-bola-perdda/campo-a-bola-perdida-campo-2-6-desktop.jpg'
    'bola-2-mobile.jpg'='entregas/07-cenarios3d-personagens-animacoes/recebidos/bg-a-bola-perdda/campo-a-bola-perdida-campo-2-6-mobile.jpg'
    'portrait-filhote-v01.png'='entregas/05-hub-identidade-e-arte2d/recebidos/portrait-filhote-v01.png'
    'portrait-igor-dalmata-01.png'='entregas/05-hub-identidade-e-arte2d/recebidos/portrait-igor-dalmata-01.png'
    'portrait-michel-tigre-branco-01.png'='entregas/05-hub-identidade-e-arte2d/recebidos/portrait-michel-tigre-branco-01.png'
}
foreach($entry in $battleArt.GetEnumerator()){
    if(Test-Path -LiteralPath (Join-Path $root $entry.Value)){
        $manifest+=@{Original=$entry.Value;StagedRelative="Content/Presentation/assets/runtime/battle/$($entry.Key)"}
    }
}
foreach($resource in @('assets/runtime/video/sonhando-abertura-paisagem.mp4','assets/runtime/video/sonhando-abertura-retrato.mp4')){$manifest+=@{Original=$resource;StagedRelative=('Content/Presentation/'+$resource)}}
# Validate all inputs before staging; no generated source is treated as canonical.
foreach($item in $manifest){if(!(Test-Path -LiteralPath (Join-Path $root $item.Original) -PathType Leaf)){throw 'Missing canonical input'}}
foreach($item in $manifest){
    $from=Join-Path $root $item.Original;$to=Join-Path $stage $item.StagedRelative
    New-Item -ItemType Directory -Force -Path (Split-Path $to -Parent) | Out-Null
    Copy-Item -LiteralPath $from -Destination $to
    $item.SHA256=(Get-FileHash -LiteralPath $from -Algorithm SHA256).Hash
    if($item.SHA256 -ne (Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash){throw 'Staged source hash mismatch'}
}
$project=Join-Path $stage 'RpgEngineProbe.uproject'
$archive=Join-Path $run 'archive'
$arguments=@($uat,('-ScriptsForProject='+$project),'BuildCookRun','-nocompile','-installed','-unattended','-nop4','-utf8output',('-project='+$project),'-target=RpgEngineProbe','-platform=Win64','-clientconfig=Development','-build','-cook','-stage','-pak','-archive',('-archivedirectory='+$archive),'-map=/Game/PrototypeHub','-ubtargs=-NoEngineChanges -NoHotReloadFromIDE -NoXGE -NoSNDBS -NoFASTBuild -NoUBA -MaxParallelActions=2','-AdditionalCookerOptions=-culture=en -ini:EditorSettings:[/Script/UnrealEd.AnalyticsPrivacySettings]:bSendUsageData=False')
$plan=[ordered]@{FileName=$dotnet;ArgumentList=$arguments;WorkingDirectory=(Join-Path $engine 'Engine');Environment=@{DOTNET_CLI_TELEMETRY_OPTOUT='1';DOTNET_SKIP_FIRST_TIME_EXPERIENCE='1'};ExecutionAuthorized=$false;Note='Plan only. Review/authorize toolchain, child processes, cache writes and package launch separately. No network isolation.'}
$planPath=Join-Path $run 'package-plan.json'
$plan | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $planPath -Encoding utf8
[ordered]@{CheckedUtc=[DateTime]::UtcNow.ToString('o');Status='prepared_not_built';EngineVersion='5.8.4';EngineChangelist=$version.Changelist;Stage=$stage;Archive=$archive;Plan=$planPath;Target='RpgEngineProbe';Platform='Win64';Configuration='Development';Map='/Game/PrototypeHub';SourceManifest=$manifest;BuildExecuted=$false;CookExecuted=$false;EditorOpened=$false;PackageValidated=$false;NetworkChanged=$false;ProductPortugueseLocalizationValidated=$false} | ConvertTo-Json -Depth 7 | Set-Content -LiteralPath (Join-Path $root 'docs/relatorios/atuais/ENG-01-PACOTE-PREPARACAO.json') -Encoding utf8
Write-Output "PACKAGE_PREPARED_ONLY inputs=$($manifest.Count) plan=$planPath"
