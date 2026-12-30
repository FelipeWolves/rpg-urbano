#include "ProbeInventory.h"
#include "BossGalleryWidget.h"
#include "TimerManager.h"
#include "ProbeArena.h"
#include "ProbeAttackAnimation.h"
#include "ProbeBattleDraft.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ProbeCastModels.h"
#include "ProbeJackkyMotion.h"
#include "Misc/App.h"
#include "Misc/Guid.h"
#include <algorithm>
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ConfigCacheIni.h"
#if PLATFORM_ANDROID
#include "Android/AndroidPlatformMisc.h"
// Same read-only GameActivity display metadata used by UE's AndroidWindow.
extern FString AndroidThunkCpp_GetMetaDataString(const FString& Key);
#include "DeviceProfiles/DeviceProfileManager.h"
#include "HAL/IConsoleManager.h"
#endif
#include "rpg/arena_layout.hpp"
#include "rpg/arena_accessibility.hpp"
#include "Engine/UserInterfaceSettings.h"
#include "Misc/ScopeExit.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/TargetPoint.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Canvas.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Math/RotationMatrix.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Widgets/SViewport.h"
#include "Engine/Texture2D.h"
#include "CanvasTypes.h"

#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"
namespace {
rpg::presentation::ArenaSurface ArenaSurfaceFor(const UCanvas& canvas,rpg::presentation::SafeInsets safe)
{
    const FIntPoint size(canvas.SizeX,canvas.SizeY);
    double dpi=GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(size);
#if PLATFORM_ANDROID
    // Convert Android density to render pixels, including MobileContentScaleFactor.
    // Cache the panel dimensions independent of orientation, not the render size.
    static const double perPixel=[](){
        const auto value=[](const TCHAR* group,const TCHAR* field){
            TArray<FString> parts;
            AndroidThunkCpp_GetMetaDataString(FString(group)).ParseIntoArray(parts,TEXT(";"));
            for(int32 i=0;i+1<parts.Num();i+=2){
                if(parts[i]==field){return FCString::Atoi(*parts[i+1]);}
            }
            return 0;
        };
        const int32 density=value(TEXT("unreal.displaymetrics.metrics"),TEXT("densityDpi"));
        const int32 nativeSide=FMath::Min(value(TEXT("unreal.display"),TEXT("realWidth")),value(TEXT("unreal.display"),TEXT("realHeight")));
        return density>0 && nativeSide>0?density/(160.0*nativeSide):0.0;
    }();
    dpi=FMath::Max(dpi,perPixel*FMath::Min(size.X,size.Y));
#endif
    // UCanvas may already be scaled by the viewport. Never apply it twice.
    const double applied=canvas.Canvas?canvas.Canvas->GetDPIScale():1.0;
    return rpg::presentation::arena_surface(size.X,size.Y,safe,dpi/FMath::Max(0.01,applied));
}

constexpr double BattleLoboHeight=300.0;
const FName FeetSocket(TEXT("Socket_Feet"));
const FName ChestSocket(TEXT("Socket_Chest"));
const FName HeadSocket(TEXT("Socket_HeadTop"));
const FName KouryshuuVisualTag(TEXT("KouryshuuVisual"));
const FName BattleSlotTag(TEXT("BattleArenaSlot"));
const FName BackdropHiddenFloorTag(TEXT("BattleBackdropHiddenFloor"));

FName BattleSlotName(bool ally,int32 index){
    return FName(*FString::Printf(TEXT("%s_%02d"),ally?TEXT("Ally"):TEXT("Enemy"),index));
}

FVector AnchorLocation(const AStaticMeshActor& fighter,FName socket){
    const auto* mesh=fighter.GetStaticMeshComponent();
    if(socket==HeadSocket && fighter.ActorHasTag(KouryshuuVisualTag)){
        return fighter.GetActorLocation()+FVector(0,0,335);
    }
    if(const auto* visual=fighter.FindComponentByClass<USkeletalMeshComponent>()){
        if(socket==HeadSocket){return visual->Bounds.Origin+FVector(0,0,visual->Bounds.BoxExtent.Z);}
    }
    const double height=mesh->Bounds.BoxExtent.Z;
    if(mesh->DoesSocketExist(socket)){return mesh->GetSocketLocation(socket);}
    const auto center=mesh->Bounds.Origin;
    if(socket==FeetSocket){return center-FVector(0,0,height);}
    if(socket==HeadSocket){return center+FVector(0,0,height+30);}
    return center;
}


// Visual aliases only. The reference encounter keeps its A1..B3 IDs and ATB rules.
const FAtlasCharacter* ClassicTrainingModel(const std::string& id)
{
    if(id=="A1"){return &AtlasCharacters[0];} // Felipe
    if(id=="A2"){return &AtlasCharacters[1];} // Gib
    if(id=="A3"){return &AtlasCharacters[2];} // Igor
    if(id=="B1"){return &AtlasCharacters[3];} // Michel
    if(id=="B2"){return &AtlasCharacters[4];} // Jackky
    if(id=="B3"){return &BallStoryWolf;}
#if WITH_EDITOR
    if(id=="A4"){return &AtlasCharacters[3];}
    if(id=="B4"){return &AtlasVariants[1].Appearance;}
    if(id=="A5"){return &AtlasCharacters[4];}
    if(id=="B5"){return &AtlasVariants[2].Appearance;}
#endif
    return nullptr;
}

struct FClassicSlot
{
    FVector Feet;
    FRotator Facing;
    double Height;
};

// The side camera looks along +Y, so world -X is screen right.
// Positions are in arena space. The camera supplies the diagonal on screen.
FClassicSlot ClassicSlot(bool ally,int32 index,int32 count,bool boss,const FAtlasCharacter* model)
{
    const double side=ally?-1.0:1.0;
    const double t=index-0.5*(count-1);
    const double scale=count<=3?1.0:3.15/count;
    double height=164.0*scale;
    double width=0.0;
    if(model){
        if(const auto* mesh=LoadObject<USkeletalMesh>(nullptr,model->Mesh)){
            const auto extent=mesh->GetBounds().BoxExtent;
            width=FMath::Clamp(extent.X/FMath::Max(1.0,extent.Z),0.35,1.3);
            height*=FMath::Clamp(1.25-0.32*width,0.87,1.0);
        }
    }
    if(boss){height=245.0*scale;}
    const double step=185.0*scale;
    // Same front/rear convention as the training panel. A solo fighter stays centered.
    const double rank=ally && count>1?((index%2)*20.0-20.0*(count/2)/count):0.0;
    const FVector feet(side*(245.0+rank),t*step,0.0);
    return {feet,FRotator(0,ally?0.0:180.0,0),height};
}

constexpr double BattleModelYawOffset=90.0;
constexpr double YoungWolfYawOffset=-90.0;

void ShowBattleModel(AStaticMeshActor& actor,const FAtlasCharacter& modelInfo,double height,bool reducedMotion,
                     double yawOffset=BattleModelYawOffset, UMaterialInterface* materialOverride=nullptr)
{
    auto* model=LoadObject<USkeletalMesh>(nullptr,modelInfo.Mesh);
    if(!model){return;}

    auto* visual=NewObject<USkeletalMeshComponent>(&actor,TEXT("BattleCharacterVisual"));
    auto* anchor=actor.GetStaticMeshComponent();
    actor.AddInstanceComponent(visual);
    visual->SetupAttachment(anchor);
    visual->SetSkeletalMeshAsset(model);
    if(materialOverride){
#if WITH_EDITOR
        // The first preview frame can arrive before a newly imported shader is ready.
        if(FApp::CanEverRender()){materialOverride->EnsureIsComplete();}
#endif
        visual->SetMaterial(0,materialOverride);
    }
    visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    const auto bounds=model->GetBounds();
    const double scale=height/FMath::Max(1.0,2.0*bounds.BoxExtent.Z);
    const double floorOffset=-anchor->GetStaticMesh()->GetBounds().BoxExtent.Z;
    visual->SetRelativeLocation(FVector(0,0,floorOffset+(bounds.BoxExtent.Z-bounds.Origin.Z)*scale));
    // Align the mesh's authored forward axis with the battle slot's +X.
    visual->SetRelativeRotation(FRotator(0,yawOffset,0));
    visual->SetRelativeScale3D(FVector(scale));
    visual->RegisterComponent();
    anchor->SetVisibility(false,false);

    auto* idle=*modelInfo.Animation?LoadObject<UAnimSequence>(nullptr,modelInfo.Animation):nullptr;
    if(idle && !reducedMotion){
        visual->PlayAnimation(idle,true);
        visual->SetPlayRate(0.55f);
    }
    UE_LOG(LogTemp,Display,TEXT("ARENA_CHARACTER_VISUAL id=%s animated=%s"),*actor.Tags[0].ToString(),idle && !reducedMotion?TEXT("yes"):TEXT("no"));
}

bool ShowKouryshuu(AStaticMeshActor& actor,double desiredHeight=385.0)
{
    constexpr const TCHAR* parts[]={TEXT("Corpo"),TEXT("Asa_E"),TEXT("Asa_D"),TEXT("Cauda")};
    UStaticMesh* models[UE_ARRAY_COUNT(parts)]{};
    for(int32 i=0;i<UE_ARRAY_COUNT(parts);++i){
        const FString path=FString::Printf(TEXT("/Game/Characters/Kouryshuu/SM_Kouryshuu_%s.SM_Kouryshuu_%s"),parts[i],parts[i]);
        models[i]=LoadObject<UStaticMesh>(nullptr,*path);
        if(!models[i]){return false;}
    }

    auto* anchor=actor.GetStaticMeshComponent();
    const double modelHeight=models[0]->GetBoundingBox().GetSize().Z;
    if(modelHeight<=UE_KINDA_SMALL_NUMBER){return false;}
    const FVector floor(0,0,-anchor->GetStaticMesh()->GetBounds().BoxExtent.Z);
    const FVector scale(desiredHeight/modelHeight);
    for(UStaticMesh* mesh:models){
#if WITH_EDITOR
        if(FApp::CanEverRender()){
            for(const FStaticMaterial& slot:mesh->GetStaticMaterials()){
                if(auto* material=slot.MaterialInterface.Get()){material->EnsureIsComplete();}
            }
        }
#endif
        auto* part=NewObject<UStaticMeshComponent>(&actor);
        actor.AddInstanceComponent(part);
        part->SetupAttachment(anchor);
        part->SetStaticMesh(mesh);
        part->SetRelativeTransform(FTransform(FRotator(0,-45,0),floor,scale));
        part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        part->SetCollisionResponseToAllChannels(ECR_Ignore);
        part->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        part->RegisterComponent();
    }
    anchor->SetVisibility(false,false);
    actor.Tags.Add(KouryshuuVisualTag);
    UE_LOG(LogTemp,Display,TEXT("KOURYSHUU_SCORE_BOSS_READY parts=4"));
    return true;
}

FString Label(const std::string& value){return UTF8_TO_TCHAR(value.c_str());}
rpg::CombatProfile SelectedCombatProfile(){FString name;if(FParse::Value(FCommandLine::Get(),TEXT("CombatProfile="),name) && name==TEXT("Classic")){return rpg::CombatProfile::Classic;}if(!name.IsEmpty() && name!=TEXT("Team")){UE_LOG(LogTemp,Warning,TEXT("Unknown CombatProfile; using Team"));}return rpg::CombatProfile::Team;}
struct CastBattleMember {
    const char* Id;
    const TCHAR* Portrait;
    double Height;
    const TCHAR* Run;
};
constexpr CastBattleMember CastBattleMembers[]={
    {"FILHOTE",TEXT("CHAR_FILHOTE"),185,TEXT("/Game/Characters/Elenco/GibV02/AN_GibV02_Run.AN_GibV02_Run")},
    {"DALMATA",TEXT("CHAR_DALMATIAN"),255,TEXT("/Game/Characters/Elenco/Igor/AN_Igor_Run.AN_Igor_Run")},
    {"MICHEL",TEXT("CHAR_MICHEL"),285,TEXT("/Game/Characters/Elenco/Michel/AN_Michel_Run.AN_Michel_Run")}
};

bool CastBattleRequested()
{
    return SelectedCombatProfile()==rpg::CombatProfile::Team &&
        FParse::Param(FCommandLine::Get(),TEXT("CastBattleQA"));
}

rpg::EncounterSetup CastBattleSetup()
{
    auto setup=rpg::felipe_pilot_setup();
    for(const auto& member:CastBattleMembers){
        const std::string id=member.Id;
        const auto attackId=id+"-QA-A1";
        setup.roster.push_back({id,rpg::Team::A,12000,1600,105});
        rpg::SkillDefinition attack{attackId,id,0,rpg::TargetRule::Enemy,{{rpg::EffectKind::Damage}}};
        attack.basic=true;
        setup.rules.skills.push_back(std::move(attack));
        setup.loadouts.push_back({id,{{1,"Ataque de teste",attackId,{}}}});
    }
    return setup;
}

#if WITH_EDITOR
// Only the isolated, offscreen QA process can drive the HUD.
const FString& AbilityCaptureDir(){
    static const FString folder=[]{
        FString value;
        if(FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) && FParse::Param(FCommandLine::Get(),TEXT("Arena"))){
            FParse::Value(FCommandLine::Get(),TEXT("AbilityCaptureDir="),value);
        }
        return value;
    }();
    return folder;
}
#endif
rpg::EncounterSetup SelectedEncounter(){
#if WITH_EDITOR
    if(!AbilityCaptureDir().IsEmpty()){
        auto setup=rpg::terminal_lab_setup();
        for(auto& unit:setup.roster){
            if(unit.id=="A2"){unit.speed=1000;}
            if(unit.id=="A3"){unit.speed=910;}
            if(unit.id=="B1"){unit.speed=810;}
        }
        // B1 targets the lowest-HP opponent, A3, after A3 has spent its second skill.
        for(auto& skill:setup.rules.skills){
            if(skill.id=="B1-terceira"){
                skill.target=rpg::TargetRule::Enemy;
                rpg::EffectDefinition silence{rpg::EffectKind::Silence,0,2};
                silence.irresistible=true;silence.debuff=true;
                skill.effects={silence};
            }
        }
        return setup;
    }
#endif
    if(CastBattleRequested()){return CastBattleSetup();}if(SelectedCombatProfile()==rpg::CombatProfile::Classic){return rpg::classic_reference_setup();}if(FParse::Param(FCommandLine::Get(),TEXT("FelipePilot"))){return rpg::felipe_pilot_setup(FParse::Param(FCommandLine::Get(),TEXT("FelipeTutorial")));}return rpg::terminal_lab_setup();}
std::optional<rpg::presentation::ArenaLayout> SelectedLayout(){FString name;if(!FParse::Value(FCommandLine::Get(),TEXT("ArenaLayout="),name)){return rpg::presentation::default_arena_layout;}return rpg::presentation::parse_arena_layout(TCHAR_TO_UTF8(*name));}
}
// Gallery previews read immutable encounter fixtures, never the active session.
const rpg::Definition* ProbeAtlasStats(int family,bool classic)
{
    if(family<0 || family>=int(UE_ARRAY_COUNT(AtlasCharacters))){return nullptr;}
    const auto& identity=AtlasCharacters[family];
    if(classic){
        static const auto lab=rpg::classic_reference_setup();
        for(const auto& unit:lab.roster){
            if(ClassicTrainingModel(unit.id)==&identity){return &unit;}
        }
        return nullptr;
    }
    static const auto cast=CastBattleSetup();
    for(const auto& unit:cast.roster){
        if(family==0 && unit.id=="FELIPE"){return &unit;}
        for(const auto& member:CastBattleMembers){
            if(unit.id==member.Id && FCString::Strcmp(identity.Portrait,member.Portrait)==0){return &unit;}
        }
    }
    return nullptr;
}

bool ProbeCheckAtlasStats()
{
    constexpr const char* labIds[]={"A1","A2","A3","B1","B2"};
    constexpr const char* castIds[]={"FELIPE","FILHOTE","DALMATA","MICHEL",nullptr};
    static_assert(UE_ARRAY_COUNT(labIds)==UE_ARRAY_COUNT(AtlasCharacters));
    for(int i=0;i<int(UE_ARRAY_COUNT(labIds));++i){
        const auto* standard=ProbeAtlasStats(i,false);
        const auto* classic=ProbeAtlasStats(i,true);
        if(!classic || classic->id!=labIds[i] || classic->classic_max_sp==0 ||
           (castIds[i] ? (!standard || standard->id!=castIds[i]) : standard!=nullptr) ||
           ProbeAtlasStats(i,false)!=standard){return false;}
    }
    return !ProbeAtlasStats(-1,false) && !ProbeAtlasStats(int(UE_ARRAY_COUNT(labIds)),true);
}

AProbeArenaHUD::AProbeArenaHUD():Session(SelectedEncounter(),SelectedCombatProfile()){ReferenceProfile=SelectedCombatProfile();CastBattleQAActive=CastBattleRequested();SessionIsFelipe=ReferenceProfile!=rpg::CombatProfile::Classic && FParse::Param(FCommandLine::Get(),TEXT("FelipePilot"));PilotTutorial=SessionIsFelipe && FParse::Param(FCommandLine::Get(),TEXT("FelipeTutorial"));static ConstructorHelpers::FObjectFinder<UStaticMesh> marker(TEXT("/Engine/BasicShapes/Cube.Cube"));TargetMarkerMesh=marker.Object;static ConstructorHelpers::FObjectFinder<UMaterialInterface> markerMaterial(TEXT("/Engine/ArtTools/RenderToTexture/Materials/Debug/M_Emissive_Color.M_Emissive_Color"));TargetMarkerMaterial=markerMaterial.Object;}
AProbeArenaMode::AProbeArenaMode(){HUDClass=AProbeArenaHUD::StaticClass();DefaultPawnClass=nullptr;}
void AProbeArenaMode::BeginPlay()
{
    Super::BeginPlay();
    const auto layout=SelectedLayout();
    if(!layout){UE_LOG(LogTemp, Error, TEXT("Unknown ArenaLayout; use Standard or Classic"));return;}
    const bool classic=*layout==rpg::presentation::ArenaLayout::ClassicLateral;
    if(auto* pc=GetWorld()->GetFirstPlayerController()){
        const FVector location=classic?FVector(0,-850,560):FVector(0,-1200,1050);
        const FRotator rotation=classic?FRotator(-33,90,0):FRotator(-40,90,0);
        auto* camera=GetWorld()->SpawnActor<ACameraActor>(location,rotation);
        if(camera){
            if(!classic){camera->Tags.AddUnique(TEXT("ArenaStandardCamera"));}
            // A constrained world view also bounds the HUD Canvas, including the startup movie.
            camera->GetCameraComponent()->SetConstraintAspectRatio(false);
            pc->SetViewTarget(camera);
        }
        pc->bShowMouseCursor=true;
        // GameOnly queues a Slate lock/high-precision capture even if the viewport enum is changed later.
        // GameAndUI releases that lock, and temporary mouse-down capture forwards the first click.
        FInputModeGameAndUI inputMode;
        inputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        inputMode.SetHideCursorDuringCapture(false);
        if(auto* viewport=GetWorld()->GetGameViewport()){inputMode.SetWidgetToFocus(viewport->GetGameViewportWidget());}
        pc->SetInputMode(inputMode);
        if(auto* viewport=GetWorld()->GetGameViewport()){viewport->SetMouseCaptureMode(EMouseCaptureMode::CaptureDuringMouseDown);viewport->SetMouseLockMode(EMouseLockMode::DoNotLock);viewport->SetHideCursorDuringCapture(false);}
    }
    UE_LOG(LogTemp, Display, TEXT("ARENA_LAYOUT %s"),classic?TEXT("Classic"):TEXT("Standard"));
}
AProbeArenaHUD::EClassicViewPattern AProbeArenaHUD::GetClassicViewPattern(bool* forced) const
{
    FString value;
    const bool commandLine=FParse::Value(FCommandLine::Get(),TEXT("ClassicViewPattern="),value);
    if(forced){*forced=commandLine;}
    if(!commandLine && !GConfig->GetString(TEXT("Lobo.Classic"),TEXT("ViewPattern"),value,GGameUserSettingsIni)){
        GConfig->GetString(TEXT("RpgPrototype"),TEXT("ClassicViewPattern"),value,GGameIni);
    }
    if(value.Equals(TEXT("PortraitStacked"),ESearchCase::IgnoreCase)){return EClassicViewPattern::PortraitStacked;}
    if(value.Equals(TEXT("HorizontalSide"),ESearchCase::IgnoreCase)){return EClassicViewPattern::HorizontalSide;}
    return EClassicViewPattern::Auto;
}

bool AProbeArenaHUD::ResolveClassicStackedView() const
{
    const auto preference=GetClassicViewPattern();
    if(preference!=EClassicViewPattern::Auto){return preference==EClassicViewPattern::PortraitStacked;}
#if PLATFORM_ANDROID || PLATFORM_IOS
    return true;
#else
    FVector2D size;
    if(const auto* viewport=GetWorld()->GetGameViewport()){
        viewport->GetViewportSize(size);
        return size.X>0 && size.Y>size.X;
    }
    return false;
#endif
}

FString AProbeArenaHUD::BattleFighterName(const std::string& id) const
{
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    if(ClassicLab){
        if(const auto* model=ClassicTrainingModel(id)){return model->ShortName;}
    }
#endif
    if(BallStoryBattleActive && id=="CHAR_FELIPE_JOVEM"){return TEXT("Jovem Lobo");}
    if(id=="ELEMENTAL_VENTO"){return TEXT("Elemental do Vento");}
    return IsKouryshuuScore() && id=="ECO-1"?FString(TEXT("Kouryshuu")):FString(UTF8_TO_TCHAR(id.c_str()));
}

const TCHAR* AProbeArenaHUD::ClassicAngleName() const
{
    switch(ClassicAngle.Get(EClassicAngle::Lateral)){
        case EClassicAngle::Noroeste:return TEXT("Noroeste");
        case EClassicAngle::Frente:return TEXT("Frente");
        case EClassicAngle::Nordeste:return TEXT("Nordeste");
        default:return TEXT("Lateral");
    }
}

void AProbeArenaHUD::CycleClassicAngle()
{
    const auto index=static_cast<int32>(ClassicAngle.Get(EClassicAngle::Lateral));
    ClassicAngle=static_cast<EClassicAngle>((index+1)%static_cast<int32>(EClassicAngle::Count));
}

#if WITH_EDITOR
void AProbeArenaHUD::MeasureClassicProjection(const TCHAR* shot)
{
    // Project a plumb line independent of pose, and a conservative torso proxy.
    TArray<FBox2D> silhouettes;
    double maxTilt=0, overlap=0;
    int32 clipped=0;
    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
        if(!it->ActorHasTag(TEXT("RpgPrototypeActor"))){continue;}
        const auto* height=ClassicTestHeights.Find(it->Tags[0]);
        if(!height){continue;}
        FVector feet=AnchorLocation(**it,FeetSocket);
        if(const auto* rest=ClassicRestOffsets.Find(it->Tags[0])){
            if(const auto* bodyMesh=it->FindComponentByClass<USkeletalMeshComponent>()){
                feet+=it->GetActorTransform().TransformVector(bodyMesh->GetRelativeLocation()-*rest);
            }
        }
        FVector2D a,b;
        if(!PlayerOwner->ProjectWorldLocationToScreen(feet,a) ||
           !PlayerOwner->ProjectWorldLocationToScreen(feet+FVector(0,0,*height),b)){++clipped;continue;}
        const double h=a.Y-b.Y;
        maxTilt=FMath::Max(maxTilt,FMath::RadiansToDegrees(FMath::Atan2(FMath::Abs(a.X-b.X),h)));
        const double x=(a.X+b.X)*0.5, radius=h*(it->ActorHasTag(KouryshuuVisualTag)?0.42:0.18);
        const FBox2D body(FVector2D(x-radius,b.Y),FVector2D(x+radius,a.Y));
        const auto safe=ArenaSurfaceFor(*Canvas,HubInsets);
        const auto panels=rpg::presentation::classic_panels(safe.width,safe.height,ClassicPartySize,bUseVerticalStackedClassicView,false);
        const double limit=!bUseVerticalStackedClassicView && body.Min.X<safe.x+(panels.commands.x+panels.commands.width)*safe.scale?
            panels.commands.y:panels.team.y;
        if(BattleBackdrop && BattleBackdrop->IsVisible()){
            const FVector normal=PlayerOwner->PlayerCameraManager->GetCameraRotation().Vector();
            const double clearance=FVector::DotProduct(BattleBackdrop->GetComponentLocation()-feet,normal);
            if(clearance<*height){++clipped;}
        }
        if(h<=0 || body.Min.X<safe.x || body.Max.X>safe.x+safe.width*safe.scale || b.Y<safe.y+60*safe.scale || a.Y>safe.y+limit*safe.scale){++clipped;}
        for(const auto& other:silhouettes){
            const double w=FMath::Max(0.0,FMath::Min(body.Max.X,other.Max.X)-FMath::Max(body.Min.X,other.Min.X));
            const double y=FMath::Max(0.0,FMath::Min(body.Max.Y,other.Max.Y)-FMath::Max(body.Min.Y,other.Min.Y));
            overlap=FMath::Max(overlap,w*y/FMath::Max(1.0,FMath::Min(body.GetArea(),other.GetArea())));
        }
        silhouettes.Add(body);
    }
    UE_LOG(LogTemp,Display,TEXT("LAB_PROJECTION shot=%s count=%d tilt=%.2f overlap=%.3f clipped=%d"),shot,silhouettes.Num(),maxTilt,overlap,clipped);
}
#endif

void AProbeArenaHUD::UpdateClassicCamera(bool enabled,double now)
{
    auto* camera=Cast<ACameraActor>(PlayerOwner->GetViewTarget());
    if(!enabled){
        if(auto* previous=ClassicArenaCamera.Get()){
            previous->SetActorTransform(ClassicCameraOriginal);
            previous->GetCameraComponent()->SetConstraintAspectRatio(ClassicCameraOriginalAspect);
            previous->GetCameraComponent()->SetFieldOfView(ClassicOriginalFov);
        }
        ClassicArenaCamera.Reset();
        return;
    }
    if(!camera){return;}

    const bool stacked=bUseVerticalStackedClassicView;
    const auto angle=ClassicAngle.Get(EClassicAngle::Lateral);
    // Longer lens, lower elevation. Aim below the actors to reserve space for commands.
    constexpr float lens=23.f;
    double orbit=-30.0, elevation=stacked?28.0:22.0;
    switch(angle){
        case EClassicAngle::Noroeste: orbit=-39.0; elevation=stacked?29.0:24.0; break;
        case EClassicAngle::Frente: orbit=-90.0; elevation=stacked?30.0:25.0; break;
        case EClassicAngle::Nordeste: orbit=-127.0; elevation=stacked?28.0:23.0; break;
        default: break;
    }
    const bool across=angle==EClassicAngle::Frente || angle==EClassicAngle::Nordeste;
    const bool full=ClassicPartySize>=4;
    const double aspect=Canvas && Canvas->SizeY>0?double(Canvas->SizeX)/Canvas->SizeY:16.0/9.0;
    const double narrow=stacked?FMath::Max(1.0,0.5625/aspect):FMath::Max(1.0,aspect*9.0/16.0);
    const double framing=ClassicHasBoss?1.14:ClassicPartySize==1?0.88:full?1.06:1.0;
    const auto safe=ArenaSurfaceFor(*Canvas,HubInsets);
    const auto panels=rpg::presentation::classic_panels(safe.width,safe.height,ClassicPartySize,stacked,true);
    const double floorY=stacked?panels.team.y:FMath::Min(panels.team.y,panels.commands.y+51.0);
    const double top=(safe.y+64.0*safe.scale)/Canvas->SizeY;
    const double lower=(safe.y+floorY*safe.scale)/Canvas->SizeY;
    const double reference=stacked?(full?0.234:0.256):(full?0.318:0.335);
    const double fit=FMath::Max(1.0,(stacked?0.31:0.49)/FMath::Max(0.15,lower-top));
    const double distance=(stacked?6600.0:3750.0)*framing*narrow*(across?1.08:1.0)*fit;
    const double center=FMath::Min(reference+safe.y/Canvas->SizeY,(top+lower)*0.5);
    const double tilt=FMath::RadiansToDegrees(FMath::Atan((1.0-2.0*center)*FMath::Tan(FMath::DegreesToRadians(lens*0.5))/FMath::Max(aspect,16.0/9.0)));
    const FVector pivot(0,0,ClassicHasBoss?105.0:full?62.0:82.0);
    const FRotator viewAxis(-elevation,90.0+orbit,0);
    const FTransform target(FRotator(-elevation-tilt,viewAxis.Yaw,0),pivot-distance*viewAxis.Vector());
    if(ClassicArenaCamera.Get()!=camera){
        ClassicArenaCamera=camera;
        ClassicCameraOriginal=camera->GetActorTransform();
        ClassicOriginalFov=camera->GetCameraComponent()->FieldOfView;
        camera->GetCameraComponent()->SetFieldOfView(lens);
        ClassicCameraOriginalAspect=camera->GetCameraComponent()->bConstrainAspectRatio;
        camera->GetCameraComponent()->SetConstraintAspectRatio(false);
        ClassicCameraTarget=target;
        ClassicCameraAnimationStart=-1;
        camera->SetActorTransform(target);
        return;
    }
    if(!ClassicCameraTarget.Equals(target)){
        ClassicCameraStart=camera->GetActorTransform();
        ClassicCameraTarget=target;
        ClassicCameraAnimationStart=now;
        UE_LOG(LogTemp,Display,TEXT("CLASSIC_CAMERA_SWITCH %s"),ClassicAngleName());
    }
    if(ClassicCameraAnimationStart<0){return;}
    const double sweep=FMath::FindDeltaAngleDegrees(ClassicCameraStart.Rotator().Yaw,ClassicCameraTarget.Rotator().Yaw);
    const double duration=FMath::Clamp(FMath::Abs(sweep)/100.0,0.65,1.4);
    const float linear=HubReducedMotion?1.f:FMath::Clamp(static_cast<float>((now-ClassicCameraAnimationStart)/duration),0.f,1.f);
    const float eased=linear*linear*(3.f-2.f*linear);
    // Interpolate in the orbit frame so long switches never cut through the formation.
    const FRotator from=ClassicCameraStart.Rotator(), to=ClassicCameraTarget.Rotator();
    const FRotator rotation(FMath::Lerp(from.Pitch,to.Pitch,double(eased)),from.Yaw+sweep*eased,0);
    const FVector startLocal=ClassicCameraStart.GetLocation().RotateAngleAxis(-from.Yaw,FVector::UpVector);
    const FVector endLocal=ClassicCameraTarget.GetLocation().RotateAngleAxis(-to.Yaw,FVector::UpVector);
    camera->SetActorLocationAndRotation(FMath::Lerp(startLocal,endLocal,double(eased)).RotateAngleAxis(rotation.Yaw,FVector::UpVector),rotation);
    if(linear>=1.f){
        ClassicCameraAnimationStart=-1;
        UE_LOG(LogTemp,Display,TEXT("CLASSIC_CAMERA_SETTLED"));
    }
}

void AProbeArenaHUD::BeginPlay()
{
    Super::BeginPlay();
    if(ReferenceProfile==rpg::CombatProfile::Team){Message=TEXT("Segure uma habilidade para ver detalhes.");}
#if PLATFORM_ANDROID
    const auto& console=IConsoleManager::Get();
    const auto* effects=console.FindConsoleVariable(TEXT("sg.EffectsQuality"));
    const auto* shadows=console.FindConsoleVariable(TEXT("sg.ShadowQuality"));
    const auto* scale=console.FindConsoleVariable(TEXT("r.MobileContentScaleFactor"));
    UE_LOG(LogTemp,Display,TEXT("LOBO_GPU_PROFILE profile=%s model=%s gpu=%s effects=%d shadows=%d scale=%.2f"),
        *UDeviceProfileManager::Get().GetActiveDeviceProfileName(),*FAndroidMisc::GetDeviceModel(),*FAndroidMisc::GetGPUFamily(),
        effects?effects->GetInt():-1,shadows?shadows->GetInt():-1,scale?scale->GetFloat():-1.f);
#endif
    UpdateMobileOrientation();
    HubEnabled=true;bool startInHub=true;
    GConfig->GetBool(TEXT("RpgPrototype"),TEXT("StartInHub"),startInHub,GGameIni);
    if(FParse::Param(FCommandLine::Get(),TEXT("Hub"))){startInHub=true;}
    if(GetWorld()->GetMapName().EndsWith(TEXT("BattleArena")) || FParse::Param(FCommandLine::Get(),TEXT("Arena"))){startInHub=false;}
    Flow=rpg::presentation::ScreenFlow(startInHub?rpg::presentation::UiScreen::Hub:rpg::presentation::UiScreen::Arena);
    Hub3DEnabled=!FParse::Param(FCommandLine::Get(),TEXT("Hub2D")) &&
        (startInHub || GetWorld()->GetMapName().EndsWith(TEXT("EditableHub")) || FParse::Param(FCommandLine::Get(),TEXT("Hub3D")));
    LoadHubCatalog();LoadUiResources();LoadTutorialProgress();
    FString inspection;
    const bool namedInspection=FParse::Value(FCommandLine::Get(),TEXT("Inspection="),inspection);
    if(namedInspection || FParse::Param(FCommandLine::Get(),TEXT("Inspection"))){
        InspectionFrames=rpg::presentation::arena_inspection_frames();
        InspectionMode=true;Flow=rpg::presentation::ScreenFlow(rpg::presentation::UiScreen::Arena);
        if(!HubEnabled){LoadHubCatalog();}
        if(!inspection.IsEmpty()){
            const auto found=std::ranges::find(InspectionFrames,TCHAR_TO_UTF8(*inspection),&rpg::presentation::InspectionFrame::id);
            if(found!=InspectionFrames.end()){InspectionIndex=static_cast<int32>(found-InspectionFrames.begin());}
            else{UE_LOG(LogTemp,Warning,TEXT("Unknown inspection case; using first read-only case"));}
        }
    }
    LoadPresentationPreferences();
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("ArenaContrastQA"))){Preferences.high_contrast=true;}
    if(FParse::Param(FCommandLine::Get(),TEXT("MeasureFormations"))){
        const auto inset=[](const TCHAR* key){
            int32 value=0;
            FParse::Value(FCommandLine::Get(),key,value);
            return static_cast<double>(FMath::Clamp(value,0,128));
        };
        HubInsets={inset(TEXT("SafeLeft=")),inset(TEXT("SafeTop=")),inset(TEXT("SafeRight=")),inset(TEXT("SafeBottom="))};
    }
#endif
    LoadCombatAudioPreferences();
#if WITH_EDITOR
    if(!InspectionMode && FParse::Param(FCommandLine::Get(),TEXT("AtlasGalleryQA")) && Flow.open_location()){
        AtlasQaOpen=true;LibraryAtlasOpen=true;AtlasGalleryOpen=true;
        FParse::Value(FCommandLine::Get(),TEXT("AtlasGalleryCharacter="),AtlasGalleryCharacter);
        FParse::Value(FCommandLine::Get(),TEXT("AtlasGalleryVariant="),AtlasGalleryVariant);
    }
    if(!InspectionMode){
        AProbeBattleDraft* selected=nullptr;
        if(GetWorld()->WorldType==EWorldType::PIE){
            TActorIterator<AProbeBattleDraft> drafts(GetWorld());
            if(drafts){
                selected=*drafts;
                ++drafts;
                if(drafts){
                    selected=nullptr;
                    UE_LOG(LogTemp,Warning,TEXT("Use apenas um Rascunho de Batalha por mapa."));
                }
            }
        }else if(FParse::Param(FCommandLine::Get(),TEXT("BattleDraftQA"))){
            selected=GetWorld()->SpawnActor<AProbeBattleDraft>();
        }
        if(selected){
            if(auto preview=selected->BuildPreview()){
                Waves=std::move(preview);
                WavesActive=true;
                DraftTitle=selected->GetActorLabel();
                Flow=rpg::presentation::ScreenFlow(rpg::presentation::UiScreen::Arena);
                UE_LOG(LogTemp,Display,TEXT("BATTLE_DRAFT_READY waves=%d"),selected->Waves.Num());
            }
        }
    }
#if WITH_EDITOR
    if(!startInHub && FParse::Param(FCommandLine::Get(),TEXT("FrontsQA"))){
        HubPanelRoute=rpg::presentation::HubRoute::Terminal;
        TerminalNav.embark(rpg::presentation::TerminalRoute::Monorail);
        TerminalNav.advance_lab_page();
        TerminalNav.advance_lab_page();
        SharedGlobalSpecial=FParse::Param(FCommandLine::Get(),TEXT("GlobalPulseQA"));
        SharedLabs[SharedGlobalSpecial?1:0]=std::make_unique<rpg::presentation::SharedVisualSession>(
            rpg::presentation::shared_lab_definition(SharedGlobalSpecial));
        SharedActive=true;
    }
    if(!startInHub && FParse::Param(FCommandLine::Get(),TEXT("SequenceQA"))){
        HubPanelRoute=rpg::presentation::HubRoute::Terminal;
        TerminalNav.embark(rpg::presentation::TerminalRoute::Monorail);
        TerminalNav.advance_lab_page();
        SequencePhased=!FParse::Param(FCommandLine::Get(),TEXT("FixedKitQA"));
        SequenceLabs[SequencePhased?1:0]=std::make_unique<rpg::presentation::SequentialVisualSession>(
            rpg::presentation::sequential_lab_definition(SequencePhased));
        SequenceActive=true;
    }
#endif
    if(!WavesActive && !InspectionMode && !startInHub && FParse::Param(FCommandLine::Get(),TEXT("KouryshuuQA"))){
        SelectedPveLab=rpg::presentation::PveLabKind::Score;
#if WITH_EDITOR
        if(FParse::Param(FCommandLine::Get(),TEXT("PveResultQA"))){
            HubPanelRoute=rpg::presentation::HubRoute::Terminal;
            TerminalNav.embark(rpg::presentation::TerminalRoute::Monorail);
            TerminalNav.advance_lab_page();
            if(FParse::Param(FCommandLine::Get(),TEXT("SurvivalQA"))){
                SelectedPveLab=rpg::presentation::PveLabKind::Survival;
            }
        }
#endif
        auto& session=PveLabs[static_cast<std::size_t>(SelectedPveLab)];
        session=std::make_unique<rpg::presentation::PveVisualSession>(rpg::presentation::pve_lab_definition(SelectedPveLab));
        PveActive=true;
        CombatAudioOptions=FParse::Param(FCommandLine::Get(),TEXT("CombatAudioQA"));
    }
    if(!InspectionMode && !startInHub && !PveActive && !WavesActive && FParse::Param(FCommandLine::Get(),TEXT("BattleArtTutorial"))){
        Tutorial=std::make_unique<rpg::presentation::TutorialSession>();
        TutorialActive=true;
        Tutorial->acknowledge();
    }
#endif
    RefreshArenaActors();
#if WITH_EDITOR
    if(startInHub && FParse::Param(FCommandLine::Get(),TEXT("BossGalleryQA"))){
        HubPanelRoute=rpg::presentation::HubRoute::Terminal;
        if(Flow.open_location()){
            OpenBossGallery();
            FString screenshot;
            if(FParse::Value(FCommandLine::Get(),TEXT("BossGalleryScreenshot="),screenshot) && BossGalleryWidget){
                FTimerHandle screenshotTimer;
                GetWorld()->GetTimerManager().SetTimer(screenshotTimer,FTimerDelegate::CreateWeakLambda(this,[this,screenshot]{
                    if(BossGalleryWidget){FScreenshotRequest::RequestScreenshot(screenshot,true,false);}
                }),1.f,false);
            }
            if(FParse::Param(FCommandLine::Get(),TEXT("BossGalleryChallengeQA")) && BossGalleryWidget){
                FTimerHandle challengeTimer;
                GetWorld()->GetTimerManager().SetTimer(challengeTimer,FTimerDelegate::CreateWeakLambda(this,[this]{
                    if(!BossGalleryWidget){return;}
                    if(auto* challenge=Cast<UButton>(BossGalleryWidget->GetWidgetFromName(TEXT("BossChallenge")))){
                        challenge->OnClicked.Broadcast();
                    }
                }),2.f,false);
            }
        }
    }
#endif
}
void AProbeArenaHUD::OpenBossGallery(){
    if(BossGalleryWidget){return;}
#if !UE_BUILD_SHIPPING
    EnsureAuthoringSave();
#endif
    auto* widgetClass=LoadClass<UBossGalleryWidget>(nullptr,TEXT("/Game/UI/WBP_BossGallery.WBP_BossGallery_C"));
    if(!widgetClass){UE_LOG(LogTemp,Warning,TEXT("BOSS_GALLERY_WIDGET_MISSING"));return;}
    BossGalleryWidget=CreateWidget<UUserWidget>(PlayerOwner,widgetClass);
    if(!BossGalleryWidget){return;}
    if(auto* back=Cast<UButton>(BossGalleryWidget->GetWidgetFromName(TEXT("BossBack")))){
        back->OnClicked.AddDynamic(this,&AProbeArenaHUD::CloseBossGallery);
    }
    if(auto* dragon=Cast<UButton>(BossGalleryWidget->GetWidgetFromName(TEXT("BossKouryshuu")))){
        dragon->OnClicked.AddDynamic(this,&AProbeArenaHUD::SelectGalleryKouryshuu);
    }
    if(auto* challenge=Cast<UButton>(BossGalleryWidget->GetWidgetFromName(TEXT("BossChallenge")))){
        challenge->OnClicked.AddDynamic(this,&AProbeArenaHUD::ChallengeGalleryKouryshuu);
    }
    HideTerminalWorldDock();
    HideHubNavigation();
    Pointer.cancel_until_release();
#if !UE_BUILD_SHIPPING
    auto* root=BossGalleryWidget->GetRootWidget();
    while(root && !Cast<UCanvasPanel>(root)){
        auto* wrapper=Cast<UPanelWidget>(root);
        root=wrapper && wrapper->GetChildrenCount()==1?wrapper->GetChildAt(0):nullptr;
    }
    if(auto* canvas=Cast<UCanvasPanel>(root);canvas && BossGalleryWidget->WidgetTree){
        auto* editor=BossGalleryWidget->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("BossEditLocal"));
        auto* label=BossGalleryWidget->WidgetTree->ConstructWidget<UTextBlock>();
        label->SetText(FText::FromString(TEXT("Editar vitrine")));
        editor->AddChild(label);
        editor->OnClicked.AddDynamic(this,&AProbeArenaHUD::OpenDragonAuthoring);
        auto* slot=canvas->AddChildToCanvas(editor);
        slot->SetAnchors(FAnchors(1.f,0.f));
        slot->SetAlignment(FVector2D(1,0));
        slot->SetPosition(FVector2D(-12,66));
        slot->SetSize(FVector2D(142,48));
        slot->SetZOrder(50);
    }
#endif
    BossGalleryWidget->AddToViewport(20);
    SelectGalleryKouryshuu();
}

void AProbeArenaHUD::SelectGalleryKouryshuu(){
    if(!BossGalleryWidget){return;}
    if(BossGalleryCamera){
        BossGalleryCamera->GetCaptureComponent2D()->CaptureScene();
        return;
    }
    auto* widget=CastChecked<UBossGalleryWidget>(BossGalleryWidget);
    const auto settings=EffectiveBossVisual(*widget);
    const FVector origin(58000,0,1500);
    BossGalleryDragon=GetWorld()->SpawnActor<AStaticMeshActor>(origin,FRotator(0,FMath::Clamp(settings.Yaw,-180.f,180.f),0));
    auto* base=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(!BossGalleryDragon || !base){return;}
    auto* anchor=BossGalleryDragon->GetStaticMeshComponent();
    anchor->SetMobility(EComponentMobility::Movable);
    anchor->SetStaticMesh(base);
    if(!ShowKouryshuu(*BossGalleryDragon)){return;}
    BossGalleryDragon->SetActorEnableCollision(false);
    FBox bounds(ForceInit);
    TArray<UStaticMeshComponent*> components;
    BossGalleryDragon->GetComponents(components);
    for(auto* part:components){
        if(part!=anchor){bounds+=part->Bounds.GetBox();}
    }
    if (settings.Hologram) {
        auto* projection = widget->HologramMaterial.LoadSynchronous();
        if (!projection) {
            projection = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/UI/MI_KouryshuuHologram.MI_KouryshuuHologram"));
        }
        if (projection) {
#if WITH_EDITOR
            if (FApp::CanEverRender()) { projection->EnsureIsComplete(); }
#endif
            auto* hologram = UMaterialInstanceDynamic::Create(projection, BossGalleryDragon);
            const auto scaleEffect=[&](const TCHAR* name,float multiplier){
                const FName parameter(name);
                float baseValue=0.f;
                if(projection->GetScalarParameterValue(FMaterialParameterInfo(parameter),baseValue)){
                    hologram->SetScalarParameterValue(parameter,baseValue*multiplier);
                }
            };
            scaleEffect(TEXT("Brilho das linhas"),FMath::Clamp(settings.Glow,0.f,3.f));
            scaleEffect(TEXT("Brilho das bordas"),FMath::Clamp(settings.Glow,0.f,3.f));
            scaleEffect(TEXT("Velocidade da faixa"),FMath::Clamp(settings.Scan,0.f,3.f));
            scaleEffect(TEXT("Opacidade"),FMath::Clamp(settings.Opacity,0.1f,2.f));
            if (HubReducedMotion) { hologram->SetScalarParameterValue(TEXT("Movimento"), 0.f); }
            for (auto* part : components) {
                if (part == anchor) { continue; }
                for (int32 slot = 0; slot < part->GetNumMaterials(); ++slot) {
                    part->SetMaterial(slot, hologram);
                }
            }
            UE_LOG(LogTemp, Display, TEXT("BOSS_GALLERY_HOLOGRAM_READY"));
        }
    }
    if(!bounds.IsValid){return;}
    const FVector center=bounds.GetCenter();
    const double size=bounds.GetExtent().GetMax();
    const FVector focus=center+FVector(0,0,FMath::Clamp(settings.Height,-1.f,1.f)*bounds.GetExtent().Z);
    const FVector lookFrom=focus+FVector(2.45,-1.25,0.31)*size*FMath::Clamp(settings.Distance,0.35f,3.f);
    BossGalleryCamera=GetWorld()->SpawnActor<ASceneCapture2D>(lookFrom,(focus-lookFrom).Rotation());
    if(!BossGalleryCamera){return;}
    BossGalleryRender=NewObject<UTextureRenderTarget2D>(this);
    BossGalleryRender->ClearColor=FLinearColor(0.012f,0.018f,0.036f);
    int32 captureSize=640;
#if PLATFORM_ANDROID
    const auto* effects=IConsoleManager::Get().FindConsoleVariable(TEXT("sg.EffectsQuality"));
    captureSize=effects && effects->GetInt()>=2?512:384;
#endif
    BossGalleryRender->InitCustomFormat(captureSize,captureSize,PF_B8G8R8A8,false);
    auto* capture=BossGalleryCamera->GetCaptureComponent2D();
    capture->TextureTarget=BossGalleryRender;
    capture->CaptureSource=SCS_FinalColorLDR;
    capture->FOVAngle=FMath::Clamp(settings.Fov,15.f,85.f);
    capture->bCaptureEveryFrame=false;
    capture->bCaptureOnMovement=false;
    capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    capture->ShowOnlyActorComponents(BossGalleryDragon);
    capture->ShowFlags.SetFog(false);
    capture->ShowFlags.SetAtmosphere(false);
    capture->ShowFlags.SetEyeAdaptation(false);
    for(const auto& offset : {FVector(-1.2,-2.1,1.7),FVector(1.5,-1.7,0.8),FVector(0.5,1.8,1.6)}){
        auto* light=NewObject<UPointLightComponent>(BossGalleryCamera);
        BossGalleryCamera->AddInstanceComponent(light);
        light->SetMobility(EComponentMobility::Movable);
        light->SetIntensity(15000);
        light->SetAttenuationRadius(size*6);
        light->SetupAttachment(capture);
        light->SetWorldLocation(center+offset*size);
        light->RegisterComponent();
    }
    if(auto* image=Cast<UImage>(BossGalleryWidget->GetWidgetFromName(TEXT("BossPreview")))){
        image->SetBrushResourceObject(BossGalleryRender);
    }
    BossGalleryCaptureTime=GetWorld()->GetTimeSeconds();
    FTimerHandle previewTimer;
    GetWorld()->GetTimerManager().SetTimer(previewTimer,FTimerDelegate::CreateWeakLambda(this,[this,camera=BossGalleryCamera.Get()]{
        if(IsValid(camera) && BossGalleryCamera==camera){camera->GetCaptureComponent2D()->CaptureScene();}
    }),0.15f,false);
    UE_LOG(LogTemp,Display,TEXT("BOSS_GALLERY_READY Kouryshuu"));
}

void AProbeArenaHUD::CloseBossGallery(){
    if(BossGalleryWidget){BossGalleryWidget->RemoveFromParent();BossGalleryWidget=nullptr;}
    ResetBossGalleryPreview();
    Pointer.cancel_until_release();
}

void AProbeArenaHUD::ResetBossGalleryPreview(){
    if(IsValid(BossGalleryCamera)){BossGalleryCamera->Destroy();}
    if(IsValid(BossGalleryDragon)){BossGalleryDragon->Destroy();}
    BossGalleryCamera=nullptr;
    BossGalleryDragon=nullptr;
    BossGalleryRender=nullptr;
}

void AProbeArenaHUD::ChallengeGalleryKouryshuu(){
    if(!BossGalleryWidget){return;}
    CloseBossGallery();
    EnterPveLab(rpg::presentation::PveLabKind::Score);
    BossGalleryBattle=IsKouryshuuScore();
    UE_LOG(LogTemp,Display,TEXT("BOSS_GALLERY_CHALLENGE entered=%d"),BossGalleryBattle?1:0);
}

void AProbeArenaHUD::UpdateScoreDragon(double now,bool upcoming,bool hit)
{
    auto* body=ScoreDragon.Get();
    if(!body || !DragonIdle || !DragonClaw){return;}
    constexpr double contact=12.0/30.0;
    const bool prepare=upcoming && NextAutomatic-now<=contact && !HubReducedMotion;
    if(hit && !HubReducedMotion){DragonImpact=now;}
    const bool recovering=DragonImpact>=0 && now-DragonImpact<DragonClaw->GetPlayLength()-contact;
#if WITH_EDITOR
    // Instância de prévia isolada. Fotografa a pose avaliada no tick anterior.
    static FString folder;
    static const bool capture=FParse::Value(FCommandLine::Get(),TEXT("DragonCapture="),folder);
    if(capture){
        static int32 stage=0;
        static double start=now;
        const TCHAR* shot=nullptr;
        if(stage==0 && now-start>=.05){shot=TEXT("base");}
        else if(stage==1 && prepare && NextAutomatic-now<=.17){shot=TEXT("preparo");}
        else if(stage==2 && recovering && !hit){shot=TEXT("impacto");}
        else if(stage==3 && !recovering && !DragonPreparing){shot=TEXT("retorno");}
        if(shot){
            const auto claw=body->GetBoneLocation(TEXT("garra_E"));
            UE_LOG(LogTemp,Display,TEXT("DRAGON_PHASE %s claw=%s"),shot,*claw.ToString());
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(folder,FString(shot)+TEXT(".png")),false,false);
            ++stage;
        }
        if(stage==4 && !FScreenshotRequest::IsScreenshotRequested()){FPlatformMisc::RequestExit(false);}
    }
#endif
    if((prepare || recovering) && !HubReducedMotion){
        if(!DragonPreparing){
            body->PlayAnimation(DragonClaw,false);
            body->SetPlayRate(0.f);
            DragonPreparing=true;
        }
        const double pos=recovering?contact+now-DragonImpact:FMath::Clamp(contact+now-NextAutomatic,0.,contact);
        body->SetPosition(static_cast<float>(pos),false);
    }else if(DragonPreparing){
        body->PlayAnimation(DragonIdle,true);
        body->SetPlayRate(HubReducedMotion?0.f:1.f);
        DragonPreparing=false;
        DragonImpact=-1;
    }
}

void AProbeArenaHUD::RefreshArenaActors()
{
    ScoreDragon.Reset();
    DragonImpact=-1;
    DragonPreparing=false;
    EndLoboAttack();DestroyTargetMarker();const auto layout=SelectedLayout();if(!layout){return;}
    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){if(it->Tags.Contains(FName(TEXT("RpgPrototypeActor")))){it->Tags.Empty();it->SetActorHiddenInGame(true);it->SetActorEnableCollision(false);it->Destroy();}}
    std::vector<rpg::Definition> roster;
    const auto snapshot=InspectionMode?InspectionFrames[InspectionIndex].battle:ActiveState().combat.battle;
    for(const auto& fighter:snapshot.fighters){roster.push_back(fighter.definition);}
    auto* mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    const bool classicView=ReferenceProfile==rpg::CombatProfile::Classic && !SessionIsFelipe && !PveActive && !WavesActive && !SequenceActive && !SharedActive && !TutorialActive && !InspectionMode;
    const auto placements=SharedActive?rpg::presentation::shared_arena_placements(ActiveShared()->observation()):rpg::presentation::arena_placements(roster,classicView?rpg::presentation::ArenaLayout::ClassicLateral:*layout);
    TMap<FName,FTransform> slots;
    if(!classicView && *layout==rpg::presentation::ArenaLayout::StandardDepth && !SharedActive){
        for(TActorIterator<ATargetPoint> it(GetWorld());it;++it){
            if(it->Tags.Num()==2 && it->Tags[0]==BattleSlotTag){slots.Add(it->Tags[1],it->GetActorTransform());}
        }
    }
    ClassicRestOffsets.Reset();
    const int32 numAllies=static_cast<int32>(std::ranges::count(roster,rpg::Team::A,&rpg::Definition::team));
    const int32 numEnemies=static_cast<int32>(roster.size())-numAllies;
    ClassicPartySize=FMath::Max(numAllies,numEnemies);
    ClassicHasBoss=std::ranges::any_of(roster,[](const auto& unit){return unit.is_boss;});
#if WITH_EDITOR
    ClassicTestHeights.Reset();
#endif
    // The viewport can still be uninitialized on direct arena startup.
    // Use a safe spacing for the three single-member fronts in either orientation.
    const bool compactFronts=SharedActive && numAllies==3;
    int32 allySlot=0,enemySlot=0;
    for(const auto& placement:placements){
        const bool ally=placement.side==rpg::Team::A;
        const FName slot=BattleSlotName(ally,ally?++allySlot:++enemySlot);
        const auto fighter=std::ranges::find_if(snapshot.fighters,[&](const rpg::Fighter& unit){
            return unit.definition.id==placement.fighter_id;
        });
        const FTransform* anchor=slots.Find(fighter!=snapshot.fighters.end() && fighter->definition.is_boss?
            FName(TEXT("Boss_01")):slot);
        FVector position(compactFronts && ally?placement.x*.69f:placement.x,placement.y,placement.z);
        FRotator facing(0,placement.facing_yaw,0);
        const bool large=classicView && fighter!=snapshot.fighters.end() && fighter->definition.is_boss;
        const auto* training=classicView && ClassicLab && !large?ClassicTrainingModel(placement.fighter_id):nullptr;
        double classicHeight=0;
        if(classicView && mesh){
            const auto point=ClassicSlot(ally,(ally?allySlot:enemySlot)-1,ally?numAllies:numEnemies,
                                         large,training);
            position=point.Feet+FVector(0,0,mesh->GetBounds().BoxExtent.Z);
            facing=point.Facing;
            classicHeight=point.Height;
#if WITH_EDITOR
            ClassicTestHeights.Add(FName(*Label(placement.fighter_id)),point.Height);
#endif
        }else if(anchor && mesh){
            position=anchor->GetLocation()+FVector(0,0,mesh->GetBounds().BoxExtent.Z);
            facing=anchor->Rotator();
        }
        FActorSpawnParameters spawn;spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* sphere=GetWorld()->SpawnActor<AStaticMeshActor>(position,facing,spawn);
        if(sphere && mesh){sphere->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);sphere->GetStaticMeshComponent()->SetStaticMesh(mesh);sphere->GetStaticMeshComponent()->UpdateBounds();sphere->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);sphere->GetStaticMeshComponent()->SetCollisionResponseToAllChannels(ECR_Ignore);sphere->GetStaticMeshComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);sphere->Tags.Add(FName(*Label(placement.fighter_id)));sphere->Tags.Add(FName(TEXT("RpgPrototypeActor")));
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
            if(classicView && ClassicLab){
                if(large){ShowKouryshuu(*sphere,classicHeight);}
                else if(training){
                    const double yaw=training==&BallStoryWolf?YoungWolfYawOffset:BattleModelYawOffset+training->GalleryYaw;
                    // Gib was not visible with the imported idle in the training preview.
                    // Use the Atlas reference pose for this training alias only.
                    const bool march=training==&AtlasCharacters[4] && JackkyMotion::Load(JackkyClips,JackkyLoadAttempted);
                    auto appearance=march?JackkyMotion::March:*training;
                    if(training==&AtlasCharacters[1]){appearance.Animation=TEXT("");}
                    ShowBattleModel(*sphere,appearance,classicHeight,HubReducedMotion,yaw);
                    if(auto* body=sphere->FindComponentByClass<USkeletalMeshComponent>()){
                        ClassicRestOffsets.Add(sphere->Tags[0],body->GetRelativeLocation());
                        if(training==&AtlasCharacters[4]){body->SetForcedLOD(1);}
                        if(march){
                            body->ComponentTags.Add(TEXT("JackkyMarch"));
                            JackkyMotion::Pose(body,JackkyClips);
                        }
                    }
                }
                continue;
            }
#endif
            if(IsKouryshuuScore() && placement.fighter_id=="ECO-1"){
#if WITH_EDITOR
                if(!HubReducedMotion){
                    constexpr FAtlasCharacter dragon{TEXT("Kouryshuu"),TEXT("Kouryshuu"),TEXT(""),
                        TEXT("/Game/Characters/Ensaios/Kouryshuu/SK_Kouryshuu.SK_Kouryshuu"),
                        TEXT("/Game/Characters/Ensaios/Kouryshuu/AN_Repouso.AN_Repouso")};
                    DragonIdle=LoadObject<UAnimSequence>(nullptr,dragon.Animation);
                    DragonClaw=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Ensaios/Kouryshuu/AN_Garra.AN_Garra"));
                    if(DragonIdle && DragonClaw){
                        ShowBattleModel(*sphere,dragon,385.,false,-45.);
                        if(auto* body=sphere->FindComponentByClass<USkeletalMeshComponent>()){
                            // The FBX importer can drop slot assignments when it builds the skeleton.
                            for(int32 i=0;i<body->GetSkeletalMeshAsset()->GetMaterials().Num();++i){
                                const bool torso=body->GetSkeletalMeshAsset()->GetMaterials()[i].MaterialSlotName.ToString().StartsWith(TEXT("Corpo"));
                                auto* material=LoadObject<UMaterialInterface>(nullptr,torso?
                                    TEXT("/Game/Characters/Ensaios/Kouryshuu/M_Kouryshuu_Corpo.M_Kouryshuu_Corpo"):
                                    TEXT("/Game/Characters/Ensaios/Kouryshuu/M_Kouryshuu_Asas_Cauda.M_Kouryshuu_Asas_Cauda"));
                                if(material){body->SetMaterial(i,material);material->EnsureIsComplete();}
                            }
                            ScoreDragon=body;
                            body->SetPlayRate(1.f);
                            sphere->Tags.Add(KouryshuuVisualTag);
                            UE_LOG(LogTemp,Display,TEXT("DRAGON_READY height=%.2f"),2*body->Bounds.BoxExtent.Z);
                        }
                    }
                }
#endif
                if(!ScoreDragon.IsValid()){ShowKouryshuu(*sphere);}
            }else if(BallStoryBattleActive && placement.fighter_id=="ELEMENTAL_VENTO"){
                if(!BallStoryElementalArt){
                    BallStoryElementalArt=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Characters/Lobo/Jovem/T_ElementalVento.T_ElementalVento"));
                }
                if(BallStoryElementalArt){sphere->GetStaticMeshComponent()->SetVisibility(false,false);}
            }else if(placement.fighter_id=="FELIPE" || placement.fighter_id=="CHAR_FELIPE_JOVEM"){
                auto* material=BallStoryBattleActive?LoadObject<UMaterialInterface>(nullptr,
                    TEXT("/Game/Characters/Lobo/Jovem/M_LoboJovem.M_LoboJovem")):nullptr;
                ShowBattleModel(*sphere,BallStoryBattleActive?BallStoryWolf:AtlasCharacters[0],BattleLoboHeight,
                    HubReducedMotion,BallStoryBattleActive?YoungWolfYawOffset:BattleModelYawOffset,material);
                if(BallStoryBattleActive){
                    if(sphere->FindComponentByClass<USkeletalMeshComponent>()){
                        auto* fill=NewObject<UPointLightComponent>(sphere,TEXT("StoryWolfFill"));
                        sphere->AddInstanceComponent(fill);
                        fill->SetupAttachment(sphere->GetRootComponent());
                        fill->SetCastShadows(false);
                        fill->SetIntensityUnits(ELightUnits::Candelas);
                        fill->SetIntensity(450.f);
                        fill->SetAttenuationRadius(550.f);
                        const FVector camera=PlayerOwner->PlayerCameraManager?
                            PlayerOwner->PlayerCameraManager->GetCameraLocation():position-FVector(180,0,0);
                        const FVector offset=180*(camera-position).GetSafeNormal()+FVector(0,0,65);
                        fill->SetRelativeLocation(sphere->GetActorTransform().InverseTransformVectorNoScale(offset));
                        fill->RegisterComponent();
                    }
                }
            }else if(CastBattleQAActive){
                const auto member=std::ranges::find(CastBattleMembers,placement.fighter_id,&CastBattleMember::Id);
                if(member!=std::end(CastBattleMembers)){
                    const auto model=std::ranges::find_if(AtlasCharacters,[&](const FAtlasCharacter& item){
                        return FCString::Strcmp(item.Portrait,member->Portrait)==0;
                    });
                    if(model!=std::end(AtlasCharacters)){
                        ShowBattleModel(*sphere,*model,member->Height,HubReducedMotion);
                    }
                }
            }
        }
    }
    if(TutorialActive){WaveGeometryIndex=static_cast<int32>(Tutorial->wave_index());}else if(WavesActive){WaveGeometryIndex=static_cast<int32>(Waves->wave_index());}
    if(SequenceActive){SequenceGeometryIndex=static_cast<int32>(ActiveSequence()->squad_index());}
}
void AProbeArenaHUD::OpenInfo(const FString& title,const std::vector<std::string>& lines)
{
    PopupTitle=title;PopupLines.Empty();PopupPage=0;
    for(const auto& value:lines){
        FString text=Label(value);
        PopupLines.Add(text);
    }
    if(PopupLines.IsEmpty()){PopupLines.Add(TEXT("No information available."));}
}
bool AProbeArenaHUD::StartLoboAttack(const std::string& actor,const std::string& target,uint64 revision,bool automatic)
{
    const bool felipe=actor=="FELIPE" || actor=="CHAR_FELIPE_JOVEM";
    const auto member=std::ranges::find_if(CastBattleMembers,[&](const CastBattleMember& entry){return actor==entry.Id;});
    const bool castMember=member!=std::end(CastBattleMembers);
    if(HubReducedMotion || (automatic?actor!="ECO-1":(!felipe && !castMember))){return false;}
    AStaticMeshActor* attacker=nullptr;
    AStaticMeshActor* defender=nullptr;
    const FName actorTag(*Label(actor)),targetTag(*Label(target));
    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
        if(!it->Tags.Contains(FName(TEXT("RpgPrototypeActor")))){continue;}
        if(it->Tags.Contains(actorTag)){attacker=*it;}
        if(it->Tags.Contains(targetTag)){defender=*it;}
    }
    if(!attacker || !defender){return false;}
    auto* skeletal=attacker->FindComponentByClass<USkeletalMeshComponent>();
    UMeshComponent* visual=automatic?static_cast<UMeshComponent*>(attacker->GetStaticMeshComponent()):skeletal;
    const bool youngWolf=BallStoryBattleActive && actor=="CHAR_FELIPE_JOVEM";
    auto* clip=felipe?LoadObject<UAnimSequence>(nullptr,youngWolf?BallStoryWolfRun:
        TEXT("/Game/Characters/Lobo/Base/AN_Lobo_Base_Garra.AN_Lobo_Base_Garra")):nullptr;
    if(!visual || (felipe && !clip)){return false;}
    const FVector home=visual->GetComponentLocation();
    FVector direction=defender->GetActorLocation()-home;
    direction.Z=0;
    if(direction.SizeSquared()<1){return false;}
    LoboAttack.Visual=visual;
    LoboAttack.Home=visual->GetComponentTransform();
    const double distance=direction.Size();
    direction/=distance;
    LoboAttack.Approach=home+direction*FMath::Max(0.0,distance-132.0);
    LoboAttack.Defender=defender;
    LoboAttack.DefenderHome=defender->GetActorLocation();
    LoboAttack.DefenderRotation=defender->GetActorRotation();
    LoboAttack.Automatic=automatic;
    LoboAttack.Procedural=castMember;
    LoboAttack.YoungWolf=youngWolf;
    LoboAttack.Facing=FQuat(FRotator(0,direction.Rotation().Yaw+
        (youngWolf?YoungWolfYawOffset:BattleModelYawOffset),0));
    LoboAttack.RecoilOffset=direction*42.0;
    LoboAttack.ImpactAnchor=AnchorLocation(*defender,HeadSocket);
    LoboAttack.Target=target;
    LoboAttack.Revision=revision;
    LoboAttack.Started=GetWorld()->GetTimeSeconds();
    if(skeletal && !automatic){
        visual->SetWorldRotation(LoboAttack.Facing);
        if(clip && !youngWolf){
            auto* run=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Lobo/Base/AN_Felipe_Run.AN_Felipe_Run"));
            auto* previous=skeletal->GetSingleNodeInstance();
            auto* idle=previous?Cast<UAnimSequence>(previous->GetCurrentAsset()):nullptr;
            const auto* mesh=skeletal->GetSkeletalMeshAsset();
            if(mesh && run && idle && run->GetSkeleton()==mesh->GetSkeleton() &&
                idle->GetSkeleton()==mesh->GetSkeleton() && clip->GetSkeleton()==mesh->GetSkeleton()){
                LoboAttack.Idle=idle;
                LoboAttack.IdlePosition=previous->GetCurrentTime();
                LoboAttack.IdlePlayRate=previous->GetPlayRate();
                skeletal->SetAnimInstanceClass(UProbeAttackAnimation::StaticClass());
                if(auto* blend=Cast<UProbeAttackAnimation>(skeletal->GetAnimInstance())){
                    LoboAttack.Blend=blend;
                    LoboAttack.Run=run;
                    LoboAttack.Claw=clip;
                    blend->KeepClips(idle,run,clip);
                    blend->SetSamples(idle,LoboAttack.IdlePosition,nullptr,0.0,0.f);
                    UE_LOG(LogTemp,Display,TEXT("FELIPE_A1_BLEND run=%s claw=%s"),*run->GetName(),*clip->GetName());
                }
            }
        }
        if(clip && !LoboAttack.Blend.IsValid()){
            skeletal->PlayAnimation(clip,false);
            skeletal->SetPlayRate(youngWolf?2.7f:1.0f);
        }else if(castMember){
            auto* run=LoadObject<UAnimSequence>(nullptr,member->Run);
            const auto* mesh=skeletal->GetSkeletalMeshAsset();
            if(run && mesh && run->GetSkeleton()==mesh->GetSkeleton()){
                if(auto* idle=skeletal->GetSingleNodeInstance()){
                    LoboAttack.Idle=idle->GetCurrentAsset();
                    LoboAttack.IdlePlayRate=idle->GetPlayRate();
                }
                LoboAttack.Run=run;
                skeletal->PlayAnimation(run,false);
                skeletal->GetSingleNodeInstance()->SetPlaying(false);
                UE_LOG(LogTemp,Display,TEXT("CAST_RUN_PLAY actor=%s clip=%s"),*Label(actor),*run->GetName());
            }
        }
    }
    Gesture.cancel();
    Pointer.cancel_until_release();
    UE_LOG(LogTemp,Display,TEXT("LOBO_ATTACK_BEGIN actor=%s target=%s"),*Label(actor),*Label(target));
    return true;
}

void AProbeArenaHUD::EndLoboAttack()
{
    if(auto* visual=LoboAttack.Visual.Get()){
        visual->SetWorldTransform(LoboAttack.Home);
        if(auto* skeletal=Cast<USkeletalMeshComponent>(visual); skeletal){
            if(LoboAttack.Run.IsValid()){
                if(auto* idle=LoboAttack.Idle.Get()){
                    skeletal->PlayAnimation(idle,true);
                    skeletal->SetPlayRate(LoboAttack.IdlePlayRate);
                    if(LoboAttack.Claw.IsValid()){
                        skeletal->SetPosition(LoboAttack.IdlePosition,false);
                    }
                }else{
                    skeletal->SetAnimation(nullptr);
                }
            }else if(LoboAttack.Procedural){
                // A cast member without a run clip keeps its current idle.
            }else if(LoboAttack.YoungWolf){
                skeletal->SetAnimation(nullptr);
            }else if(auto* idle=LoadObject<UAnimSequence>(nullptr,AtlasCharacters[0].Animation)){
                skeletal->PlayAnimation(idle,true);
                skeletal->SetPlayRate(0.55f);
            }
        }
    }
    if(auto* defender=LoboAttack.Defender.Get()){
        defender->SetActorLocationAndRotation(LoboAttack.DefenderHome,LoboAttack.DefenderRotation);
    }
    LoboAttack={};
}

void AProbeArenaHUD::UpdateLoboAttack()
{
    if(!LoboAttack.IsActive()){return;}
    auto* visual=LoboAttack.Visual.Get();
    if(!visual || Flow.screen()!=rpg::presentation::UiScreen::Arena){EndLoboAttack();return;}
    // The authored clip runs at 30 fps. Reach each landing pose before holding it.
    constexpr double ApproachStart=1.0/30.0, ApproachLand=9.0/30.0;
    constexpr double Contact=11.0/30.0, RetreatStart=16.0/30.0, RetreatLand=23.0/30.0;
    const bool blendedFelipe=LoboAttack.Blend.IsValid();
    // Give the running half-cycle room to play, then shift the authored strike
    // and the approved retreat together without altering their own timing.
    const double approachExtension=blendedFelipe?8.0/30.0:0.0;
    const double approachLand=ApproachLand+approachExtension;
    const double contact=Contact+approachExtension;
    const double retreatStart=RetreatStart+approachExtension;
    const double retreatLand=blendedFelipe?25.0/30.0+approachExtension:RetreatLand;
    const double duration=(blendedFelipe?28.0/30.0:25.0/30.0)+approachExtension;
    const double now=GetWorld()->GetTimeSeconds();
    const double elapsed=now-LoboAttack.Started;
    const auto travel=[elapsed](double start,double land,double exponent){
        const double alpha=FMath::Clamp((elapsed-start)/(land-start),0.0,1.0);
        return FMath::InterpEaseInOut(0.0,1.0,alpha,exponent);
    };
    const double approach=travel(ApproachStart,approachLand,blendedFelipe?1.25:2.0);
    const double retreat=travel(retreatStart,retreatLand,2.0);
    FVector position=FMath::Lerp(LoboAttack.Home.GetLocation(),LoboAttack.Approach,approach-retreat);
    if(LoboAttack.Automatic){
        position.Z+=72.0*(4.0*approach*(1.0-approach))+40.0*(4.0*retreat*(1.0-retreat));
    }
    if(auto* blend=LoboAttack.Blend.Get()){
        auto* run=LoboAttack.Run.Get();
        auto* claw=LoboAttack.Claw.Get();
        auto* idle=Cast<UAnimSequence>(LoboAttack.Idle.Get());
        const double halfCycle=run->GetPlayLength()*0.5;
        const double approachSample=halfCycle*approach;
        const double moveOut=FMath::Clamp((elapsed-retreatStart)/(retreatLand-retreatStart),0.0,1.0);
        // Retrace the approach with the enemy still in front. Reverse the same
        // half-stride so the two legs keep their phase while the body retreats.
        const double retreatSample=halfCycle*(1.0-moveOut);
        const double retreatBlendEnd=retreatStart+0.055;
        const double settleStart=21.0/30.0+approachExtension;
        const double settle=FMath::SmoothStep(settleStart,duration-1.0/30.0,elapsed);
        const double clawTime=FMath::Clamp(elapsed-approachExtension,ApproachLand-0.06,static_cast<double>(claw->GetPlayLength()));
        if(elapsed<ApproachStart+0.05){
            blend->SetSamples(idle,LoboAttack.IdlePosition,run,approachSample,
                FMath::SmoothStep(0.0,ApproachStart+0.05,elapsed));
        }else if(elapsed<retreatStart-0.045){
            blend->SetSamples(run,approachSample,claw,clawTime,
                FMath::SmoothStep(approachLand-0.07,approachLand+0.025,elapsed));
        }else if(elapsed<retreatBlendEnd){
            blend->SetSamples(claw,clawTime,run,retreatSample,
                FMath::SmoothStep(retreatStart-0.045,retreatBlendEnd,elapsed));
        }else{
            blend->SetSamples(run,retreatSample,idle,LoboAttack.IdlePosition,settle);
        }
        visual->SetWorldRotation(FQuat::Slerp(LoboAttack.Facing,LoboAttack.Home.GetRotation(),settle));
        if(elapsed>=contact && !LoboAttack.ClawPoseLogged){
            LoboAttack.ClawPoseLogged=true;
            UE_LOG(LogTemp,Display,TEXT("FELIPE_A1_APPROACH travel_seconds=%.3f"),approachLand-ApproachStart);
            UE_LOG(LogTemp,Display,TEXT("FELIPE_A1_CLAW source_time=%.3f"),clawTime);
        }
        if(elapsed>=retreatBlendEnd && !LoboAttack.RetreatPoseLogged){
            LoboAttack.RetreatPoseLogged=true;
            const double turn=FMath::RadiansToDegrees(LoboAttack.Facing.AngularDistance(visual->GetComponentQuat()));
            UE_LOG(LogTemp,Display,TEXT("FELIPE_A1_RETREAT mode=backstep turn_deg=%.2f"),turn);
        }
    }
    if(LoboAttack.Procedural){
        const double impact=FMath::Max(0.0,1.0-FMath::Abs(elapsed-Contact)/0.12);
        FRotator rotation=LoboAttack.Facing.Rotator();
        rotation.Roll=-18.0*impact;
        if(auto* run=LoboAttack.Run.Get()){
            constexpr double TurnDuration=0.10;
            const double turn=FMath::SmoothStep(RetreatStart-TurnDuration*0.5,RetreatStart+TurnDuration*0.5,elapsed);
            rotation.Yaw+=180.0*turn;
            const bool returning=elapsed>=RetreatStart;
            const double phase=returning
                ? FMath::Clamp((elapsed-RetreatStart)/(RetreatLand-RetreatStart),0.0,1.0)
                : FMath::Clamp((elapsed-ApproachStart)/(ApproachLand-ApproachStart),0.0,1.0);
            const double halfCycle=static_cast<double>(run->GetPlayLength())*0.5;
            const double animationTime=(returning?1.0+phase:phase)*halfCycle;
            CastChecked<USkeletalMeshComponent>(visual)->SetPosition(static_cast<float>(animationTime),false);
            const double finish=FMath::SmoothStep(RetreatLand,duration,elapsed);
            visual->SetWorldRotation(FQuat::Slerp(rotation.Quaternion(),LoboAttack.Home.GetRotation(),finish));
        }else{
            position.Z+=30.0*FMath::Sin(PI*(approach-retreat));
            visual->SetWorldRotation(rotation);
        }
    }
    visual->SetWorldLocation(position);
    if(elapsed>=contact && !LoboAttack.Applied){
        LoboAttack.Applied=true;
        const auto result=LoboAttack.Automatic?StepActiveBattle():SubmitActiveSlot(LoboAttack.Revision,1,LoboAttack.Target);
        ShowActionFeedback(result);
        if(result.accepted()){
            int64 damage=0, absorbed=0;
            for(const auto& event:result.action.events){
                if(event.type==rpg::EventType::Attack && event.target==LoboAttack.Target){
                    if(event.hit){
                        damage+=event.hit->health_damage;
                        absorbed+=event.hit->absorbed;
                    }else if(BallStoryBattleActive){
                        damage+=event.amount;
                    }
                }
            }
            if(damage>0 || absorbed>0){
                LoboAttack.ImpactTime=now;
                LoboAttack.DamageLabel=damage>0?FString::Printf(TEXT("-%lld"),static_cast<long long>(damage)):
                    FString::Printf(TEXT("Escudo %lld"),static_cast<long long>(absorbed));
                UE_LOG(LogTemp,Display,TEXT("LOBO_HIT_REACTION damage=%lld absorbed=%lld"),static_cast<long long>(damage),static_cast<long long>(absorbed));
            }
        }
        NextAutomatic=now+0.5;
        UE_LOG(LogTemp,Display,TEXT("LOBO_ATTACK_IMPACT accepted=%d landing_error=%.2f"),result.accepted()?1:0,FVector::Dist(visual->GetComponentLocation(),LoboAttack.Approach));
    }
    if(LoboAttack.ImpactTime>=0){
        if(auto* defender=LoboAttack.Defender.Get()){
            const double reactionAge=now-LoboAttack.ImpactTime;
            const double kick=FMath::Clamp(reactionAge/0.045,0.0,1.0);
            const double recovery=FMath::Clamp((reactionAge-0.045)/0.19,0.0,1.0);
            const double recoil=kick*FMath::Square(1.0-recovery);
            defender->SetActorLocation(LoboAttack.DefenderHome+LoboAttack.RecoilOffset*recoil);
            if(LoboAttack.Automatic){
                defender->SetActorRotation(LoboAttack.DefenderRotation+FRotator(8.0*recoil,0,0));
            }
        }
    }
    if(elapsed>=duration){
        const double landingError=FVector::Dist(visual->GetComponentLocation(),LoboAttack.Home.GetLocation());
        EndLoboAttack();
        UE_LOG(LogTemp,Display,TEXT("LOBO_ATTACK_RETURN landing_error=%.2f"),landingError);
    }
}

void AProbeArenaHUD::ShowActionFeedback(const rpg::presentation::VisualResult& result)
{
    for(const auto& event:result.action.events){if(event.type==rpg::EventType::PassiveTriggered){VigilFlashActor=Label(event.actor);VigilFlashUntil=GetWorld()->GetTimeSeconds()+0.8;}}
    if(result.accepted() && BallStoryBattleActive){
        const double now=GetWorld()->GetTimeSeconds();
        for(const auto& event:result.action.events){
            if(event.target=="ELEMENTAL_VENTO" && event.type==rpg::EventType::Attack && event.amount>0){
                BallStoryHitAt=now;
            }
            if(event.actor=="ELEMENTAL_VENTO" && event.type==rpg::EventType::GuardSet){
                BallStoryGuardAt=now;
            }
            if(event.target=="ELEMENTAL_VENTO" && event.status_kind==rpg::EffectKind::Heal && event.amount>0){
                BallStoryHealAt=now;
            }
        }
    }
    if(result.accepted() && TutorialActive && Tutorial->finished() && Tutorial->hud().objective_met){RecordTutorialCompletion(false);}
    LastActionFeedback=rpg::presentation::action_feedback(result);HasActionFeedback=true;Message=Label(LastActionFeedback.summary);
}
void AProbeArenaHUD::ReadPointer()
{
    float mx=0,my=0,tx=0,ty=0;bool touched=false;
    int32 viewportWidth=0,viewportHeight=0;PlayerOwner->GetViewportSize(viewportWidth,viewportHeight);
    const auto inViewport=[&](float x,float y){return x>=0 && y>=0 && x<viewportWidth && y<viewportHeight;};
    const bool mouseValid=PlayerOwner->GetMousePosition(mx,my) && inViewport(mx,my);
    PlayerOwner->GetInputTouchState(ETouchIndex::Touch1,tx,ty,touched);
    if(touched){LastTouchX=tx;LastTouchY=ty;}
    if(Canvas->Canvas){
        // Canvas drawing has a transform in addition to viewport coordinates:
        // player view origin, safe-zone translation and Canvas DPI scale.
        const FMatrix transform=Canvas->Canvas->GetTransform();
        const auto origin=transform.TransformPosition(FVector::ZeroVector);
        const auto axisX=transform.TransformPosition(FVector(1,0,0));
        const auto axisY=transform.TransformPosition(FVector(0,1,0));
        const double dpi=Canvas->Canvas->GetDPIScale();
        const rpg::presentation::CanvasMapping mapping{origin.X*dpi,origin.Y*dpi,
            (axisX.X-origin.X)*dpi,(axisY.X-origin.X)*dpi,(axisX.Y-origin.Y)*dpi,(axisY.Y-origin.Y)*dpi};
        if(CanvasCoordinatesKnown && !rpg::presentation::same_canvas_mapping(CanvasCoordinates,mapping)){
            Pointer.cancel_until_release();Gesture.cancel();
        }
        CanvasCoordinates=mapping;CanvasCoordinatesKnown=true;
    }
    const auto mouse=rpg::presentation::viewport_to_canvas(mx,my,CanvasCoordinates);
    const auto touch=rpg::presentation::viewport_to_canvas(LastTouchX,LastTouchY,CanvasCoordinates);
    const auto* viewport=GetWorld()->GetGameViewport();
    InputWindowActive=viewport && viewport->Viewport && rpg::presentation::canvas_input_active(viewport->Viewport->IsForegroundWindow(),viewport->Viewport->HasFocus());
    const bool focused=InputWindowActive;
    const std::uint8_t screen=SearchActive?180:TutorialActive && Tutorial->awaiting_lesson()?181:IntroActive?128:InspectionMode?(!PopupLines.IsEmpty()?201:200):static_cast<std::uint8_t>(Flow.screen())+(!PopupLines.IsEmpty()?16:0);
    Input=Pointer.update({PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton),mouseValid && mouse.has_value() && CanvasCoordinatesKnown,mouse?mouse->x:0,mouse?mouse->y:0},
        {touched,inViewport(LastTouchX,LastTouchY) && touch.has_value() && CanvasCoordinatesKnown,touch?touch->x:0,touch?touch->y:0},focused,GetWorld()->GetTimeSeconds(),{SearchActive?Search.state().revision:InspectionMode?static_cast<std::uint64_t>(InspectionIndex):ActiveState().revision,screen,HubEnabled && !IntroActive && !InspectionMode && PopupLines.IsEmpty() && (Flow.screen()==rpg::presentation::UiScreen::Hub || (Flow.screen()==rpg::presentation::UiScreen::Location && ((GamesOpen && (SnakeOpen || RhythmOpen)) || (PubQaOpen && !PubBoardOpen && PubPreview==INDEX_NONE) || (AtlasQaOpen && (!LibraryAtlasOpen || AtlasGalleryOpen) && !StoryCoverPanelOpen) || (HubPanelRoute==rpg::presentation::HubRoute::Terminal && !TerminalNav.labs_open()))))});
    if(Input.cancelled){Gesture.cancel();}
}
UTexture2D* AProbeArenaHUD::BattleArtTexture(FName file)
{
    auto* cached=BattleArt.Find(file);
    if(!cached){
        cached=&BattleArt.Add(file,FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/
            TEXT("Presentation/assets/runtime/battle")/file.ToString()));
    }
    return cached->Get();
}

UTexture2D* AProbeArenaHUD::BattlePortrait(const FString& actor)
{
    if(actor.Equals(TEXT("CHAR_JACKKY"))){
        return LoadObject<UTexture2D>(nullptr,TEXT("/Game/UI/T_Atlas_Jackky.T_Atlas_Jackky"));
    }
    if(actor.Equals(TEXT("CHAR_MICHEL")) || actor.Equals(TEXT("MICHEL"))){
        return BattleArtTexture(TEXT("portrait-michel-tigre-branco-01.png"));
    }
    if(actor.Equals(TEXT("CHAR_DALMATIAN")) || actor.Equals(TEXT("CHAR_IGOR")) || actor.Equals(TEXT("IGOR"))){
        return BattleArtTexture(TEXT("portrait-igor-dalmata-01.png"));
    }
    if(actor.Equals(TEXT("CHAR_FILHOTE")) || actor.Equals(TEXT("CHAR_CUB")) || actor.Equals(TEXT("FILHOTE"))){
        return BattleArtTexture(TEXT("portrait-filhote-v01.png"));
    }
    return actor.Contains(TEXT("FELIPE")) || actor.Contains(TEXT("JOVEM"))?UiTexture(TEXT("avatar-felipe-v01")):nullptr;
}

void AProbeArenaHUD::HideBattleBackdrop()
{
    if(!BattleBackdrop || !BattleBackdrop->IsVisible()){return;}
    BattleBackdrop->SetVisibility(false);
    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
        if(it->Tags.Remove(BackdropHiddenFloorTag)>0){it->SetActorHiddenInGame(false);}
    }
}

bool AProbeArenaHUD::UpdateBattleBackdrop()
{
    const auto mapping=SelectedLayout();
    if(!mapping ||
        !CanvasCoordinatesKnown || !PlayerOwner->PlayerCameraManager){
        HideBattleBackdrop();
        return false;
    }
    using rpg::presentation::PresentationMode;
    const auto entryView=PubQaBattle?PubView:StoryQaBattle && StoryQaFromLibrary?LibraryView:HubView;
    const bool mobile=entryView==rpg::presentation::HubView::Focused || Preferences.mode==PresentationMode::Mobile ||
        (Preferences.mode==PresentationMode::Auto && Canvas->SizeY>Canvas->SizeX);
    const TCHAR* file=TutorialActive?
        (Tutorial->wave_index()==0?(mobile?TEXT("bola-1-mobile.jpg"):TEXT("bola-1-desktop.jpg")):
            (mobile?TEXT("bola-2-mobile.jpg"):TEXT("bola-2-desktop.jpg"))):
        (mobile?TEXT("generic-mobile.png"):TEXT("generic-desktop.png"));
    auto* texture=BattleArtTexture(FName(file));
    if(!texture){HideBattleBackdrop();return false;}
    if(!BattleBackdrop){
        auto* mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
        auto* base=LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
        if(!mesh || !base){return false;}
        // The HUD actor is hidden in the world, so the backdrop needs a scene actor.
        auto* backdropActor=GetWorld()->SpawnActor<AStaticMeshActor>();
        if(!backdropActor){return false;}
        BattleBackdrop=backdropActor->GetStaticMeshComponent();
        BattleBackdrop->SetMobility(EComponentMobility::Movable);
        BattleBackdrop->SetStaticMesh(mesh);
        BattleBackdrop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        BattleBackdrop->SetCastShadow(false);
        BattleBackdrop->SetVisibility(false);
        BattleBackdropMaterial=UMaterialInstanceDynamic::Create(base,BattleBackdrop);
        BattleBackdropMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor::White);
        BattleBackdrop->SetMaterial(0,BattleBackdropMaterial);
    }
    const bool changed=BattleBackdropTexture!=texture;
    if(changed){
        BattleBackdropTexture=texture;
        BattleBackdropMaterial->SetTextureParameterValue(TEXT("SlateUI"),texture);
    }
    const auto* camera=PlayerOwner->PlayerCameraManager.Get();
    const auto location=camera->GetCameraLocation();
    const auto rotation=camera->GetCameraRotation();
    const auto forward=rotation.Vector();
    // Keep the camera-facing scenery beyond the entire stage, including during long-lens orbits.
    const double depth=ClassicArenaCamera.IsValid()?FMath::Max(4000.0,location.Size()+1000.0):4000.0;
    const auto pointOnPlane=[&](double x,double y,FVector& point){
        const auto pixel=rpg::presentation::canvas_to_viewport(x,y,CanvasCoordinates);
        FVector origin,direction;
        if(!pixel || !PlayerOwner->DeprojectScreenPositionToWorld(pixel->x,pixel->y,origin,direction)){return false;}
        const double alignment=FVector::DotProduct(direction,forward);
        if(alignment<=0.01){return false;}
        point=origin+direction*((depth-FVector::DotProduct(origin-location,forward))/alignment);
        return true;
    };
    FVector topLeft,bottomRight,center;
    if(!pointOnPlane(0,0,topLeft) || !pointOnPlane(Canvas->SizeX,Canvas->SizeY,bottomRight) ||
        !pointOnPlane(Canvas->SizeX*0.5,Canvas->SizeY*0.5,center)){
        HideBattleBackdrop();return false;
    }
    const FRotationMatrix axes(rotation);
    const FVector diagonal=bottomRight-topLeft;
    const FVector right=axes.GetUnitAxis(EAxis::Y);
    const double viewportWidth=FMath::Abs(FVector::DotProduct(diagonal,right));
    const double viewportHeight=FMath::Abs(FVector::DotProduct(diagonal,axes.GetUnitAxis(EAxis::Z)));
    const double aspect=double(texture->GetSizeX())/texture->GetSizeY();
    const double height=FMath::Max(viewportHeight,viewportWidth/aspect)*1.01;
    const auto dimensions=BattleBackdrop->GetStaticMesh()->GetBounds().BoxExtent*2.0;
    const auto facing=FRotationMatrix::MakeFromXZ(right,-forward).ToQuat();
    BattleBackdrop->SetWorldLocationAndRotation(center,facing);
    BattleBackdrop->SetWorldScale3D(FVector(height*aspect/dimensions.X,height/dimensions.Y,1));
    const bool showing=!BattleBackdrop->IsVisible();
    if(showing){
        // The stock floor extends behind the roster and intersects the camera-facing art.
        // Keep fighter geometry and hit targets, and hide only the floor supplied by the arena.
        for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
            const UStaticMesh* mesh=it->GetStaticMeshComponent()->GetStaticMesh();
            if(!it->IsHidden() && ((mesh && mesh->GetFName()==TEXT("SM_Template_Map_Floor")) ||
                it->GetActorNameOrLabel()==TEXT("Piso da Arena"))){
                it->Tags.AddUnique(BackdropHiddenFloorTag);
                it->SetActorHiddenInGame(true);
            }
        }
        BattleBackdrop->SetVisibility(true);
    }
    if(showing || changed){

        UE_LOG(LogTemp,Display,TEXT("BATTLE_BACKDROP_READY art=%s"),file);
    }
    return true;
}

void AProbeArenaHUD::DrawHUD()
{
    Super::DrawHUD();if(!Canvas || !PlayerOwner){return;}
    UpdateMobileOrientation();
    const double frameTime=GetWorld()->GetTimeSeconds();
    const double elapsed=AtbFrameTime<0?0:FMath::Clamp(frameTime-AtbFrameTime,0.0,0.25);
    AtbFrameTime=frameTime;
    if(ReferenceProfile==rpg::CombatProfile::Classic && !InspectionMode &&
       !TutorialActive && !PveActive && !WavesActive && !SequenceActive && !SharedActive &&
       Flow.screen()==rpg::presentation::UiScreen::Arena){
        static const bool active=[]{
            FString mode;
            FParse::Value(FCommandLine::Get(),TEXT("ClassicATB="),mode);
            return mode.Equals(TEXT("Active"),ESearchCase::IgnoreCase);
        }();
        const bool submenu=!PopupLines.IsEmpty() || SelectedSlot!=0 || Gesture.active();
        if(active || !submenu){
            AtbCarry+=elapsed*60.0;
            const auto ticks=static_cast<std::uint32_t>(AtbCarry);
            AtbCarry-=ticks;
            Session.tick_classic_atb(ticks,submenu,active);
        }
    }else{AtbCarry=0;}
    if(!HubEnabled || IntroActive || InspectionMode || SearchActive || LocalTextOverlay || StoryVideoOverlay ||
        !PopupLines.IsEmpty() || Flow.screen()!=rpg::presentation::UiScreen::Hub){
        HideHubNavigation();
    }
    UpdateLoboAttack();
    if(!LoboAttack.IsActive() && SequenceActive && SequenceGeometryIndex!=static_cast<int32>(ActiveSequence()->squad_index())){RefreshArenaActors();}
    if(!LoboAttack.IsActive() && TutorialActive && WaveGeometryIndex!=static_cast<int32>(Tutorial->wave_index())){RefreshArenaActors();}
    if(!LoboAttack.IsActive() && WavesActive && WaveGeometryIndex!=static_cast<int32>(Waves->wave_index())){RefreshArenaActors();}
    HideTargetMarker();ReadPointer();
    if(Flow.in_hub() || IntroActive || SearchActive){HideBattleBackdrop();}
    if(LocalTextOverlay){
        if(PlayerOwner->WasInputKeyJustPressed(EKeys::Escape) || PlayerOwner->WasInputKeyJustPressed(EKeys::Android_Back)){
            if(AboutSection>=-1){OpenAbout(AboutSection>=0?-1:-2);}
            else{CloseLocalTextOverlay();}
        }
        return;
    }
    if(StoryVideoOverlay){
        if(PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)){CloseStoryVideo();}
        return;
    }
    // Optional visual consumers never gate command dispatch or mutate the battle.
    for(int32 i=0;i<64;++i){const auto cue=TutorialActive?Tutorial->next_visual_cue():SharedActive?ActiveShared()->next_visual_cue():SequenceActive?ActiveSequence()->next_visual_cue():WavesActive?Waves->next_visual_cue():PveActive?ActivePve()->next_visual_cue():Session.next_visual_cue();if(!cue){break;}
        if(!InspectionMode && Flow.screen()==rpg::presentation::UiScreen::Arena){
            if(cue->phase==rpg::presentation::CuePhase::Begin){
                CombatCueTime=GetWorld()->GetTimeSeconds();
                CombatCueImpact=CombatCueEnded=false;
                CombatCueActor.clear();CombatCueTargets.Reset();CombatCueAction.reset();
            }
            if(cue->event){
                const auto& event=*cue->event;
                if(event.action_context && !CombatCueAction){
                    CombatCueActor=event.action_context->actor;
                    CombatCueAction=event.action_context->type;
                }
                if(CombatCueActor.empty()){CombatCueActor=event.actor;}
                if(cue->phase==rpg::presentation::CuePhase::Impact && !event.target.empty()){
                    CombatCueTargets.AddUnique(event.target);
                }
            }
            if(cue->phase==rpg::presentation::CuePhase::End){CombatCueEnded=true;}
            if(cue->phase==rpg::presentation::CuePhase::Impact && !CombatCueImpact){
                CombatCueImpact=true;
                if(IsKouryshuuScore() || FParse::Param(FCommandLine::Get(),TEXT("CombatCueAudio"))){PlayCombatImpactSound();}
            }
        }
        UE_LOG(LogTemp,VeryVerbose,TEXT("VIS_CUE revision=%llu phase=%d index=%llu"),cue->revision,static_cast<int32>(cue->phase),static_cast<uint64>(cue->index));
    }
#if WITH_EDITOR
    static bool ballStoryPreviewRequested=false;
    if(!ballStoryPreviewRequested && FParse::Param(FCommandLine::Get(),TEXT("BallStoryPreview"))){
        ballStoryPreviewRequested=true;
        if(StartStandardTutorial(true)){
            Tutorial->acknowledge();
            if(FParse::Param(FCommandLine::Get(),TEXT("BallStoryPreviewAttack"))){
                StartLoboAttack("CHAR_FELIPE_JOVEM","ELEMENTAL_VENTO",Tutorial->state().revision);
            }
        }
    }
    static bool authoringTestStarted=false;
    if(!authoringTestStarted && FParse::Param(FCommandLine::Get(),TEXT("GameAuthoringSmoke"))){
        FString qaRoot;
        if(FParse::Value(FCommandLine::Get(),TEXT("UserDir="),qaRoot) && !qaRoot.IsEmpty()){
            authoringTestStarted=true;
            const bool passed=RunGameAuthoringSmoke(FParse::Param(FCommandLine::Get(),TEXT("GameAuthoringReopen")));
            if(passed && ClassicLab && FParse::Param(FCommandLine::Get(),TEXT("ClassicLabViews"))){return;}
            UE_LOG(LogTemp,Display,TEXT("GAME_AUTHORING_SMOKE passed=%d"),passed);
            FPlatformMisc::RequestExitWithStatus(false,passed?0:1);
            return;
        }
    }
    static bool ballStorySmokeStarted=false;
    if(!ballStorySmokeStarted && FParse::Param(FCommandLine::Get(),TEXT("BallStorySmoke"))){
        FString testRoot;
        if(FParse::Value(FCommandLine::Get(),TEXT("UserDir="),testRoot) && !testRoot.IsEmpty()){
            ballStorySmokeStarted=true;
            RunBallStorySmoke(FParse::Param(FCommandLine::Get(),TEXT("BallStoryReopen")));
            return;
        }
    }
#endif
    if(!StartupIntroRequested && HubEnabled && InputWindowActive && Flow.screen()==rpg::presentation::UiScreen::Hub && !InspectionMode && !SearchActive && PopupLines.IsEmpty()){
        StartupIntroRequested=true;
        if(!FParse::Param(FCommandLine::Get(),TEXT("SkipStartupIntro"))){StartIntro();}
    }
    if(IntroActive){DrawIntro();return;}
    if(SearchActive){DrawClassicSearch();return;}
    // Hub dialogs must be rendered before any underlying hub/team actions.
    if(Flow.in_hub() && !PopupLines.IsEmpty()){
        DrawRect(HubPanel,0,0,Canvas->SizeX,Canvas->SizeY);
        if(DrawInfoPanel(PopupTitle,PopupLines,PopupPage)==1){PopupLines.Empty();Pointer.cancel_until_release();}
        return;
    }
    if(Flow.in_hub()){CombatCueTime=-1;}
    if(!InspectionMode && !LoboAttack.IsActive() && ActiveFinished()){Flow.finish();}
#if WITH_EDITOR
    bool inspectResult=false;
    if(FParse::Param(FCommandLine::Get(),TEXT("PveResultQA")) && PveActive && ActiveFinished()){
        static int32 resultFrame=0;
        ++resultFrame;
        inspectResult=resultFrame==2 || resultFrame==10;
        if(resultFrame==5){
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("resultado.png")),true,false);
        }
        if(resultFrame==6 || resultFrame==14){
            const auto receipt=ActivePve()->receipt();
            const bool visible=receipt && PopupLines.Contains(Label("Recibo: "+receipt->attempt_id));
            UE_LOG(LogTemp,Display,TEXT("PVE_RESULT visible=%d receipts=%d"),visible?1:0,int32(ActivePve()->receipt_count()));
            if(!visible || ActivePve()->receipt_count()!=1){FPlatformMisc::RequestExitWithStatus(false,1);return;}
            PopupLines.Empty();
        }
        if(resultFrame==18){
            ReturnToHub();
            const bool ok=Flow.screen()==rpg::presentation::UiScreen::Location &&
                HubPanelRoute==rpg::presentation::HubRoute::Terminal && TerminalNav.labs_open() && TerminalNav.lab_page()==1;
            UE_LOG(LogTemp,Display,TEXT("PVE_RETURN terminal=%d"),ok?1:0);
            FPlatformMisc::RequestExitWithStatus(false,ok?0:1);return;
        }
    }
#else
    constexpr bool inspectResult=false;
#endif
    UpdateKouryshuuMusic();
    if(BossGalleryWidget){
        if(AuthoringPanel!=EAuthoringPanel::Dragon && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)){CloseBossGallery();return;}
        const auto settings=EffectiveBossVisual(*CastChecked<UBossGalleryWidget>(BossGalleryWidget));
        const double now=GetWorld()->GetTimeSeconds();
        const double captureElapsed=now-BossGalleryCaptureTime;
        const double interval=BossGalleryRender && BossGalleryRender->SizeX<=384?1.0/30.0:1.0/60.0;
        if(captureElapsed+0.0001>=interval && IsValid(BossGalleryDragon) && IsValid(BossGalleryCamera)){
            // Keep the fractional frame so a small timing drift cannot halve the cadence.
            const double step=FMath::FloorToDouble((captureElapsed+0.0001)/interval)*interval;
            BossGalleryCaptureTime+=step;
            if(!HubReducedMotion){
                const bool rotate=settings.Rotate && settings.Speed>0.f;
                if(rotate){BossGalleryDragon->AddActorLocalRotation(FRotator(0,FMath::Clamp(settings.Speed,0.f,90.f)*FMath::Min(step,0.1),0));}
                if(rotate || settings.Hologram){BossGalleryCamera->GetCaptureComponent2D()->CaptureSceneDeferred();}
            }
        }
        if(AuthoringPanel==EAuthoringPanel::Dragon){DrawGameAuthoring();}
        return;
    }
    if(AuthoringPanel!=EAuthoringPanel::None){DrawGameAuthoring();return;}
    if(CombatAudioOptions){
        DrawCombatAudioOptions();
        return;
    }
    if(!InspectionMode && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)){HandleBack();return;}
    if(HubEnabled && Flow.in_hub()){
        ClassicAngle.Reset();
        UpdateClassicCamera(false,frameTime);
        DrawHub();return;
    }
    RestoreInteriorCamera();
    RestoreHub3DCamera();
    const bool classicView=ReferenceProfile==rpg::CombatProfile::Classic && !SessionIsFelipe && !PveActive && !WavesActive && !SequenceActive && !SharedActive && !TutorialActive && !InspectionMode;
    if(classicView){
        const bool stacked=ResolveClassicStackedView();
        if(stacked!=bUseVerticalStackedClassicView){
            bUseVerticalStackedClassicView=stacked;
            Pointer.cancel_until_release();Gesture.cancel();
            UE_LOG(LogTemp,Display,TEXT("CLASSIC_VIEW %s"),stacked?TEXT("PortraitStacked"):TEXT("HorizontalSide"));
        }
        if(!ClassicAngle.IsSet()){
            FString mode;
            FParse::Value(FCommandLine::Get(),TEXT("ClassicCamera="),mode);
            if(mode.Equals(TEXT("Auto"),ESearchCase::IgnoreCase)){ClassicAngle=stacked?EClassicAngle::Noroeste:EClassicAngle::Lateral;}
            else if(mode.Equals(TEXT("Diagonal"),ESearchCase::IgnoreCase) || mode.Equals(TEXT("Noroeste"),ESearchCase::IgnoreCase)){ClassicAngle=EClassicAngle::Noroeste;}
            else if(mode.Equals(TEXT("Lateral"),ESearchCase::IgnoreCase)){ClassicAngle=EClassicAngle::Lateral;}
            else if(mode.Equals(TEXT("Frente"),ESearchCase::IgnoreCase)){ClassicAngle=EClassicAngle::Frente;}
            else if(mode.Equals(TEXT("Nordeste"),ESearchCase::IgnoreCase)){ClassicAngle=EClassicAngle::Nordeste;}
            else{ClassicAngle=(FGuid::NewGuid().A&1u)?EClassicAngle::Lateral:EClassicAngle::Noroeste;}
            UE_LOG(LogTemp,Display,TEXT("CLASSIC_CAMERA_INITIAL %s"),ClassicAngleName());
        }
        if(PopupLines.IsEmpty() && Flow.screen()==rpg::presentation::UiScreen::Arena &&
           PlayerOwner->WasInputKeyJustPressed(EKeys::C)){
            CycleClassicAngle();
        }
    }
    UpdateClassicCamera(classicView,frameTime);
    if(!classicView && Canvas->SizeY>0){
        auto* arenaCamera=Cast<ACameraActor>(PlayerOwner->GetViewTarget());
        if(arenaCamera && arenaCamera->ActorHasTag(TEXT("ArenaStandardCamera"))){
            // Keep all floor anchors. On short screens lift the nearest feet
            // above the action bar. On narrow ones protect the outer flanks.
            const auto safe=ArenaSurfaceFor(*Canvas,HubInsets);
            const double aspect=double(Canvas->SizeX)/Canvas->SizeY;
            const double top=(safe.y+88*safe.scale)/Canvas->SizeY;
            const double floorY=(safe.y+(safe.height-196)*safe.scale)/Canvas->SizeY;
            const auto view=rpg::presentation::standard_framing(aspect,top,floorY);
            arenaCamera->GetCameraComponent()->SetFieldOfView(view.fov);
            arenaCamera->SetActorRotation(FRotator(-view.pitch,90,0));
        }
    }
    const bool backdropReady=UpdateBattleBackdrop();
    SetSceneFogHidden(backdropReady);
#if WITH_EDITOR
    if(authoringTestStarted && ClassicLab && FParse::Param(FCommandLine::Get(),TEXT("ClassicLabViews"))){
        static int32 stableFrames=0;
        if(ClassicCameraAnimationStart<0){
            ++stableFrames;
            if(stableFrames%15==0 && stableFrames<=60){
                int32 count=0;
                for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
                    if(!it->ActorHasTag(TEXT("RpgPrototypeActor"))){continue;}
                    const bool ally=it->Tags[0].ToString().StartsWith(TEXT("A"));
                    FVector2D point;
                    const auto* visual=it->FindComponentByClass<USkeletalMeshComponent>();
                    if(!visual || !visual->IsVisible() || !visual->WasRecentlyRendered(0.25f) ||
                       !PlayerOwner->ProjectWorldLocationToScreen(it->GetActorLocation(),point) ||
                       point.X<=0 || point.X>=Canvas->SizeX || point.Y<=0 || point.Y>=Canvas->SizeY ||
                       ((ClassicAngle==EClassicAngle::Lateral || ClassicAngle==EClassicAngle::Noroeste) && (point.X>Canvas->SizeX*0.5)!=ally)){break;}
                    ++count;
                }
                UE_LOG(LogTemp,Display,TEXT("LAB_VIEW angle=%s placed=%d"),ClassicAngleName(),count);
                MeasureClassicProjection(ClassicAngleName());
                if(count!=6){FPlatformMisc::RequestExitWithStatus(false,1);return;}
                FString folder;
                if(FParse::Value(FCommandLine::Get(),TEXT("UserDir="),folder)){
                    FScreenshotRequest::RequestScreenshot(FPaths::Combine(folder,FString(ClassicAngleName())+TEXT(".png")),false,false);
                }
            }
            if(stableFrames>15 && stableFrames<60 && stableFrames%15==2){CycleClassicAngle();}
            if(stableFrames==61){
                const auto surfaceQA=ArenaSurfaceFor(*Canvas,HubInsets);
                const auto items=rpg::presentation::classic_panels(surfaceQA.width,surfaceQA.height,3,bUseVerticalStackedClassicView,false).command(3);
                Input={};Input.tap=true;Input.released=true;
                Input.x=Input.origin_x=surfaceQA.x+(items.x+items.width/2)*surfaceQA.scale;
                Input.y=Input.origin_y=surfaceQA.y+(items.y+items.height/2)*surfaceQA.scale;
            }
            if(stableFrames==62){
                const bool bag=!PopupLines.IsEmpty() && PopupTitle==ProbeClassicBagTitle;
                UE_LOG(LogTemp,Display,TEXT("CLASSIC_ITEMS opened=%d reduced=%d contrast=%d"),int(bag),int(HubReducedMotion),int(Preferences.high_contrast));
                if(!bag){FPlatformMisc::RequestExitWithStatus(false,1);return;}
                PopupLines.Empty();
            }
            if(stableFrames>=63){
                FString folder;
                FParse::Value(FCommandLine::Get(),TEXT("UserDir="),folder);
                const auto shot=[&](const TCHAR* name){
                    MeasureClassicProjection(name);
                    FScreenshotRequest::RequestScreenshot(FPaths::Combine(folder,name),false,false);
                };
                static TWeakObjectPtr<USkeletalMeshComponent> runner;
                static FVector home;
                static double start=-1,peak=0;
                static bool capturedAdvance=false;
                static int32 sample=0;
                const auto fail=[](){UE_LOG(LogTemp,Error,TEXT("CLASSIC_STAGE_FAILED"));FPlatformMisc::RequestExitWithStatus(false,1);};
                if(stableFrames==63){
                    Session.tick_classic_atb(10000,false,false);
                    const auto state=Session.state();
                    if(!state.combat.battle.current_actor || state.automatic){fail();return;}
                    SelectedSlot=1;SelectionRevision=state.revision;
                    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
                        if(it->ActorHasTag(TEXT("RpgPrototypeActor")) && it->ActorHasTag(FName(*Label(*state.combat.battle.current_actor)))){
                            runner=it->FindComponentByClass<USkeletalMeshComponent>();
                        }
                    }
                    if(!runner.IsValid()){fail();return;}
                    home=runner->GetComponentLocation();
                }
                if(stableFrames<=68){
                    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
                        if(!it->ActorHasTag(TEXT("RpgPrototypeActor")) || !it->ActorHasTag(TEXT("B2"))){continue;}
                        FVector2D point;
                        if(!PlayerOwner->ProjectWorldLocationToScreen(it->GetActorLocation(),point)){fail();return;}
                        Input={};Input.origin_x=Input.x=point.X;Input.origin_y=Input.y=point.Y;
                        Input.down=stableFrames<68;Input.tap=!Input.down;
                    }
                    if(stableFrames==66){shot(TEXT("Alvo.png"));}
                    if(stableFrames==68){start=frameTime;}
                }else if(sample==0){
                    if(!runner.IsValid()){fail();return;}
                    const double displacement=FVector::Dist(home,runner->GetComponentLocation());
                    if((HubReducedMotion && !capturedAdvance && frameTime-start>=0.16) || (!HubReducedMotion && peak<65 && displacement>=65)){
                        shot(TEXT("Avanco.png"));
                        capturedAdvance=true;
                    }
                    peak=FMath::Max(peak,displacement);
                    if(frameTime-start>0.47){
                        UE_LOG(LogTemp,Display,TEXT("CLASSIC_RETURN peak=%.2f error=%.3f"),peak,displacement);
                        if((HubReducedMotion?peak>0.1:peak<65) || displacement>0.1){fail();return;}
                        shot(TEXT("Retorno.png"));sample=1;
                    }
                }else{
                    ++sample;
                    const int32 stage=(sample-1)/32;
                    const int32 tick=(sample-1)%32;
                    if(stage>=4){FPlatformMisc::RequestExitWithStatus(false,0);return;}
                    const int sizes[]={1,4,5,3};
                    const bool dragon=stage==3;
                    const int size=sizes[stage];
                    if(tick==4){
                        auto setup=rpg::classic_reference_setup();
                        const auto base=setup.roster;
                        setup.roster.clear();
                        for(int team=0;team<2;++team){
                            const int n=dragon && team?1:size;
                            for(int i=0;i<n;++i){
                                auto unit=base[team*3+i%3];
                                unit.id=std::string(team?"B":"A")+std::to_string(i+1);
                                unit.is_boss=dragon && team;
                                setup.roster.push_back(unit);
                            }
                        }
                        Session=rpg::presentation::VisualSession(std::move(setup),rpg::CombatProfile::Classic);
                        CombatCueTime=-1;Message.Empty();SelectedSlot=0;SelectedTarget.Empty();RefreshArenaActors();
                    }
                    if(tick==18){ClassicAngle=EClassicAngle::Noroeste;}
                    if(tick==28){ClassicAngle=EClassicAngle::Lateral;}
                    if(tick==25){
                        const TCHAR* names[]={TEXT("Duelo-NO.png"),TEXT("Quatro-NO.png"),TEXT("Cinco-NO.png"),TEXT("Chefe-NO.png")};
                        shot(names[stage]);
                    }
                    if(tick==16){
                        const TCHAR* names[]={TEXT("Duelo.png"),TEXT("Quatro.png"),TEXT("Cinco.png"),TEXT("Chefe.png")};
                        shot(names[stage]);
                    }
                }
            }
        }
    }
    if(backdropReady){
        static FString capture;
        static const bool captureRequested=FParse::Value(FCommandLine::Get(),TEXT("BattleArtCapture="),capture);
        static int32 renderedFrames=0;
        static bool captured=false;
        const bool storyImpact=BallStoryBattleActive && FParse::Param(FCommandLine::Get(),TEXT("BallStoryPreviewAttack"));
        if(captureRequested && !captured &&
           (storyImpact?BallStoryGuardAt>=0:++renderedFrames==(BallStoryBattleActive?90:12))){
            FScreenshotRequest::RequestScreenshot(capture,false,false);
            captured=true;
        }
    }
#endif
    // Keep the backdrop full bleed. Fit only the interactive layer, including
    // overlays. Native safe zones are handled by the viewport before this pass.
    const auto surface=ArenaSurfaceFor(*Canvas,HubInsets);
    const FIntPoint originalSize(Canvas->SizeX,Canvas->SizeY);
    const auto originalMapping=CanvasCoordinates;
    const auto originalPointer=Input;
    Canvas->Canvas->PushRelativeTransform(FScaleMatrix(surface.scale)*FTranslationMatrix(FVector(surface.x,surface.y,0)));
    Canvas->SizeX=surface.width; Canvas->SizeY=surface.height;
    CanvasCoordinates=surface.mapping(originalMapping);
    Input=surface.local(originalPointer);
    ON_SCOPE_EXIT {
        Canvas->Canvas->PopTransform();
        Canvas->SizeX=originalSize.X; Canvas->SizeY=originalSize.Y;
        CanvasCoordinates=originalMapping;
        Input=originalPointer;
    };
    if(!InspectionMode && (Flow.screen()==rpg::presentation::UiScreen::Pause || Flow.screen()==rpg::presentation::UiScreen::AbandonConfirm)){DrawBattleMenu();return;}
    std::optional<rpg::presentation::Rect> elementalBounds;
    if(BallStoryBattleActive && BallStoryElementalArt){
        const auto state=Tutorial->state();
        const auto elemental=std::ranges::find_if(state.combat.battle.fighters,[](const rpg::Fighter& fighter){
            return fighter.definition.id=="ELEMENTAL_VENTO";
        });
        const double effectTime=GetWorld()->GetTimeSeconds();
        const auto remaining=[effectTime](double since,double duration){
            return since<0.0?0.0:FMath::Clamp(1.0-(effectTime-since)/duration,0.0,1.0);
        };
        const double impact=remaining(BallStoryHitAt,0.22);
        const double guard=remaining(BallStoryGuardAt,0.38);
        const double healing=remaining(BallStoryHealAt,0.42);
        if(elemental!=state.combat.battle.fighters.end() && (elemental->health>0 || impact>0)){
            const FName elementalTag(TEXT("ELEMENTAL_VENTO"));
            for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
                if(!it->Tags.Contains(elementalTag)){continue;}
                FVector2D feet;
                if(PlayerOwner->ProjectWorldLocationToScreen(AnchorLocation(**it,FeetSocket),feet)){
                    const float h=FMath::Clamp(Canvas->SizeY*0.20f,84.f,190.f);
                    const float w=h*BallStoryElementalArt->GetSizeX()/BallStoryElementalArt->GetSizeY();
                    if(const auto position=rpg::presentation::viewport_to_canvas(feet.X,feet.Y,CanvasCoordinates)){
                        elementalBounds=rpg::presentation::Rect{position->x-w*0.5f,position->y-h,w,h};
                        const double x=position->x;
                        const double feetY=position->y;
                        const double centerY=feetY-h*0.53;
                        const auto ellipse=[&](double middleY,double rx,double ry,
                                               FLinearColor color,float stroke){
                            FVector2D previous(x+rx,middleY);
                            for(int32 step=1;step<=24;++step){
                                const double angle=2.0*PI*step/24.0;
                                const FVector2D next(x+rx*FMath::Cos(angle),middleY+ry*FMath::Sin(angle));
                                DrawLine(previous.X,previous.Y,next.X,next.Y,color,stroke);
                                previous=next;
                            }
                        };
                        if(elemental->health>0){
                            ellipse(feetY,h*0.28,h*0.045,FLinearColor(0.26f,0.75f,0.80f,0.32f),1.5f);
                        }
                        const double bounce=HubReducedMotion?0.0:3.0*FMath::Sin(effectTime*2.1);
                        const double squeeze=HubReducedMotion?1.0:1.0-impact*0.09;
                        const float opacity=elemental->health>0?1.f:static_cast<float>(impact);
                        DrawTexture(BallStoryElementalArt,x-w*squeeze*0.5,feetY-h+bounce,w*squeeze,h,0,0,1,1,
                            FLinearColor(1.f,1.f,1.f,opacity),BLEND_Translucent);
                        if(impact>0){
                            const double radius=h*(HubReducedMotion?0.21:0.14+0.15*(1.0-impact));
                            ellipse(centerY,radius,radius*0.58,FLinearColor(1.f,0.83f,0.45f,impact*0.85f),2.f);
                        }
                        if(elemental->guarding || guard>0){
                            ellipse(centerY,h*0.35,h*0.34,FLinearColor(0.45f,0.77f,1.f,
                                static_cast<float>(0.35+guard*0.45)),2.f);
                        }
                        if(healing>0){
                            const double radius=h*(HubReducedMotion?0.24:0.17+healing*0.19);
                            ellipse(centerY,radius,radius*0.42,FLinearColor(0.24f,1.f,0.65f,healing*0.92f),2.f);
                            DrawText(TEXT("Cura"),FLinearColor(0.32f,1.f,0.72f,healing),x-25,
                                elementalBounds->y+20,HubBodyFont,0.82f);
                        }
                    }
                }
                break;
            }
        }
    }
    if(TutorialActive && Tutorial->awaiting_lesson() && !(BallStoryBattleActive && LoboAttack.IsActive())){DrawTutorialLesson();return;}
    auto view=ActiveState();
    if(InspectionMode){view={static_cast<std::uint64_t>(InspectionIndex),{SelectedCombatProfile(),{},InspectionFrames[InspectionIndex].battle,{}},{},{},false,true};}
    const double now=GetWorld()->GetTimeSeconds();
    const auto layout=SelectedLayout();
    const bool classic=classicView || layout==rpg::presentation::ArenaLayout::ClassicLateral;
#if WITH_EDITOR
    static std::array<rpg::presentation::Rect,3> qaCards{};
    static std::vector<rpg::presentation::TargetHitRegion> qaRegions;
    if(!AbilityCaptureDir().IsEmpty()){
        // Input is replayed at 40 fps against last frame's actual hit regions.
        static int32 tick=0;
        static rpg::presentation::PointerInput replay;
        ++tick;
        const auto checkFrame=[&](bool ok){
            if(!ok){
                UE_LOG(LogTemp,Error,TEXT("ABILITY_QA_FAILED tick=%d slot=%d rev=%llu"),tick,SelectedSlot,static_cast<unsigned long long>(view.revision));
                FPlatformMisc::RequestExitWithStatus(false,1);
            }
        };
        const auto capture=[&](const TCHAR* name){
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(AbilityCaptureDir(),name),false,false);
        };
        const bool closed=PopupLines.IsEmpty();
        switch(tick){
        case 32:checkFrame(!closed && !view.revision && !SelectedSlot);capture(TEXT("passiva.png"));break;
        case 39:case 81:case 118:case 168:checkFrame(!closed);HandleBack();break;
        case 75:checkFrame(!closed && !view.revision && !SelectedSlot);capture(TEXT("consulta.png"));break;
        case 91:checkFrame(closed && SelectedSlot==1 && !view.revision);break;
        case 97:checkFrame(SelectedSlot==1 && !view.revision && Message.Contains(TEXT("inválido")));capture(TEXT("invalido.png"));break;
        case 105:checkFrame(view.revision==1 && view.combat.battle.current_actor=="A3" && !SelectedSlot);break;
        case 113:checkFrame(!closed && view.revision==1 && !SelectedSlot);capture(TEXT("condicao.png"));break;
        case 125:checkFrame(SelectedTarget==TEXT("B1") && view.revision==1);break;
        case 132:checkFrame(SelectedTarget==TEXT("B2") && view.revision==1);capture(TEXT("alvo.png"));break;
        case 140:checkFrame(view.revision==2 && view.automatic && !SelectedSlot);break;
        case 164:checkFrame(!closed && view.revision==2 && view.automatic);break;
        // Back deliberately gives the player half a second before resuming automation.
        case 198:checkFrame(closed && view.revision==3 && view.combat.battle.current_actor=="A2");break;
        case 212:
            checkFrame(view.revision==4 && view.combat.battle.current_actor=="A3" &&
                rpg::presentation::ability_card(view,1).selectable &&
                rpg::presentation::ability_card(view,2).cooldown>0 &&
                rpg::presentation::ability_card(view,3).status=="Silêncio");
            capture(TEXT("recarga.png"));break;
        case 220:checkFrame(!closed && view.revision==4 && SelectedSlot==0);capture(TEXT("silencio.png"));break;
        case 228:
            UE_LOG(LogTemp,Display,TEXT("ABILITY_QA_COMPLETE"));
            FPlatformMisc::RequestExit(false);break;
        }
        const auto target=[&](const char* id){
            for(const auto& region:qaRegions){if(region.id==id && region.label){return region.bounds;}}
            checkFrame(false);return rpg::presentation::Rect{};
        };
        rpg::presentation::Rect hit{};
        if(tick==29 || tick==137 || tick==142){hit=qaCards[1];}
        if((tick>=45 && tick<=70) || tick==87){hit=qaCards[0];}
        if(tick==109 || tick==216){hit=qaCards[2];}
        if(tick==201){hit=target("B1");}
        if(tick==205){hit=qaCards[0];}
        if(tick==94){hit=target("A2");}
        if(tick==101 || tick==122){hit=target("B1");}
        if(tick==129){hit=target("B2");}
        static rpg::presentation::PointerSample sample{};
        sample.down=hit.width>0;
        if(sample.down){sample={true,true,hit.x+hit.width/2,hit.y+hit.height/2};}
        Input=replay.update(sample,{},true,now,{view.revision,static_cast<std::uint8_t>(PopupLines.IsEmpty()?0:1)});
        if(Input.cancelled){Gesture.cancel();}
    }
#endif
    const float mx=static_cast<float>(Input.x),my=static_cast<float>(Input.y);
    const bool pressed=Input.pressed;
    const bool released=Input.released;
    const auto inspectAbility=[&](uint32 slot){
        OpenInfo(TEXT("Detalhes da habilidade"),rpg::presentation::ability_details(view,slot));
        Pointer.cancel_until_release();
    };
    if(auto held=Gesture.hold(now,view.revision)){inspectAbility(*held);}
    const bool abilityRelease=Gesture.active() && released;
    const bool bossTurn=IsKouryshuuScore() && view.automatic && !view.stopped &&
        view.combat.battle.current_actor==std::optional<std::string>("ECO-1");
    if(ScoreDragon.IsValid()){UpdateScoreDragon(now,bossTurn,false);}
    const auto shortSlot=released?Gesture.release(now,view.revision):std::optional<std::uint32_t>{};
    const bool clicked=Input.tap && !abilityRelease;
    const auto inside=[&](float x,float y,float w,float h){return mx>=x && mx<x+w && my>=y && my<y+h;};
    if(!LoboAttack.IsActive() && Flow.accepts_actions(!PopupLines.IsEmpty()) && !Gesture.active() && !Input.down && !Input.tap && !abilityRelease && view.automatic && !view.stopped && now>=NextAutomatic){
        if(SessionIsFelipe && !TutorialActive && !PveActive && !WavesActive && !SequenceActive && !SharedActive &&
            view.combat.battle.current_actor==std::optional<std::string>("ECO-1")){
            const auto& roster=view.combat.battle.fighters;
            const auto aliveAlly=[](const rpg::Fighter& unit){return unit.definition.team==rpg::Team::A && unit.health>0;};
            const auto target=std::ranges::find_if(roster,aliveAlly);
            if(target!=roster.end() && target->definition.id=="FELIPE" &&
                std::ranges::count_if(roster,aliveAlly)==1 && StartLoboAttack("ECO-1","FELIPE",view.revision,true)){return;}
        }
        const auto result=StepActiveBattle();
        if(bossTurn && result.accepted() && result.action.action_context &&
           result.action.action_context->actor=="ECO-1" && !result.action.action_context->target.empty()){
            UpdateScoreDragon(now,false,true);
        }
        ShowActionFeedback(result);
        NextAutomatic=now+0.5;SelectedSlot=0;SelectedTarget.Empty();view=ActiveState();
    }
    const bool classicRules=view.combat.profile==rpg::CombatProfile::Classic;
    const bool running=InspectionMode?view.combat.battle.phase==rpg::Phase::Running:!ActiveFinished() || LoboAttack.IsActive();
    const bool manual=running && !LoboAttack.IsActive() && !view.automatic && !view.stopped && Flow.accepts_actions(!PopupLines.IsEmpty());
    if((SelectedSlot || !SelectedTarget.IsEmpty()) && SelectionRevision!=view.revision){SelectedSlot=0;SelectedTarget.Empty();}
    const auto& currentId=view.combat.battle.current_actor;
    const auto classicActor=std::ranges::find_if(view.combat.battle.fighters,[&](const rpg::Fighter& unit){return currentId==unit.definition.id;});
    const auto special=std::ranges::find_if(view.combat.battle.rules.skills,[&](const rpg::SkillDefinition& skill){
        return currentId==skill.owner && skill.classic_kind==rpg::ClassicSkillKind::Special;
    });
    const bool specialReady=classicRules && classicActor!=view.combat.battle.fighters.end() &&
        classicActor->classic_limit==10000 && special!=view.combat.battle.rules.skills.end();
    auto candidates=ActiveTargets(view,static_cast<std::uint32_t>(SelectedSlot));
    if(SelectedSlot==5 && specialReady){
        for(const auto& unit:view.combat.battle.fighters){
            const bool ally=unit.definition.team==classicActor->definition.team;
            if(unit.health>0 && ((special->target==rpg::TargetRule::Ally && ally) ||
                ((special->target==rpg::TargetRule::Enemy || special->target==rpg::TargetRule::EnemyTeam) && !ally))){
                candidates.push_back(unit.definition.id);
            }
        }
    }
    const auto validTarget=[&](const std::string& id){return std::ranges::find(candidates,id)!=candidates.end();};
    const auto submit=[&](const FString& id){
        if(!classicRules && SelectedSlot==1 && validTarget(TCHAR_TO_UTF8(*id)) &&
            StartLoboAttack(view.combat.battle.current_actor.value_or(""),TCHAR_TO_UTF8(*id),SelectionRevision)){
            SelectedSlot=0;
            SelectedTarget.Empty();
            return;
        }
        const bool useSpecial=SelectedSlot==5 && specialReady;
        const auto result=classicRules?SubmitActiveAction(SelectionRevision,{currentId.value_or(""),
            useSpecial?rpg::ActionType::Skill:rpg::ActionType::Attack,TCHAR_TO_UTF8(*id),useSpecial?special->id:std::string{}}):
            SubmitActiveSlot(SelectionRevision,static_cast<uint32>(SelectedSlot),TCHAR_TO_UTF8(*id));
        ShowActionFeedback(result);
        if(LastActionFeedback.applied){NextAutomatic=now+0.5;}
        UE_LOG(LogTemp, Display, TEXT("VIS_ACTION accepted=%d revision=%llu"),result.accepted()?1:0,static_cast<unsigned long long>(ActiveState().revision));
        if(!LastActionFeedback.retry_target || classicRules){SelectedSlot=0;}SelectedTarget.Empty();
    };
#if WITH_EDITOR
    if(manual && WavesActive && !DraftTitle.IsEmpty() && FParse::Param(FCommandLine::Get(),TEXT("BattleDraftQA"))){
        const auto targets=ActiveTargets(view,1);
        if(!targets.empty()){ShowActionFeedback(SubmitActiveSlot(view.revision,1,targets.front()));return;}
    }
    if(WavesActive && !DraftTitle.IsEmpty() && Waves->finished() && FParse::Param(FCommandLine::Get(),TEXT("BattleDraftQA"))){
        const auto result=Waves->hud();
        UE_LOG(LogTemp,Display,TEXT("BATTLE_DRAFT_FINISHED objective=%d wave=%d"),result.objective_met,static_cast<int32>(result.wave_number));
        FPlatformMisc::RequestExit(false);
    }
    const bool castAttackQA=CastBattleQAActive && FParse::Param(FCommandLine::Get(),TEXT("CastAttackQA"));
    const bool kouryshuuAudioQA=(IsKouryshuuScore() && FParse::Param(FCommandLine::Get(),TEXT("KouryshuuAudioQA"))) ||
        (PveActive && FParse::Param(FCommandLine::Get(),TEXT("PveResultQA")));
    if(SharedActive && FParse::Param(FCommandLine::Get(),TEXT("FrontsQA"))){
        static int32 frames=0,priorBoss=-1;
        const auto par=ActiveShared()->hud();
        const int32 step=par.finished?-2:int32(par.boss_actions);
        if(step!=priorBoss){
            priorBoss=step;frames=0;
            UE_LOG(LogTemp,Display,TEXT("PAR_CHECK boss=%d pulses=%d global=%d next=%s local=%s total=%d hp=%d fronts=%d,%d,%d won=%d"),
                int32(par.boss_actions),int32(par.global_pulses),int32(par.last_boss_global),
                *Label(par.next_local_front.value_or("-")),*Label(par.last_local_front.value_or("-")),
                int32(par.global_actions),int32(par.boss_health),int32(par.fronts[0].allied_actions),
                int32(par.fronts[1].allied_actions),int32(par.fronts[2].allied_actions),int32(par.objective_met));
        }
        ++frames;
        if(frames==2 && step>=0 && step<=2){
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),FString::Printf(TEXT("par-%d.png"),step)),true,false);
        }
        if(par.finished && frames==3){inspectResult=true;}
        if(par.finished && frames==6){
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("final.png")),true,false);
        }
        if(par.finished && frames==10){
            const bool result=!PopupLines.IsEmpty();
            ReturnToHub();
            const bool ok=result && Flow.screen()==rpg::presentation::UiScreen::Location &&
                TerminalNav.labs_open() && TerminalNav.lab_page()==2;
            UE_LOG(LogTemp,Display,TEXT("PAR_RETURN ok=%d"),ok?1:0);
            FPlatformMisc::RequestExitWithStatus(false,ok?0:1);return;
        }
        if(manual && frames>3){
            const auto result=SubmitActiveSlot(view.revision,1,par.boss_id);
            if(!result.accepted()){FPlatformMisc::RequestExitWithStatus(false,1);return;}
            ShowActionFeedback(result);NextAutomatic=now+.25;return;
        }
    }
    if(SequenceActive && FParse::Param(FCommandLine::Get(),TEXT("SequenceQA"))){
        static int32 frames=0,previous=-1;
        const auto seq=ActiveSequence()->hud();
        const int32 step=seq.finished?4:static_cast<int32>(seq.squad_number);
        if(step!=previous){previous=step;frames=0;}
        ++frames;
        if(frames==3){
            UE_LOG(LogTemp,Display,TEXT("SEQ_CHECK step=%d local=%llu total=%llu hp=%lld"),step,
                static_cast<unsigned long long>(seq.local_actions),static_cast<unsigned long long>(seq.global_actions),
                static_cast<long long>(seq.boss_health));
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),FString::Printf(TEXT("seq-%d.png"),step)),true,false);
        }
        if(seq.finished && frames==6){inspectResult=true;}
        if(seq.finished && frames==9){
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("final.png")),true,false);
        }
        if(seq.finished && frames==13){
            const bool result=!PopupLines.IsEmpty();
            ReturnToHub();
            const bool ok=result && Flow.screen()==rpg::presentation::UiScreen::Location &&
                TerminalNav.labs_open() && TerminalNav.lab_page()==1;
            UE_LOG(LogTemp,Display,TEXT("SEQ_RETURN ok=%d"),ok?1:0);
            FPlatformMisc::RequestExitWithStatus(false,ok?0:1);return;
        }
        if(manual && frames>6){
            const auto result=SubmitActiveSlot(view.revision,1,seq.boss_id);
            if(!result.accepted()){FPlatformMisc::RequestExitWithStatus(false,1);return;}
            ShowActionFeedback(result);NextAutomatic=now+.5;return;
        }
    }
    if(manual && (castAttackQA || kouryshuuAudioQA || (!HasActionFeedback && FParse::Param(FCommandLine::Get(),TEXT("LoboAttackQA"))))){
        const auto targets=ActiveTargets(view,1);
        if(!targets.empty()){
            if(kouryshuuAudioQA){
                const auto result=SubmitActiveSlot(view.revision,1,targets.front());
                ShowActionFeedback(result);
                if(result.accepted()){
                    NextAutomatic=now+0.5;
                    return;
                }
            }else if(StartLoboAttack(view.combat.battle.current_actor.value_or(""),targets.front(),view.revision)){return;}
        }
    }
#endif
    const auto buttonFrame=[&](float x,float y,float w,float h,bool enabled,bool selected){
        const bool hovered=enabled && PopupLines.IsEmpty() && inside(x,y,w,h);
        if(Preferences.high_contrast || !classicRules){
            auto fill=enabled?FLinearColor(0.08f,0.20f,0.32f,0.64f):FLinearColor(0.07f,0.10f,0.15f,0.45f);
            if(Preferences.high_contrast){fill=FLinearColor(0.012f,0.035f,0.06f,0.99f);}
            DrawRect(fill,x,y,w,h);
        }
        if(selected || hovered){
            DrawRect(FLinearColor(0.12f,0.47f,0.53f,selected?0.48f:0.24f),x,y,w,h);
        }
        const FLinearColor border=selected || hovered?HubCyan:enabled?
            FLinearColor(0.36f,0.71f,0.79f,0.75f):FLinearColor(0.46f,0.56f,0.63f,0.48f);
        const float stroke=selected || hovered?2.f:1.f;
        DrawLine(x,y,x+w,y,border,stroke);
        DrawLine(x+w,y,x+w,y+h,border,stroke);
        DrawLine(x+w,y+h,x,y+h,border,stroke);
        DrawLine(x,y+h,x,y,border,stroke);
    };
    const auto button=[&](float x,float y,float w,float h,const FString& text,bool enabled){
        buttonFrame(x,y,w,h,enabled,false);
        if(!text.IsEmpty()){
            float tw=0,th=0;
            GetTextSize(text,tw,th);
            const float scale=FMath::Min(1.f,(w-12.f)/FMath::Max(1.f,tw));
            const float ty=y+(h-th*scale)*0.5f;
            DrawText(text,FLinearColor(0.01f,0.02f,0.03f,0.94f),x+7,ty+1,nullptr,scale);
            DrawText(text,FColor::White,x+6,ty,nullptr,scale);
        }
        return clicked && enabled && !LoboAttack.IsActive() && rpg::presentation::pointer_clicked(Input,{x,y,w,h});
    };
    const FString actor=view.combat.battle.current_actor?Label(*view.combat.battle.current_actor):TEXT("-");
    const bool standardHud=!classic && !classicRules && Canvas->SizeX>=320 && Canvas->SizeY>=470;
    const auto& fighters=view.combat.battle.fighters;
    const auto boss=std::ranges::find_if(fighters,[](const rpg::Fighter& fighter){
        return fighter.definition.team==rpg::Team::B && fighter.definition.is_boss;
    });
    const bool bossPanel=!classicRules && boss!=fighters.end();
    const float headerOffset=bossPanel?44.f:0.f;
    const auto fittedText=[&](const FString& line,FLinearColor color,float x,float y,float width,float preferred){
        float measured=0,height=0;
        GetTextSize(line,measured,height,HubBodyFont);
        const float scale=FMath::Clamp(width/FMath::Max(1.f,measured),0.f,preferred);
        DrawText(line,FLinearColor(0.01f,0.02f,0.03f,0.95f),x+1,y+1,HubBodyFont,scale);
        DrawText(line,color,x,y,HubBodyFont,scale);
    };
    // The same absorption order and HP clipping apply to all three HUD surfaces.
    const auto shieldInk=[](rpg::EffectKind kind){
        return kind==rpg::EffectKind::SilverShield?FLinearColor(0.88f,0.81f,1.f):FLinearColor(0.07f,0.59f,1.f);
    };
    const auto shieldBand=[&](const rpg::presentation::ShieldDisplay& shield,float x,float y,float width,float thickness){
        float left=x;
        for(const auto& layer:shield.layers){
            if(layer.points<=0){continue;}
            const float span=width*static_cast<float>(layer.fraction);
            DrawRect(shieldInk(layer.kind),left,y,span,thickness);
            left+=span;
        }
    };
    const auto shieldIcons=[&](const rpg::presentation::ShieldDisplay& shield,float x,float y){
        int32 count=0;
        for(const auto& layer:shield.layers){
            if(layer.points<=0){continue;}
            const bool silver=layer.kind==rpg::EffectKind::SilverShield;
            const float left=x+count*14.f;
            const auto ink=shieldInk(layer.kind);
            DrawRect(FLinearColor(0.01f,0.02f,0.05f,0.87f),left,y,13.f,15.f);
            if(auto* texture=UiTexture(silver?TEXT("ico_status_shield_silver"):TEXT("ico_status_shield_standard"))){
                DrawTexture(texture,left,y,13.f,13.f,0,0,1,1,FLinearColor::White,BLEND_Translucent);
            }else{
                DrawText(silver?TEXT("S"):TEXT("P"),ink,left+3.f,y,nullptr,0.8f);
            }
            DrawRect(ink,left,y+13.f,13.f,2.f);
            if(++count==2){break;}
        }
        return count;
    };
    const auto pveHud=PveActive?std::optional<rpg::presentation::PveHud>{rpg::presentation::pve_hud(ActivePve()->observation())}:std::nullopt;
    const auto sharedHud=SharedActive?std::optional<rpg::presentation::SharedHud>{ActiveShared()->hud()}:std::nullopt;
    const FString sceneTitle=BallStoryBattleActive?FString(TEXT("A Bola Perdida · 1-2")):SharedActive?FString(TEXT("Três frentes · chefe compartilhado")):SequenceActive?FString(TEXT("Equipes sequenciais")):WavesActive?(DraftTitle.IsEmpty()?FString(TEXT("ONDAS LOCAIS / Felipe")):DraftTitle):PveActive?Label(pveHud->mode_label)+TEXT(" / Felipe e ecos"):classic?FString(TEXT("RPG URBANO / Classic lateral arena")):FString(TEXT("Arena · Modo Padrão"));
    const double cueAge=now-CombatCueTime;
    const bool showCue=CombatCueTime>=0 && cueAge>=0 && cueAge<0.72;
    const bool headerCue=showCue && !classicView && !CombatCueActor.empty();
    const bool narrowHeader=Canvas->SizeX<720;
    const bool classicHeader=classicView && !InspectionMode && running;
    if(Preferences.high_contrast){DrawRect(FLinearColor(0.01f,0.02f,0.04f,0.96f),0,headerOffset,Canvas->SizeX,classicHeader?64:58);}
    if((!classicHeader || Canvas->SizeX>=382) && !(narrowHeader && headerCue)){
        const float reserved=classicHeader?310.f:narrowHeader?(classicRules && !InspectionMode?162.f:40.f):350.f;
        fittedText(classicRules && !InspectionMode?FString(TEXT("Modo Clássico")):sceneTitle,FColor::White,20,headerOffset+15.f,Canvas->SizeX-reserved,1.f);
    }
    if(!SequenceActive && !SharedActive && !BallStoryBattleActive && (!classicRules || InspectionMode)){fittedText(FString::Printf(TEXT("Vez de %s · Rodada %llu · Turno %llu · Ações %llu"),*actor,
        static_cast<unsigned long long>(view.combat.battle.round),static_cast<unsigned long long>(view.combat.battle.turn_id),static_cast<unsigned long long>(view.combat.battle.accepted_actions)),FColor::White,20,headerOffset+38.f,Canvas->SizeX-(IsKouryshuuScore()?130.f:40.f),0.88f);}
    if(!headerCue && !BallStoryBattleActive && !narrowHeader && (!classicRules || InspectionMode)){DrawText(classicRules?TEXT("Rules: Classic / Attack + Defense"):TEXT("Equipe · Habilidades"),FColor::Cyan,Canvas->SizeX-320.f,headerOffset+15.f);}
    if(PveActive){
        const auto hud=rpg::presentation::pve_hud(ActivePve()->observation());
        DrawText(Label(hud.objective_label)+TEXT(" — ")+BattleFighterName(hud.boss_id),FColor::Cyan,20,headerOffset+62.f,nullptr,0.85f);
        DrawText(FString::Printf(TEXT("Chefe PV %lld/%lld | Acoes %llu/%llu"),static_cast<long long>(hud.boss_health),static_cast<long long>(hud.boss_max_health),static_cast<unsigned long long>(hud.actions.completed),static_cast<unsigned long long>(hud.actions.goal.value_or(0))),FColor::White,20,headerOffset+82.f,nullptr,0.75f);
        DrawText(Label(hud.status_label),hud.encounter_finished?FColor::Yellow:FColor::White,20,headerOffset+102.f,nullptr,0.8f);
    }
        if(PveActive && SelectedPveLab==rpg::presentation::PveLabKind::Phased){
        const auto observation=ActivePve()->observation();
        DrawText(TEXT("Fase: ")+Label(observation.phase_id.value_or("Inicial")),FColor::Orange,20,headerOffset+122.f,nullptr,0.8f);
    }
    if(PveActive && pveHud->score){
        FString text;
        if(pveHud->boss_turns.goal){text=FString::Printf(TEXT("Chefe %llu/%llu turnos naturais | Score %lld"),static_cast<unsigned long long>(pveHud->boss_turns.completed),static_cast<unsigned long long>(*pveHud->boss_turns.goal),static_cast<long long>(*pveHud->score));}
        else{text=FString::Printf(TEXT("Score %lld — %s"),static_cast<long long>(*pveHud->score),pveHud->encounter_finished?TEXT("consolidado"):TEXT("parcial"));}
        DrawText(text,FColor::Orange,20,headerOffset+122.f,nullptr,0.7f);
    }
    if(BallStoryBattleActive){
        fittedText(TEXT("Elemental do Vento · Nv. 1 · Ar"),FColor::White,20,headerOffset+42.f,Canvas->SizeX-40.f,0.76f);
    }else if(WavesActive || TutorialActive){
        const auto hud=TutorialActive?Tutorial->hud():Waves->hud();
        DrawText(FString::Printf(TEXT("Onda %llu/%llu — %s"),static_cast<unsigned long long>(hud.wave_number),static_cast<unsigned long long>(hud.wave_count),*Label(hud.wave_id)),FColor::Cyan,20,headerOffset+62.f,nullptr,0.85f);
        DrawText(FString::Printf(TEXT("Acoes globais %llu/%llu | Nesta onda %llu"),static_cast<unsigned long long>(hud.global_actions),static_cast<unsigned long long>(hud.global_goal.value_or(0)),static_cast<unsigned long long>(hud.local_actions)),FColor::White,20,headerOffset+82.f,nullptr,0.75f);
        DrawText(Label(hud.status),hud.finished?FColor::Yellow:FColor::White,20,headerOffset+102.f,nullptr,0.8f);
        if(hud.previous_wave){DrawText(TEXT("Transicao de ")+Label(*hud.previous_wave)+TEXT(" — detalhes abaixo"),FColor::Orange,20,headerOffset+122.f,nullptr,0.7f);}
    }
        if(SequenceActive && PopupLines.IsEmpty()){
            const auto hud=ActiveSequence()->hud();
            const auto ally=std::ranges::find_if(fighters,[](const auto& f){return f.definition.team==rpg::Team::A;});
            const FString member=ally==fighters.end()?Label(hud.squad_id):BattleFighterName(ally->definition.id);
            const auto counter=[&](uint64 used,const std::optional<std::uint64_t>& limit){
                return Label(std::to_string(used)+(limit?"/"+std::to_string(*limit):""));
            };
            const float w=FMath::Min(340.f,Canvas->SizeX-32.f),y=headerOffset+38.f;
            DrawRect(FLinearColor(.015f,.035f,.07f,Preferences.high_contrast?.96f:.74f),12,y,w,88);
            DrawRect(FLinearColor(.12f,.84f,.85f),12,y,3,88);
            fittedText(FString::Printf(TEXT("Equipe %d/%d  ·  %s"),int32(hud.squad_number),int32(hud.squad_count),*member),
                FColor::Cyan,22,y+3,w-18,.86f);
            fittedText(TEXT("Ações da equipe ")+counter(hud.local_actions,hud.local_goal)+TEXT("  ·  Total ")+
                counter(hud.global_actions,hud.global_goal),FColor::White,22,y+25,w-18,.75f);
            fittedText(TEXT("PV do chefe ")+counter(hud.boss_health,hud.boss_max_health)+
                (SequencePhased?TEXT("  ·  ")+Label(hud.boss_phase):FString()),FColor::White,22,y+45,w-18,.72f);
            const FString state=hud.finished?Label(hud.status):
                hud.previous_squad && hud.local_actions==0?FString::Printf(TEXT("Troca da equipe %d para %d  ·  PV mantidos"),int32(hud.squad_number)-1,int32(hud.squad_number)):
                TEXT("Vez de ")+actor+(hud.next_squad?FString::Printf(TEXT("  ·  Próxima equipe %d"),int32(hud.squad_number)+1):FString(TEXT("  ·  Última equipe")));
            fittedText(state,FColor::Yellow,22,y+65,w-18,.72f);
    }
    if(sharedHud && PopupLines.IsEmpty()){
        const auto& hud=*sharedHud;
        const float w=FMath::Min(355.f,Canvas->SizeX-32.f),y=headerOffset+38.f;
        DrawRect(FLinearColor(.015f,.035f,.07f,Preferences.high_contrast?.96f:.78f),12,y,w,88);
        DrawRect(FLinearColor(.12f,.84f,.85f),12,y,3,88);
        const FString turn=hud.finished?Label(hud.status):TEXT("Vez de ")+actor+
            (hud.actor_front?TEXT("  ·  ")+Label(*hud.actor_front):FString());
        fittedText(turn,FColor::Cyan,22,y+3,w-18,.84f);
        fittedText(FString::Printf(TEXT("PV únicos %lld/%lld  ·  Ações %llu"),
            static_cast<long long>(hud.boss_health),static_cast<long long>(hud.boss_max_health),
            static_cast<unsigned long long>(hud.global_actions))+
            (hud.global_goal?TEXT("/")+Label(std::to_string(*hud.global_goal)):FString()),FColor::White,22,y+25,w-18,.72f);
        const FString last=hud.last_boss_global?FString(TEXT("Pulso global · todas as frentes vivas")):
            hud.last_local_front?TEXT("Pulso local · ")+Label(*hud.last_local_front):
            FString(SharedGlobalSpecial?TEXT("Especial global habilitado"):TEXT("Pulsos locais alternados"));
        fittedText(last,hud.last_boss_global?FColor::Yellow:FColor::Orange,22,y+45,w-18,.73f);
        fittedText((hud.finished?FString(TEXT("Encerrado")):TEXT("Próximo local: ")+Label(hud.next_local_front.value_or("-")))+
            TEXT("  ·  Ações do chefe: ")+Label(std::to_string(hud.boss_actions)),FColor::White,22,y+65,w-18,.71f);
    }
    if(bossPanel){
        const float width=FMath::Min(600.f,Canvas->SizeX-24.f);
        const float x=(Canvas->SizeX-width)*0.5f,y=4.f;
        const auto health=rpg::presentation::shield_display(*boss);
        const int32 percent=FMath::RoundToInt(100.0*health.health_fraction);
        DrawRect(FLinearColor(0.048f,0.028f,0.052f,Preferences.high_contrast?0.96f:0.67f),x,y,width,40);
        DrawRect(FLinearColor(0.72f,0.27f,0.33f),x,y,3,40);
        fittedText(TEXT("CHEFE  ·  ")+BattleFighterName(boss->definition.id),FLinearColor(1.f,0.76f,0.78f),
            x+12,y+3,width-(health.points?136.f:100.f),0.83f);
        fittedText(FString::Printf(TEXT("HP %d%%"),percent),FLinearColor::White,x+width-86,y+3,76,0.82f);
        DrawRect(FLinearColor(0.12f,0.08f,0.13f),x+12,y+23,width-24,8);
        DrawRect(FLinearColor(0.83f,0.22f,0.31f),x+12,y+23,(width-24)*health.health_fraction,8);
        shieldBand(health,x+12,y+23,width-24,4.f);
        shieldIcons(health,x+width-120,y+4);
    }
    const bool showImpact=showCue && CombatCueImpact && (HubReducedMotion || LoboAttack.IsActive() || cueAge>=0.10) && cueAge<0.42;
    // This short visual advance never moves the root, changes ATB or dispatches actions.
    // Each sample starts at the saved rest offset, including recovery and interruption.
    if(classicView && ClassicLab){
        for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
            if(!it->ActorHasTag(TEXT("RpgPrototypeActor"))){continue;}
            const auto* rest=ClassicRestOffsets.Find(it->Tags[0]);
            auto* body=it->FindComponentByClass<USkeletalMeshComponent>();
            if(!rest || !body){continue;}
            double step=0.0;
            if(!HubReducedMotion && showCue && cueAge<0.44 && CombatCueAction==rpg::ActionType::Attack &&
               it->Tags[0]==FName(*Label(CombatCueActor))){
                const double phase=FMath::Clamp(cueAge/0.44,0.0,1.0);
                step=75.0*FMath::Square(FMath::Sin(PI*phase));
            }
            // The exposed flank can step out around its neighbour. Keep this in
            // team-local space so switching cameras never redirects the animation.
            const double flank=FVector::DotProduct(it->GetActorLocation(),it->GetActorRightVector());
            const FVector stride=flank>150.0?FVector(0.72,0.694,0.0):FVector::ForwardVector;
            body->SetRelativeLocation(*rest+step*stride);
            if(body->ComponentHasTag(TEXT("JackkyMarch"))){
                // Mirror the first weight shift on recovery. Do not accelerate an entire run into 440 ms.
                JackkyMotion::Pose(body,JackkyClips,step>0 ?
                    JackkyMotion::FSample{JackkyMotion::Start,static_cast<float>(step/75.0*0.25)} : JackkyMotion::FSample{});
            }
        }
    }
    TArray<FBox2D> occupied;
    std::vector<rpg::presentation::TargetHitRegion> targetRegions,barMargins;
    const auto pickArenaTarget=[&](const auto& input){
        const auto hit=rpg::presentation::pick_target(input,targetRegions);
        return hit?hit:rpg::presentation::pick_target(input,barMargins);
    };
    const FVector cameraPosition=PlayerOwner->PlayerCameraManager?PlayerOwner->PlayerCameraManager->GetCameraLocation():FVector::ZeroVector;
    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
        if(!IsValid(*it) || !it->Tags.Contains(FName(TEXT("RpgPrototypeActor")))){continue;}
        for(const auto& fighter:view.combat.battle.fighters){
            const FString id=Label(fighter.definition.id);
            if(!it->Tags.Contains(FName(*id))){continue;}
            it->SetActorHiddenInGame(fighter.health<=0);
            it->GetStaticMeshComponent()->SetCollisionEnabled(fighter.health>0?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
            FVector2D screen;
            const bool kouryshuu=it->ActorHasTag(KouryshuuVisualTag);
            FVector worldMarker=AnchorLocation(**it,kouryshuu?FeetSocket:HeadSocket);
            if(classicView && kouryshuu){worldMarker.Z=it->GetComponentsBoundingBox(true).Max.Z;}
            if(!PlayerOwner->ProjectWorldLocationToScreen(worldMarker,screen)){continue;}
            const auto labelPosition=rpg::presentation::viewport_to_canvas(screen.X,screen.Y,CanvasCoordinates);
            if(!labelPosition){continue;}screen=FVector2D(labelPosition->x,labelPosition->y);
            if(fighter.health<=0){continue;}
            const bool active=running && view.combat.battle.current_actor==fighter.definition.id;
            const bool hit=showImpact && CombatCueTargets.Contains(fighter.definition.id);
            const bool targetable=manual && SelectedSlot!=0 && validTarget(fighter.definition.id);
            const bool crowded=ClassicPartySize>=4 && Canvas->SizeX>Canvas->SizeY;
            const float width=FMath::Clamp(Canvas->SizeX*0.10f,34.f,crowded?42.f:88.f);
            const float x=FMath::Clamp(static_cast<float>(screen.X)-width*0.5f,4.f,FMath::Max(4.f,Canvas->SizeX-width-4.f));
            const auto* sprite=fighter.definition.id=="ELEMENTAL_VENTO" && elementalBounds?&*elementalBounds:nullptr;
            const float anchorY=sprite?FMath::Max(headerOffset+65.f,static_cast<float>(sprite->y)-10.f):FMath::Max(headerOffset+52.f,static_cast<float>(screen.Y)-9.f);
            float y=anchorY;
            const bool floatingHealth=!classicRules && (!bossPanel || &fighter!=&*boss);
            const auto shield=rpg::presentation::shield_display(fighter);
            const float iconSpace=shield.points?20.f:2.f;
            if(floatingHealth){
                for(int32 attempt=0;attempt<6;++attempt){
                    y=FMath::Max(headerOffset+52.f,anchorY-attempt*11.f);
                    const FBox2D box(FVector2D(x,y-iconSpace),FVector2D(x+width,y+8));
                    if(!occupied.ContainsByPredicate([&](const FBox2D& other){return box.Intersect(other);})){
                        occupied.Add(box);break;
                    }
                }
                DrawRect(FLinearColor(0.025f,0.034f,0.05f,0.94f),x-1,y-1,width+2,7.f);
                const FLinearColor life=fighter.definition.team==rpg::Team::A?
                    FLinearColor(0.19f,0.89f,0.76f):FLinearColor(0.94f,0.30f,0.45f);
                DrawRect(life,x,y,width*static_cast<float>(shield.health_fraction),5.f);
                if(sprite && fighter.guarding){
                    fittedText(TEXT("Defesa"),FColor(196,231,255),x-2,y-15-iconSpace,72,0.66f);
                }
                shieldBand(shield,x,y,width,2.f);
            }
            if(classicView){
                const bool friendly=fighter.definition.team==rpg::Team::A;
                const float badgeX=static_cast<float>(screen.X)+(friendly && ClassicPartySize>=4?-9.f:0.f), badgeY=anchorY;
                const FLinearColor tint=friendly?FLinearColor(0.1f,0.95f,0.92f):FLinearColor(1.f,0.19f,0.24f);
                // Split wings for allies, closed diamond for enemies. Keep the gold turn arrow above.
                for(int pass=0;pass<2;++pass){
                    const float stroke=pass?2.f:4.f;
                    const FLinearColor ink=pass?tint:FLinearColor::Black;
                    for(float sign:{-1.f,1.f}){
                        DrawLine(badgeX+sign*(friendly?9.f:5.f),badgeY,badgeX,badgeY+5.f,ink,stroke);
                        if(!friendly){DrawLine(badgeX+sign*5.f,badgeY,badgeX,badgeY-5.f,ink,stroke);}
                    }
                }
            }
            if(active || hit){
                const float sx=static_cast<float>(screen.X)+(classicView && fighter.definition.team==rpg::Team::A && ClassicPartySize>=4?-9.f:0.f), sy=(floatingHealth?y:anchorY)-(classicView?10.f:(floatingHealth && shield.points?23.f:4.f));
                const FLinearColor marker=hit?FLinearColor(1.f,0.48f,0.24f):classicRules?
                    FLinearColor(0.93f,0.72f,0.32f):FLinearColor(0.25f,0.93f,0.89f);
                DrawLine(sx-5,sy-5,sx,sy,marker,2.f);
                DrawLine(sx+5,sy-5,sx,sy,marker,2.f);
            }

            int32 effectIndex=floatingHealth?shieldIcons(shield,x,y-20.f):0;
            if(!classicRules){
                for(const auto& status:fighter.statuses){
                    FString effectName;
                    switch(status.kind){
                        case rpg::EffectKind::Bleed:effectName=TEXT("bleed");break;
                        case rpg::EffectKind::Poison:effectName=TEXT("poison");break;
                        case rpg::EffectKind::Silence:effectName=TEXT("silence");break;
                        case rpg::EffectKind::Suppression:effectName=TEXT("suppression");break;
                        case rpg::EffectKind::Freeze:effectName=TEXT("freeze");break;
                        case rpg::EffectKind::Petrify:effectName=TEXT("petrification");break;
                        case rpg::EffectKind::Invincible:
                        case rpg::EffectKind::DebuffImmunity:effectName=TEXT("immunity_invincible");break;
                        default:break;
                    }
                    if(effectName.IsEmpty()){continue;}
                    if(auto* texture=UiTexture(TEXT("ico_status_")+effectName)){
                        DrawTexture(texture,x+effectIndex*14.f,y-20.f,13.f,13.f,0,0,1,1,FLinearColor::White,BLEND_Translucent);
                        if(++effectIndex==3){break;}
                    }
                }
            }

            if(targetable || SelectedSlot==0 || (!classicRules && manual)){
                const double depth=FVector::DistSquared(cameraPosition,it->GetActorLocation());
                if(sprite){targetRegions.push_back({fighter.definition.id,*sprite,depth,false});}
                if(floatingHealth){
                    // Only visible ink gets priority over a body. A padded
                    // touch margin must never steal a neighbour's center.
                    targetRegions.push_back({fighter.definition.id,{x,y-(effectIndex?20.f:4.f),width,effectIndex?29.f:13.f},depth,true});
                    const float touchWidth=FMath::Max(48.f,width);
                    const float touchX=FMath::Clamp(x+(width-touchWidth)*0.5f,0.f,FMath::Max(0.f,Canvas->SizeX-touchWidth));
                    barMargins.push_back({fighter.definition.id,{touchX,y-20.f,touchWidth,48.f},depth,true});
                }
                FVector center,extent;center=it->GetStaticMeshComponent()->Bounds.Origin;extent=it->GetStaticMeshComponent()->Bounds.BoxExtent;
                if(classicView && ClassicLab){
                    if(const auto* body=it->FindComponentByClass<USkeletalMeshComponent>()){
                        center=body->Bounds.Origin;
                        extent.Z=body->Bounds.BoxExtent.Z;
                    }
                }
                double left=1e20,top=1e20,right=-1e20,bottomEdge=-1e20;int projected=0;
                for(int corner=0;corner<8;++corner){
                    FVector2D viewportPoint;
                    const FVector point=center+FVector((corner&1)?extent.X:-extent.X,(corner&2)?extent.Y:-extent.Y,(corner&4)?extent.Z:-extent.Z);
                    if(!PlayerOwner->ProjectWorldLocationToScreen(point,viewportPoint)){continue;}
                    if(const auto mapped=rpg::presentation::viewport_to_canvas(viewportPoint.X,viewportPoint.Y,CanvasCoordinates)){
                        left=std::min(left,mapped->x);right=std::max(right,mapped->x);top=std::min(top,mapped->y);bottomEdge=std::max(bottomEdge,mapped->y);++projected;
                    }
                }
                if(projected==8){const double w=std::max(48.0,right-left),h=std::max(48.0,bottomEdge-top);targetRegions.push_back({fighter.definition.id,{(left+right-w)/2,(top+bottomEdge-h)/2,w,h},depth,false});}
            }
            if(fighter.health>0 && !classicView && (SelectedTarget==id || (classic && targetable && pickArenaTarget(Input)==fighter.definition.id))){
                FString style;FParse::Value(FCommandLine::Get(),TEXT("TargetMarker="),style);
                const int32 segments=style==TEXT("Diamond")?4:28;
                // World-depth lines sit at the model's feet instead of painting over its silhouette.
                FVector center,extent;center=it->GetStaticMeshComponent()->Bounds.Origin;extent=it->GetStaticMeshComponent()->Bounds.BoxExtent;
                const float radius=rpg::presentation::marker_radius(static_cast<float>(extent.X),static_cast<float>(extent.Y));
                const FVector base=AnchorLocation(**it,FeetSocket)+FVector(0,0,1);
                UpdateTargetMarker(base,radius,segments);
            }
        }
    }
#if WITH_EDITOR
    if(!AbilityCaptureDir().IsEmpty()){qaRegions=targetRegions;}
#endif
    if(classicView){
        // Resolve only after collecting all hit regions, using the same picker as the tap.
        auto preview=Input;
        preview.tap=Input.tap || Input.down;
        const auto hovered=SelectedSlot? rpg::presentation::pick_target(preview,targetRegions):std::nullopt;
        const auto focus=hovered?Label(*hovered):showCue && CombatCueTargets.Num()?Label(CombatCueTargets[0]):SelectedTarget;
        if(!focus.IsEmpty()){
            for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
                if(!it->ActorHasTag(TEXT("RpgPrototypeActor")) || !it->ActorHasTag(FName(*focus)) || it->IsHidden()){continue;}
                const auto feet=AnchorLocation(**it,FeetSocket);
                UpdateTargetMarker(feet+FVector(0,0,1),it->ActorHasTag(KouryshuuVisualTag)?95.f:55.f,28);
                FVector2D p;
                if(PlayerOwner->ProjectWorldLocationToScreen(feet,p)){
                    if(const auto uv=rpg::presentation::viewport_to_canvas(p.X,p.Y,CanvasCoordinates)){
                        for(float sign:{-1.f,1.f}){
                            for(float dy:{-1.f,1.f}){
                                DrawLine(uv->x+sign*19,uv->y+dy*11,uv->x+sign*12,uv->y+dy*5,FLinearColor::Black,5.f);
                                DrawLine(uv->x+sign*19,uv->y+dy*11,uv->x+sign*12,uv->y+dy*5,FLinearColor(1.f,0.8f,0.18f),3.f);
                            }
                        }
                    }
                }
                break;
            }
        }
    }
#if WITH_EDITOR
    // A ranged claw trace joins the evaluated hand to the actual PvE cue target.
    const double traceAge=now-DragonImpact;
    if(ScoreDragon.IsValid() && DragonImpact>=0 && traceAge>=0 && traceAge<.28 &&
       !HubReducedMotion && CombatCueActor=="ECO-1" && CombatCueTargets.Num()){
        for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
            if(!it->ActorHasTag(TEXT("RpgPrototypeActor")) ||
               !it->ActorHasTag(FName(*Label(CombatCueTargets[0])))){continue;}
            FVector2D a,b;
            const auto* victim=it->FindComponentByClass<USkeletalMeshComponent>();
            if(!PlayerOwner->ProjectWorldLocationToScreen(ScoreDragon->GetBoneLocation(TEXT("garra_E")),a) ||
               !PlayerOwner->ProjectWorldLocationToScreen(victim?victim->Bounds.Origin:it->GetActorLocation(),b)){break;}
            const auto start=rpg::presentation::viewport_to_canvas(a.X,a.Y,CanvasCoordinates);
            const auto end=rpg::presentation::viewport_to_canvas(b.X,b.Y,CanvasCoordinates);
            if(!start || !end){break;}
            const FVector2D from(start->x,start->y),to(end->x,end->y);
            const auto dir=(to-from).GetSafeNormal();
            const FVector2D side(-dir.Y,dir.X);
            const float fade=1.f-static_cast<float>(traceAge/.28);
            for(int32 claw=-1;claw<=1;++claw){
                FVector2D last=from;
                for(int32 j=1;j<=16;++j){
                    const float t=j/16.f,curve=FMath::Sin(PI*t);
                    const auto point=from+(to-from)*t+side*(curve*(18+claw*9)+t*claw*5);
                    DrawLine(last.X,last.Y,point.X,point.Y,FLinearColor(1,.08,.015,.29f*fade),(3.2f*curve+.6f)*fade);
                    DrawLine(last.X,last.Y,point.X,point.Y,FLinearColor(1,.76,.32,fade),(1.4f*curve+.3f)*fade);
                    last=point;
                }
            }
            break;
        }
    }
#endif
    if(LoboAttack.ImpactTime>=0 && !LoboAttack.DamageLabel.IsEmpty()){
        FVector2D hitPoint;
        if(PlayerOwner->ProjectWorldLocationToScreen(LoboAttack.ImpactAnchor,hitPoint)){
            if(const auto mapped=rpg::presentation::viewport_to_canvas(hitPoint.X,hitPoint.Y,CanvasCoordinates)){
                const float progress=FMath::Clamp(static_cast<float>((now-LoboAttack.ImpactTime)/0.46),0.f,1.f);
                float textWidth=0,textHeight=0;
                GetTextSize(LoboAttack.DamageLabel,textWidth,textHeight,HubBodyFont,1.25f);
                const float x=FMath::Clamp(static_cast<float>(mapped->x)-textWidth*0.5f,8.f,FMath::Max(8.f,Canvas->SizeX-textWidth-8.f));
                const float y=FMath::Max(42.f,static_cast<float>(mapped->y)-22.f-progress*32.f);
                const float alpha=1.f-FMath::Clamp((progress-0.55f)/0.45f,0.f,1.f);
                DrawText(LoboAttack.DamageLabel,FLinearColor(0.02f,0.02f,0.03f,alpha),x+1,y+2,HubBodyFont,1.25f);
                DrawText(LoboAttack.DamageLabel,FLinearColor(1.f,0.64f,0.28f,alpha),x,y,HubBodyFont,1.25f);
            }
        }
    }
#if WITH_EDITOR
    if(InspectionMode && FParse::Param(FCommandLine::Get(),TEXT("MeasureFormations"))){
        static int32 last=INDEX_NONE;
        static int32 stable=0;
        if(last!=InspectionIndex){last=InspectionIndex;stable=0;}
        if(++stable==30){
            int32 count=0,clipped=0,missed=0;
            if(surface.x!=8 || surface.y!=28 || surface.width!=originalSize.X-16 || surface.height!=originalSize.Y-48){++clipped;}
            double low=0,minX=Canvas->SizeX;
            for(const auto& region:targetRegions){
                const auto& r=region.bounds;
                if(!region.label){
                    ++count;
                    low=FMath::Max(low,r.y+r.height);
                    minX=FMath::Min(minX,FMath::Min(r.x,Canvas->SizeX-r.x-r.width));
                    if(r.width<48 || r.height<48 || r.y<58 || r.y+r.height>Canvas->SizeY-187 || r.x<0 || r.x+r.width>Canvas->SizeX){++clipped;}
                }
                rpg::presentation::PointerFrame tap{};
                tap.origin_x=tap.x=r.x+r.width/2; tap.origin_y=tap.y=r.y+r.height/2; tap.tap=true;
                if(pickArenaTarget(tap)!=region.id){++missed;}
            }
            if(static_cast<int32>(barMargins.size())!=count){++missed;}
            UE_LOG(LogTemp,Display,TEXT("FORMATION_QA %s count=%d clipped=%d missed=%d reduced=%d contrast=%d side=%.1f bottom=%.1f"),
                *Label(InspectionFrames[InspectionIndex].id),count,clipped,missed,int(HubReducedMotion),int(Preferences.high_contrast),minX,Canvas->SizeY-low);
        }
    }
#endif
    if(InspectionMode){DrawInspectionControls();return;}
    if(showCue && !CombatCueActor.empty()){
        const bool ended=CombatCueEnded && (HubReducedMotion?!showImpact:cueAge>=0.42);
        const TCHAR* phase=showImpact?TEXT("Impacto"):ended?TEXT("Ação resolvida"):TEXT("Início da ação");
        FString caption=FString(phase)+TEXT(" · ")+Label(CombatCueActor);
        if(CombatCueAction){
            switch(*CombatCueAction){
            case rpg::ActionType::Attack:caption+=TEXT(" · Ataque");break;
            case rpg::ActionType::Guard:caption+=TEXT(" · Guarda");break;
            case rpg::ActionType::Skill:caption+=TEXT(" · Habilidade");break;
            case rpg::ActionType::Skip:caption+=TEXT(" · Passou a vez");break;
            }
        }
        if(showImpact && CombatCueTargets.Num()==1){caption+=TEXT(" → ")+Label(CombatCueTargets[0]);}
        if(showImpact && CombatCueTargets.Num()>1){caption+=FString::Printf(TEXT(" → %d alvos"),CombatCueTargets.Num());}
        const float width=narrowHeader && headerCue?Canvas->SizeX-20.f:FMath::Min(290.f,Canvas->SizeX*0.46f);
        const float x=Canvas->SizeX-width-10.f;
        float textWidth=0,textHeight=0;GetTextSize(caption,textWidth,textHeight);
        const float cueY=classicView?Canvas->SizeY-28.f:headerOffset+12.f;
        DrawRect(FLinearColor(0.025f,0.045f,0.075f,Preferences.high_contrast?0.94f:0.57f),x,cueY,width,25);
        DrawText(caption,showImpact?FColor::Orange:FColor::Cyan,x+6,cueY+4,nullptr,
            FMath::Min(0.85f,(width-12)/FMath::Max(1.f,textWidth)));
    }
    const float bottom=FMath::Max(0.f,Canvas->SizeY-135.f);
    if(!classicRules){
        constexpr int32 bands=12;
        constexpr float bandHeight=135.f/bands;
        for(int32 band=0;band<bands;++band){
            const float alpha=Preferences.high_contrast?0.9f:0.48f*(band+1)/bands;
            DrawRect(FLinearColor(0.022f,0.036f,0.062f,alpha),0,bottom-12+band*bandHeight,Canvas->SizeX,bandHeight);
        }
    }
    if(standardHud){
        const float panelWidth=Canvas->SizeX>=840?Canvas->SizeX-690.f:Canvas->SizeX>=640?118.f:0.f;
        if(panelWidth>0){
            DrawRect(FLinearColor(0.06f,0.12f,0.2f,Preferences.high_contrast?0.98f:0.38f),20,bottom,panelWidth,50);
            auto* portrait=BattlePortrait(actor);
            if(portrait){
                DrawTexture(portrait,24,bottom+5,40,40,0,0,1,1,FLinearColor::White,BLEND_Translucent);
            }
            const float offset=portrait?49.f:9.f;
            fittedText(TEXT("TURNO ATUAL"),FLinearColor(0.35f,0.83f,0.93f),20+offset,bottom+5,panelWidth-offset-5,0.72f);
            fittedText(actor,FLinearColor::White,20+offset,bottom+23,panelWidth-offset-5,0.88f);
        }
    }
    if(!classicRules && running && Canvas->SizeX>=280 &&
       view.combat.battle.rules.timing!=rpg::TimingProfile::FixedRounds){
            std::vector<const rpg::Fighter*> living;
            for(const auto& fighter:fighters){if(fighter.health>0){living.push_back(&fighter);}}
            std::ranges::stable_sort(living,[&](const rpg::Fighter* a,const rpg::Fighter* b){
                const auto& current=view.combat.battle.current_actor;
                if((current==a->definition.id)!=(current==b->definition.id)){return current==a->definition.id;}
                return a->ap>b->ap;
            });
            const float trackWidth=Canvas->SizeX-40.f;
            const int32 count=FMath::Min(static_cast<int32>(living.size()),10);
            const float chipWidth=(trackWidth-42.f)/FMath::Max(1,count);
            DrawRect(FLinearColor(0.035f,0.066f,0.10f,Preferences.high_contrast?0.99f:0.31f),20,bottom+97,trackWidth,24);
            fittedText(classicRules?TEXT("ATB"):TEXT("AP"),FLinearColor(0.39f,0.82f,0.95f),27,bottom+100,32,0.8f);
            for(int32 index=0;index<count;++index){
                const auto& fighter=*living[index];
                const bool active=view.combat.battle.current_actor==fighter.definition.id;
                const float chipX=58.f+index*chipWidth;
                DrawRect(active?FLinearColor(0.07f,0.29f,0.34f,0.60f):FLinearColor(0.09f,0.13f,0.18f,0.34f),
                    chipX,bottom+99,chipWidth-3,20);
                const auto maximum=classicRules?rpg::classic_atb_max:rpg::action_bar_max;
                const float fill=active?1.f:FMath::Clamp(static_cast<float>(fighter.ap)/maximum,0.f,1.f);
                DrawRect(FLinearColor(0.15f,0.21f,0.28f),chipX+3,bottom+114,chipWidth-9,4);
                if(fill>0.f){DrawRect(fill>=1.f?FLinearColor(0.34f,0.94f,0.82f):FLinearColor(0.27f,0.54f,0.79f),chipX+3,bottom+114,(chipWidth-9)*fill,4);}
                fittedText(BattleFighterName(fighter.definition.id),
                    active?FLinearColor(0.59f,1.f,0.97f):FLinearColor::White,chipX+4,bottom+101,chipWidth-10,0.67f);
            }
    }
    if(!classicRules && !standardHud && !classic){
        const float portraitX=Canvas->SizeX-795.f;DrawRect(FLinearColor(0.06f,0.12f,0.2f,Preferences.high_contrast?0.96f:0.38f),portraitX,bottom-20,120,95);
        DrawText(TEXT("ACTIVE UNIT"),FColor::Cyan,portraitX+8,bottom-12);DrawText(actor,FColor::White,portraitX+15,bottom+8,nullptr,2.f);if((actor.Contains(TEXT("FELIPE")) || actor.Contains(TEXT("JOVEM"))) && UiTexture(TEXT("avatar-felipe-v01"))){DrawTexture(UiTexture(TEXT("avatar-felipe-v01")),portraitX,bottom-20,95,95,0,0,1,1,FLinearColor::White,BLEND_Translucent);}else{DrawText(TEXT("Retrato provisório"),FColor::White,portraitX+8,bottom+55);}
    }
    if(classicRules){
        const auto actorIt=std::ranges::find(view.combat.battle.fighters,view.combat.battle.current_actor.value_or(""),[](const rpg::Fighter& f){return f.definition.id;});
        const bool blocked=actorIt!=view.combat.battle.fighters.end() && rpg::incapacitated(*actorIt);
        const auto perform=[&](rpg::ActionType type){
            const auto result=SubmitActiveAction(view.revision,{view.combat.battle.current_actor.value_or(""),type,{},{}});
            ShowActionFeedback(result);if(LastActionFeedback.applied){NextAutomatic=now+0.5;}SelectedSlot=0;SelectedTarget.Empty();
            UE_LOG(LogTemp,Display,TEXT("VIS_CLASSIC_ACTION accepted=%d"),result.accepted()?1:0);
        };
        const bool compact=bUseVerticalStackedClassicView;
        std::vector<const rpg::Fighter*> team;
        for(const auto& fighter:fighters){
            if(fighter.definition.team==rpg::Team::A){team.push_back(&fighter);}
        }
        std::ranges::stable_sort(team,{},[](const auto* fighter){return fighter->definition.formation_slot;});
        const auto panels=rpg::presentation::classic_panels(Canvas->SizeX,Canvas->SizeY,static_cast<int>(team.size()),compact,specialReady);
        const float commandWidth=panels.commands.width,commandHeight=panels.commands.height;
        const float inset=panels.commands.x,commandY=panels.commands.y;
        const float teamX=panels.team.x,teamY=panels.team.y,teamWidth=panels.team.width,teamHeight=panels.team.height;
        constexpr float rowHeight=48.f;
        const FLinearColor panel(0.027f,0.055f,0.085f,0.97f), accent(0.26f,0.76f,0.79f);
        if(Preferences.high_contrast){DrawRect(panel,inset,commandY,commandWidth,commandHeight);}
        DrawRect(accent,inset,commandY,commandWidth,2.f);
        if(Preferences.high_contrast){DrawRect(panel,teamX,teamY,teamWidth,teamHeight);}
        DrawRect(accent,teamX,teamY,teamWidth,2.f);

        const float nameX=teamX+12.f, hpX=teamX+teamWidth*0.31f, spX=teamX+teamWidth*0.53f,
            atbX=teamX+teamWidth*0.70f, limitX=teamX+teamWidth*0.85f;
        const float atbWidth=limitX-atbX-8.f, limitWidth=teamX+teamWidth-12.f-limitX;
        fittedText(TEXT("EQUIPE"),accent,nameX,teamY+8,hpX-nameX-6.f,0.85f);
        fittedText(TEXT("PV"),accent,hpX,teamY+8,spX-hpX-6.f,0.85f);
        fittedText(TEXT("SP"),accent,spX,teamY+8,atbX-spX-6.f,0.85f);
        fittedText(TEXT("LIMITE"),accent,limitX,teamY+8,limitWidth,0.80f);
        fittedText(TEXT("ATB"),accent,atbX,teamY+8,atbWidth,0.85f);
        for(std::size_t index=0;index<team.size();++index){
            const auto& unit=*team[index];
            const bool acting=running && view.combat.battle.current_actor==unit.definition.id;
            const float y=panels.member(static_cast<int>(index)).y;
            const float fill=acting?1.f:FMath::Clamp(static_cast<float>(unit.ap)/rpg::classic_atb_max,0.f,1.f);
            if(acting){
                DrawRect(FLinearColor(0.24f,0.19f,0.09f,Preferences.high_contrast?0.92f:0.44f),teamX+4,y,teamWidth-8,rowHeight-2);
                DrawRect(FLinearColor(0.93f,0.72f,0.32f),teamX+4,y,3,rowHeight-2);
            }
            const auto ink=unit.health>0?FLinearColor::White:FLinearColor(0.55f,0.62f,0.68f);
            const FString fileira=compact?((index%2==0)?TEXT(" [F]"):TEXT(" [R]")):TEXT("");
            const FString name=BattleFighterName(unit.definition.id)+fileira+(unit.guarding?TEXT(" · Guarda"):TEXT(""));
            const auto protection=rpg::presentation::shield_display(unit);
            const int32 badgeCount=shieldIcons(protection,nameX,y+3.f);
            const float nameLeft=nameX+badgeCount*14.f;
            fittedText(name,ink,nameLeft,y+3,hpX-nameLeft-7.f,0.81f);
            fittedText(FString::Printf(TEXT("%lld / %lld"),static_cast<long long>(unit.health),
                static_cast<long long>(unit.definition.max_health)),ink,hpX,y+3,spX-hpX-7.f,0.75f);
            fittedText(FString::Printf(TEXT("%u / %u"),unit.classic_sp,unit.definition.classic_max_sp),ink,spX,y+3,atbX-spX-7.f,0.75f);
            if(compact || protection.points){
                const float hpWidth=spX-hpX-8.f;
                DrawRect(FLinearColor(0.13f,0.22f,0.29f),hpX,y+20,hpWidth,3.f);
                DrawRect(FLinearColor(0.20f,0.85f,0.69f),hpX,y+20,hpWidth*protection.health_fraction,3.f);
                shieldBand(protection,hpX,y+20,hpWidth,1.5f);
            }
            if(compact){
                const float sp=unit.definition.classic_max_sp?static_cast<float>(unit.classic_sp)/unit.definition.classic_max_sp:0.f;
                DrawRect(FLinearColor(0.13f,0.22f,0.29f),spX,y+20,atbX-spX-8.f,3.f);
                DrawRect(FLinearColor(0.37f,0.61f,0.91f),spX,y+20,(atbX-spX-8.f)*sp,3.f);
                fittedText(FString::Printf(TEXT("%u%%"),unit.classic_limit/100),ink,limitX,y-1.f,limitWidth,0.69f);
            }
            const float limitY=y+(compact?17.f:8.f);
            DrawRect(FLinearColor(0.13f,0.22f,0.29f),limitX,limitY,limitWidth,7.f);
            if(unit.classic_limit>0){
                DrawRect(FLinearColor(0.94f,0.70f,0.27f),limitX,limitY,limitWidth*(unit.classic_limit/10000.f),7.f);
            }
            DrawRect(FLinearColor(0.13f,0.22f,0.29f),atbX,y+8,atbWidth,7.f);
            if(unit.health>0 && fill>0.f){DrawRect(fill>=1.f?accent:FLinearColor(0.28f,0.49f,0.69f),atbX,y+8,atbWidth*fill,7.f);}
            if(clicked && PopupLines.IsEmpty() && rpg::presentation::pointer_clicked(Input,panels.member(static_cast<int>(index)))){
                OpenInfo(name,rpg::presentation::effect_details(unit));return;
            }
        }

        fittedText(TEXT("COMANDOS"),accent,inset+12,commandY+7,commandWidth-24,0.85f);
        const TCHAR* commands[]={blocked?TEXT("Passar"):TEXT("Atacar"),TEXT("Habilidades / Magias"),TEXT("Defender"),TEXT("Itens")};
        if(running && !view.stopped){
            if(specialReady){
                const float y=commandY+23.f;
                if(button(inset+8.f,y,commandWidth-16.f,48.f,TEXT("Especial"),manual && !blocked)){
                    SelectedSlot=5;SelectionRevision=view.revision;SelectedTarget.Empty();
                    if(special->target==rpg::TargetRule::Self){submit(Label(*currentId));}
                    else{Message=TEXT("Escolha o alvo do Especial.");}
                    return;
                }
            }
            for(uint32 index=0;index<4;++index){
                const uint32 position=index==0?1:index==1?3:index==2?2:4;
                const auto hitBox=panels.command(index);
                const float x=hitBox.x,y=hitBox.y,width=hitBox.width,height=hitBox.height;
                const bool enabled=position==3 || position==4 || (manual && (!blocked || position==1));
                const bool targeting=position==1 && SelectedSlot==1;
                buttonFrame(x,y,width,height,enabled,targeting);
                fittedText(commands[index],enabled?FLinearColor::White:FLinearColor(0.55f,0.62f,0.68f),x+9,y+(height-17.f)*0.5f,width-18.f,0.9f);
                if(!enabled || !PopupLines.IsEmpty() || !inside(x,y,width,height)){continue;}
                // Items is a menu, not one of the three ability gesture slots.
                if(position==4){
                    if(!clicked || !rpg::presentation::pointer_clicked(Input,hitBox)){continue;}
                }else{
                    if(pressed){Gesture.press(position,now,view.revision);}
                    if(shortSlot!=position){continue;}
                }
                if(position==3){OpenInfo(TEXT("Habilidades e magias"),rpg::presentation::ability_details(view,3));return;}
                if(position==4){OpenInfo(ProbeClassicBagTitle,ProbeClassicInventoryLines());return;}
                if(position==2){perform(rpg::ActionType::Guard);return;}
                if(blocked){perform(rpg::ActionType::Skip);return;}
                SelectedSlot=1;SelectionRevision=view.revision;SelectedTarget.Empty();
                const auto ids=ActiveTargets(view,1);
                if(!classic && !ids.empty()){SelectedTarget=Label(ids.front());}
                Message=classic?TEXT("Escolha um inimigo."):TEXT("Alvo sugerido. Troque ou confirme.");
                return;
            }
        }
    }
    for(const auto& ability:view.abilities){
        const auto card=rpg::presentation::ability_card(view,ability.slot.position);
        const bool ready=manual && card.selectable && (!TutorialActive || Tutorial->allowed_slot(ability.slot.position));
        const float cardStart=Canvas->SizeX>=840?Canvas->SizeX-660.f:Canvas->SizeX>=640?140.f:20.f;
        const float cardWidth=FMath::Max(48.f,(Canvas->SizeX-cardStart-20.f)/3.f-8.f);
        const float x=cardStart+(ability.slot.position-1)*(cardWidth+8.f);
#if WITH_EDITOR
        if(!AbilityCaptureDir().IsEmpty() && ability.slot.position>=1 && ability.slot.position<=3){
            qaCards[ability.slot.position-1]={x,bottom,cardWidth,50};
        }
#endif
        const FString text=FString::Printf(TEXT("A%u · %s"),ability.slot.position,*Label(ability.slot.name));
        button(x,bottom,cardWidth,50,TEXT(""),ready);
        const float iconSize=standardHud?FMath::Clamp(cardWidth*0.29f,22.f,44.f):44.f;
        const bool young=actor.Contains(TEXT("JOVEM"));
        const bool felipe=young || actor.Contains(TEXT("FELIPE"));
        const bool compactCard=cardWidth<146.f;
        const float textOffset=felipe?iconSize+10.f:7.f;
        const bool badgeSpace=card.badge!=rpg::presentation::AbilityBadge::Ready && card.badge!=rpg::presentation::AbilityBadge::Cooldown;
        const float titleSpace=cardWidth-textOffset-(badgeSpace?29.f:5.f);
        const auto title=compactCard?FString::Printf(TEXT("A%u"),ability.slot.position):text;
        fittedText(title,FLinearColor::White,x+textOffset,bottom+5,titleSpace,0.82f);
        FString icon=young?FString::Printf(TEXT("ico_skill_jovem_lobo_a%u"),ability.slot.position):FString::Printf(TEXT("ico_skill_felipe_a%u"),ability.slot.position);
        if(ability.slot.position==2){const auto unit=std::ranges::find(view.combat.battle.fighters,view.combat.battle.current_actor.value_or(""),[](const rpg::Fighter& f){return f.definition.id;});if((VigilFlashActor==actor && now<VigilFlashUntil) || (unit!=view.combat.battle.fighters.end()&&unit->definition.vigil&&unit->vigil_charges>=unit->definition.vigil->max_party_size)){icon+=TEXT("_active");}}
        if(felipe){if(auto* texture=UiTexture(icon)){DrawTexture(texture,x+6,bottom+(50-iconSize)*0.5f,iconSize,iconSize,0,0,1,1,ready?FLinearColor::White:FLinearColor(0.5f,0.5f,0.6f,1.f),BLEND_Translucent);}}
        const FColor color=card.badge==rpg::presentation::AbilityBadge::Passive?FColor(180,130,240):card.badge==rpg::presentation::AbilityBadge::Ready?FColor::Cyan:card.badge==rpg::presentation::AbilityBadge::Unavailable?FColor(180,180,180):FColor(245,158,11);
        const bool selected=ready && SelectedSlot==static_cast<int32>(ability.slot.position);
        const auto status=card.badge==rpg::presentation::AbilityBadge::Cooldown?
            FString::Printf(TEXT("Recarga %d"),card.cooldown):selected?FString(TEXT("Escolha o alvo")):Label(card.status);
        fittedText(status,FLinearColor(color),x+textOffset,bottom+27,cardWidth-textOffset-5.f,0.75f);
        const float cx=x+cardWidth-16,cy=bottom+15;
        if(card.badge==rpg::presentation::AbilityBadge::Locked){
            DrawLine(cx-6,cy-1,cx+6,cy-1,FLinearColor(color),1.5f);DrawLine(cx-6,cy-1,cx-6,cy+7,FLinearColor(color),1.5f);
            DrawLine(cx+6,cy-1,cx+6,cy+7,FLinearColor(color),1.5f);DrawLine(cx-6,cy+7,cx+6,cy+7,FLinearColor(color),1.5f);
            DrawLine(cx-4,cy-1,cx-4,cy-7,FLinearColor(color),1.5f);DrawLine(cx-4,cy-7,cx+4,cy-7,FLinearColor(color),1.5f);DrawLine(cx+4,cy-7,cx+4,cy-1,FLinearColor(color),1.5f);
        }else if(card.badge==rpg::presentation::AbilityBadge::Unavailable){
            for(int i=0;i<20;++i){const float a=2*PI*i/20,b=2*PI*(i+1)/20;DrawLine(cx+7*FMath::Cos(a),cy+7*FMath::Sin(a),cx+7*FMath::Cos(b),cy+7*FMath::Sin(b),FLinearColor(color),1.5f);}
            DrawLine(cx-5,cy+5,cx+5,cy-5,FLinearColor(color),1.5f);
        }else if(card.badge==rpg::presentation::AbilityBadge::Passive){DrawText(TEXT("i"),color,cx-3,cy-9);}
        if(selected){DrawLine(x+2,bottom+2,x+cardWidth-2,bottom+2,FLinearColor::Yellow,2);}
        if(pressed && PopupLines.IsEmpty() && inside(x,bottom,cardWidth,50)){Gesture.press(ability.slot.position,now,view.revision);}
        if(shortSlot==ability.slot.position && inside(x,bottom,cardWidth,50) && PopupLines.IsEmpty()){
            if(!ready){
                if(TutorialActive && !Tutorial->allowed_slot(ability.slot.position)){
                    Message=TEXT("Neste primeiro passo, use A1 — Garra do Asfalto.");
                }else if(!card.selectable){inspectAbility(ability.slot.position);}
                return;
            }
            const auto ids=ActiveTargets(view,ability.slot.position);
            if(ids.empty()){Message=TEXT("Nenhum alvo válido para esta habilidade.");return;}
            SelectedSlot=static_cast<int32>(ability.slot.position);SelectionRevision=view.revision;
            if(!classicRules){
                candidates=ids;
                const bool marked=!SelectedTarget.IsEmpty();
                if(marked && validTarget(TCHAR_TO_UTF8(*SelectedTarget))){
                    const FString target=SelectedTarget;
                    submit(target);
                }else if(ids.size()==1 && (!marked || currentId==ids.front())){
                    submit(Label(ids.front()));
                }else{
                    SelectedTarget.Empty();
                    Message=marked?TEXT("Alvo incompatível. Escolha outro."):TEXT("Escolha o alvo da habilidade.");
                }
                return;
            }
            const bool hadTarget=!SelectedTarget.IsEmpty();
            const bool keepsTarget=hadTarget && !classic && std::ranges::find(ids,TCHAR_TO_UTF8(*SelectedTarget))!=ids.end();
            if(!keepsTarget){
                SelectedTarget.Empty();
                if(!classic && !ids.empty() && (!hadTarget || ids.size()==1)){
                    SelectedTarget=Label(ids.front());
                }
            }
            Message=SelectedTarget.IsEmpty()?TEXT("Escolha um alvo válido."):TEXT("Confirme a ação ou troque o alvo.");
            return;
        }
    }
    if(classicView && PopupLines.IsEmpty() && running &&
       button(FMath::Max(0.f,Canvas->SizeX-288.f),12.f,130.f,48.f,
           FString::Printf(TEXT("Câmera: %s"),ClassicAngleName()),true)){
        CycleClassicAngle();
        Pointer.cancel_until_release();
        return;
    }
    if(HubEnabled && PopupLines.IsEmpty() && button(classicRules?Canvas->SizeX-150.f:20.f,classicRules?12.f:bottom-52,130,48.f,running?TEXT("Pausar / Voltar"):PubQaBattle?TEXT("Voltar ao Pub"):StoryQaBattle?TEXT("Voltar à trilha"):BallStoryBattleActive?TEXT("Voltar ao mapa"):ClassicLab?TEXT("Voltar ao Lab-Exp"):BossGalleryBattle?TEXT("Voltar à vitrine"):TerminalNav.labs_open()?TEXT("Voltar ao Terminal"):TEXT("Voltar ao hub"),true)){if(running){HandleBack();}else{Flow.finish();ReturnToHub();}return;}
    if(IsKouryshuuScore() && running && PopupLines.IsEmpty() &&
       (PlayerOwner->WasInputKeyJustPressed(EKeys::F8) || button(Canvas->SizeX-100.f,48.f,80.f,48.f,TEXT("Áudio"),true))){
        CombatAudioOptions=true;
        Gesture.cancel();Pointer.cancel_until_release();
        return;
    }
    const float messageY=classicRules?Canvas->SizeY-50.f:bottom+51.f;
    const rpg::presentation::Rect messageArea{20,messageY,std::max(48.0,static_cast<double>(Canvas->SizeX)-40-(classicView && showCue?FMath::Min(290.f,Canvas->SizeX*0.46f):0.f)),48};
    const float messageScale=0.75f;float ellipsisWidth=0,ellipsisHeight=0;GetTextSize(TEXT("..."),ellipsisWidth,ellipsisHeight,HubBodyFont);
    const std::string messageText=TCHAR_TO_UTF8(*Message);
    const auto messageLines=rpg::presentation::wrap_text(messageText,std::max(1.0,messageArea.width-26-ellipsisWidth*messageScale),[&](std::string_view text){float width=0,height=0;GetTextSize(Label(std::string(text)),width,height,HubBodyFont);return static_cast<double>(width*messageScale);});
    const FString shortMessage=messageLines.empty()?TEXT(""):Label(messageLines.front())+(messageLines.size()>1?TEXT("..."):TEXT(""));
    FColor messageColor=FColor::White;
    if(HasActionFeedback && messageText==LastActionFeedback.summary){messageColor=LastActionFeedback.tone==rpg::presentation::FeedbackTone::Success?FColor::Cyan:LastActionFeedback.tone==rpg::presentation::FeedbackTone::Error?FColor::Red:FColor::Yellow;}
    if(Preferences.high_contrast){DrawRect(FLinearColor(0.01f,0.02f,0.04f,0.98f),16,messageY,static_cast<float>(messageArea.width)+8,48);}
    DrawText(shortMessage,messageColor,20,messageY+8,HubBodyFont,messageScale);
    DrawText(TEXT("[i]"),FColor::Cyan,static_cast<float>(messageArea.x+messageArea.width-22),messageY+8,HubBodyFont,messageScale);
    if(rpg::presentation::contains(messageArea,Input.x,Input.y)){DrawLine(20,messageY+26,static_cast<float>(messageArea.x+messageArea.width),messageY+26,FLinearColor(0.2f,0.8f,0.9f),1);}
    if(PopupLines.IsEmpty() && rpg::presentation::pointer_clicked(Input,messageArea)){
        std::vector<std::string> lines={"Mensagem atual: "+messageText};
        if(HasActionFeedback){lines.push_back("Ultima tentativa de acao:");lines.insert(lines.end(),LastActionFeedback.details.begin(),LastActionFeedback.details.end());}
        else{lines.push_back("Nenhuma tentativa de acao registrada nesta sessao de tela.");}
        OpenInfo(TEXT("Mensagem / ultima acao"),lines);return;
    }
    if((PveActive || WavesActive || SequenceActive || SharedActive || TutorialActive) && PopupLines.IsEmpty() && (inspectResult || button(160,bottom-52,FMath::Max(48.f,FMath::Min(210.f,Canvas->SizeX-180.f)),48,running?TEXT("Detalhes do encontro"):TEXT("Resultado do encontro"),true))){
        std::vector<std::string> lines;
        if(SharedActive){
            const auto& hud=*sharedHud;
            lines={hud.status,"PV compartilhados: "+std::to_string(hud.boss_health)+"/"+std::to_string(hud.boss_max_health),
                "Total de ações: "+std::to_string(hud.global_actions)+" (chefe: "+std::to_string(hud.boss_actions)+")",
                "Pulsos globais: "+std::to_string(hud.global_pulses)};
            for(const auto& front:hud.fronts){
                lines.push_back(front.id+(front.active?" · ativa":" · eliminada")+" · ações: "+std::to_string(front.allied_actions));
            }
            if(hud.last_local_front){lines.push_back("Último alvo local: "+*hud.last_local_front);}
            if(!hud.finished && hud.next_local_front){lines.push_back("Próximo alvo local: "+*hud.next_local_front);}
            if(SharedGlobalSpecial){lines.push_back("O pulso global mantém a ordem dos alvos locais.");}
        }else if(SequenceActive){
            const auto hud=ActiveSequence()->hud();
            lines={hud.status,"Equipe "+std::to_string(hud.squad_number)+"/"+std::to_string(hud.squad_count),
                "PV do chefe: "+std::to_string(hud.boss_health)+"/"+std::to_string(hud.boss_max_health),
                "Ações da equipe (ambos os lados): "+std::to_string(hud.local_actions),
                "Total do encontro: "+std::to_string(hud.global_actions)+" ações",
                "Os PV do chefe passam de uma equipe para a próxima."};
            if(SequencePhased){lines.push_back("Fase: "+hud.boss_phase);}
            if(!hud.finished && hud.next_squad){lines.push_back("Próxima equipe: "+std::to_string(hud.squad_number+1));}
            if(hud.previous_squad){lines.push_back("Equipe anterior: "+std::to_string(hud.squad_number-1));}
            if(SequencePhased && hud.previous_phase){lines.push_back("Fase anterior: "+*hud.previous_phase);}
        }else if(BallStoryBattleActive){
            const auto hud=Tutorial->hud();
            lines={"A Bola Perdida — Etapa 1-2","Jovem Lobo contra Elemental do Vento","Ações: "+std::to_string(hud.global_actions)};
            if(hud.finished){lines.push_back(hud.objective_met?"Vitória · Selo da Tempestade disponível no inventário.":"Tentativa encerrada.");}
        }else if(WavesActive || TutorialActive){const auto hud=TutorialActive?Tutorial->hud():Waves->hud();lines={hud.status,"Onda "+std::to_string(hud.wave_number)+"/"+std::to_string(hud.wave_count)+": "+hud.wave_id,"Acoes globais: "+std::to_string(hud.global_actions),"Acoes nesta onda: "+std::to_string(hud.local_actions)};
            if(hud.previous_wave){lines.push_back("Transicao anterior: "+*hud.previous_wave+" -> "+hud.wave_id);}
            for(const auto& event:(TutorialActive?Tutorial->transition_events():Waves->transition_events())){if(event.status_kind){lines.push_back(event.target+" | "+rpg::presentation::effect_name(*event.status_kind)+" | "+std::to_string(event.amount));}}
        }else{const auto hud=rpg::presentation::pve_hud(ActivePve()->observation());lines={hud.status_label,"Objetivo: "+hud.objective_label,"Chefe: "+std::string(IsKouryshuuScore()?"Kouryshuu":hud.boss_id),"Acoes: "+std::to_string(hud.actions.completed)};
            for(const auto& phase:ActivePve()->phase_events()){lines.push_back("Transicao aplicada: "+phase.id);}
            if(hud.boss_turns.goal){lines.push_back("Turnos naturais do chefe: "+std::to_string(hud.boss_turns.completed)+"/"+std::to_string(*hud.boss_turns.goal));}
            if(hud.remaining_actions){lines.push_back("Ações restantes: "+std::to_string(*hud.remaining_actions));}
            if(const auto receipt=ActivePve()->receipt()){
                lines.push_back("Recibo: "+receipt->attempt_id);
                lines.push_back("Pontuação final: "+std::to_string(receipt->score));
                lines.push_back(receipt->survived?"Equipe sobreviveu":"Equipe não sobreviveu");
                lines.push_back(receipt->reward_tier?"Faixa de teste: "+*receipt->reward_tier:"Sem faixa de recompensa definida");
            }else if(hud.score){
                lines.push_back("Pontuação parcial: "+std::to_string(*hud.score));
                lines.push_back("Sem recibo nesta tentativa.");
            }
        }
        if(!BallStoryBattleActive){lines.push_back("Teste local · Consultar não concede itens ou créditos.");}
        OpenInfo(BallStoryBattleActive?TEXT("A Bola Perdida"):running?TEXT("Encontro local"):TEXT("Resultado do encontro"),lines);return;
    }    if(!running && !view.progress.completions.empty()){
        const auto& result=view.progress.completions.back();
        if(PopupLines.IsEmpty() && button(20,88,190,48,TEXT("Detalhes do resultado"),true)){
            OpenInfo(TEXT("Resultado do laboratório"),{
                "Tentativa: "+std::to_string(result.attempt),
                "Acoes aceitas: "+std::to_string(result.actions),
                "Recompensa desta tentativa: "+std::to_string(result.credits),
                "Saldo local: "+std::to_string(view.progress.credits),
                result.reason==rpg::EndReason::Elimination?"Encerramento: eliminacao":result.reason==rpg::EndReason::ActionLimit?"Encerramento: limite de acoes":"Encerramento: limite tecnico",
                "Valores provisorios do laboratorio; consultar nao concede recompensa."});return;
        }
    }
    if(!running && !PveActive && !WavesActive && !SequenceActive && !SharedActive){DrawText(view.combat.battle.winner==rpg::Team::A?TEXT("Team A wins"):view.combat.battle.winner==rpg::Team::B?TEXT("Team B wins"):TEXT("Draw"),FColor::Yellow,20,62);}
    if((!running || view.stopped) && PopupLines.IsEmpty() && button(20.f,bottom,100,50,TEXT("Nova tentativa"),true)){
        if(classicView){ClassicAngle.Reset();}
        ResetActiveBattle();Flow.finish();Flow.restart_result();Gesture.cancel();SelectedSlot=0;SelectedTarget.Empty();NextAutomatic=0;Message=TEXT("New attempt.");UE_LOG(LogTemp,Display,TEXT("VIS_RESET"));return;
    }
    if(classicRules && !classic && button(20.f,64.f,130,48.f,TEXT("Confirmar"),
        manual && SelectedSlot!=0 && !SelectedTarget.IsEmpty())){
        submit(SelectedTarget);return;
    }
    if(PopupLines.IsEmpty() && clicked && manual && SelectedSlot){
        if(const auto target=pickArenaTarget(Input)){
            const int32 slot=SelectedSlot;
            if(!classicRules && !validTarget(*target)){
                Message=TEXT("Alvo inválido. Escolha outro.");
                return;
            }
            if(!classicRules || classic || slot==5){
                submit(Label(*target));
            }else{
                SelectedTarget=Label(*target);
                Message=TEXT("Alvo alterado. Confirme quando estiver pronto.");
            }
            UE_LOG(LogTemp,Display,TEXT("VIS_TARGET_SELECTED slot=%d revision=%llu"),slot,static_cast<unsigned long long>(view.revision));
            return;
        }
    }
    if(PopupLines.IsEmpty() && clicked && SelectedSlot==0){
        if(const auto id=pickArenaTarget(Input)){
            const auto fighter=std::ranges::find(fighters,*id,[](const rpg::Fighter& unit){return unit.definition.id;});
            if(fighter!=fighters.end()){
                if(!classicRules && manual && classicActor!=fighters.end() &&
                    fighter->definition.team!=classicActor->definition.team && SelectedTarget!=Label(*id)){
                    SelectedTarget=Label(*id);
                    SelectionRevision=view.revision;
                    Message=TEXT("Alvo marcado. Escolha uma habilidade.");
                    UE_LOG(LogTemp,Display,TEXT("VIS_TARGET_PRESELECTED revision=%llu"),static_cast<unsigned long long>(view.revision));
                    return;
                }
                auto details=rpg::presentation::effect_details(*fighter);
                details.insert(details.begin(),"PV: "+std::to_string(fighter->health)+" / "+std::to_string(fighter->definition.max_health));
                OpenInfo(BattleFighterName(*id),details);
                return;
            }
        }
    }
    if(!PopupLines.IsEmpty()){
        Gesture.cancel();
        if(DrawInfoPanel(PopupTitle,PopupLines,PopupPage)==1){PopupLines.Empty();}
    }
}
void AProbeArenaHUD::DrawInspectionControls()
{
    const auto& frame=InspectionFrames[InspectionIndex];
    bool openDetails=false;
#if WITH_EDITOR
    FString folder;
    if(FParse::Value(FCommandLine::Get(),TEXT("FormationCaptureDir="),folder)){
        static int32 frames=0;
        ++frames;
        if(frames==30){
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(folder,Label(frame.id)+TEXT(".png")),false,false);
        }
        if(frames==36){
            const auto next=InspectionIndex+1;
            if(next>=static_cast<int32>(InspectionFrames.size()) || !InspectionFrames[next].id.starts_with("Formation")){
                FPlatformMisc::RequestExit(false);
            }else{
                InspectionIndex=next; frames=0; RefreshArenaActors();
            }
            return;
        }
    }
    if(FParse::Value(FCommandLine::Get(),TEXT("InspectionCaptureDir="),folder)){
        static int32 frames=0;
        ++frames;
        if(frames==40 || frames==85){
            const FString file=Label(frame.id)+(frames==40?TEXT(".png"):TEXT("-details.png"));
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(folder,file),false,false);
        }
        openDetails=frames==55;
        if(frames==105){FPlatformMisc::RequestExit(false);}
    }
#endif
    if(!PopupLines.IsEmpty()){
        if(DrawInfoPanel(PopupTitle,PopupLines,PopupPage)==1){PopupLines.Empty();}return;
    }
    const bool landscape=Canvas->SizeX>Canvas->SizeY;
    const float footer=landscape?90.f:145.f;
    const float top=FMath::Max(80.f,Canvas->SizeY-footer);
    DrawRect(FLinearColor(0.02f,0.03f,0.05f,0.95f),0,top,Canvas->SizeX,footer);
    const auto heading=FString::Printf(TEXT("Inspeção · somente leitura · %d / %d"),InspectionIndex+1,static_cast<int32>(InspectionFrames.size()));
    DrawText(heading,FColor::Yellow,16,top+8);
    DrawText(Label(frame.id),FColor::White,landscape?264.f:16.f,top+(landscape?8.f:32.f));
    if(!landscape){DrawText(TEXT("Sem comandos de combate, progresso ou recompensa."),FColor::White,16,top+55,nullptr,0.8f);}
    const double width=(Canvas->SizeX-32.0)/3;
    const auto button=[&](int index,const TCHAR* text){
        const rpg::presentation::Rect rect{8+index*(width+8),Canvas->SizeY-56.0,width,48};
        DrawRect(FLinearColor(0.08f,0.20f,0.32f),static_cast<float>(rect.x),static_cast<float>(rect.y),static_cast<float>(rect.width),48);
        DrawText(text,FColor::White,static_cast<float>(rect.x+8),static_cast<float>(rect.y+10));
        return rpg::presentation::pointer_clicked(Input,rect);
    };
    const int32 count=static_cast<int32>(InspectionFrames.size());
    int32 next=InspectionIndex;
    if(button(0,TEXT("Anterior"))){next=(InspectionIndex+count-1)%count;}
    if(button(1,TEXT("Próximo"))){next=(InspectionIndex+1)%count;}
    if(button(2,TEXT("Detalhes")) || openDetails){
        std::vector<std::string> lines=frame.notes;
        const auto focus=std::ranges::find(frame.battle.fighters,frame.focus,[](const rpg::Fighter& f){return f.definition.id;});
        if(focus!=frame.battle.fighters.end()){
            lines.push_back("Foco: "+frame.focus+" | PV "+std::to_string(focus->health)+"/"+std::to_string(focus->definition.max_health));
            const auto details=rpg::presentation::effect_details(*focus);lines.insert(lines.end(),details.begin(),details.end());
        }
        OpenInfo(Label(frame.id),lines);return;
    }
    if(next!=InspectionIndex){InspectionIndex=next;Gesture.cancel();SelectedSlot=0;SelectedTarget.Empty();RefreshArenaActors();}
}

void AProbeArenaHUD::HandleBack()
{
    if(LoboAttack.IsActive()){return;}
    if(TutorialInventoryOpen){
        TutorialInventoryOpen=false;
        Pointer.cancel_until_release();
        return;
    }
    if(RitualFormationMenu && Flow.screen()==rpg::presentation::UiScreen::Location && PopupLines.IsEmpty()){
        RitualFormationMenu=false;Pointer.cancel_until_release();return;
    }
    if(TeamFormationsOpen && Flow.screen()==rpg::presentation::UiScreen::TeamSetup && PopupLines.IsEmpty()){
        TeamFormationsOpen=false;TeamMenuPage=0;Pointer.cancel_until_release();return;
    }
    if(GamesOpen && Flow.screen()==rpg::presentation::UiScreen::Location && PopupLines.IsEmpty()){
        BackFromGames();return;
    }
    if(PubQaOpen && Flow.screen()==rpg::presentation::UiScreen::Location && PopupLines.IsEmpty()){
        BackFromPubQa();return;
    }
    if(AtlasQaOpen && Flow.screen()==rpg::presentation::UiScreen::Location && PopupLines.IsEmpty()){
        BackFromAtlasQa();
        return;
    }
    if(StoryQaOpen && Flow.screen()==rpg::presentation::UiScreen::Location && PopupLines.IsEmpty()){
        BackFromStoryQa();
        return;
    }
    if(Flow.screen()==rpg::presentation::UiScreen::Location && HubPanelRoute==rpg::presentation::HubRoute::Terminal && TerminalNav.labs_open() && PopupLines.IsEmpty()){
        TerminalNav.close_labs();
        Pointer.cancel_until_release();
        return;
    }
    if(Flow.screen()==rpg::presentation::UiScreen::Location && HubPanelRoute==rpg::presentation::HubRoute::Terminal
        && TerminalShortcutOpen && PopupLines.IsEmpty()){
        ToggleTerminalShortcut();
        return;
    }
    BattleMenuPage=0;
    const auto effect=Flow.back(!PopupLines.IsEmpty(),SelectedSlot!=0 || !SelectedTarget.IsEmpty());
    if(effect==rpg::presentation::BackEffect::CloseDetails){PopupLines.Empty();}
    if(effect==rpg::presentation::BackEffect::CancelSelection){SelectedSlot=0;SelectedTarget.Empty();Message=TEXT("Seleção cancelada.");}
    if(Flow.screen()==rpg::presentation::UiScreen::Hub && (ClassicLab || TerminalNav.labs_open() || PveActive || WavesActive || SequenceActive || SharedActive || TutorialActive)){ReturnToHub();}
    Gesture.cancel();Pointer.cancel_until_release();NextAutomatic=GetWorld()->GetTimeSeconds()+0.5;
}
void AProbeArenaHUD::DrawBattleMenu()
{
    const bool confirming=Flow.screen()==rpg::presentation::UiScreen::AbandonConfirm;
    TArray<FString> paragraphs;
    paragraphs.Add(confirming?TEXT("Abandonar encerra esta tentativa sem vitória ou recompensa. O progresso anterior é preservado. Ao entrar em batalha novamente, será iniciada outra tentativa."):TEXT("Batalha pausada. Nenhum comando ou turno automático será executado enquanto este painel estiver aberto."));
    const int32 result=DrawInfoPanel(confirming?TEXT("CONFIRMAR ABANDONO"):TEXT("PAUSA"),paragraphs,BattleMenuPage,true,
        confirming?TEXT("Confirmar abandono"):TEXT("Abandonar tentativa"),confirming?TEXT("Cancelar"):TEXT("Retomar"));
    if(result==1){BattleMenuPage=0;if(confirming){Flow.back(false,false);}else{Flow.resume();}NextAutomatic=GetWorld()->GetTimeSeconds()+0.5;}
    if(result==2){
        if(confirming){if(Flow.confirm_abandon()){if(TutorialActive){Tutorial->abandon();}else if(SharedActive){ActiveShared()->abandon();}else if(SequenceActive){ActiveSequence()->abandon();}else if(WavesActive){Waves->abandon();}else if(PveActive){ActivePve()->abandon();}ReturnToHub();Message=TEXT("Tentativa abandonada sem recompensa.");}}
        else{BattleMenuPage=0;Flow.request_abandon();}
    }
}
