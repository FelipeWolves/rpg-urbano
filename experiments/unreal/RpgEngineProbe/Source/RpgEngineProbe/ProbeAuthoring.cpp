#if WITH_EDITOR

#include "BossGalleryWidget.h"
#include "ProbeGalleryConfig.h"
#include "ProbeBattleDraft.h"
#include "ProbeCastModels.h"
#include "Animation/AnimSequence.h"
#include "Editor.h"
#include "Editor/EditorEngine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "Framework/Docking/TabManager.h"
#include "HAL/PlatformProcess.h"
#include "IDetailsView.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "PlayInEditorDataTypes.h"
#include "PropertyEditorModule.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Subsystems/EditorAssetSubsystem.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "LoboAuthoring"

namespace {
const FName BattleEditorTab("LoboBattleAuthoring");
const FName CastEditorTab("LoboCastAuthoring");
const FName MenuOwner("LoboAuthoring");
FDelegateHandle MenuStartup;

TSharedRef<IDetailsView> MakeDetails()
{
    FDetailsViewArgs args;
    args.NameAreaSettings=FDetailsViewArgs::HideNameArea;
    args.bLockable=false;
    args.bUpdatesFromSelection=false;
    return FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(args);
}

class SBattleAuthoring final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SBattleAuthoring) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&)
    {
        Details=MakeDetails();
        Details->SetIsPropertyVisibleDelegate(FIsPropertyVisible::CreateLambda([](const FPropertyAndParent& item){
            return item.Property.GetMetaData(TEXT("Category"))==TEXT("Fase") || !item.ParentProperties.IsEmpty();
        }));
        ChildSlot
        [
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(12,8)
            [ SNew(STextBlock).Text(LOCTEXT("BattleHelp","Crie uma cópia da arena ou abra um mapa de fase existente.")) ]
            +SVerticalBox::Slot().AutoHeight().Padding(12,4)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
                [ SNew(SButton).Text(LOCTEXT("NewPhase","Nova fase")).OnClicked(this,&SBattleAuthoring::NewPhase) ]
                +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
                [ SNew(SButton).Text(LOCTEXT("ReadPhase","Carregar fase aberta")).OnClicked(this,&SBattleAuthoring::Refresh) ]
                +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
                [ SNew(SButton).Text(LOCTEXT("SavePhase","Validar e salvar")).OnClicked(this,&SBattleAuthoring::SavePhase) ]
                +SHorizontalBox::Slot().AutoWidth()
                [ SNew(SButton).Text(LOCTEXT("TestPhase","Testar batalha")).OnClicked(this,&SBattleAuthoring::PlayPhase) ]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(12,4)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)
                [ SNew(STextBlock).Text(LOCTEXT("LocalStoryNode","A Bola Perdida · Nó local")) ]
                +SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)
                [ SNew(SSpinBox<int32>).MinValue(3).MaxValue(10).Value(3).OnValueChanged_Lambda([this](int32 node){StoryNode=node;}) ]
                +SHorizontalBox::Slot().AutoWidth()
                [ SNew(SButton).Text(LOCTEXT("PublishMap","Publicar no jogo local")).OnClicked(this,&SBattleAuthoring::Publish) ]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(12,8)
            [ SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]{return Status;}) ]
            +SVerticalBox::Slot().FillHeight(1).Padding(12,0,12,8)
            [ Details.ToSharedRef() ]
        ];
        Refresh();
    }

#if WITH_DEV_AUTOMATION_TESTS
    bool CheckPhaseLifecycle(FAutomationTestBase& test)
    {
        NewPhase();
        if(!test.TestTrue(TEXT("Nova fase cria um rascunho"),Draft.IsValid())){return false;}
        const FString phaseName=Draft->GetWorld()->GetOutermost()->GetName();
        if(!test.TestTrue(TEXT("Fase criada em /Game/Fases"),phaseName.StartsWith(TEXT("/Game/Fases/Fase_")))){return false;}
        Draft->Modify();
        Draft->Waves={{EProbeDraftEnemy::Eco1,1,1},{EProbeDraftEnemy::Eco2,1,2}};
        Draft->ActionLimit=12;
        Draft->RestoreTeamBetweenWaves=true;
        Draft->MarkPackageDirty();
        SavePhase();
        if(!test.TestFalse(TEXT("Mapa salvo sem alterações pendentes"),Draft->GetOutermost()->IsDirty())){return false;}
        const auto mapFile=[](const TCHAR* name){
            return FPackageName::LongPackageNameToFilename(name,FPackageName::GetMapPackageExtension());
        };
        if(!test.TestTrue(TEXT("Sai do mapa criado"),FEditorFileUtils::LoadMap(mapFile(TEXT("/Game/PrototypeHub")),false)) ||
           !test.TestTrue(TEXT("Reabre a fase salva"),FEditorFileUtils::LoadMap(mapFile(*phaseName),false))){return false;}
        Refresh();
        if(!test.TestTrue(TEXT("Rascunho e ondas foram restaurados"),Draft.IsValid() && Draft->Waves.Num()==2 &&
            Draft->ActionLimit==12 && Draft->RestoreTeamBetweenWaves && Draft->Waves[1].Enemy==EProbeDraftEnemy::Eco2 &&
            Draft->Waves[1].Attack==2)){return false;}
        // Publish must persist the latest values to the map as well as to the local slot.
        Draft->Modify();
        Draft->Waves[1].Attack=3;
        Draft->MarkPackageDirty();
        StoryNode=7;
        Publish();
        auto* save=UProbeAuthoringSave::Load();
        const auto* phase=save?save->Phases.Find(StoryNode):nullptr;
        return test.TestTrue(TEXT("Publica a fase editada no nó 07 e salva o mapa"),phase && phase->Waves.Num()==2 &&
            phase->Waves[1].Attack==3 && phase->ActionLimit==12 && phase->RestoreTeam && !Draft->GetOutermost()->IsDirty());
    }
#endif

private:
    UWorld* EditorWorld() const
    {
        return GEditor && !GEditor->PlayWorld?GEditor->GetEditorWorldContext().World():nullptr;
    }

    FReply Refresh()
    {
        auto* world=EditorWorld();
        Draft.Reset();
        Status=LOCTEXT("NoDraft","O mapa aberto ainda não tem um rascunho. Use Nova fase para criar um.");
        if(world){
            TActorIterator<AProbeBattleDraft> drafts(world);
            if(drafts){
                Draft=*drafts;
                ++drafts;
                if(drafts){
                    Draft.Reset();
                    Status=LOCTEXT("SeveralDrafts","Deixe somente um Rascunho de Batalha no mapa.");
                }else{
                    Status=FText::FromString(world->GetOutermost()->GetName());
                }
            }
        }
        Details->SetObject(Draft.Get());
        return FReply::Handled();
    }

    FReply NewPhase()
    {
        if(!EditorWorld()){Status=LOCTEXT("StopPhasePlay","Encerre a prévia antes de criar outra fase.");return FReply::Handled();}
        if(!FEditorFileUtils::SaveDirtyPackages(true,true,true)){return FReply::Handled();}
        auto* assets=GEditor->GetEditorSubsystem<UEditorAssetSubsystem>();
        FString destination;
        for(int32 index=1;index<=9999;++index){
            destination=FString::Printf(TEXT("/Game/Fases/Fase_%02d"),index);
            if(!assets->DoesAssetExist(destination)){break;}
        }
        const FString source=FPackageName::LongPackageNameToFilename(TEXT("/Game/BattleArena"),FPackageName::GetMapPackageExtension());
        const FString target=FPackageName::LongPackageNameToFilename(destination,FPackageName::GetMapPackageExtension());
        if(assets->DoesAssetExist(destination) || !FEditorFileUtils::LoadMap(source,true)){
            Status=LOCTEXT("CannotCopyArena","Não foi possível abrir o mapa BattleArena como modelo.");
            return FReply::Handled();
        }
        auto* world=EditorWorld();
        if(!world){
            Status=LOCTEXT("NoTemplateWorld","A Unreal não carregou o mapa de edição.");
            return FReply::Handled();
        }
        if(!TActorIterator<AProbeBattleDraft>(world)){
            GEditor->AddActor(world->GetCurrentLevel(),AProbeBattleDraft::StaticClass(),FTransform::Identity);
        }
        if(!FEditorFileUtils::SaveMap(world,target)){
            Status=LOCTEXT("CannotSaveCopy","A fase está aberta, mas a Unreal não salvou a cópia.");
            return FReply::Handled();
        }
        return Refresh();
    }

    bool Validate()
    {
        Refresh();
        if(!Draft.IsValid()){return false;}
        if(!Draft->BuildPreview()){
            Status=LOCTEXT("InvalidPhase","Use de 1 a 5 ondas e confira PV, ataque e limite de ações. O Output Log tem os detalhes.");
            return false;
        }
        return true;
    }

    FReply SavePhase()
    {
        if(Validate()){
            Status=FEditorFileUtils::SaveLevel(Draft->GetLevel())?
                LOCTEXT("PhaseSaved","Fase validada e salva."):LOCTEXT("PhaseSaveFailed","A Unreal não salvou o mapa.");
        }
        return FReply::Handled();
    }

    FReply Publish()
    {
        if(!Validate()){return FReply::Handled();}
        if(Draft->GetOutermost()->IsDirty() && !FEditorFileUtils::SaveLevel(Draft->GetLevel())){
            Status=LOCTEXT("SaveBeforePublishFailed","Não foi possível salvar o mapa. A publicação anterior foi preservada.");
            return FReply::Handled();
        }
        auto* save=UProbeAuthoringSave::Load();
        if(save && UProbeAuthoringSave::IsStoryNode(StoryNode)){
            save->Phases.Add(StoryNode,Draft->ExportPhase());
            if(save->Store()){
                Status=FText::Format(LOCTEXT("LocalPublished","Fase publicada no nó {0}. Reabra a prévia para carregar."),
                    FText::AsNumber(StoryNode));
                return FReply::Handled();
            }
        }
        Status=LOCTEXT("LocalPublishFailed","Não foi possível gravar a publicação local.");
        return FReply::Handled();
    }

    FReply PlayPhase()
    {
        if(Validate()){
            FRequestPlaySessionParams params;
            params.bAllowOnlineSubsystem=false;
            GEditor->RequestPlaySession(params);
            Status=LOCTEXT("TestingPhase","Prévia solicitada. Encerre o Play para voltar à edição.");
        }
        return FReply::Handled();
    }

    TSharedPtr<IDetailsView> Details;
    TWeakObjectPtr<AProbeBattleDraft> Draft;
    int32 StoryNode=3;
    FText Status;
};

class SCastAuthoring final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCastAuthoring) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&)
    {
        Details=MakeDetails();
        for(const auto& item:AtlasCharacters){Entries.Add(MakeShared<FString>(item.Name));}
        Entries.Add(MakeShared<FString>(BallStoryWolf.Name));
        Entries.Add(MakeShared<FString>(TEXT("Kouryshuu · Chefe PvE")));
        ChildSlot
        [
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(12,8)
            [
                SNew(SComboBox<TSharedPtr<FString>>)
                .OptionsSource(&Entries).InitiallySelectedItem(Entries[0])
                .OnSelectionChanged(this,&SCastAuthoring::SelectEntry)
                .OnGenerateWidget_Lambda([](TSharedPtr<FString> item){
                    return SNew(STextBlock).Text(FText::FromString(*item));
                })
                [ SNew(STextBlock).Text_Lambda([this]{return FText::FromString(*Entries[Index]);}) ]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(12,4)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
                [ SNew(SButton).Text(LOCTEXT("SaveVisual","Salvar ajustes")).OnClicked(this,&SCastAuthoring::SaveVisual) ]
                +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
                [ SNew(SButton).Text(LOCTEXT("OpenMesh","Abrir malha")).OnClicked(this,&SCastAuthoring::OpenMesh) ]
                +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
                [
                    SNew(SButton).Text(LOCTEXT("OpenAnimation","Abrir animação"))
                    .IsEnabled_Lambda([this]{return AnimationPath()!=nullptr;})
                    .OnClicked(this,&SCastAuthoring::OpenAnimation)
                ]
                +SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SButton).Text(LOCTEXT("PreviewCast","Prévia 3D"))
                    .IsEnabled_Lambda([this]{return Asset.IsValid();})
                    .OnClicked(this,&SCastAuthoring::Preview)
                ]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(12,8)
            [ SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]{return Status;}) ]
            +SVerticalBox::Slot().FillHeight(1).Padding(12,0,12,8)
            [ Details.ToSharedRef() ]
        ];
        SelectEntry(Entries[0],ESelectInfo::Direct);
    }

private:
    static constexpr int32 YoungWolfIndex=UE_ARRAY_COUNT(AtlasCharacters);
    static constexpr int32 BossIndex=YoungWolfIndex+1;

    const TCHAR* MeshPath() const
    {
        if(Index==BossIndex){return TEXT("/Game/Characters/Kouryshuu/SM_Kouryshuu_Corpo.SM_Kouryshuu_Corpo");}
        return Index==YoungWolfIndex?BallStoryWolf.Mesh:AtlasCharacters[Index].Mesh;
    }

    const TCHAR* AnimationPath() const
    {
        if(Index==BossIndex){return nullptr;}
        return Index==YoungWolfIndex?BallStoryWolfRun:AtlasCharacters[Index].Animation;
    }

    void SelectEntry(TSharedPtr<FString> entry,ESelectInfo::Type)
    {
        const int32 index=Entries.IndexOfByKey(entry);
        if(index==INDEX_NONE){return;}
        Index=index;
        if(Index==BossIndex){
            auto* gallery=LoadClass<UBossGalleryWidget>(nullptr,TEXT("/Game/UI/WBP_BossGallery.WBP_BossGallery_C"));
            Asset=gallery?gallery->ClassGeneratedBy.Get():nullptr;
            if(gallery){LoboGallery::ReadOfficial(ProjectVisual);}
            BossDefaults.Reset(gallery?DuplicateObject<UBossGalleryWidget>(gallery->GetDefaultObject<UBossGalleryWidget>(),GetTransientPackage()):nullptr);
            if(auto* widget=BossDefaults.Get()){
                widget->bUseHologram=ProjectVisual.Hologram;
                widget->bAutoRotate=ProjectVisual.Rotate;
                widget->RotationSpeed=ProjectVisual.Speed;
                widget->InitialYaw=ProjectVisual.Yaw;
                widget->DistanceScale=ProjectVisual.Distance;
                widget->FocusHeight=ProjectVisual.Height;
                widget->FieldOfView=ProjectVisual.Fov;
                Details->SetObject(widget);
            }
            Status=LOCTEXT("BossHelp","Ajuste holograma, giro e enquadramento. Salve para conferir na vitrine do jogo.");
        }else{
            Asset=LoadObject<USkeletalMesh>(nullptr,MeshPath());
            Details->SetObject(Asset.Get());
            Status=Index==YoungWolfIndex?
                LOCTEXT("YoungHelp","Edite a malha ou abra a corrida para conferir o Jovem Lobo."):
                LOCTEXT("CharacterHelp","Edite a malha e os materiais. Salve para conferir no Atlas.");
        }
        if(!Asset.IsValid()){Status=LOCTEXT("MissingVisual","O recurso visual selecionado está indisponível.");}
    }

    TStrongObjectPtr<UBossGalleryWidget> BossDefaults;
    FProbeBossVisual ProjectVisual;
    FReply SaveVisual()
    {
        if(Index==BossIndex){
            auto* widget=BossDefaults.Get();
            if(!widget){return FReply::Handled();}
            LoboGallery::ReadOfficial(ProjectVisual);
            ProjectVisual.Hologram=widget->bUseHologram;
            ProjectVisual.Rotate=widget->bAutoRotate;
            ProjectVisual.Speed=widget->RotationSpeed;
            ProjectVisual.Yaw=widget->InitialYaw;
            ProjectVisual.Distance=widget->DistanceScale;
            ProjectVisual.Height=widget->FocusHeight;
            ProjectVisual.Fov=widget->FieldOfView;
            Status=LoboGallery::Publish(ProjectVisual)?LOCTEXT("PublishedBoss","Vitrine publicada para as próximas versões."):LOCTEXT("PublishFailed","Falha ao publicar a vitrine.");
            return FReply::Handled();
        }
        if(Asset.IsValid()){
            Asset->MarkPackageDirty();
            const bool saved=GEditor->GetEditorSubsystem<UEditorAssetSubsystem>()->SaveLoadedAsset(Asset.Get(),false);
            Status=saved?LOCTEXT("VisualSaved","Ajustes salvos."):LOCTEXT("VisualSaveFailed","A Unreal não salvou o recurso.");
        }
        return FReply::Handled();
    }

    FReply OpenMesh(){return OpenAsset(MeshPath());}
    FReply OpenAnimation(){return OpenAsset(AnimationPath());}

    FReply OpenAsset(const TCHAR* path)
    {
        if(path){
            auto* object=LoadObject<UObject>(nullptr,path);
            if(object){GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(object);}
            else{Status=LOCTEXT("MissingAsset","A Unreal não conseguiu carregar o recurso selecionado.");}
        }
        return FReply::Handled();
    }

    FReply Preview()
    {
        if(!Asset.IsValid()){return FReply::Handled();}
        if(Asset->GetOutermost()->IsDirty()){
            Status=LOCTEXT("SaveBeforePreview","Salve os ajustes para que a prévia carregue a versão editada.");
            return FReply::Handled();
        }
        const FString preview=Index==BossIndex?TEXT("-BossGalleryQA"):
            Index==YoungWolfIndex?TEXT("-BallStoryPreview"):FString::Printf(TEXT("-AtlasGalleryQA -AtlasGalleryCharacter=%d"),Index);
        const FString args=FString::Printf(TEXT("\"%s\" -game -windowed -ResX=1024 -ResY=700 -SkipStartupIntro -UserDir=\"%s\" %s"),
            *FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath()),
            *FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("PreviaAutoria")),
            *preview);
        auto process=FPlatformProcess::CreateProc(FPlatformProcess::ExecutablePath(),*args,true,false,false,nullptr,0,nullptr,nullptr);
        Status=process.IsValid()?LOCTEXT("PreviewStarted","Prévia aberta em uma janela separada."):
            LOCTEXT("PreviewFailed","Não foi possível abrir a prévia.");
        if(process.IsValid()){FPlatformProcess::CloseProc(process);}
        return FReply::Handled();
    }

    TArray<TSharedPtr<FString>> Entries;
    TSharedPtr<IDetailsView> Details;
    TWeakObjectPtr<UObject> Asset;
    int32 Index=0;
    FText Status;
};

void RegisterMenu()
{
    FToolMenuOwnerScoped owner(MenuOwner);
    auto& section=UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools")->FindOrAddSection("Lobo");
    section.Label=LOCTEXT("LoboSection","LOBO");
    const auto add=[&section](FName tab,const FText& title,const FText& tip){
        section.AddMenuEntry(tab,title,tip,FSlateIcon(),FUIAction(FExecuteAction::CreateLambda([tab]{
            FGlobalTabmanager::Get()->TryInvokeTab(tab);
        })));
    };
    add(BattleEditorTab,LOCTEXT("BattleTab","Editor de Fases"),LOCTEXT("BattleTip","Crie, edite e teste uma fase de combate."));
    add(CastEditorTab,LOCTEXT("CastTab","Personagens e Chefes"),LOCTEXT("CastTip","Edite e confira os recursos visuais do elenco."));
}
}

void RegisterLoboAuthoring()
{
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(BattleEditorTab,FOnSpawnTab::CreateLambda([](const FSpawnTabArgs&){
        return SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SBattleAuthoring)];
    })).SetDisplayName(LOCTEXT("BattleTab","Editor de Fases")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(CastEditorTab,FOnSpawnTab::CreateLambda([](const FSpawnTabArgs&){
        return SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SCastAuthoring)];
    })).SetDisplayName(LOCTEXT("CastTab","Personagens e Chefes")).SetMenuType(ETabSpawnerMenuType::Hidden);
    MenuStartup=UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateStatic(&RegisterMenu));
}

void UnregisterLoboAuthoring()
{
    UToolMenus::UnRegisterStartupCallback(MenuStartup);
    UToolMenus::UnregisterOwner(MenuOwner);
    FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(BattleEditorTab);
    FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(CastEditorTab);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoboAuthoringLifecycleTest,"LOBO.Authoring.Lifecycle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLoboAuthoringLifecycleTest::RunTest(const FString&)
{
    FString profile;
    if(!FParse::Param(FCommandLine::Get(),TEXT("LoboAuthoringIsolated")) ||
        !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),profile) || profile.IsEmpty()){
        AddError(TEXT("Execute o teste em uma cópia isolada do projeto com um UserDir próprio."));
        return false;
    }
    const auto tab=FGlobalTabmanager::Get()->TryInvokeTab(BattleEditorTab);
    if(!TestTrue(TEXT("Editor de Fases aberto"),tab.IsValid())){return false;}
    const bool passed=StaticCastSharedRef<SBattleAuthoring>(tab->GetContent())->CheckPhaseLifecycle(*this);
    tab->RequestCloseTab();
    return passed;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoboAuthoringTabsTest,"LOBO.Authoring.Tabs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLoboAuthoringTabsTest::RunTest(const FString&)
{
    const auto battle=FGlobalTabmanager::Get()->TryInvokeTab(BattleEditorTab);
    const auto cast=FGlobalTabmanager::Get()->TryInvokeTab(CastEditorTab);
    TestTrue(TEXT("A aba de fases foi aberta"),battle.IsValid());
    TestTrue(TEXT("A aba de elenco foi aberta"),cast.IsValid());
    TestNotNull(TEXT("Mapa base das fases"),LoadObject<UWorld>(nullptr,TEXT("/Game/BattleArena.BattleArena")));
    TestNotNull(TEXT("Vitrine editável de Kouryshuu"),
        LoadClass<UBossGalleryWidget>(nullptr,TEXT("/Game/UI/WBP_BossGallery.WBP_BossGallery_C")));
    if(battle.IsValid()){battle->RequestCloseTab();}
    if(cast.IsValid()){cast->RequestCloseTab();}
    return true;
}
#endif

#undef LOCTEXT_NAMESPACE
#endif
