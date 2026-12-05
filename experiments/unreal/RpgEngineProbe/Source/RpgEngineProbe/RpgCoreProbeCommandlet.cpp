#include "BossGalleryWidget.h"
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
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionFresnel.h"
#include "Materials/MaterialExpressionPixelNormalWS.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTime.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Editor/EditorEngine.h"
#include "FileHelpers.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/SafeZone.h"
#include "Components/ScaleBox.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Kismet2/BlueprintEditorUtils.h"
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
static bool CreateBossHologram()
{
    const auto save = [](UObject* asset, const TCHAR* relative) {
        FSavePackageArgs args;
        args.TopLevelFlags = RF_Public | RF_Standalone;
        return UPackage::SavePackage(asset->GetPackage(), asset, *(FPaths::ProjectContentDir()/relative), args);
    };
    const TCHAR* materialPath = TEXT("/Game/UI/M_BossHologram");
    auto* material = LoadObject<UMaterial>(nullptr, TEXT("/Game/UI/M_BossHologram.M_BossHologram"), nullptr, LOAD_NoWarn);
    if (!material) {
        material = NewObject<UMaterial>(CreatePackage(materialPath), TEXT("M_BossHologram"), RF_Public | RF_Standalone);
        material->BlendMode = BLEND_Translucent;
        material->SetShadingModel(MSM_Unlit);

        const auto add = [material]<typename T>(int32 x, int32 y) {
            auto* expression = NewObject<T>(material);
            expression->Material = material;
            expression->MaterialExpressionEditorX = x;
            expression->MaterialExpressionEditorY = y;
            material->GetExpressionCollection().AddExpression(expression);
            return expression;
        };
        const auto scalar = [&](const TCHAR* name, float value, int32 y) {
            auto* expression = add.template operator()<UMaterialExpressionScalarParameter>(-1050, y);
            expression->ParameterName = name;
            expression->DefaultValue = value;
            return expression;
        };
        const auto color = [&](const TCHAR* name, FLinearColor value, int32 y) {
            auto* expression = add.template operator()<UMaterialExpressionVectorParameter>(-840, y);
            expression->ParameterName = name;
            expression->DefaultValue = value;
            return expression;
        };
        const auto input = [](UMaterialExpressionCustom* node, const TCHAR* name, UMaterialExpression* expression, int32 output = 0) {
            auto& parameter = node->Inputs.AddDefaulted_GetRef();
            parameter.InputName = name;
            parameter.Input.Connect(output, expression);
        };
        auto* position = add.template operator()<UMaterialExpressionWorldPosition>(-620, -480);
        auto* time = add.template operator()<UMaterialExpressionTime>(-620, -300);
        auto* normal = add.template operator()<UMaterialExpressionPixelNormalWS>(-620, -120);
        auto* rim = add.template operator()<UMaterialExpressionFresnel>(-620, 50);
        auto* emissive = add.template operator()<UMaterialExpressionCustom>(-390, -300);
        emissive->OutputType = CMOT_Float3;
        emissive->Code = TEXT(R"(
float height = Pos.z - 1500.0;
float lines = smoothstep(0.76, 0.99, frac(height / max(1.0, Spacing)));
float phase = frac(height / 490.0 - Clock * Motion * SweepSpeed);
float sweep = 1.0 - smoothstep(0.0, 0.05, abs(phase - 0.5));
float light = 0.42 + 0.58 * abs(dot(normalize(N), normalize(float3(0.8, -0.5, 0.8))));
return BaseColor * light * (0.82 + 0.18 * lines) + RimColor * (Rim * Edge + lines * Scan + sweep * 0.45);
)");
        input(emissive, TEXT("Pos"), position);
        input(emissive, TEXT("Clock"), time);
        input(emissive, TEXT("N"), normal);
        input(emissive, TEXT("Rim"), rim);
        input(emissive, TEXT("BaseColor"), color(TEXT("Cor do corpo"), FLinearColor(0.47f, 0.09f, 0.042f), -180), 0);
        input(emissive, TEXT("RimColor"), color(TEXT("Cor das bordas"), FLinearColor(1.f, 0.42f, 0.10f), 60), 0);
        input(emissive, TEXT("Spacing"), scalar(TEXT("Espacamento das linhas"), 7.f, -350));
        input(emissive, TEXT("Scan"), scalar(TEXT("Brilho das linhas"), 0.24f, -240));
        input(emissive, TEXT("Edge"), scalar(TEXT("Brilho das bordas"), 1.2f, -130));
        input(emissive, TEXT("SweepSpeed"), scalar(TEXT("Velocidade da faixa"), 0.22f, -20));
        input(emissive, TEXT("Motion"), scalar(TEXT("Movimento"), 1.f, 90));
        auto* opacity = add.template operator()<UMaterialExpressionCustom>(-370, 230);
        opacity->Code = TEXT("return saturate(Density * (1.0 - Rim * EdgeFade));");
        input(opacity, TEXT("Density"), scalar(TEXT("Opacidade"), 0.88f, 220));
        input(opacity, TEXT("Rim"), rim);
        input(opacity, TEXT("EdgeFade"), scalar(TEXT("Transparencia nas bordas"), 0.33f, 330));
        material->GetEditorOnlyData()->EmissiveColor.Connect(0, emissive);
        material->GetEditorOnlyData()->Opacity.Connect(0, opacity);
        material->PostEditChange();
        if (!save(material, TEXT("UI/M_BossHologram.uasset"))) { return false; }
    }
    if (!IFileManager::Get().FileExists(*(FPaths::ProjectContentDir()/TEXT("UI/MI_KouryshuuHologram.uasset")))) {
        auto* instance = NewObject<UMaterialInstanceConstant>(CreatePackage(TEXT("/Game/UI/MI_KouryshuuHologram")),
            TEXT("MI_KouryshuuHologram"), RF_Public | RF_Standalone);
        instance->SetParentEditorOnly(material);
        instance->PostEditChange();
        return save(instance, TEXT("UI/MI_KouryshuuHologram.uasset"));
    }
    return true;
}

static void StyleBossGallery(UWidgetTree& tree)
{
    if (auto* backdrop = Cast<UBorder>(tree.FindWidget(TEXT("Backdrop")))) {
        backdrop->SetBrushColor(FLinearColor(0.008f, 0.011f, 0.018f));
    }
    const auto style = [&](const TCHAR* name, FLinearColor fill, FLinearColor label) {
        if (auto* button = Cast<UButton>(tree.FindWidget(FName(name)))) {
            button->SetBackgroundColor(fill);
            if (auto* caption = Cast<UTextBlock>(button->GetContent())) {
                caption->SetColorAndOpacity(FSlateColor(label));
                caption->SetShadowOffset(FVector2D(0.f, 1.f));
                caption->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.65f));
            }
        }
    };
    const FLinearColor metal(0.16f, 0.12f, 0.095f);
    const FLinearColor ivory(0.96f, 0.88f, 0.73f);
    style(TEXT("BossBack"), metal, ivory);
    style(TEXT("BossLockedTwo"), metal, ivory);
    style(TEXT("BossLockedThree"), metal, ivory);
    style(TEXT("BossKouryshuu"), FLinearColor(0.38f, 0.20f, 0.10f), ivory);
    style(TEXT("BossChallenge"), FLinearColor(0.75f, 0.38f, 0.11f), FLinearColor::White);
    if (auto* title = Cast<UTextBlock>(tree.FindWidget(TEXT("SectionTitle")))) {
        title->SetColorAndOpacity(FSlateColor(ivory));
    }
}

static bool CreateBossGallery()
{
    const FString path=FPaths::ProjectContentDir()/TEXT("UI/WBP_BossGallery.uasset");
    auto* package=CreatePackage(TEXT("/Game/UI/WBP_BossGallery"));
    UWidgetBlueprint* blueprint=nullptr;
    if(IFileManager::Get().FileExists(*path)){
        blueprint=LoadObject<UWidgetBlueprint>(nullptr,TEXT("/Game/UI/WBP_BossGallery.WBP_BossGallery"));
        if(!blueprint || !blueprint->WidgetTree){return false;}
        if(!blueprint->ParentClass || !blueprint->ParentClass->IsChildOf(UBossGalleryWidget::StaticClass())){
            blueprint->ParentClass=UBossGalleryWidget::StaticClass();
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(blueprint);
        }
        StyleBossGallery(*blueprint->WidgetTree);
        FKismetEditorUtilities::CompileBlueprint(blueprint);
        if(blueprint->Status==BS_Error){return false;}
        FSavePackageArgs args;
        args.TopLevelFlags=RF_Public|RF_Standalone;
        return UPackage::SavePackage(package,blueprint,*path,args);
    }
    auto* factory=NewObject<UWidgetBlueprintFactory>();
    factory->ParentClass=UBossGalleryWidget::StaticClass();
    blueprint=Cast<UWidgetBlueprint>(factory->FactoryCreateNew(UWidgetBlueprint::StaticClass(),
        package,TEXT("WBP_BossGallery"),RF_Public|RF_Standalone,nullptr,GWarn));
    if(!blueprint || !blueprint->WidgetTree){return false;}
    auto* tree=blueprint->WidgetTree.Get();
    auto* safe=tree->ConstructWidget<USafeZone>(USafeZone::StaticClass(),TEXT("SafeArea"));
    auto* canvas=tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("GalleryLayout"));
    safe->AddChild(canvas);
    tree->RootWidget=safe;
    const auto place=[&](UWidget* widget,float left,float top,float right,float bottom){
        auto* slot=canvas->AddChildToCanvas(widget);
        slot->SetAnchors(FAnchors(left,top,right,bottom));
        slot->SetOffsets(FMargin(0));
    };
    const auto text=[&](const TCHAR* name,const TCHAR* label,int32 size,FLinearColor color){
        auto* caption=tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),FName(name));
        auto font=caption->GetFont();
        font.Size=size;
        caption->SetFont(font);
        caption->SetText(FText::FromString(label));
        caption->SetJustification(ETextJustify::Center);
        caption->SetColorAndOpacity(FSlateColor(color));
        return caption;
    };
    const FLinearColor ivory(0.94f,0.91f,0.84f), gold(1.f,0.73f,0.39f), muted(0.52f,0.57f,0.66f);
    auto* backdrop=tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("Backdrop"));
    backdrop->SetBrushColor(FLinearColor(0.012f,0.018f,0.036f,1.f));
    place(backdrop,0,0,1,1);
    place(text(TEXT("SectionTitle"),TEXT("CHEFES DE EQUIPAMENTOS"),24,ivory),0.14f,0.055f,0.86f,0.11f);
    auto* render=tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("BossPreview"));
    auto* fit=tree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(),TEXT("PreviewFit"));
    fit->SetStretch(EStretch::ScaleToFit);
    FSlateBrush preview;
    preview.SetImageSize(FVector2D(640,640));
    render->SetBrush(preview);
    fit->AddChild(render);
    place(fit,0.10f,0.12f,0.90f,0.70f);
    place(text(TEXT("BossName"),TEXT("KOURYSHUU"),32,gold),0.20f,0.69f,0.80f,0.75f);
    place(text(TEXT("BossMode"),TEXT("Pontuação por dano"),21,ivory),0.20f,0.75f,0.80f,0.79f);
    const auto action=[&](const TCHAR* name,const TCHAR* label,FLinearColor color,float left,float top,float right,float bottom,bool enabled){
        auto* button=tree->ConstructWidget<UButton>(UButton::StaticClass(),FName(name));
        button->SetBackgroundColor(color);
        button->SetIsEnabled(enabled);
        button->AddChild(text(*FString::Printf(TEXT("%s_Label"),name),label,21,enabled?ivory:muted));
        place(button,left,top,right,bottom);
    };
    action(TEXT("BossBack"),TEXT("Voltar"),FLinearColor(0.13f,0.26f,0.38f),0.035f,0.035f,0.16f,0.11f,true);
    action(TEXT("BossKouryshuu"),TEXT("Kouryshuu"),FLinearColor(0.45f,0.26f,0.14f),0.36f,0.80f,0.64f,0.89f,true);
    action(TEXT("BossLockedTwo"),TEXT("Indisponível"),FLinearColor(0.16f,0.19f,0.26f),0.06f,0.80f,0.34f,0.89f,false);
    action(TEXT("BossLockedThree"),TEXT("Indisponível"),FLinearColor(0.16f,0.19f,0.26f),0.66f,0.80f,0.94f,0.89f,false);
    action(TEXT("BossChallenge"),TEXT("DESAFIAR"),FLinearColor(0.28f,0.47f,0.52f),0.29f,0.91f,0.71f,0.985f,true);
    StyleBossGallery(*tree);
    FKismetEditorUtilities::CompileBlueprint(blueprint);
    if(blueprint->Status==BS_Error){return false;}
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
    if(FParse::Param(*Params,TEXT("BossGallery"))){return CreateBossGallery() && CreateBossHologram()?0:1;}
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
