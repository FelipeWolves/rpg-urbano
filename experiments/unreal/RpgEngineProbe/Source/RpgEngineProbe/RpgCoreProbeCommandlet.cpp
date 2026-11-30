#include "RpgCoreProbeCommandlet.h"
#include "CoreProbe.h"
URpgCoreProbeCommandlet::URpgCoreProbeCommandlet()
{
    IsClient=false;
    IsServer=false;
    IsEditor=false;
    LogToConsole=true;
}
int32 URpgCoreProbeCommandlet::Main(const FString& Params)
{
    (void)Params;
    const auto result=rpg_probe::Run();
    UE_LOG(LogTemp, Display, TEXT("RPG_CORE_PROBE passed=%d checkpoints=%d failures=%d accepted=%d credits=%d"),
        result.passed?1:0,result.checkpoints,result.failures,result.accepted,result.credits);
    return result.passed?0:1;
}

#if WITH_EDITOR
#include "Editor.h"
#include "Editor/EditorEngine.h"
#include "FileHelpers.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/UnrealType.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintFactory.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
bool BuildEditableHub(UWorld& world);

static bool CreateHubNavigation()
{
    const FString path=FPaths::ProjectContentDir()/TEXT("UI/WBP_HubNavigation.uasset");
    if(IFileManager::Get().FileExists(*path)){
        UE_LOG(LogTemp,Error,TEXT("Hub navigation already exists. Existing edits were preserved."));
        return false;
    }
    auto* package=CreatePackage(TEXT("/Game/UI/WBP_HubNavigation"));
    auto* factory=NewObject<UWidgetBlueprintFactory>();
    auto* blueprint=Cast<UWidgetBlueprint>(factory->FactoryCreateNew(UWidgetBlueprint::StaticClass(),
        package,TEXT("WBP_HubNavigation"),RF_Public|RF_Standalone,nullptr,GWarn));
    if(!blueprint || !blueprint->WidgetTree){return false;}
    auto* tree=blueprint->WidgetTree.Get();
    auto* row=tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("NavigationRow"));
    tree->RootWidget=row;
    const auto text=[&](const TCHAR* name,const TCHAR* label){
        auto* caption=tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),FName(name));
        auto font=caption->GetFont();
        font.Size=13;
        caption->SetFont(font);
        caption->SetText(FText::FromString(label));
        caption->SetJustification(ETextJustify::Center);
        caption->SetColorAndOpacity(FSlateColor(FLinearColor(0.83f,0.92f,1.f)));
        return caption;
    };
    const TCHAR* names[]={TEXT("Nav_Left"),TEXT("Nav_Center"),TEXT("Nav_Right"),TEXT("Nav_View"),TEXT("Nav_Options")};
    const TCHAR* labels[]={TEXT("Esquerda"),TEXT("Centro"),TEXT("Direita"),TEXT("Focar área"),TEXT("Opções")};
    for(int32 index=0;index<UE_ARRAY_COUNT(names);++index){
        auto* button=tree->ConstructWidget<UButton>(UButton::StaticClass(),FName(names[index]));
        if(auto* focusable=FindFProperty<FBoolProperty>(UButton::StaticClass(),TEXT("IsFocusable"))){
            focusable->SetPropertyValue_InContainer(button,false);
        }
        button->SetBackgroundColor(FLinearColor(0.16f,0.27f,0.41f,0.96f));
        UWidget* content=text(*FString::Printf(TEXT("Caption_%d"),index),labels[index]);
        if(index==3){
            auto* options=tree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(),TEXT("ViewLabels"));
            options->AddChild(content);
            options->AddChild(text(TEXT("Caption_Panorama"),TEXT("Panorama")));
            content=options;
        }
        auto* contentSlot=CastChecked<UButtonSlot>(button->AddChild(content));
        contentSlot->SetHorizontalAlignment(HAlign_Center);
        contentSlot->SetVerticalAlignment(VAlign_Center);
        auto* slot=row->AddChildToHorizontalBox(button);
        slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        slot->SetPadding(FMargin(0,0,index==UE_ARRAY_COUNT(names)-1?0.f:3.f,0));
    }
    FKismetEditorUtilities::CompileBlueprint(blueprint);
    if(blueprint->Status==BS_Error){return false;}
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(path),true);
    FSavePackageArgs args;
    args.TopLevelFlags=RF_Public|RF_Standalone;
    return UPackage::SavePackage(package,blueprint,*path,args);
}
#include "rpg/arena_layout.hpp"
#endif

UCreateBattleArenaCommandlet::UCreateBattleArenaCommandlet(){
    IsClient=false;
    IsServer=false;
    IsEditor=true;
    LogToConsole=true;
}

int32 UCreateBattleArenaCommandlet::Main(const FString& Params){
#if WITH_EDITOR
    if(FParse::Param(*Params,TEXT("VerifyHubNavigation"))){
        auto* blueprint=LoadObject<UWidgetBlueprint>(nullptr,TEXT("/Game/UI/WBP_HubNavigation.WBP_HubNavigation"));
        if(!blueprint || !blueprint->GeneratedClass || !blueprint->WidgetTree){return 1;}
        const TCHAR* names[]={TEXT("Nav_Left"),TEXT("Nav_Center"),TEXT("Nav_Right"),TEXT("Nav_View"),TEXT("Nav_Options")};
        for(const auto* name:names){if(!Cast<UButton>(blueprint->WidgetTree->FindWidget(FName(name)))){return 1;}}
        UE_LOG(LogTemp,Display,TEXT("HUB_NAV_UMG_OK buttons=5"));
        return 0;
    }
    if(FParse::Param(*Params,TEXT("HubNavigation"))){return CreateHubNavigation()?0:1;}
    const bool hub=FParse::Param(*Params,TEXT("Hub3D"));
    const FString filename=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/
        (hub?TEXT("EditableHub.umap"):TEXT("BattleArena.umap")));
    if(IFileManager::Get().FileExists(*filename)){
        UE_LOG(LogTemp,Error,TEXT("Editable map already exists: %s"),*filename);
        return 1;
    }
    UWorld* world=GEditor?GEditor->NewMap(false):nullptr;
    if(hub){
        if(!world || !BuildEditableHub(*world)){return 1;}
        world->PersistentLevel->MarkPackageDirty();
        return FEditorFileUtils::SaveLevel(world->PersistentLevel,filename)?0:1;
    }
    auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(!world || !cube){return 1;}
    const auto platform=[&](const TCHAR* label,FVector position,FVector scale){
        auto* actor=world->SpawnActor<AStaticMeshActor>(position,FRotator::ZeroRotator);
        if(!actor){return false;}
        actor->SetActorLabel(label);
        actor->GetStaticMeshComponent()->SetStaticMesh(cube);
        actor->SetActorScale3D(scale);
        return true;
    };
    if(!platform(TEXT("Piso da Arena"),FVector(0,0,-15),FVector(16,22,0.3)) ||
       !platform(TEXT("Estrado do Chefe"),FVector(0,655,16),FVector(3.4,2.4,0.32))){return 1;}
    auto* key=world->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-48,-35,0));
    auto* fill=world->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-32,145,0));
    if(!key || !fill){return 1;}
    key->SetActorLabel(TEXT("Luz Principal"));
    key->GetComponent()->SetIntensity(3.0f);
    fill->SetActorLabel(TEXT("Luz de Preenchimento"));
    fill->GetComponent()->SetIntensity(0.7f);
    fill->GetComponent()->SetCastShadows(false);
    const auto addSlot=[&](const FString& name,FVector feet,float facing){
        auto* point=world->SpawnActor<ATargetPoint>(feet,FRotator(0,facing,0));
        if(!point){return false;}
        point->SetActorLabel(name);
        point->Tags={FName(TEXT("BattleArenaSlot")),FName(*name)};
        return true;
    };
    std::vector<rpg::Definition> roster;
    for(const auto side:{rpg::Team::A,rpg::Team::B}){
        for(int32 index=1;index<=5;++index){
            rpg::Definition unit{};
            unit.id=side==rpg::Team::A?"Ally_0":"Enemy_0";
            unit.id+=std::to_string(index);
            unit.team=side;
            roster.push_back(std::move(unit));
        }
    }
    for(const auto& slot:rpg::presentation::arena_placements(roster)){
        if(!addSlot(UTF8_TO_TCHAR(slot.fighter_id.c_str()),FVector(slot.x,slot.y,0),slot.facing_yaw)){return 1;}
    }
    if(!addSlot(TEXT("Boss_01"),FVector(0,655,32),-90)){return 1;}
    world->PersistentLevel->MarkPackageDirty();
    const bool saved=FEditorFileUtils::SaveLevel(world->PersistentLevel,filename);
    UE_LOG(LogTemp,Display,TEXT("BATTLE_ARENA_MAP saved=%d slots=11 path=%s"),saved?1:0,*filename);
    return saved?0:1;
#else
    return 1;
#endif
}
