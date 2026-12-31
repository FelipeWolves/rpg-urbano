#include "ProbeArena.h"
#include "rpg/terminal_view.hpp"
#include "ProbeSceneArt.h"
#include "ProbeCastModels.h"
#include "ProbeHubCouriers.h"
#include "ProbeHubStation.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Engine/UserInterfaceSettings.h"
#include "Algo/AnyOf.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/World.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#if WITH_EDITOR
#include "Materials/MaterialInstanceConstant.h"
#include "UnrealClient.h"
#endif
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/Parse.h"
#if PLATFORM_ANDROID
#include "HAL/IConsoleManager.h"
#endif

namespace {
const FVector PlazaOrigin(18000,0,0);
constexpr float HubPortraitFov=57.f;
#if WITH_EDITOR
// Centimetres. Keep the isolated study and the playable backdrop on the same dimensions.
struct FHubScaleStudy {
    FVector Origin{15600,0,0};
    FVector Live{4100,-650,0};
    double Rail() const {return FMath::Min(Height,Roof-1000.);}
    double Track() const {return FMath::Min(3500.,Depth*.5);}
    double Height=2500, Width=25000, Depth=11000, Roof=3500;
    FHubScaleStudy(){
        double metres=0;
        auto read=[&](const TCHAR* key,double& cm){
            if(FParse::Value(FCommandLine::Get(),key,metres) && metres>=10 && metres<=300){cm=100*metres;}
        };
        read(TEXT("HubTerminalWidth="),Width);
        read(TEXT("HubTerminalDepth="),Depth);
        read(TEXT("HubTerminalHeight="),Roof); Roof=FMath::Max(Roof,1500.);
    }
};
bool HubScaleStudy(){
    static const bool enabled=FParse::Param(FCommandLine::Get(),TEXT("HubScaleStudy"));
    return enabled;
}
const FHubScaleStudy& Study(){
    static const FHubScaleStudy model;
    return model;
}
#endif
const FVector HubTrainTrack[]={
    {930,365,378},{865,610,369},{655,835,359},{355,1045,350},{30,1230,342},{-410,1430,334}
};

double HubMoonPhase()
{
    // Mean synodic cycle from the new moon of 2000-01-06 18:14 UTC.
    constexpr double synodicDays=29.530588853;
    const double cycles=(FDateTime::UtcNow()-FDateTime(2000,1,6,18,14)).GetTotalDays()/synodicDays;
    return cycles-FMath::FloorToDouble(cycles);
}

UMaterialInterface* LoadPlazaFinish(const TCHAR* name)
{
    const FString path=FString::Printf(TEXT("/Game/Hub/SceneArt/M_%s_Plaza.M_%s_Plaza"),name,name);
    return LoadObject<UMaterialInterface>(nullptr,*path);
}
struct AmbientSignal {
    FVector position;
    FLinearColor color;
    double period;
};
const AmbientSignal AmbientSignals[]={
    {{520,-1000,325},{0.59f,0.27f,0.90f,1.f},6.5},
    {{900,-550,450},{0.27f,0.72f,0.94f,1.f},8.0},
    {{120,105,220},{0.22f,0.82f,0.66f,1.f},7.2},
    {{385,1010,392},{0.88f,0.52f,0.21f,1.f},9.0},
};
using rpg::presentation::HubArea;
struct DestinationAnchor {
    std::string_view id;
    FVector point;
    HubArea area;
};
const DestinationAnchor DestinationAnchors[]={
    {"terminal",{820,-55,555},HubArea::Center},
    {"library",{955,-890,540},HubArea::Left},
    {"lab-exp",{600,-1130,330},HubArea::Left},
    {"plaza",{-425,-345,175},HubArea::Center},
    {"games",{165,105,225},HubArea::Center},
    {"arena-pvp",{690,825,280},HubArea::Right},
    {"pub",{-160,880,52},HubArea::Right},
};
}

bool BuildHubGeometry(UWorld& world,TFunctionRef<UMaterialInterface*(FLinearColor,float)> finish)
{
    auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if(!cube || !cylinder){return false;}
    auto* stone=finish({0.71f,0.57f,0.39f,1},0.85f);
    auto* pavement=finish({0.38f,0.43f,0.46f,1},0.82f);
    auto* terminal=finish({0.14f,0.29f,0.36f,1},0.34f);
    auto* labMaterial=finish({0.26f,0.15f,0.37f,1},0.55f);
    auto* arenaMaterial=finish({0.38f,0.16f,0.29f,1},0.61f);
    auto* pubMaterial=finish({0.39f,0.21f,0.095f,1},0.75f);
    auto* gamesMaterial=finish({0.08f,0.44f,0.39f,1},0.47f);
    auto* rail=finish({0.24f,0.26f,0.29f,1},0.63f);
    auto* foliage=finish({0.11f,0.32f,0.14f,1},0.88f);
    auto* glass=finish({0.12f,0.33f,0.48f,1},0.22f);
    auto* silver=finish({0.39f,0.47f,0.55f,1},0.42f);
    auto* stoneTrim=finish({0.83f,0.72f,0.53f,1},0.80f);
    auto* tile=finish({0.46f,0.51f,0.54f,1},0.80f);
    auto* tealTrim=finish({0.24f,0.67f,0.64f,1},0.40f);
    auto* labTrim=finish({0.52f,0.32f,0.68f,1},0.54f);
    auto* arenaTrim=finish({0.59f,0.33f,0.43f,1},0.62f);
    auto* pubTrim=finish({0.70f,0.47f,0.22f,1},0.66f);
    auto* darkFrame=finish({0.115f,0.14f,0.19f,1},0.69f);
    UMaterialInterface* current=pavement;
    const auto volume=[&](UStaticMesh* mesh,FVector center,FVector scale,FRotator rotation=FRotator::ZeroRotator){
        auto* actor=world.SpawnActor<AStaticMeshActor>(PlazaOrigin+center,rotation);
        if(!actor){return static_cast<AStaticMeshActor*>(nullptr);}
        auto* component=actor->GetStaticMeshComponent();
        component->SetMobility(EComponentMobility::Movable);
        component->SetStaticMesh(mesh);
        if(current){component->SetMaterial(0,current);}
        component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        actor->SetActorScale3D(scale);
        return actor;
    };
    // The main terrace leaves a lower pocket on the right for the Pub.
    volume(cube,{570,-470,-28},{32,22,0.5});
    volume(cube,{1130,1030,-28},{20.8,8,0.5});
    volume(cube,{-340,1030,-175},{8.6,8,0.5});
    for(int step=0;step<6;++step){
        volume(cube,{70-step*54.0,934,-13-step*24.5},{0.54,3.0,0.2});
    }
    current=terminal;
    volume(cube,{1080,0,230},{3,12,4.6});
    volume(cube,{890,0,460},{1.8,13,0.35});
    for(double y:{-430.,-220.,220.,430.}){
        volume(cube,{900,y,225},{0.45,0.45,4.5});
    }
    current=stone;
    if(!world.IsGameWorld() || !scene_art::Load(TEXT("HubFountain"))){
        volume(cylinder,{-425,-345,35},{2.6,2.6,0.7});
        volume(cylinder,{-425,-345,94},{0.75,0.75,1.18});
        volume(cylinder,{-425,-345,160},{1.5,1.5,0.22});
    }

    volume(cube,{-170,-330,35},{0.6,2,0.65});
    const auto facade=[&](UStaticMesh* mesh,FVector origin,float yaw,FVector local,FVector scale){
        const FRotator rotation(0,yaw,0);
        volume(mesh,origin+rotation.RotateVector(local),scale,rotation);
    };
    const FVector library(1120,-995,0),lab(680,-1230,0),arena(835,935,0);
    facade(cube,library,-35,{0,0,240},{3.5,5.8,4.8});
    facade(cube,library,-35,{-110,0,492},{2.8,6.4,0.38});
    for(double y:{-180.,0.,180.}){
        facade(cylinder,library,-35,{-185,y,213},{0.44,0.44,4.2});
    }
    current=labMaterial;
    facade(cube,lab,-48,{0,0,140},{2.4,4.2,2.8});
    facade(cube,lab,-48,{-121,0,294},{2.8,4.8,0.28});
    current=arenaMaterial;
    facade(cube,arena,42,{0,0,135},{3.5,5.3,2.7});
    facade(cube,arena,42,{-100,0,267},{2.4,5.7,0.18});
    current=gamesMaterial;
    if(!world.IsGameWorld() || !scene_art::Load(TEXT("HubKiosk"))){
        volume(cylinder,{205,105,100},{3.2,4.3,2.0});
        volume(cylinder,{205,105,204},{3.7,4.7,0.3});
    }

    current=pubMaterial;
    volume(cube,{-260,1150,-55},{3.0,3.8,1.9});
    volume(cube,{-290,923,31},{2.6,0.7,0.18});

    // Surface panels give each destination a readable finish from both camera views.
    current=glass;
    for(double y:{-440.,-220.,0.,220.,440.}){
        volume(cube,{924,y,315},{0.10,1.9,2.38});
    }
    current=silver;
    volume(cube,{914,0,194},{0.22,11.0,0.16});
    volume(cube,{914,0,437},{0.22,11.0,0.13});
    for(double y:{-550.,-330.,-110.,110.,330.,550.}){
        volume(cube,{916,y,314},{0.16,0.10,2.39});
    }
    current=darkFrame;
    volume(cube,{923,0,82},{0.16,1.34,1.62});

    current=stoneTrim;
    facade(cube,library,-35,{-176,0,404},{0.18,5.65,0.20});
    facade(cube,library,-35,{-176,0,42},{0.18,5.65,0.18});
    for(double y:{-180.,0.,180.}){
        facade(cylinder,library,-35,{-185,y,412},{0.57,0.57,0.17});
        facade(cylinder,library,-35,{-185,y,16},{0.57,0.57,0.23});
    }
    current=darkFrame;
    facade(cube,library,-35,{-177,0,122},{0.12,1.25,2.02});

    current=labTrim;
    facade(cube,lab,-48,{-125,0,233},{0.14,3.85,0.19});
    facade(cube,lab,-48,{-124,-170,137},{0.12,0.14,1.65});
    facade(cube,lab,-48,{-124,170,137},{0.12,0.14,1.65});
    current=glass;
    facade(cube,lab,-48,{-125,0,134},{0.14,2.65,1.35});

    current=darkFrame;
    facade(cube,arena,42,{-178,0,124},{0.12,4.65,1.8});
    current=arenaTrim;
    for(double y:{-220.,-110.,0.,110.,220.}){
        facade(cube,arena,42,{-186,y,126},{0.10,0.12,1.94});
    }
    facade(cube,arena,42,{-187,0,222},{0.09,4.65,0.13});

    if(!world.IsGameWorld() || !scene_art::Load(TEXT("HubKiosk"))){
        current=tealTrim;
        volume(cylinder,{205,105,181},{3.24,4.34,0.10});
        volume(cylinder,{205,105,37},{3.24,4.34,0.15});
        current=darkFrame;
        volume(cube,{43,105,109},{0.12,1.6,1.22});
    }

    current=pubTrim;
    volume(cube,{-417,1150,-7},{0.16,3.46,0.18});
    volume(cube,{-416,1035,-59},{0.12,0.84,0.66});
    volume(cube,{-416,1265,-59},{0.12,0.84,0.66});
    current=darkFrame;
    volume(cube,{-420,1150,-70},{0.16,0.78,1.22});

    current=tile;
    for(int row=0;row<3;++row){
        for(int col=0;col<5;++col){
            volume(cube,{-575+row*75.0,-495+col*75.0,0},{0.69,0.69,0.08});
        }
    }
    current=stoneTrim;
    if(!world.IsGameWorld() || !scene_art::Load(TEXT("HubFountain"))){
        volume(cylinder,{-425,-345,68},{2.62,2.62,0.09});
        volume(cylinder,{-425,-345,172},{1.52,1.52,0.08});
    }

    // Track turns out of the Terminal and advances toward the near right edge.
    current=rail;
    for(int i=1;i<UE_ARRAY_COUNT(HubTrainTrack);++i){
        const FVector start=HubTrainTrack[i-1],end=HubTrainTrack[i];
        const FVector delta=end-start;
        const FVector midpoint=(start+end)*0.5;
        const FVector lateral=FVector::CrossProduct(FVector::UpVector,delta).GetSafeNormal();
        const FRotator heading=delta.Rotation();
        const double length=(delta.Size()+15.0)/100.0;
        volume(cube,midpoint,{length,1.78,0.56},heading);
        for(double offset:{-41.,41.}){
            current=silver;
            volume(cube,midpoint+lateral*offset+FVector(0,0,33),{length,0.12,0.10},heading);
            current=rail;
        }
        if(i>=2){
            const double base=midpoint.X<100 && midpoint.Y>630?-150.0:0.0;
            volume(cube,{midpoint.X,midpoint.Y,(midpoint.Z+base)*0.5},
                {0.5,0.48,(midpoint.Z-base)/100.0});
        }
    }
    // Lower Terminal annex feeds a separate monorail beam on the left.
    current=terminal;
    volume(cube,{1090,-700,157},{2.8,3.4,3.14});
    volume(cube,{1080,-714,318},{3.0,3.6,0.2});
    current=rail;
    const FVector monorail[]={{1075,-835,316},{1040,-1190,306},{850,-1510,296},{500,-1890,290}};
    for(int i=1;i<UE_ARRAY_COUNT(monorail);++i){
        const FVector delta=monorail[i]-monorail[i-1];
        const FVector midpoint=(monorail[i]+monorail[i-1])*0.5;
        volume(cube,midpoint,{(delta.Size()+14)/100,0.86,0.48},delta.Rotation());
        if(i==2){
            volume(cube,{midpoint.X,midpoint.Y,midpoint.Z*0.5},{0.42,0.42,midpoint.Z/100});
        }
    }
    // Keep the distant facades cooler and less saturated than the plaza.
    current=finish({0.105f,0.15f,0.21f},0.89f);
    for(int i=0;i<7;++i){
        const double height=5.0+(i%3)*1.4;
        const double x=1970.0+(i%2)*140;
        const double y=-1500.0+i*500;
        volume(cube,{x,y,height*50},{2.8,3.1,height});
        volume(cube,{x+24,y,height*100+35},{1.85,2.04,0.70});
    }
    current=foliage;
    for(double y:{-660.,580.}){
        volume(cylinder,{145,y,32},{1.2,1.2,0.64});
        volume(cylinder,{145,y,108},{0.21,0.21,1.5});
        volume(cylinder,{145,y,205},{1.3,1.3,0.85});
    }
    current=finish({0.14f,0.18f,0.23f},0.87f);
    volume(cube,{1600,980,360},{4,5,7.2});
    volume(cube,{1630,980,748},{2.8,3.9,0.56});
    for(int32 index=0;index<UE_ARRAY_COUNT(AmbientSignals);++index){
        const auto& signal=AmbientSignals[index];
        current=finish(signal.color,0.58f);
        if(auto* actor=volume(cube,signal.position,{0.13,0.22,0.14})){
            actor->Tags.Add(FName(*FString::Printf(TEXT("HubSignal_%d"),index)));
        }
    }
    if(auto* light=world.SpawnActor<APointLight>(PlazaOrigin+FVector(100,-450,800),FRotator::ZeroRotator)){
        light->Tags.Add(FName(TEXT("HubAtmosphereLight")));
        if(auto* component=light->FindComponentByClass<UPointLightComponent>()){
            component->SetMobility(EComponentMobility::Movable);
            component->SetIntensity(65000.f);
            component->SetAttenuationRadius(3800.f);
            component->SetCastShadows(false);
        }
    }
    return true;
}
#if WITH_EDITOR
bool BuildEditableHub(UWorld& world)
{
    auto* parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    FLinearColor defaultColor;
    if(!parent || !parent->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")),defaultColor)){
        parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/ArtTools/RenderToTexture/Materials/Debug/M_Emissive_Color.M_Emissive_Color"));
    }
    if(!parent){return false;}
    if(!BuildHubGeometry(world,[&](FLinearColor color,float roughness)->UMaterialInterface*{
        auto* material=NewObject<UMaterialInstanceConstant>(&world);
        material->SetParentEditorOnly(parent);
        material->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Color")),color);
        material->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Roughness")),roughness);
        return material;
    })){return false;}
    for(const auto& anchor:DestinationAnchors){
        auto* point=world.SpawnActor<ATargetPoint>(PlazaOrigin+anchor.point,FRotator::ZeroRotator);
        if(!point){return false;}
        const FString id=UTF8_TO_TCHAR(anchor.id.data());
        point->SetActorLabel(TEXT("Destino - ")+id);
        point->Tags={FName(TEXT("HubDestination")),FName(*id)};
    }
    auto* camera=world.SpawnActor<ACameraActor>(PlazaOrigin+FVector(-760,0,530),FRotator(-12,0,0));
    if(!camera){return false;}
    camera->SetActorLabel(TEXT("Vista de referência do Hub"));
    AddProbePlazaWeatherMarkers(world,PlazaOrigin);
    return true;
}
#endif
namespace {
int32 HubDetailLevel()
{
#if WITH_EDITOR
    static const int32 preview=[]{
        int32 value=2;
        FParse::Value(FCommandLine::Get(),TEXT("HubDetail="),value);
        return FMath::Clamp(value,0,2);
    }();
    return preview;
#elif PLATFORM_ANDROID
    static const auto* effects=IConsoleManager::Get().FindConsoleVariable(TEXT("sg.EffectsQuality"));
    return effects?FMath::Clamp(effects->GetInt(),0,2):1;
#elif PLATFORM_IOS
    return 1;
#else
    return 2;
#endif
}

struct UrbanPlacement
{
    FVector Foot;
    double Yaw=0.0;
};

UInstancedStaticMeshComponent* PlaceUrbanProps(AActor& actor,const TCHAR* name,
    TConstArrayView<UrbanPlacement> positions,UMaterialInstanceDynamic* signal)
{
    const FString path=FString::Printf(TEXT("/Game/Hub/SceneArt/Props/SM_%s.SM_%s"),name,name);
    auto* mesh=LoadObject<UStaticMesh>(nullptr,*path,nullptr,LOAD_NoWarn);
    if(!mesh){return nullptr;}
    auto* group=NewObject<UInstancedStaticMeshComponent>(&actor);
    actor.AddInstanceComponent(group);
    group->SetupAttachment(actor.GetRootComponent());
    group->SetStaticMesh(mesh);
    group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    for(int32 slot=0;slot<mesh->GetStaticMaterials().Num();++slot){
        const auto& material=mesh->GetStaticMaterials()[slot];
#if WITH_EDITOR
        if(FApp::CanEverRender() && material.MaterialInterface){material.MaterialInterface->EnsureIsComplete();}
#endif
        if(signal && material.MaterialSlotName==FName(TEXT("Sinal"))){group->SetMaterial(slot,signal);}
    }
    for(const auto& entry:positions){
        group->AddInstance(FTransform(FRotator(0,entry.Yaw,0),entry.Foot));
    }
    group->RegisterComponent();
    return group;
}

void BuildHubExteriorDetails(UWorld& world,TFunctionRef<UMaterialInterface*(FLinearColor,float)> finish,
    TObjectPtr<UMaterialInstanceDynamic>& fountainWater,TObjectPtr<UMaterialInstanceDynamic>& plazaStone,
    FProbePlazaWeather& plazaWeather,TObjectPtr<UMaterialInstanceDynamic>& urbanSignal,
    TArray<TObjectPtr<UPointLightComponent>>& urbanLights,bool& urbanScale,bool& stationHD)
{
    auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(!cube || !cylinder || !sphere){return;}
    auto* details=world.SpawnActor<AActor>();
    if(!details){return;}
    auto* root=NewObject<USceneComponent>(details);
    details->SetRootComponent(root);
    details->AddInstanceComponent(root);
    root->RegisterComponent();
    details->SetActorLocation(PlazaOrigin);
    plazaWeather.Initialize(*details,*cube,*cylinder,*sphere,finish);
    const auto group=[&](UStaticMesh* mesh,FLinearColor color,float roughness,UMaterialInterface* material=nullptr){
        auto* parts=NewObject<UInstancedStaticMeshComponent>(details);
        details->AddInstanceComponent(parts);
        parts->SetupAttachment(root);
        parts->SetStaticMesh(mesh);
        parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(!material){material=finish(color,roughness);}
        if(material){parts->SetMaterial(0,material);}
        parts->RegisterComponent();
        return parts;
    };
    auto* limestone=group(cube,{0.72f,0.58f,0.41f},0.82f);
    auto* palePavers=group(cube,{0.35f,0.36f,0.35f},0.79f);
    auto* darkPavers=group(cube,{0.285f,0.31f,0.33f},0.85f);
    auto* iron=group(cube,{0.065f,0.085f,0.09f},0.45f);
    auto* brass=group(cube,{0.71f,0.41f,0.12f},0.36f);
    auto* lampGlass=group(cube,{1.f,0.70f,0.34f},0.24f);
    auto* glazing=group(cube,{0.16f,0.32f,0.43f},0.22f);
    auto* oak=group(cube,{0.30f,0.15f,0.073f},0.72f);
    auto* wine=group(cube,{0.36f,0.073f,0.13f},0.91f);
    auto* canvas=group(cube,{0.76f,0.58f,0.33f},0.88f);
    auto* brightLeaves=group(sphere,{0.40f,0.48f,0.11f},0.89f);
    auto* water=group(cylinder,{0.19f,0.53f,0.62f},0.15f);
    const auto put=[](UInstancedStaticMeshComponent* style,FVector point,FVector scale,FRotator rotation={}){
        style->AddInstance(FTransform(rotation,point,scale));
    };
    // Fill the gaps behind the main skyline with a quieter, more distant silhouette.
    auto* distantBuildings=group(cube,{0.17f,0.23f,0.30f},0.94f);
    distantBuildings->SetCastShadow(false);
    for(int32 index=0;index<23;++index){
        const double height=270.0+54.0*((index*7)%5);
        const double x=3360.0+180.0*(index%2);
        const double y=-4950.0+450.0*index;
        put(distantBuildings,{x,y,(height-1100.0)*0.5},{3.2,3.6+0.24*(index%3),(height+1100.0)/100.0});
    }
    const int32 detail=HubDetailLevel();
    // Two cool planes behind the existing city. Setbacks and narrower rooflines leave sky between towers.
    auto* horizon=group(cube,{0.235f,0.32f,0.425f},0.93f);
    auto* windows=group(cube,{0.36f,0.52f,0.64f},0.31f);
    horizon->SetCastShadow(false);
    windows->SetCastShadow(false);
    for(int32 i=-9;i<=9;++i){
        const double y=i*475.0+145.0;
        const double top=770.0+((i+11)*11%7)*74.0;
        const double x=4070.0+(i%2)*210.0;
        put(horizon,{x,y,(top-470.0)*0.5},{3.2,3.35,(top+470.0)/100.});
        if(i%3!=0){put(horizon,{x,y,top+53.0},{2.2,2.4,1.1});}
        if(detail>0 && i%2==0){put(horizon,{x,y+60,top+135.0},{0.1,0.1,2.9});}
    }
    for(int32 i=0;i<7;++i){
        const double x=1970.0+(i%2)*140.0;
        const double y=-1500.0+i*500.0;
        const double top=500+(i%3)*140.0;
        put(distantBuildings,{x+18,y,top+82},{1.38,1.54,.3});
        put(windows,{x-70,y,top+48},{.04,1.84,.16});
        for(int32 floor=0;floor<2+detail;++floor){
            const double z=top-42-floor*56.;
            for(const double side:{-1.,1.}){
                put(windows,{x-141,y+side*75,z},{.04,1.16,.20});
                if(detail>0){put(windows,{x-5,y+side*156,z},{2.58,.04,.20});}
            }
        }
    }
    // The close-up tower belongs to the compact Hub. Retain its exact component ranges.
    const int32 towerFrames=iron->GetInstanceCount();
    const int32 towerWindows=windows->GetInstanceCount();
    const int32 towerBlocks=distantBuildings->GetInstanceCount();
    put(distantBuildings,{1640,980,807},{1.96,2.72,.64});
    put(iron,{1640,980,879},{.08,.08,.86});
    for(int floor=0;floor<4+detail;++floor){
        const double z=684.-floor*58.;
        put(windows,{1398,980,z},{.05,4.62,.25});
        put(windows,{1600,728,z},{3.65,.05,.25});
    }
    for(int bay=-2;bay<=2;++bay){
        put(iron,{1393,980.+bay*108,554},{.10,.12,3.38});
        put(iron,{1600.+bay*87,723,554},{.12,.10,3.38});
    }
    const int32 towerFrameCount=iron->GetInstanceCount()-towerFrames;
    const int32 towerWindowCount=windows->GetInstanceCount()-towerWindows;
    const int32 towerBlockCount=distantBuildings->GetInstanceCount()-towerBlocks;
    // Close the exposed side edges in the wide shot, leaving the lowered Pub terrace clear.
    for(double side:{-1.,1.}){
        for(int i=0;i<8;++i){
            const double x=-540.0+395*i;
            const double y=side*(2230.0+185*(i%3));
            const double top=315.+((i*5)%7)*47.;
            put(horizon,{x,y,(top-1200)*.5},{3.75,3.45,(top+1200.)/100.});
            put(horizon,{x,y,top+34},{2.45,2.23,.75});
            if(i%3==1){put(distantBuildings,{x+28,y,top+108},{1.26,1.48,.78});}
            for(double edge:{-1.,1.}){
                put(distantBuildings,{x+edge*122,y-side*178,top-150},{.14,.11,3.12});
            }
            if(detail>0){
                for(int floor=0;floor<5;++floor){
                    put(windows,{x,y-side*174,top-56-floor*75.},{3.20,.05,.26});
                }
            }
        }
        const double edge=side<0?-1560:1410;
        const double foot=side<0?0:-150;
        const double limit=side<0?1010:415;
        const double middle=side<0?0:-335;
        put(iron,{middle,edge,foot+58},{limit*.02,.12,.09});
        put(limestone,{middle,edge,foot+19},{limit*.02,.31,.42});
        for(int i=-5;i<=5;++i){put(iron,{middle+i*limit*.2,edge,foot+39},{.095,.095,.64});}
    }
    const auto onFacade=[&](UInstancedStaticMeshComponent* style,FVector origin,double yaw,FVector point,FVector scale){
        const FRotator rotation(0,yaw,0);
        put(style,origin+rotation.RotateVector(point),scale,rotation);
    };

    // Replace the central walk with the beveled stone kit, keeping the wider terrace in place.
    auto* stone=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Hub/SceneArt/M_HubPedraPraca.M_HubPedraPraca"),nullptr,LOAD_NoWarn);
    auto* slab=scene_art::Load(TEXT("HubLajePraca"));
    const FBox slabBounds=slab?slab->GetBoundingBox():FBox(ForceInit);
    UInstancedStaticMeshComponent* stonePavers=nullptr;
    FVector slabScale=FVector::OneVector;
    FVector slabTop=FVector::ZeroVector;
    if(stone && slab && slabBounds.GetSize().GetMin()>UE_KINDA_SMALL_NUMBER){
#if WITH_EDITOR
        if(FApp::CanEverRender()){stone->EnsureIsComplete();}
#endif
        plazaStone=UMaterialInstanceDynamic::Create(stone,details);
        stonePavers=group(slab,FLinearColor::White,0.85f,plazaStone.Get());
        slabScale=FVector(106.8,101.4,3.6)/slabBounds.GetSize();
        slabTop=FVector(slabBounds.GetCenter().X,slabBounds.GetCenter().Y,slabBounds.Max.Z)*slabScale;
    }
    int32 refinedTiles=0;
    for(int32 row=-1;row<15;++row){
        for(int32 col=0;col<19;++col){
            const double x=-822+row*111.0;
            const double y=-1452+col*106.0+((row+2)%2)*35.0;
            if((x<138 && y>570) || FVector2D(x+425,y+345).SizeSquared()<FMath::Square(153.0)){continue;}
            // Keep a continuous stone field. On the light profile use detailed slabs on the central avenue only.
            if(stonePavers && (detail>0 || (col>=10 && col<=14))){
                put(stonePavers,FVector(x,y,1.25)-slabTop,slabScale);
                ++refinedTiles;
            }else{
                put((col==9 || col==15)?darkPavers:palePavers,{x,y,-0.5},{1.08,1.02,0.035});
            }
        }
    }
    // Close the staggered end of the avenue at the retaining wall, short of the first step.
    if(stonePavers && detail>0){
        for(int row=-1;row<15;++row){
            const double lastCenter=-1452.+18*106.+((row+2)%2)*35.;
            const double start=lastCenter+55.;
            constexpr double edge=611.;
            const FVector trimScale=FVector(106.8,edge-start,3.6)/slabBounds.GetSize();
            const FVector trimTop=slabTop/slabScale*trimScale;
            put(stonePavers,FVector(-822.+row*111.,(start+edge)*.5,1.25)-trimTop,trimScale);
            ++refinedTiles;
        }
    }
    // Trim the terrace without extending the upper floor over the Pub or the stairwell.
    put(iron,{-1006,-460,-12},{.52,21.9,.22});
    put(brass,{-990,-460,.4},{.043,21.9,.026});
    for(int i=0;i<7;++i){
        const double x=152.+i*107.;
        for(int j=0;j<5;++j){
            const double y=668.+j*105.;
            if(stonePavers && detail>0){
                put(stonePavers,FVector(x,y,1.25)-slabTop,slabScale);
                ++refinedTiles;
            }else{put(darkPavers,{x,y,-.5},{1.045,1.02,.035});}
        }
    }
    // Fit the lower landing without bridging the stairwell or entering the Pub.
    if(stonePavers && detail>0){
        const FVector smallScale=FVector(84.,97.,3.6)/slabBounds.GetSize();
        const FVector smallTop=slabTop/slabScale*smallScale;
        for(int row=0;row<9;++row){
            for(int col=0;col<8;++col){
                const double x=-726.+row*87.,y=680.+col*100.;
                if((col>=3 && row>=3) || (col>=1 && row>=6)){continue;}
                put(stonePavers,FVector(x,y,-148.75)-smallTop,smallScale);
                ++refinedTiles;
            }
        }
    }
    for(int i=0;i<6;++i){
        put(brass,{45-i*54.,934,-2.5-i*24.5},{.035,2.96,.025});
        // Back each tread to the lower landing. Existing walking surfaces and runoff stay in place.
        const double top=-5.0-i*24.5;
        put(darkPavers,{70-i*54.,934,(top-151.)*.5},{.53,2.98,(top+151.)/100.});
    }
    put(darkPavers,{-470,615,-84},{11.2,.25,1.60});
    put(darkPavers,{104,1025,-84},{.25,7.9,1.60});
    put(iron,{-905,616,-114},{2.8,.29,2.18});
    auto* animatedWater=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Hub/SceneArt/M_HubFountain_Water.M_HubFountain_Water"),nullptr,LOAD_NoWarn);
    if(animatedWater){
        fountainWater=UMaterialInstanceDynamic::Create(animatedWater,details);
    }
    auto* fountainFinish=fountainWater?static_cast<UMaterialInterface*>(fountainWater.Get()):LoadPlazaFinish(TEXT("HubFountain"));
    const bool hasFountain=scene_art::Place(*details,scene_art::Load(TEXT("HubFountain")),
        {-425,-345,3},{320,320,250},0.0,fountainFinish);
    if(!hasFountain){fountainWater=nullptr;}
    constexpr double treeLane=-480.0;
    const bool hasRing=hasFountain && plazaStone && scene_art::Place(*details,
        scene_art::Load(TEXT("HubAnelFontePraca")),{-425,-345,0},{388,388,4.2},0.0,plazaStone.Get());
    const bool hasPlanter=plazaStone && scene_art::Place(*details,scene_art::Load(TEXT("HubCanteiroPraca")),
        {145,treeLane,0},{132,132,62},0.0,plazaStone.Get(),1);
    const bool hasGrate=stonePavers && scene_art::Place(*details,scene_art::Load(TEXT("HubGrelhaPraca")),
        {510,-99,0},{36.5,59,2.0});
    if(hasRing){
        for(TActorIterator<AStaticMeshActor> part(&world);part;++part){
            if(part->GetStaticMeshComponent()->GetStaticMesh()!=cube ||
                !part->GetActorScale3D().Equals(FVector(0.69,0.69,0.08),0.002)){continue;}
            const FVector location=part->GetActorLocation()-PlazaOrigin;
            if(FMath::IsNearlyZero(location.Z,0.5) && location.X>=-575.5 && location.X<=-424.5 &&
                location.Y>=-495.5 && location.Y<=-194.5){
                part->SetActorHiddenInGame(true);
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("LOBO_HUB_PLAZA_STONE paving=%d ring=%d planter=%d grate=%d"),
        refinedTiles,hasRing,hasPlanter,hasGrate);
    const bool hasKiosk=scene_art::Place(*details,scene_art::Load(TEXT("HubKiosk")),
        {210,105,3},{394,488,260},0.0,LoadPlazaFinish(TEXT("HubKiosk")));
    if(world.GetMapName().EndsWith(TEXT("EditableHub"))){
        // Older editable maps contain the blockout at these generated positions.
        // Keep hand-placed geometry and hide only matching placeholders during play.
        const FVector fountainParts[]={{-425,-345,35},{-425,-345,94},{-425,-345,160},{-425,-345,68},{-425,-345,172}};
        const FVector kioskParts[]={{205,105,100},{205,105,204},{205,105,181},{205,105,37}};
        const auto at=[&](const AStaticMeshActor& actor,const FVector& point){
            return actor.GetActorLocation().Equals(PlazaOrigin+point,0.5);
        };
        for(TActorIterator<AStaticMeshActor> part(&world);part;++part){
            const UStaticMesh* mesh=part->GetStaticMeshComponent()->GetStaticMesh();
            const bool primitive=mesh==cylinder;
            const bool fountain=hasFountain && primitive && Algo::AnyOf(fountainParts,[&](const FVector& point){return at(**part,point);});
            const bool kiosk=hasKiosk && ((primitive && Algo::AnyOf(kioskParts,[&](const FVector& point){return at(**part,point);})) ||
                (mesh==cube && at(**part,{43,105,109})));
            if(fountain || kiosk){part->SetActorHiddenInGame(true);}
        }
    }
    if(!hasFountain){
        put(water,{-425,-345,70},{2.38,2.38,0.027});
        put(water,{-425,-345,173},{1.39,1.39,0.023});
        for(int32 index=0;index<12;++index){
            const double angle=index*UE_TWO_PI/12.0;
            const FVector radial(FMath::Cos(angle),FMath::Sin(angle),0);
            const FVector center(-425,-345,0);
            put(limestone,center+radial*138+FVector(0,0,28),{0.40,0.66,0.49},FRotator(0,FMath::RadiansToDegrees(angle),0));
            if(index%3==0){put(brightLeaves,center+radial*151+FVector(0,0,48),{0.55,0.55,0.43});}
        }
    }

    const FVector library(1120,-995,0);
    const FRotator libraryAngle(0,-35,0);
    bool hd=false;
#if WITH_EDITOR
    // Local test only. Require a complete import before hiding the previous facade.
    if(!FParse::Param(FCommandLine::Get(),TEXT("HubLibraryLegacy"))){
        auto* mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Hub/BibHD/SM_BibHD_Full.SM_BibHD_Full"),nullptr,LOAD_NoWarn);
        if(mesh && mesh->GetMaterial(0) && mesh->GetMaterial(0)->GetName()==TEXT("M_BibHD")){
            const FVector extent=mesh->GetBoundingBox().GetSize();
            if(extent.GetMin()>UE_KINDA_SMALL_NUMBER){
                const FVector size=extent*(1650./extent.GetMax());
                const bool study=HubScaleStudy();
                if(study || !FParse::Param(FCommandLine::Get(),TEXT("HubCompact"))){
                    const auto& m=Study();
                    const FVector origin=study?m.Origin:m.Live;
                    const FVector book=extent*(m.Height/extent.Z);
                    const double gap=800, left=-gap*.5-book.X*.5, edge=gap*.5;
                    stationHD=!study && !FParse::Param(FCommandLine::Get(),TEXT("HubBlockout")) &&
                        HubStation::Place(*details);
                    const FVector libraryFoot=stationHD ? FVector(HubStation::LibraryX+book.Y*.5,HubStation::LibraryY,0)
                                                        : origin+FVector(book.Y*.5,left,0);
                    hd=scene_art::Place(*details,mesh,libraryFoot,book,90.);
                    if(hd){
                        // Specified by centre on the floor and full dimensions.
                        auto box=[&](auto* style,double x,double y,double z,double d,double w,double h){
                            put(style,origin+FVector(x,y,z+h*.5),FVector(d,w,h)/100.);
                        };
                        urbanScale=!study;
                        if(urbanScale){
                            // Ground behind the existing terrace, clear of the lower Pub.
                            if(!stationHD){box(palePavers,5000,0,-210,16000,58000,205);}
                            if(stationHD){
                                for(int i=towerFrameCount;i>0;--i){iron->RemoveInstance(towerFrames+i-1);}
                                for(int i=towerWindowCount;i>0;--i){windows->RemoveInstance(towerWindows+i-1);}
                                for(int i=towerBlockCount;i>0;--i){distantBuildings->RemoveInstance(towerBlocks+i-1);}
                            }
                            // Leave sight lines above both side streets for the elevated lines.
                            for(auto* layer:{distantBuildings,horizon,windows}){
                                for(int i=layer->GetInstanceCount()-1;i>=0;--i){
                                    FTransform transform;
                                    if(!layer->GetInstanceTransform(i,transform)){continue;}
                                    const FVector at=transform.GetLocation();
                                    if((stationHD && at.Y>1900 && at.X>-800) || at.X>3000 || (at.X>1800 && FMath::Abs(at.Y)<1900) ||
                                       (at.X>500 && at.Y<-1900)){layer->RemoveInstance(i);}
                                }
                            }
                            auto* facadeLight=NewObject<UPointLightComponent>(details);
                            details->AddInstanceComponent(facadeLight);
                            facadeLight->SetupAttachment(root);
                            facadeLight->SetMobility(EComponentMobility::Movable);
                            facadeLight->SetRelativeLocation(libraryFoot+FVector(-book.Y*.5-1450,0,1810));
                            facadeLight->SetCastShadows(false);
                            facadeLight->SetLightColor(FLinearColor(1.f,.71f,.43f));
                            facadeLight->SetAttenuationRadius(3400.f);
                            facadeLight->SetIntensity(230000.f);
                            facadeLight->RegisterComponent();
                            auto* stationLight=NewObject<UPointLightComponent>(details);
                            details->AddInstanceComponent(stationLight);
                            stationLight->SetupAttachment(root);
                            stationLight->SetMobility(EComponentMobility::Movable);
                            stationLight->SetRelativeLocation(stationHD?FVector(HubStation::Front-1950,HubStation::Centre,1850):origin+FVector(-2250,edge+2800,2200));
                            stationLight->SetCastShadows(false);
                            stationLight->SetLightColor(FLinearColor(.37f,.66f,1.f));
                            stationLight->SetAttenuationRadius(4500.f);
                            stationLight->SetIntensity(stationHD?820000.f:460000.f);
                            stationLight->RegisterComponent();
                            if(stationHD){
                                // Broad, non-shadowing washes keep the wings and the side of the library readable.
                                const auto wash=[&](FVector position,FLinearColor tint,float power,float reach){
                                    auto* light=NewObject<UPointLightComponent>(details);
                                    details->AddInstanceComponent(light);
                                    light->SetupAttachment(root);
                                    light->SetMobility(EComponentMobility::Movable);
                                    light->SetRelativeLocation(position);
                                    light->SetCastShadows(false);
                                    light->SetLightColor(tint);
                                    light->SetAttenuationRadius(reach);
                                    light->SetIntensity(power);
                                    light->RegisterComponent();
                                };
                                for(double side:{-1.,1.}){
                                    wash({HubStation::Front-1800,HubStation::Centre+side*3840,1700},
                                         {.98f,.69f,.43f},550000.f,4560.f);
                                }
                                if(HubStation::StudyEnabled()){
                                    for(double x:{6600.,8440.,10500.,12500.,14500.,16600.,18100.}){
                                        wash({x,1650,472},{1.f,.83f,.65f},130000.f,2150.f);
                                    }
                                }
                                wash({4850,-3360,1570},{.51f,.70f,1.f},235000.f,3500.f);
                                wash({7320,11400,2600},{.44f,.68f,1.f},390000.f,5650.f);
                            }
                        }else{
                            box(palePavers,0,0,-50,24000,64000,50);
                        }
                        for(int j=0;study && j<30;++j){
                            box(darkPavers,-300*j,0,0,3,64000,1);
                            box(darkPavers,-4500,(j-15)*600,0,9000,3,1);
                        }
                        if(stationHD){
                            if(!HubStation::StudyEnabled()){
                                HubStation::Tracks(iron,limestone,brass,palePavers);
                                UE_LOG(LogTemp,Display,TEXT("LOBO_TER_HD width=17000 mono=2500 rail=1900"));
                            }
                        }else{
                            const double mid=edge+m.Width*.5;
                            // Keep the guideway behind the library and reserve a full floor above the station.
                            const double rail=m.Rail();
                            const double ceiling=rail+500.;
                            const double track=m.Track();
                            const double tunnel=520.;
                            box(iron,m.Depth*.5,mid,0,m.Depth,m.Width,rail);
                            box(iron,m.Depth*.5,mid,ceiling,m.Depth,m.Width,m.Roof-ceiling);
                            box(iron,(track-tunnel/2)*.5,mid,rail,track-tunnel/2,m.Width,500);
                            box(iron,(track+tunnel/2+m.Depth)*.5,mid,rail,m.Depth-track-tunnel/2,m.Width,500);
                            box(glazing,0,mid,0,40,m.Width,m.Roof);
                            const int bays=FMath::RoundToInt(m.Width/550.);
                            for(int i=0;i<=bays;++i){
                                box(limestone,0,edge+i*m.Width/bays,0,70,33,m.Roof);
                            }
                            const int floors=FMath::Max(1,FMath::RoundToInt(rail/500.));
                            for(int i=1;i<floors;++i){
                                box(palePavers,0,mid,i*rail/floors,80,m.Width,32);
                            }
                            for(double z:{rail,ceiling}){
                                box(brass,0,mid,z-48,100,m.Width,48);
                                box(brass,track,edge,z-48,track*2,60,48);
                            }
                            box(brass,0,mid,m.Roof-95,140,m.Width,95);
                            box(iron,-40,edge+FMath::Min(2550.,m.Width*.5),0,100,940,450);
                            box(brass,-185,edge+FMath::Min(2550.,m.Width*.5),450,380,1150,40);
                            box(palePavers,track,edge-5400,rail-125,420,10800,125);
                            for(int i=0;i<6;++i){box(iron,track,-650-i*1800,0,190,170,rail-125);}
                            for(int i=0;study && i<3;++i){
                                const double car=edge-800-i*1600;
                                box(canvas,track,car,rail,330,1560,350);
                                for(int k=0;k<5;++k){box(iron,track-166,car+600-k*300,rail+140,10,222,140);}
                            }
                            UE_LOG(LogTemp,Display,TEXT("LOBO_STATION rail_cm=%.0f upper_cm=%.0f roof_cm=%.0f"),rail,ceiling,m.Roof);
                            UE_LOG(LogTemp,Display,TEXT("LOBO_SCALE_STUDY library=%s terminal_cm=%.0fx%.0fx%.0f"),*book.ToString(),m.Width,m.Depth,m.Roof);
                        }
                    }
                }else{
                    hd=scene_art::Place(*details,mesh,{1640,-1215,0},size,75.);
                }
                if(hd){
                    UE_LOG(LogTemp,Display,TEXT("LOBO_LIBRARY_HD cm=%s"),*((study || urbanScale)?extent*(Study().Height/extent.Z):size).ToString());
                    // Suppress only the original library primitives, including the saved map.
                    for(TActorIterator<AStaticMeshActor> it(&world);it;++it){
                        UStaticMesh* shape=it->GetStaticMeshComponent()->GetStaticMesh();
                        const FVector pos=it->GetActorLocation()-PlazaOrigin;
                        if(stationHD && shape==cube && HubStation::OldPiece(pos,MakeArrayView(HubTrainTrack))){
                            it->SetActorHiddenInGame(true);
                            continue;
                        }
                        if(urbanScale && shape==cube && pos.X>=1970 && pos.X<=2134 && FMath::Abs(pos.Y)<=1500 && pos.Z>200){
                            it->SetActorHiddenInGame(true);
                        }
                        const FVector p=libraryAngle.UnrotateVector(pos-library);
                        if(FMath::Abs(p.Y)>181 || p.Z<10 || p.Z>500){continue;}
                        if((shape==cylinder && FMath::Abs(p.X+185)<1) ||
                           (shape==cube && (FMath::Abs(p.X)<1 || FMath::Abs(p.X+110)<1 || FMath::Abs(p.X+176.5)<1))){
                            it->SetActorHiddenInGame(true);
                        }
                    }
                }
            }
        }
    }
#endif
    const bool hasLibraryFacade=hd || scene_art::Place(*details,scene_art::Load(TEXT("HubLibraryFacade")),
        library+libraryAngle.RotateVector(FVector(-247,0,37)),{133,625,470},145,LoadPlazaFinish(TEXT("HubLibraryFacade")));
    if(hasFountain && hasKiosk && hasLibraryFacade){
        UE_LOG(LogTemp,Display,TEXT("HUB_SCENE_ART_READY"));
    }
    if(!hasLibraryFacade){
        for(const double y:{-228.0,228.0}){
            onFacade(wine,library,-35,{-194,y,277},{0.07,0.54,2.27});
            onFacade(brass,library,-35,{-200,y,385},{0.12,0.68,0.045});
            onFacade(brass,library,-35,{-200,y,168},{0.08,0.55,0.037});
        }
    }

    if(!hd){
        for(int32 level=0;level<5;++level){
            onFacade(limestone,library,-35,{-198-level*24.0,0,49-level*10.0},{0.40,5.65+level*0.16,0.14});
        }
    }
    if(!hasLibraryFacade){
        for(const double y:{-164.0,164.0}){
            put(limestone,library+FRotator(0,-35,0).RotateVector(FVector(-171,y,492)),{0.19,3.75,0.19},
                FRotator(0,-35,FMath::Sign(y)*22));
        }
    }

    auto* fabric=group(cube,{.26f,.035f,.55f},.94f);
    fabric->SetCastShadow(false);
    const FVector lintel=stationHD ? FVector(HubStation::LibraryX-20,HubStation::LibraryY,1240) : urbanScale ? FVector(3970,-3816,1290) : hd ? FVector(1152,-1084,500) : library+libraryAngle.RotateVector(FVector(-345,0,413));
    plazaWeather.BindLibraryBanners(*fabric,FTransform(urbanScale ? FRotator::ZeroRotator : hd ? FRotator(0,-15,0) : libraryAngle,lintel));
    for(double side:{-1.,1.}){
        if(!hd){
            onFacade(brass,library,-35,{-345,side*225,417},{.09,.90,.085});
            onFacade(iron,library,-35,{-290,side*225,417},{1.13,.08,.082});
            onFacade(iron,library,-35,{-229,side*298,270},{.14,.14,3.62});
        }
        // Paired triangular braces at the lab and the entrance of the arena.
        onFacade(iron,{680,-1230,0},-48,{-164,side*174,166},{.18,.20,2.4});
        onFacade(brass,{680,-1230,0},-48,{-177,side*174,252},{.12,.32,.12});
        onFacade(iron,{835,935,0},42,{-208,side*229,132},{.22,.32,2.55});
    }
    if(!hd){
        // Winged crest in relief, built from the same instanced brass as the station.
        const auto relief=[&](double y0,double z0,double y1,double z1,double thickness){
            const FVector a=library+libraryAngle.RotateVector(FVector(-332,y0,z0));
            const FVector b=library+libraryAngle.RotateVector(FVector(-332,y1,z1));
            put(brass,(a+b)*0.5,{((a-b).Size()+2)/100.,.07,thickness/100.},(b-a).Rotation());
        };
        onFacade(iron,library,-35,{-321,0,449},{.1,2.04,.73});
        for(double side:{-1.,1.}){
            relief(0,425,side*21,455,6);
            relief(side*21,455,side*18,474,6);
            relief(side*18,474,side*7,461,6);
            relief(side*7,461,0,461,6);
            for(int feather=0;feather<3;++feather){
                relief(side*29,456-10*feather,side*(94-15*feather),473-15*feather,5);
            }
        }
    }

    if(!stationHD){
        const auto terminalPart=[&](const TCHAR* name,FVector foot,FVector size,double yaw=0.0){
            const FString path=FString::Printf(TEXT("/Game/Hub/TerminalKit/SM_%s.SM_%s"),name,name);
            auto* mesh=LoadObject<UStaticMesh>(nullptr,*path);
            if(!mesh){return false;}

            const FBox bounds=mesh->GetBoundingBox();
            const FVector extent=bounds.GetSize();
            if(extent.GetMin()<=UE_KINDA_SMALL_NUMBER){return false;}

            const FVector scale=size/extent;
            const FRotator rotation(0,yaw,0);
            const FVector pivot(bounds.GetCenter().X,bounds.GetCenter().Y,bounds.Min.Z);
            auto* part=NewObject<UStaticMeshComponent>(details);
            details->AddInstanceComponent(part);
            part->SetupAttachment(root);
            part->SetStaticMesh(mesh);
            part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            part->SetRelativeTransform(FTransform(rotation,foot-rotation.RotateVector(pivot*scale),scale));
            part->RegisterComponent();
            return true;
        };

        const bool hasFacade=terminalPart(TEXT("Facade"),{855,0,1},{170,350,414},180);
        const bool hasCanopy=terminalPart(TEXT("Canopy"),{813,0,407},{178,550,72});
        const bool hasWestWindow=terminalPart(TEXT("Window"),{877,-353,158},{293,22,240},90);
        const bool hasEastWindow=terminalPart(TEXT("Window"),{877,353,158},{293,22,240},90);
        const bool hasBench=terminalPart(TEXT("Bench"),{730,352,1},{79,182,177},180);
        if(hasFacade && hasCanopy && hasWestWindow && hasEastWindow && hasBench){
            UE_LOG(LogTemp,Display,TEXT("HUB_TERMINAL_KIT_READY"));
        }

        // Keep the original details where the new modules do not cover the terminal.
        for(int32 bay=-5;bay<=5;++bay){
            const double y=bay*100.0;
            const bool coveredByWindow=(bay<=-2 && bay>=-5 && hasWestWindow) ||
                (bay>=2 && bay<=5 && hasEastWindow);
            const bool coveredByFacade=FMath::Abs(bay)<=1 && hasFacade;
            if(!coveredByWindow && !coveredByFacade){
                if(bay!=0){put(glazing,{908,y,296},{0.058,0.91,2.20});}
                put(iron,{897,y+48,298},{0.11,0.038,2.39});
            }
            if(!hasCanopy || FMath::Abs(bay)>=3){
                put(oak,{864,y,445},{1.12,0.93,0.075});
                if(bay%2==0){put(lampGlass,{844,y,437},{0.13,0.20,0.06});}
            }
        }
        if(!hasWestWindow || !hasEastWindow){
            put(iron,{892,0,297},{0.1,11.02,0.045});
        }
        if(!hasFacade){put(brass,{887,0,409},{0.095,6.70,0.055});}

        // Follow the actual pier centres so the arch faces meet even where the rail bends.
        for(int32 i=2;i<UE_ARRAY_COUNT(HubTrainTrack)-1;++i){
            const FVector a=(HubTrainTrack[i-1]+HubTrainTrack[i])*0.5;
            const FVector b=(HubTrainTrack[i]+HubTrainTrack[i+1])*0.5;
            const double yaw=(b-a).Rotation().Yaw;
            const double radius=FVector::Dist2D(a,b)*0.5-16;
            const int32 stones=detail==0?7:11;
            const auto archPoint=[&](double p){
                const double u=.5-.5*FMath::Cos(UE_PI*p);
                return FMath::Lerp(a,b,0.5+((u-0.5)*2*radius/FVector::Dist2D(a,b)))+
                    FVector(0,0,-144+105*FMath::Sin(UE_PI*p));
            };
            for(int32 k=0;k<stones;++k){
                const auto left=archPoint(double(k)/stones),right=archPoint(double(k+1)/stones);
                const auto delta=right-left;
                put(k==stones/2?brass:limestone,(right+left)*0.5,{(delta.Size()+1.)/100.,.74,.27},delta.Rotation());
            }
            put(limestone,a-FVector(0,0,151),{.72,.82,.19},FRotator(0,yaw,0));
            put(iron,(a+b)*.5-FVector(0,0,29),{(b-a).Size()/100.,1.82,.06},(b-a).Rotation());
        }
        // Ribbed iron-and-glass fanlight above the central canopy.
        const FVector spring(845,0,478);
        constexpr int32 bays=12;
        for(int32 k=0;k<bays;++k){
            const double theta=UE_PI*(k+.5)/bays;
            const double y=177*FMath::Cos(theta),h=114*FMath::Sin(theta);
            const FVector tip=spring+FVector(0,y,h);
            put(glazing,spring+FVector(0,y,h*.5),{.18,.47*FMath::Sin(theta),h/100.});
            const FVector tangent(0,-177*FMath::Sin(theta),114*FMath::Cos(theta));
            put(iron,tip,{tangent.Size()*UE_PI/bays/100.+.02,.25,.109},tangent.Rotation());
            if(k%2==0){
                const FVector start=spring+FVector(-12,0,0),end=tip-FVector(12,0,0);
                put(brass,(start+end)*.5,{(end-start).Size()/100.,.043,.043},(end-start).Rotation());
            }
        }
        put(iron,{821,0,480},{.27,11.8,.10});
        put(brass,{804,0,485},{.055,11.85,.038});
        for(double side:{-1.,1.}){
            for(int bay=0;bay<4;++bay){
                const double y=side*(204.0+bay*94);
                put(iron,{857,y,294},{.15,.075,2.69});
                put(brass,{852,y,420},{.26,.20,.14});
            }
            put(iron,{857,side*348,331},{.16,3.35,.058});
            put(brass,{844,side*349,151},{.26,3.26,.068});
        }
    }
    // Fabric canopy and grouped windows give the lower Pub a distinct front.
    for(int32 panel=0;panel<12;++panel){
        const double y=1028+panel*22.0;
        put(panel%2==0?wine:canvas,{-447,y,23},{0.66,0.215,0.07},FRotator(20,0,0));
        put(panel%2==0?wine:canvas,{-478,y,6},{0.045,0.212,0.14});
    }
    // Warm panes remain readable even when the device budget disables local terrace lights.
    UMaterialInstanceDynamic* pubGlow=nullptr;
    if(auto* tint=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Hub/SceneArt/M_HubRainLight.M_HubRainLight"),nullptr,LOAD_NoWarn)){
        pubGlow=UMaterialInstanceDynamic::Create(tint,details);
        pubGlow->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.95f,.42f,.095f));
        pubGlow->SetScalarParameterValue(TEXT("Alpha"),.50f);
    }
    auto* amber=group(cube,{.93f,.46f,.10f},.23f,pubGlow);
    amber->SetCastShadow(false);
    for(const double y:{1037.0,1263.0}){
        put(lampGlass,{-424,y,-57},{0.045,0.72,0.52});
        put(amber,{-427,y,-57},{.012,.68,.49});
        put(iron,{-431,y,-57},{0.065,0.06,0.62});
        put(iron,{-432,y,-56},{0.065,0.73,0.051});
    }

    for(double side:{-1.,1.}){
        put(oak,{-431,1150.+side*42.,-75},{.12,.08,1.43});
        put(brass,{-438,1150.+side*37.,-73},{.023,.021,1.36});
        put(amber,{-432,1150.+side*15.,-43},{.018,.25,.35});
    }
    put(brass,{-436,1176,-82},{.086,.047,.17});
    put(amber,{-453,1150,2},{.09,2.53,.045});
    put(limestone,{-440,1150,-143},{.54,1.02,.12});

    // The stair-facing wall is visible before the front door on the right wing.
    put(oak,{-260,953,19},{3.06,.16,.30});
    put(brass,{-260,943,6},{3.09,.07,.055});
    put(iron,{-260,953,-130},{3.02,.15,.37});
    for(double x:{-360.,-260.,-160.}){
        put(oak,{x,954,-52},{.86,.14,.91});
        put(lampGlass,{x,945,-52},{.71,.055,.74});
        put(amber,{x,941,-52},{.68,.012,.71});
        put(iron,{x,940,-52},{.048,.055,.80});
        put(iron,{x,940,-38},{.79,.055,.048});
        put(brass,{x,939,-95},{.91,.18,.06});
    }

    struct TreePlacement {
        FVector foot;
        FVector size;
        double yaw;
    };
    const TreePlacement trees[]={
        {{145,treeLane,62},{295,305,356},28},
        {{145,580,62},{289,304,338},-132},
        {{-703,-965,0},{328,359,443},96},
        {{455,-765,0},{318,286,381},-54},
        {{490,670,0},{340,280,395},154},
        {{330,1262,0},{298,323,373},-19}
    };
    auto* treeMesh=scene_art::Load(TEXT("HubPracaArvore"));
    const FBox treeBounds=treeMesh?treeMesh->GetBoundingBox():FBox(ForceInit);
    if(treeMesh && treeBounds.GetSize().GetMin()>UE_KINDA_SMALL_NUMBER){
#if WITH_EDITOR
        if(FApp::CanEverRender()){
            for(const auto& slot:treeMesh->GetStaticMaterials()){
                if(auto* material=slot.MaterialInterface.Get()){material->EnsureIsComplete();}
            }
        }
#endif
        auto* instances=NewObject<UInstancedStaticMeshComponent>(details);
        details->AddInstanceComponent(instances);
        instances->SetupAttachment(root);
        instances->SetStaticMesh(treeMesh);
        instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        const FVector pivot(treeBounds.GetCenter().X,treeBounds.GetCenter().Y,treeBounds.Min.Z);
        for(const auto& tree:trees){
            const FVector scale=tree.size/treeBounds.GetSize();
            const FRotator rotation(0,tree.yaw,0);
            put(instances,tree.foot-rotation.RotateVector(pivot*scale),scale,rotation);
        }
        instances->RegisterComponent();
        plazaWeather.BindTrees(*instances);
        // Older maps contain cylinders for the two trees that sit in planters.
        for(TActorIterator<AStaticMeshActor> part(&world);part;++part){
            if(part->GetStaticMeshComponent()->GetStaticMesh()!=cylinder){continue;}
            const FVector position=part->GetActorLocation()-PlazaOrigin;
            if(position.Equals(FVector(145,-660,32),0.5)){
                if(hasPlanter){part->SetActorHiddenInGame(true);}
                else{part->SetActorLocation(PlazaOrigin+FVector(145,treeLane,32));}
            }
            for(const double y:{-660.0,580.0}){
                if(position.Equals(FVector(145,y,108),0.5) || position.Equals(FVector(145,y,205),0.5)){
                    part->SetActorHiddenInGame(true);
                    break;
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("HUB_PLAZA_TREES_READY count=%d"),instances->GetInstanceCount());
    }else{
        auto* bark=group(cylinder,{0.22f,0.13f,0.07f},0.92f);
        auto* leaves=group(sphere,{0.22f,0.36f,0.085f},0.88f);
        for(const auto& tree:trees){plazaWeather.AddLeafSource(tree.foot);}
        for(const auto& tree:MakeArrayView(trees).RightChop(2)){
            put(bark,tree.foot+FVector(0,0,117),{0.32,0.32,2.35});
            for(int32 crown=0;crown<7;++crown){
                const double angle=crown*UE_TWO_PI/7.0;
                const FVector offset(FMath::Cos(angle)*76,FMath::Sin(angle)*76,231+(crown%3)*28.0);
                put(crown%3==0?brightLeaves:leaves,tree.foot+offset,{1.52,1.41,1.24});
            }
        }
    }
    if(auto* emissive=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Hub/SceneArt/Props/M_HubUrbanoSinal.M_HubUrbanoSinal"),nullptr,LOAD_NoWarn)){
        urbanSignal=UMaterialInstanceDynamic::Create(emissive,details);
    }
    auto* neon=group(cube,{.04f,.71f,.84f},.26f,urbanSignal.Get());
    neon->SetCastShadow(false);
    for(double side:{-1.,1.}){
        onFacade(neon,{835,935,0},42,{-221,side*229,157},{.045,.071,1.88});
        onFacade(neon,{680,-1230,0},-48,{-178,side*174,132},{.045,.055,1.58});
    }
    onFacade(neon,{835,935,0},42,{-222,0,251},{.055,4.60,.061});
    onFacade(brass,{680,-1230,0},-48,{-208,0,295},{.06,4.72,.077});
    UE_LOG(LogTemp,Display,TEXT("LOBO_HUB_CITY detail=%d banners=%d horizon=%d glass=%d neon=%d"),
        detail,fabric->GetInstanceCount(),horizon->GetInstanceCount(),windows->GetInstanceCount(),neon->GetInstanceCount());
#if WITH_EDITOR
    if(stationHD){
        HubStation::District(palePavers,darkPavers,limestone,brass,horizon,windows,neon,amber,stonePavers,slabScale,slabTop,detail);
    }else if(urbanScale){
        const auto& m=Study();
        const int litBays=FMath::RoundToInt(m.Width/550.);
        const double span=m.Width/litBays;
        const double rail=m.Rail();
        const int levels=FMath::Max(1,FMath::RoundToInt(rail/500.));
        for(int i=0;i<litBays;++i){
            const double y=400+(i+.5)*span;
            put(neon,m.Live+FVector(-31,y,rail+110),{.045,span*.008,.23});
            for(int j=0;j<levels;++j){
                if((i*5+j*3)%7<3){
                    put((i+j)%2?amber:neon,m.Live+FVector(-28,y,(j+.65)*rail/levels),{.04,span*.006,.58});
                }
            }
        }
    }
#endif
    // Reuse the light budget of the existing signs. Narrow panes leave most of the skyline dark.
    for(int floor=0;!stationHD && floor<3+detail;++floor){
        const double z=684.-floor*58.;
        put(neon,{1393,926.+(floor%3)*108,z},{.03,.62,.085});
        put(neon,{1556.+(floor%2)*87,723,z},{.54,.03,.085});
    }
    for(int i=0;!urbanScale && i<7;++i){
        const double x=1970.0+(i%2)*140.0;
        const double y=-1500.0+i*500.0;
        const double top=500+(i%3)*140.0;
        for(int k=0;k<2+detail;++k){
            const double z=top-42-k*56.;
            if((k+i)%3!=0){put(neon,{x-144,y+(i%2?70:-70)+k*11,z},{.023,.48,.086});}
            if(detail>0){put(neon,{x+39-k*25.,y+(y>0?-159.:159.),z},{.56,.025,.096});}
        }
    }
    for(double side:{-1.,1.}){
        for(int i=0;i<8;++i){
            const double x=-540.0+395*i;
            if((urbanScale && side<0 && x>500) || (stationHD && side>0)){continue;}
            const double y=side*(2052.+185*(i%3));
            const double top=315.+((i*5)%7)*47.;
            for(int k=0;k<1+detail;++k){
                put(neon,{x-90+(i*37+k*79)%170,y,top-56-k*75.},{.55,.028,.09});
            }
        }
    }
    const UrbanPlacement lamps[]={{{-710,-555,0}},{{305,-1020,-3}},{{386,562,-3}},{{-420,886,-150}}};
    const UrbanPlacement benches[]={{{-170,-330,1.25},88},{{280,-730,-3},-20},{{194,1180,-3},-6}};
    const UrbanPlacement rails[]={{{110,728,-3},0},{{215,1080,-3},0},{{885,1270,-3},0}};
    const UrbanPlacement corner[]={{{463,728,-3},0}};
    const UrbanPlacement signs[]={{{659,-225,1.25},-90},{{734,-982,-3},-73}};
    const UrbanPlacement boxes[]={{{455,-1285,-3},-55},{{-415,1312,-150},-92}};
    const UrbanPlacement planters[]={{{-165,-606,-3},0},{{668,-770,-3},-28},{{573,706,-3},-12}};
    const UrbanPlacement trim[]={{{-578,-345,15},90},{{29,93,43},90},{{925,-931,410},55}};
    const auto place=[&](const TCHAR* name,TConstArrayView<UrbanPlacement> points){
        return PlaceUrbanProps(*details,name,points,urbanSignal.Get())!=nullptr;
    };
    if(stationHD){
        const UrbanPlacement streetLamps[]={
            {{221,1630,0}},{{221,2630,0}},{{1315,2090,0}},{{2785,2090,0}},
            {{1320,-2230,0}},{{1320,-3820,0}},{{2920,-2230,0}},{{2920,-3820,0}}};
        const UrbanPlacement streetBeds[]={
            {{220,1810,0},90},{{220,2460,0},90},{{220,2970,0},90},{{1070,2120,0}},
            {{1555,2120,0}},{{2545,2120,0}},{{3030,2120,0}},{{1540,-2250,0}},{{1540,-3830,0}}};
        place(TEXT("HubPosteUrbano"),streetLamps);
        place(TEXT("HubFloreiraUrbana"),streetBeds);
    }
    const bool hasLamps=place(TEXT("HubPosteUrbano"),lamps);
    const bool hasBenches=place(TEXT("HubBancoPraca"),benches);
    const bool hasRails=place(TEXT("HubGuardaCorpo"),rails);
    const bool hasCorner=place(TEXT("HubGuardaCorpoCanto"),corner);
    const bool hasSigns=place(TEXT("HubTotemTerminal"),signs);
    const bool hasBoxes=place(TEXT("HubCaixaUrbana"),boxes);
    const bool hasPlanters=place(TEXT("HubFloreiraUrbana"),planters);
    const bool hasTrim=place(TEXT("HubFrisoUrbano"),MakeArrayView(trim,urbanScale?2:3));
    if(hasBenches){
        for(TActorIterator<AStaticMeshActor> part(&world);part;++part){
            if(part->GetStaticMeshComponent()->GetStaticMesh()==cube &&
                part->GetActorLocation().Equals(PlazaOrigin+FVector(-170,-330,35),0.5) &&
                part->GetActorScale3D().Equals(FVector(0.6,2,0.65),0.002)){
                part->SetActorHiddenInGame(true);
                break;
            }
        }
    }
    const auto practical=[&](FVector location,FLinearColor color,float radius){
        auto* light=NewObject<UPointLightComponent>(details);
        details->AddInstanceComponent(light);
        light->SetupAttachment(root);
        light->SetMobility(EComponentMobility::Movable);
        light->SetRelativeLocation(location);
        light->SetCastShadows(false);
        light->SetLightColor(color);
        light->SetAttenuationRadius(radius);
        light->SetIntensity(0.f);
        light->RegisterComponent();
        urbanLights.Add(light);
    };
    if(hasLamps){
        for(const auto& lamp:lamps){
            const bool terrace=lamp.Foot.Z < -100.;
            // Share one warm spill across the side and the threshold instead of adding a light.
            const FVector spill=terrace?FVector(-65,12,150):FVector(0,0,219);
            practical(lamp.Foot+spill,FLinearColor(1.f,0.61f,0.28f),terrace?525.f:315.f);
        }
    }else{
        for(const auto& lamp:lamps){
            put(iron,lamp.Foot+FVector(0,0,90),{0.11,0.11,1.8});
            put(lampGlass,lamp.Foot+FVector(0,0,191),{0.21,0.21,0.30});
        }
    }
    if(hasSigns){practical({871,-150,166},FLinearColor(0.08f,0.66f,0.86f),285.f);}
    UE_LOG(LogTemp,Display,TEXT("LOBO_HUB_URBAN lamps=%d benches=%d rails=%d corner=%d signs=%d boxes=%d planters=%d trim=%d lights=%d"),
        hasLamps,hasBenches,hasRails,hasCorner,hasSigns,hasBoxes,hasPlanters,hasTrim,urbanLights.Num());
}
}

void AProbeArenaHUD::CreateHubAmbientActors(TFunctionRef<UMaterialInterface*(FLinearColor,float)> finish)
{
    if(auto* mesh=LoadObject<USkeletalMesh>(nullptr,BallStoryWolf.Mesh)){
        if(auto* actor=GetWorld()->SpawnActor<AActor>()){
            HubYoungWolf=NewObject<UPoseableMeshComponent>(actor,TEXT("JovemLobo"));
            actor->SetRootComponent(HubYoungWolf);
            HubYoungWolf->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            HubYoungWolf->SetSkinnedAssetAndUpdate(mesh);
            const FBoxSphereBounds bounds=mesh->GetBounds();
            const double scale=165.0/FMath::Max(1.0,bounds.BoxExtent.Z*2.0);
            actor->SetActorScale3D(FVector(scale));
            actor->SetActorLocationAndRotation(PlazaOrigin+FVector(-412,-105,4.0+(bounds.BoxExtent.Z-bounds.Origin.Z)*scale),
                FRotator(0,110,0));
            HubYoungWolf->RegisterComponent();
            HubWalk.BaseZ=actor->GetActorLocation().Z-PlazaOrigin.Z;
            if(auto* run=LoadObject<UAnimSequence>(nullptr,BallStoryWolfRun);
               run && run->GetSkeleton() && mesh->GetSkeleton()==run->GetSkeleton() && run->GetPlayLength()>0){
                HubStride=run;
                const auto& reference=mesh->GetRefSkeleton();
                HubWalkPelvis=reference.FindBoneIndex(TEXT("pelvis"));
                for(int32 i=0;i<reference.GetNum();++i){
                    HubStrideBones.Add(run->GetSkeleton()->GetReferenceSkeleton().FindBoneIndex(reference.GetBoneName(i)));
                }
            }
            const auto& skeleton=mesh->GetRefSkeleton();
            for(int32 index=0;index<skeleton.GetNum();++index){
                const FString name=skeleton.GetBoneName(index).ToString().ToLower();
                if(name.EndsWith(TEXT("head"))){HubWolfHead=index;}
                if(name.EndsWith(TEXT("spine2")) || name.EndsWith(TEXT("spine_03")) || name.EndsWith(TEXT("upperchest"))){HubWolfChest=index;}
            }
            UE_LOG(LogTemp,Display,TEXT("LOBO_HUB_IDLE head=%d chest=%d"),HubWolfHead,HubWolfChest);
        }
    }
    auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(!cube){return;}
    if(HubWalk.Modular){return;}
    HubMonorail=GetWorld()->SpawnActor<AActor>();
    if(!HubMonorail){return;}
    auto* root=NewObject<USceneComponent>(HubMonorail,TEXT("Trem"));
    HubMonorail->SetRootComponent(root);
    root->RegisterComponent();
    HubCouriers::Create(*HubMonorail,PlazaOrigin,finish,HubUrbanSignal.Get());
    auto* body=finish({0.14f,0.23f,0.29f,1.f},0.38f);
    auto* glass=HubUrbanSignal?static_cast<UMaterialInterface*>(HubUrbanSignal.Get()):finish({0.20f,0.57f,0.68f,1.f},0.35f);
    const auto part=[&](FVector center,FVector size,UMaterialInterface* material){
        auto* component=NewObject<UStaticMeshComponent>(HubMonorail);
        component->SetupAttachment(root);
        component->SetStaticMesh(cube);
        component->SetRelativeLocation(center);
        component->SetRelativeScale3D(size/100.0);
        component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        component->SetCastShadow(false);
        component->SetMaterial(0,material);
        component->RegisterComponent();
    };
    for(const double offset:{-48.,48.}){
        part({offset,0,21},{91,68,42},body);
        part({offset,0,44},{86,63,5},body);
        part({offset,0,9},{92,69,3},glass);
        part({FMath::Sign(offset)*94.,0,28},{2,51,12},glass);
        if(HubDetailLevel()>0){
            for(double seam:{-12.,12.}){part({offset+seam,0,28},{3,71,14},body);}
        }
        part({offset,-34.0,28},{63,1.5,13},glass);
        part({offset,34.0,28},{63,1.5,13},glass);
    }
    if(HubTerminalHD){
        HubRegionalTrain=GetWorld()->SpawnActor<AActor>();
        if(!HubRegionalTrain){return;}
        auto* regionalRoot=NewObject<USceneComponent>(HubRegionalTrain,TEXT("Regional"));
        HubRegionalTrain->SetRootComponent(regionalRoot);
        regionalRoot->RegisterComponent();
        auto* shell=finish({.70f,.56f,.32f,1.f},.35f);
        auto* carriage=finish({.13f,.22f,.40f,1.f},.33f);
        auto* tyre=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        const auto build=[&](UStaticMesh* geometry,FVector center,FVector size,UMaterialInterface* material,bool wheel=false){
            auto* c=NewObject<UStaticMeshComponent>(HubRegionalTrain);
            c->SetupAttachment(regionalRoot);
            c->SetStaticMesh(geometry);
            c->SetRelativeLocation(center);
            c->SetRelativeScale3D(size/100.);
            if(wheel){c->SetRelativeRotation(FRotator(0,0,90));}
            c->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            c->SetCastShadow(false);
            c->SetMaterial(0,material);
            c->RegisterComponent();
        };
        for(double x:{-570.,570.}){
            build(cube,{x,0,189},{1110,344,252},carriage);
            build(cube,{x,0,326},{1090,338,22},shell);
            build(cube,{x,0,112},{1114,350,30},shell);
            for(double side:{-1.,1.}){
                build(cube,{x,side*174,230},{965,8,85},glass);
                for(int j=-2;j<=2;++j){
                    build(cube,{x+175.*j,side*179,230},{17,6,92},carriage);
                }
                for(double axle:{-360.,360.}){
                    build(tyre,{x+axle,side*HubStation::WheelOffset,42},{84,84,24},body,true);
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("LOBO_HUB_TRAINS mono=2500 regional=1900 gauge=208"));
    }
}

bool AProbeArenaHUD::RouteHubWolf(double x,double y)
{
    if(!HubYoungWolf || !HubStride || !CanvasCoordinatesKnown){return false;}
    const auto screen= rpg::presentation::canvas_to_viewport(x,y,CanvasCoordinates);
    FVector eye,ray;
    if(!screen || !PlayerOwner->DeprojectScreenPositionToWorld(screen->x,screen->y,eye,ray) || ray.Z>=-0.001){return false;}
    eye-=PlazaOrigin;
    // Intersect the upper floor, stair ramp and landing in front-to-back order.
    const double slope=150./324.;
    for(int layer=0;layer<3;++layer){
        const double grade=layer==1?slope:0.;
        const double dz=ray.Z-grade*ray.X;
        if(dz>=-1.e-5){continue;}
        const double t=((layer==2?-148.:2.)+grade*(eye.X-70.)-eye.Z)/dz;
        if(t<=0){continue;}
        const FVector hit=eye+ray*t;
        const FVector2D goal(hit);
        if(FMath::Abs(hit.Z-2.-HubWalk.Height(goal))<.1 && HubWalk.Clear(FVector2D(eye),goal,true,eye.Z)){
            return HubWalk.Go(goal);
        }
    }
    return false;
}

namespace {
FVector2D HubKeys(APlayerController& owner)
{
    if(owner.IsInputKeyDown(EKeys::LeftControl) || owner.IsInputKeyDown(EKeys::RightControl) ||
       owner.IsInputKeyDown(EKeys::LeftAlt) || owner.IsInputKeyDown(EKeys::RightAlt)){return FVector2D::ZeroVector;}
    return FVector2D(int(owner.IsInputKeyDown(EKeys::W))-int(owner.IsInputKeyDown(EKeys::S)),
                     int(owner.IsInputKeyDown(EKeys::D))-int(owner.IsInputKeyDown(EKeys::A)));
}

#if WITH_EDITOR
bool CheckHubSteering()
{
    FProbeHubWalk straight,diagonal,sprint;
    const FVector2D start=straight.Feet;
    for(int i=0;i<12;++i){
        straight.Advance(.025,{1,0});
        diagonal.Advance(.025,{1,1});
        sprint.Advance(.025,{1,0},0,true);
    }
    if(!FMath::IsNearlyEqual((straight.Feet-start).Size(),(diagonal.Feet-start).Size(),.01) ||
       sprint.Feet.X<=straight.Feet.X){return false;}
    FProbeHubWalk blocked;
    for(int i=0;i<60;++i){blocked.Advance(.025,{0,-1});}
    if(!FMath::IsNearlyEqual(blocked.Feet.Y,-150.,.1) || blocked.Weight>0){return false;}
    blocked.Advance(.025,{1,-1});
    if(blocked.Feet.X<=start.X || blocked.Feet.Y<=-150){return false;}
    FProbeHubWalk edge;
    for(int i=0;i<80;++i){edge.Advance(.025,{-1,0},0,true);}
    if(!FMath::IsNearlyEqual(edge.Feet.X,-780.,.1) || edge.Weight>0){return false;}
    return edge.Go(start) && !edge.Route.IsEmpty();
}
#endif
}

void AProbeArenaHUD::AdvanceHubWolf()
{
    if(!HubYoungWolf || !HubStride){return;}
    const bool acceptKeys=!HubWalk.Destinations && HubFollow.Enabled && HubFollow.Blend==1. && InputWindowActive &&
        HubNavigationAction==INDEX_NONE && PopupLines.IsEmpty() && !SearchActive && Hub3DApproach<=.01;
    FVector2D axes=acceptKeys?HubKeys(*PlayerOwner):FVector2D::ZeroVector;
    const bool sprint=acceptKeys && (PlayerOwner->IsInputKeyDown(EKeys::LeftShift) ||
                                     PlayerOwner->IsInputKeyDown(EKeys::RightShift));
#if WITH_EDITOR
    static const bool keyTest=FParse::Param(FCommandLine::Get(),TEXT("HubKeysQA"));
    static int32 tick=0;
    static FVector2D previous=FVector2D::ZeroVector;
    if(keyTest){
        ++tick;
        if(tick==1){HubFollow.Set(true);}
        if(tick==18){
            const bool queued=HubWalk.Go({-470,115});
            UE_LOG(LogTemp,Display,TEXT("LOBO_KEYS checks=%d queued=%d"),CheckHubSteering(),queued);
        }
        if(tick==22 || tick==60 || tick==104){previous=HubWalk.Feet;}
        if(tick==60){HubFollow.Yaw=90;}
        axes=HubFollow.Enabled && HubFollow.Blend==1. && ((tick>=22 && tick<56) || (tick>=60 && tick<104))?
            FVector2D(1,0):FVector2D::ZeroVector;
        if(tick==150){HubFollow.Set(false);}
    }
#endif
    double walkDt=GetWorld()->GetDeltaSeconds();
#if WITH_EDITOR
    static const bool testModule=FParse::Param(FCommandLine::Get(),TEXT("TerreoQA")) &&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
    if(HubWalk.Modular && testModule){
        static int32 phase=0;
        static FVector2D origin;
        static double last=-1;
        FString file;
        const auto capture=[&](const TCHAR* suffix){
            if(FParse::Value(FCommandLine::Get(),TEXT("HubCapture="),file)){
                FScreenshotRequest::RequestScreenshot(FPaths::ChangeExtension(file,suffix),true,false);
            }
        };
        const double x=HubWalk.Feet.X;
        if(phase==0 && HubFollow.Blend==1.){
            origin=HubWalk.Feet;
            if(HubWalk.Go({17200,1650})){phase=1;}
        }else if(phase==1 && x>=5000){capture(TEXT("porta.png"));phase=2;}
        else if(phase==2 && x>=9260){capture(TEXT("sala.png"));phase=3;}
        else if(phase==3 && x>=15400){capture(TEXT("saida.png"));phase=4;}
        else if(phase==4 && HubWalk.Near({17200,1650})){
            UE_LOG(LogTemp,Display,TEXT("LOBO_MOD bus=1 x=%.1f"),x);
            capture(TEXT("onibus.png"));
            if(HubWalk.Go(origin)){phase=5;}
        }else if(phase==5 && x<16900){HubFollow.Yaw=180;phase=6;}
        else if(phase==6 && HubWalk.Near(origin) && HubWalk.Feet.Equals(origin,.1)){
            UE_LOG(LogTemp,Display,TEXT("LOBO_MOD returned=1"));
            phase=7;
        }
        if(x>4660 && (!HubWalk.Inside(HubWalk.Feet) || FMath::Abs(HubWalk.Feet.Y-1650)>300 ||
                      (last>4660 && FMath::Abs(last-x)>28))){
            UE_LOG(LogTemp,Error,TEXT("LOBO_MOD invalid step"));
        }
        last=x;
        walkDt=.08;
    }
#endif
    if(axes.IsNearlyZero() && HubWalk.Route.IsEmpty() && HubWalk.Weight==0){
#if WITH_EDITOR
        if(keyTest && tick==140){
            const bool stopped=HubWalk.Feet.Equals(previous,.01) && HubWalk.Speed==0 &&
                FVector2D(HubYoungWolf->GetComponentLocation()-PlazaOrigin).Equals(previous,.1);
            UE_LOG(LogTemp,Display,TEXT("LOBO_KEYS stopped=%d"),stopped);
        }
#endif
        return;
    }
    HubWalk.Advance(walkDt,axes,HubViews.Bearing(HubFollow.Yaw),sprint);
#if WITH_EDITOR
    if(keyTest && (tick==55 || tick==103)){
        const FVector2D travel=HubWalk.Feet-previous;
        const bool aligned=tick==55?(travel.X>80 && FMath::Abs(travel.Y)<.1):
            (travel.Y>80 && FMath::Abs(travel.X)<.1);
        UE_LOG(LogTemp,Display,TEXT("LOBO_KEYS tick=%d aligned=%d cancelled=%d stride=%d"),
            tick,aligned,HubWalk.Route.IsEmpty(),HubWalk.Weight>.1);
    }
#endif
    auto* mesh=CastChecked<USkeletalMesh>(HubYoungWolf->GetSkinnedAsset());
    auto& bones=HubYoungWolf->BoneSpaceTransforms;
    const auto& rest=mesh->GetRefSkeleton().GetRefBonePose();
    const FAnimExtractContext sample(HubWalk.Phase*HubStride->GetPlayLength());
    for(int32 i=0;i<bones.Num();++i){
        if(!HubStrideBones.IsValidIndex(i) || HubStrideBones[i]==INDEX_NONE){continue;}
        FTransform stride=rest[i];
        if(HubWalk.Weight>0){
            HubStride->GetBoneTransform(stride,FSkeletonPoseBoneIndex(HubStrideBones[i]),sample,false);
            // The route owns horizontal travel, including the pelvis offset in this clip.
            if(i==0 || i==HubWalkPelvis){
                FVector translation=stride.GetTranslation();
                translation.X=rest[i].GetTranslation().X;
                translation.Y=rest[i].GetTranslation().Y;
                stride.SetTranslation(translation);
            }
        }
        const FTransform idle=(i==HubWolfChest || i==HubWolfHead)?bones[i]:rest[i];
        bones[i].Blend(idle,stride,HubWalk.Weight);
    }
    HubYoungWolf->SetWorldLocationAndRotation(PlazaOrigin+FVector(HubWalk.Feet,HubWalk.BaseZ+HubWalk.Height(HubWalk.Feet)),FRotator(0,HubWalk.Yaw,0));
    HubYoungWolf->MarkRefreshTransformDirty();
}

void AProbeArenaHUD::DrawHubWalk(const rpg::presentation::Rect& scene,const rpg::presentation::Rect& actions)
{
    using namespace rpg::presentation;
    if(!HubYoungWolf || !HubStride || Hub3DDragging || Hub3DLabelOpacity<1.f || Hub3DApproach>0.01){return;}
    if(InputWindowActive && !Hub3DTrackingDrag && PopupLines.IsEmpty() && HubNavigationAction==INDEX_NONE &&
       pointer_clicked(Input,scene) && !contains(actions,Input.x,Input.y) && !contains(actions,Input.origin_x,Input.origin_y)){
        if(!HubFollow.Enabled || HubKeys(*PlayerOwner).IsNearlyZero()){RouteHubWolf(Input.x,Input.y);}
    }
#if WITH_EDITOR
    static const bool test=FParse::Param(FCommandLine::Get(),TEXT("HubWalkQA"));
    if(test){
        static int32 frame=0;
        ++frame;
        static FVector2D requested=FVector2D::ZeroVector;
        const FVector2D target=FParse::Param(FCommandLine::Get(),TEXT("HubCapturePanorama"))?
            FVector2D(-320,430):FVector2D(-470,115);
        if(frame==60){
            FProbeHubWalk trial;
            const bool around=trial.Go({-415,-780}) && trial.Route.Num()>1;
            bool clear=around;
            for(int32 i=0;i<600 && !trial.Route.IsEmpty();++i){
                const FVector2D old=trial.Feet;
                trial.Advance(0.025);
                clear=clear && trial.Clear(old,trial.Feet);
            }
            const bool arrived=trial.Route.IsEmpty() && trial.Feet.Equals({-415,-780},0.01);
            const bool blocked=!trial.Go({-425,-345}) && !trial.Go({210,105}) && !trial.Go({145,-480}) &&
                !trial.Go({-170,-330}) && !trial.Go({-710,-555}) && !trial.Go({-400,630}) && !trial.Go({900,50});
            const bool reroute=trial.Go({0,400}) && trial.Go({-500,-850}) && trial.Route[0].Equals({-500,-850},0.01);
            FVector2D pixel=FVector2D::ZeroVector;

            const bool projected=PlayerOwner->ProjectWorldLocationToScreen(PlazaOrigin+FVector(target,2),pixel);
            // Unreal deprojects whole pixels. Verify the round trip on screen,
            // then compare the actual feet to the picked ground point in centimetres.
            const FVector2D click(FMath::RoundToDouble(pixel.X),FMath::RoundToDouble(pixel.Y));
            const auto point=viewport_to_canvas(click.X,click.Y,CanvasCoordinates);
            const bool routed=projected && point && contains(scene,point->x,point->y) &&
                RouteHubWolf(point->x,point->y);
            if(routed){requested=HubWalk.Route[0];}
            FVector2D back=FVector2D::ZeroVector;
            const bool picked=routed && PlayerOwner->ProjectWorldLocationToScreen(PlazaOrigin+FVector(requested,2),back)
                && back.Equals(click,1.01);
            UE_LOG(LogTemp,Display,TEXT("LOBO_HUB_PICK delta_px=%.3f ground_cm=%.3f"),
                FVector2D::Distance(click,back),FVector2D::Distance(target,requested));
            UE_LOG(LogTemp,Display,TEXT("LOBO_HUB_PATH around=%d clear=%d arrived=%d blocked=%d redirect=%d pick=%d"),
                around,clear,arrived,blocked,reroute,picked);
        }
        if(frame==90 || frame==170){
            const FVector2D actual(HubYoungWolf->GetComponentLocation()-PlazaOrigin);
            const auto& reference=CastChecked<USkeletalMesh>(HubYoungWolf->GetSkinnedAsset())->GetRefSkeleton().GetRefBonePose();
            int32 changed=0;
            for(int32 i=0;i<HubYoungWolf->BoneSpaceTransforms.Num();++i){
                const auto& bone=HubYoungWolf->BoneSpaceTransforms[i];
                if(bone.ContainsNaN()){changed=-1;break;}
                if(i!=HubWolfChest && i!=HubWolfHead && !bone.GetRotation().Equals(reference[i].GetRotation(),.001)){++changed;}
            }
            UE_LOG(LogTemp,Display,TEXT("LOBO_HUB_BODY frame=%d placed=%d changed=%d"),frame,actual.Equals(HubWalk.Feet,1),changed);
            UE_LOG(LogTemp,Display,TEXT("LOBO_HUB_TRAVEL frame=%d moving=%d weight=%.3f reached=%d"),
                frame,!HubWalk.Route.IsEmpty(),HubWalk.Weight,HubWalk.Feet.Equals(requested,0.1));
        }
    }
#endif
    if(HubWalk.Route.IsEmpty()){return;}
    const FVector goal=PlazaOrigin+FVector(HubWalk.Route[0],5+HubWalk.Height(HubWalk.Route[0]));
    FVector2D previous=FVector2D::ZeroVector;
    for(int i=0;i<=24;++i){
        const double angle=i*(UE_PI/12.0);
        FVector2D p;
        if(!PlayerOwner->ProjectWorldLocationToScreen(goal+FVector(22*FMath::Cos(angle),22*FMath::Sin(angle),0),p)){return;}
        const auto point=viewport_to_canvas(p.X,p.Y,CanvasCoordinates);
        if(!point || !contains(scene,point->x,point->y)){return;}
        if(i && i%6!=0){DrawLine(previous.X,previous.Y,point->x,point->y,FLinearColor(.1f,.95f,1.f,.9f),2.f);}
        previous={point->x,point->y};
    }
}

void AProbeArenaHUD::UpdateHubAmbientActors(bool visible)
{
    const bool animate=visible && !HubReducedMotion;
    const double t=animate?HubAmbientElapsed:0.0;
    if(HubYoungWolf){
        HubYoungWolf->SetVisibility(visible && HubViews.First<.65);
        if(visible){
            auto* mesh=Cast<USkeletalMesh>(HubYoungWolf->GetSkinnedAsset());
            const auto& pose=mesh->GetRefSkeleton().GetRefBonePose();
            const auto applyRotation=[&](int32 index,const FRotator& rotation){
                if(!HubYoungWolf->BoneSpaceTransforms.IsValidIndex(index)){return;}
                auto& bone=HubYoungWolf->BoneSpaceTransforms[index];
                bone=pose[index];
                bone.SetRotation((bone.GetRotation()*rotation.Quaternion()).GetNormalized());
            };
            const double breathing=HubReducedMotion?0.32*FMath::Sin(GetWorld()->GetTimeSeconds()*1.3):
                1.15*FMath::Sin(t*1.75);
            applyRotation(HubWolfChest,FRotator(breathing,0,0));
            applyRotation(HubWolfHead,FRotator(0.9*FMath::Sin(t*0.83),2.6*FMath::Sin(t*0.71),0));
            HubYoungWolf->MarkRefreshTransformDirty();
            AdvanceHubWolf();
        }
    }
    if(HubRegionalTrain){HubRegionalTrain->SetActorHiddenInGame(!visible);}
    if(HubMonorail){
        HubMonorail->SetActorHiddenInGame(!visible);
        if(visible){
            HubCouriers::Update(*HubMonorail,t,HubReducedMotion,HubDetailLevel());
#if WITH_EDITOR
            if(HubTerminalHD && HubRegionalTrain){
                const FVector high=HubStation::Mono.Point(t);
                const FVector low=HubStation::Regional.Point(t);
                HubMonorail->SetActorScale3D(FVector(10.6,4.9,7.6));
                HubMonorail->SetActorLocationAndRotation(PlazaOrigin+high,FRotator(0,-90,0));
                HubRegionalTrain->SetActorLocationAndRotation(PlazaOrigin+low,FRotator(0,90,0));
                if(FParse::Param(FCommandLine::Get(),TEXT("HubRailQA")) &&
                   (GFrameCounter==90 || GFrameCounter==170)){
                    UE_LOG(LogTemp,Display,TEXT("LOBO_RAIL_QA frame=%llu mono=%s regional=%s"),
                        static_cast<unsigned long long>(GFrameCounter),
                        *(HubMonorail->GetActorLocation()-PlazaOrigin).ToString(),
                        *(HubRegionalTrain->GetActorLocation()-PlazaOrigin).ToString());
                }
                return;
            }
            if(HubUrbanScale){
                const auto& m=Study();
                const double travel=.5-.5*FMath::Cos(t*.24);
                const FVector point=m.Live+FVector(m.Track(),-540-8870*travel,m.Rail());
                HubMonorail->SetActorScale3D(FVector(9,4.6,7));
                HubMonorail->SetActorLocationAndRotation(PlazaOrigin+point,FRotator(0,-90,0));
                return;
            }
#endif
            constexpr int32 lastSegment=UE_ARRAY_COUNT(HubTrainTrack)-2;
            const double distance=(0.5-0.5*FMath::Cos(t*0.25))*(lastSegment+1);
            const int32 segment=FMath::Min(FMath::FloorToInt(distance),lastSegment);
            const double progress=distance-segment;
            const FVector point=FMath::Lerp(HubTrainTrack[segment],HubTrainTrack[segment+1],progress);
            const FVector previous=HubTrainTrack[FMath::Max(0,segment-1)];
            const FVector next=HubTrainTrack[FMath::Min(lastSegment+1,segment+2)];
            const FVector tangent=FMath::Lerp(HubTrainTrack[segment+1]-previous,next-HubTrainTrack[segment],progress);
            HubMonorail->SetActorLocationAndRotation(PlazaOrigin+point+FVector(0,0,38),FRotator(0,tangent.Rotation().Yaw,0));
        }
    }
}

#if WITH_EDITOR
namespace {
const char* HubEntranceTest()
{
    static const char* id=[]()->const char*{
        FString name;
        if(!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) ||
           !FParse::Value(FCommandLine::Get(),TEXT("HubDoorQA="),name)){return nullptr;}
        if(name==TEXT("pub")){return "pub";}
        if(name==TEXT("library")){return "library";}
        if(name==TEXT("terminal")){return "terminal";}
        return nullptr;
    }();
    return id;
}

bool CheckHubDoors()
{
    for(const bool district:{false,true}){
        FProbeHubWalk trial;
        trial.District=district;
        if(trial.Go({-370,642}) || trial.Clear({-515,480},{-515,850}) ||
           (!district && trial.Go({4610,1640}))){return false;}
        const auto doors=trial.Doors();
        for(const auto& start:doors){
            for(const auto& goal:doors){
                if(start.At==goal.At){continue;}
                trial.Feet=start.At;
                if(!trial.Go(goal.At)){UE_LOG(LogTemp,Warning,TEXT("LOBO_DOOR blocked=%s"),UTF8_TO_TCHAR(goal.Id));return false;}
                for(int i=0;i<2500 && !trial.Route.IsEmpty();++i){
                    const auto last=trial.Feet;
                    trial.Advance(.025);
                    if(!trial.Clear(last,trial.Feet) || FMath::Abs(trial.Height(last)-trial.Height(trial.Feet))>5.){return false;}
                }
                if(!trial.Near(goal.At)){return false;}
            }
        }
    }
    return true;
}
}
#endif

bool AProbeArenaHUD::UpdateHub3D(bool focused)
{
    if(!Hub3DEnabled){RestoreHub3DCamera();return false;}
    if(!Hub3DConfigured){
        Hub3DConfigured=true;
        Hub3DCamera=GetWorld()->SpawnActor<ACameraActor>();
        if(!Hub3DCamera){return false;}

        // Owned by the preview, fixed in world space. Leave the plaza and sky dome clear.
        auto* distanceFog=NewObject<UExponentialHeightFogComponent>(Hub3DCamera,TEXT("HubDistanceFog"));
        Hub3DCamera->AddInstanceComponent(distanceFog);
        distanceFog->SetVisibility(false);
        distanceFog->SetWorldLocation(PlazaOrigin+FVector(0,0,450));
        distanceFog->SetStartDistance(2050.f);
        distanceFog->SetFogCutoffDistance(7600.f);
        distanceFog->SetFogHeightFalloff(.11f);
        distanceFog->SetFogMaxOpacity(.42f);
        distanceFog->SetFogDensity(.18f);
        distanceFog->RegisterComponent();

        const auto finish=[&](FLinearColor color,float roughness){
            auto* parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
            FLinearColor defaultColor;
            if(!parent || !parent->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")),defaultColor)){
                // The arena marker uses this same color-parameter material.
                parent=TargetMarkerMaterial.Get();
            }
            if(!parent){return static_cast<UMaterialInstanceDynamic*>(nullptr);}
            auto* material=UMaterialInstanceDynamic::Create(parent,this);
            if(!material){return material;}
#if PLATFORM_ANDROID || PLATFORM_IOS
            // The procedural palette is in linear color. Lower its peak on the mobile renderer.
            color=FMath::Lerp(FLinearColor(0.14f,0.16f,0.19f,color.A),color,0.85f);
            color.R*=0.62f;
            color.G*=0.62f;
            color.B*=0.62f;
#endif
            material->SetVectorParameterValue(TEXT("Color"),color);
            material->SetScalarParameterValue(TEXT("Roughness"),roughness);
            return material;
        };
        if(!GetWorld()->GetMapName().EndsWith(TEXT("EditableHub"))){
            if(!BuildHubGeometry(*GetWorld(),finish)){return false;}
        }
        BuildHubExteriorDetails(*GetWorld(),finish,HubFountainWater,HubPlazaStone,HubPlazaWeather,HubUrbanSignal,HubUrbanLights,HubUrbanScale,HubTerminalHD);
        HubWalk.District=HubTerminalHD;
        HubWalk.Modular=HubTerminalHD && HubStation::StudyEnabled();
        if(HubWalk.Modular){HubFollow.Set(true);}
        if(HubTerminalHD){
            distanceFog->SetFogCutoffDistance(34000.f);
            distanceFog->SetStartDistance(3850.f);
            distanceFog->SetFogMaxOpacity(.30f);
        }
        CreateHubAmbientActors(finish);
        APointLight* light=nullptr;
        double nearest=FMath::Square(3800.0);
        for(TActorIterator<APointLight> it(GetWorld());it;++it){
            if(it->ActorHasTag(FName(TEXT("HubAtmosphereLight")))){light=*it;break;}
            // Editable maps created before the atmosphere tag already contain this plaza light.
            const double distance=FVector::DistSquared(it->GetActorLocation(),PlazaOrigin);
            if(distance<nearest){light=*it;nearest=distance;}
        }
        if(light){
            HubAtmosphereLight=light->FindComponentByClass<UPointLightComponent>();
            if(HubAtmosphereLight){
                HubAtmosphereBaseIntensity=HubAtmosphereLight->Intensity;
                HubAtmosphereBaseColor=HubAtmosphereLight->GetLightColor();
            }
        }
        for(TActorIterator<ADirectionalLight> it(GetWorld());it;++it){
            auto* sun=it->FindComponentByClass<UDirectionalLightComponent>();
            if(sun && sun->Mobility==EComponentMobility::Movable &&
                sun->IsUsedAsAtmosphereSunLight() && sun->GetAtmosphereSunLightIndex()==0){
                HubSun=*it;
                break;
            }
        }
        if(!HubSun){
            HubSun=GetWorld()->SpawnActor<ADirectionalLight>(PlazaOrigin,FRotator(-48,-35,0));
            if(HubSun){
                auto* sun=HubSun->FindComponentByClass<UDirectionalLightComponent>();
                sun->SetMobility(EComponentMobility::Movable);
                sun->SetAtmosphereSunLight(true);
                sun->SetIntensity(0.f);
            }
        }
        TActorIterator<ASkyAtmosphere> sky(GetWorld());
        if(!sky){GetWorld()->SpawnActor<ASkyAtmosphere>();}
        CreateHubSky();
        if(HubSun){
            HubSunBaseRotation=HubSun->GetActorRotation();
            HubSunBaseColor=HubSun->FindComponentByClass<UDirectionalLightComponent>()->GetLightColor();
            HubSunBaseIntensity=HubSun->FindComponentByClass<UDirectionalLightComponent>()->Intensity;
        }
        Hub3DSignals.SetNum(UE_ARRAY_COUNT(AmbientSignals));
        for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
            for(int32 index=0;index<Hub3DSignals.Num();++index){
                if(!it->ActorHasTag(FName(*FString::Printf(TEXT("HubSignal_%d"),index)))){continue;}
                Hub3DSignals[index]=it->GetStaticMeshComponent()->CreateDynamicMaterialInstance(0);
                break;
            }
        }
    }
    if(!Hub3DCamera){return false;}
    auto* camera=Hub3DCamera->GetCameraComponent();
    camera->SetAspectRatio(9.f/16.f);
    camera->SetConstraintAspectRatio(focused && Canvas->SizeX>Canvas->SizeY*9.0/16.0);
    const bool portraitPanorama=!focused && Canvas->SizeY>Canvas->SizeX;

    if(PlayerOwner->GetViewTarget()!=Hub3DCamera){
        Hub3DOriginalCamera=PlayerOwner->GetViewTarget();
        PlayerOwner->SetViewTarget(Hub3DCamera);
    }
    using namespace rpg::presentation;
    UpdateHub3DAtmosphere();
    UpdateHubAmbientActors(Flow.screen()==UiScreen::Hub);
    const bool animateAmbient=!HubReducedMotion && Flow.screen()==UiScreen::Hub;
    const double ambientTime=GetWorld()->GetTimeSeconds();
    static const FName SignalColor(TEXT("Color"));
    for(int32 index=0;index<Hub3DSignals.Num();++index){
        if(auto* material=Hub3DSignals[index].Get()){
            const auto& signal=AmbientSignals[index];
            const double wave=animateAmbient?FMath::Sin(ambientTime*2.0*UE_PI/signal.period+index*1.4):0.0;
            const float intensity=0.80f+0.20f*static_cast<float>(wave);
            material->SetVectorParameterValue(SignalColor,{
                signal.color.R*intensity,signal.color.G*intensity,signal.color.B*intensity,signal.color.A});
        }
    }
    const bool approaching=Flow.screen()==UiScreen::Location && HubPanelRoute==HubRoute::Terminal;
    Hub3DApproach=rpg::presentation::terminal_progress(Hub3DApproach,GetWorld()->GetDeltaSeconds(),approaching,HubReducedMotion);
    const double blend=FMath::SmoothStep(0.0,1.0,Hub3DApproach);
    const auto selectedSide=[&](){return HubArea==HubArea::Left?-1.0:HubArea==HubArea::Right?1.0:0.0;};
    const double now=GetWorld()->GetTimeSeconds();
    constexpr double slideDuration=0.45;
    const double width=FMath::Min(static_cast<double>(Canvas->SizeX),Canvas->SizeY*9.0/16.0);
    const double height=static_cast<double>(Canvas->SizeY);
    const Rect portrait{(Canvas->SizeX-width)*0.5,(Canvas->SizeY-height)*0.5,width,height};
    // Reserve the shortcut strip and navigation bar even when the camera is letterboxed.
    const double touchHeight=48.0*FMath::Max(1.f,GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(
        FIntPoint(Canvas->SizeX,Canvas->SizeY)));
    const double leftEdge=FMath::Max(HubInsets.left,focused?portrait.x:0.0);
    const double rightEdge=FMath::Min(Canvas->SizeX-HubInsets.right,focused?portrait.x+width:double(Canvas->SizeX));
    const double topEdge=HubInsets.top+58+FMath::Max(50.0,touchHeight);
    const Rect zoomZone{leftEdge,topEdge,rightEdge-leftEdge,height-HubInsets.bottom-touchHeight-topEdge};
    const bool inHub=Flow.screen()==UiScreen::Hub && Hub3DApproach<=0.01;
    const bool canZoom=inHub && !HubWalk.Destinations && InputWindowActive && CanvasCoordinatesKnown && PopupLines.IsEmpty();
    const auto inside=[&](float px,float py){
        const auto pt=viewport_to_canvas(px,py,CanvasCoordinates);
        return pt && contains(zoomZone,pt->x,pt->y);
    };
    float ax=0,ay=0,bx=0,by=0;
    bool first=false,second=false;
    if(inHub){
        PlayerOwner->GetInputTouchState(ETouchIndex::Touch1,ax,ay,first);
        PlayerOwner->GetInputTouchState(ETouchIndex::Touch2,bx,by,second);
    }
    if(!inHub || HubZoomFocused!=focused){
        HubZoom=FProbeHubZoom{};
        HubZoomFocused=focused;
    }
    const bool pair=first && second;
    const bool validPair=pair && canZoom && inside(ax,ay) && inside(bx,by);
    float mx=0,my=0;
    int32 wheel=0;
    if(canZoom && !HubViews.Overview() && !first && !second && !Input.down && !Hub3DTrackingDrag &&
        PlayerOwner->GetMousePosition(mx,my) && inside(mx,my)){
        wheel=int32(PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollUp))-
            int32(PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollDown));
    }
    const bool consumed=HubZoom.Update(pair,first || second,validPair,
        pair?FVector2D::Distance({ax,ay},{bx,by}):0.0,wheel);
    if(consumed){
        if(Hub3DDragging){
            Hub3DSideFrom=Hub3DSide;
            Hub3DSlideStart=now;
        }
        Input.tap=false;
        HubNavigationAction=INDEX_NONE;
        if(first || second){Pointer.cancel_until_release();}
    }
#if WITH_EDITOR
    int32 qaZoom=0;
    if(inHub && FParse::Value(FCommandLine::Get(),TEXT("HubCaptureZoom="),qaZoom)){
        HubZoom.Target=FMath::Clamp(qaZoom/100.0,1.0,FProbeHubZoom::Max);
    }
#endif
    HubZoom.Tick(GetWorld()->GetDeltaSeconds(),HubReducedMotion);
#if WITH_EDITOR
    if(qaZoom && HubZoom.Current==HubZoom.Target){
        static const bool verified=[](){
            FProbeHubZoom z;
            if(!z.Update(false,false,false,0,1) || !FMath::IsNearlyEqual(z.Target,1.1)){return false;}
            z.Tick(.016,false);
            if(z.Current<=1 || z.Current>=z.Target){return false;}
            z.Update(false,false,false,0,-1);
            z.Tick(.016,true);
            if(!FMath::IsNearlyEqual(z.Current,1.0)){return false;}
            z.Update(true,true,true,100,0);
            z.Update(true,true,true,125,0);
            if(!FMath::IsNearlyEqual(z.Target,1.25)){return false;}
            z.Update(true,true,true,200,0);
            if(z.Target!=FProbeHubZoom::Max){return false;}
            z.Update(true,true,true,80,0);
            if(z.Target!=1 || !z.Update(false,true,false,0,0) || !z.Update(false,false,false,0,0)){return false;}
            if(z.Update(false,false,false,0,0)){return false;}
            z.Update(true,true,false,100,0);
            z.Update(true,true,true,190,0);
            z.Update(true,true,true,240,0);
            return z.Target==1;
        }();
        static bool reported=false;
        if(!reported){
            UE_LOG(LogTemp,Display,TEXT("LOBO_HUB_ZOOM controls=%s zoom=%d mode=%s"),
                verified?TEXT("ok"):TEXT("failed"),FMath::RoundToInt32(HubZoom.Current*100.0),
                focused?TEXT("focus"):TEXT("panorama"));
            reported=true;
        }
    }
#endif
    auto& follow=HubFollow;
    const double frameDt=GetWorld()->GetDeltaSeconds();
#if WITH_EDITOR
    if(const auto* id=HubEntranceTest();id && inHub && HubWalk.TestStep==0){
        UE_LOG(LogTemp,Display,TEXT("LOBO_DOOR routes=%d"),CheckHubDoors());
        for(const auto& door:HubWalk.Doors()){
            if(FCStringAnsi::Strcmp(door.Id,id)==0 && HubWalk.Go(door.At)){
                follow.Set(true);
                follow.Yaw=FCStringAnsi::Strcmp(id,"pub")==0?90.:0.;
                HubWalk.TestStep=1;
            }
        }
    }
    static const bool followTest=FParse::Param(FCommandLine::Get(),TEXT("HubFollowQA"));
    static int32 followFrame=0;
    if(followTest && inHub){
        ++followFrame;
        if(followFrame==1){follow.Set(true);}
        if(followFrame==15){HubWalk.Go(FVector2D(-470,115));}
        if(followFrame>100 && followFrame<=140){follow.Rotate({width/80.,0},width,height);}
        if(followFrame==145){
            FString file;
            if(FParse::Value(FCommandLine::Get(),TEXT("HubCapture="),file)){
                FScreenshotRequest::RequestScreenshot(FPaths::ChangeExtension(file,TEXT("orbit.png")),true,false);
            }
        }
        if(followFrame==155){follow.Set(false);}
    }
#endif
    if(!inHub || !HubYoungWolf || !HubStride){
        follow.Set(false);
        HubWalk.Destinations=false;
    }else if(HubWalk.Resume){
        follow.Set(true);
        follow.Yaw=HubWalk.SavedYaw;
        follow.Elevation=HubWalk.SavedElevation;
        HubZoom.Target=HubWalk.SavedZoom;
        HubWalk.Resume=false;
    }
#if PLATFORM_WINDOWS
#if WITH_EDITOR
    static const bool viewsTest=FParse::Param(FCommandLine::Get(),TEXT("HubViewsQA")) &&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
    if(viewsTest && inHub && HubYoungWolf && HubStride){
        ++HubViewsFrame;
        if(HubViewsFrame==1){follow.Set(true);follow.Yaw=20.;}
        if(HubViewsFrame==50 || HubViewsFrame==108 || HubViewsFrame==185){HubViews.Next(follow.Yaw);}
        if(HubViewsFrame==74){HubViews.Rotate({-100,0},900,600);}
        if(HubViewsFrame==90){
            UE_LOG(LogTemp,Display,TEXT("LOBO_VIEWS eyes=%d"),
                HubViews.Stable() && HubViews.Eyes() && !HubYoungWolf->IsVisible() &&
                FMath::IsNearlyZero(HubViews.Bearing(follow.Yaw)));
        }
        if(HubViewsFrame==142 || HubViewsFrame==220){
            FString file;
            if(FParse::Value(FCommandLine::Get(),TEXT("HubCapture="),file)){
                FScreenshotRequest::RequestScreenshot(FPaths::ChangeExtension(file,
                    HubViewsFrame==142?TEXT("high.png"):TEXT("third.png")),true,false);
            }
        }
        if(HubViewsFrame==220){
            UE_LOG(LogTemp,Display,TEXT("LOBO_VIEWS restored=%d"),
                HubViews.Stable() && HubViews.Mode==FProbeHubViews::EMode::Shoulder &&
                follow.Yaw==20. && HubYoungWolf->IsVisible() && HubWalk.Speed>0 &&
                !HubWalk.Route.IsEmpty() && HubWalk.Route[0].Equals(HubWalk.Doors()[0].At,.1));
        }
    }
#endif
    if(!follow.Enabled && !HubWalk.Resume && follow.Blend==0.){HubViews=FProbeHubViews{};}
    if(canZoom && !consumed && !SearchActive && follow.Enabled && follow.Blend==1. &&
       !follow.Orbit && PlayerOwner->WasInputKeyJustPressed(EKeys::V)){
        HubViews.Next(follow.Yaw);
        Input.tap=false;
    }
    HubViews.Tick(frameDt,HubReducedMotion);
#endif
    if(!follow.Enabled){HubWalk.Destinations=false;}
    follow.Blend=HubReducedMotion?(follow.Enabled?1.:0.):FMath::FInterpConstantTo(
        follow.Blend,follow.Enabled?1.:0.,frameDt,2.8);
    const bool following=follow.Enabled || follow.Blend>0;
    if(!canZoom || consumed || !follow.Enabled || follow.Blend<1. || Input.cancelled || HubViews.Overview() || !HubViews.Stable()){
        follow.CancelDrag();
    }else{
        const bool right=PlayerOwner->IsInputKeyDown(EKeys::RightMouseButton);
        const bool mouse=right && !first && PlayerOwner->GetMousePosition(mx,my);
        const auto point=viewport_to_canvas(first?ax:mx,first?ay:my,CanvasCoordinates);
        const FVector2D pos=point?FVector2D(point->x,point->y):FVector2D::ZeroVector;
        if(!follow.Orbit && point && contains(zoomZone,pos.X,pos.Y) &&
           ((first && Input.pressed) || (mouse && PlayerOwner->WasInputKeyJustPressed(EKeys::RightMouseButton)))){
            follow.Orbit=true;
            follow.Finger=first;
            follow.Last=pos;
        }
        if(follow.Orbit){
            if(point && (follow.Finger?first:mouse)){
                const FVector2D delta=pos-follow.Last;
                if(follow.Dragged || delta.SizeSquared()>=64.){
                    follow.Dragged=true;
                    if(HubViews.Eyes()){HubViews.Rotate(delta,zoomZone.width,height);}
                    else{follow.Rotate(delta,zoomZone.width,height);}
                    follow.Last=pos;
                }
            }else{
                if(follow.Dragged){Input.tap=false;}
                follow.CancelDrag();
            }
        }
        if(follow.Dragged || right){Input.tap=false;}
    }
    const double baseFov=focused?HubPortraitFov:portraitPanorama?83.0:55.0;
    camera->SetFieldOfView(static_cast<float>(FMath::RadiansToDegrees(2.0*FMath::Atan(
        FMath::Tan(FMath::DegreesToRadians(baseFov*.5))/HubZoom.Current))));
    if(following || consumed || !focused || HubReducedMotion || Flow.screen()!=UiScreen::Hub || width<=0){
        Hub3DTrackingDrag=false;
        Hub3DDragging=false;
    }else if(Input.pressed && contains(zoomZone,Input.x,Input.y)){
        Hub3DTrackingDrag=true;
        Hub3DDragging=false;
        Hub3DDragOrigin=Hub3DSide;
        Hub3DDragLastX=Input.x;
        Hub3DDragLastTime=now;
        Hub3DDragVelocity=0;
    }
    if(Hub3DTrackingDrag){
        const double dx=Input.x-Input.origin_x;
        const double dy=Input.y-Input.origin_y;
        if((Input.down || Input.released) && !Input.cancelled){
            if(FMath::Abs(dx)>=12 && FMath::Abs(dx)>1.25*FMath::Abs(dy)){
                Hub3DDragging=true;
            }
            if(now>Hub3DDragLastTime && (!Input.released || Input.x!=Hub3DDragLastX)){
                Hub3DDragVelocity=(Input.x-Hub3DDragLastX)/(now-Hub3DDragLastTime);
                Hub3DDragLastX=Input.x;
                Hub3DDragLastTime=now;
            }
            if(Hub3DDragging){
                const double desired=FMath::Clamp(Hub3DDragOrigin-dx/width,-1.0,1.0);
                const double limit=3.8*FMath::Min(0.04,double(GetWorld()->GetDeltaSeconds()));
                Hub3DSide+=FMath::Clamp(desired-Hub3DSide,-limit,limit);
            }
        }
        if(Input.released || Input.cancelled || !Input.down){
            if(Hub3DDragging){
                const double velocity=now-Hub3DDragLastTime<=0.10?Hub3DDragVelocity:0;
                const bool advance=FMath::Abs(dx)>=width*0.18
                    || (FMath::Abs(dx)>=24 && FMath::Abs(velocity)>=550 && velocity*dx>0);
                if(Input.released && !Input.cancelled && advance){
                    const double next=FMath::Clamp(selectedSide()+(dx<0?1.0:-1.0),-1.0,1.0);
                    HubArea=next<0?HubArea::Left:next>0?HubArea::Right:HubArea::Center;
                    HubView=HubView::Focused;
                    HubAreaSavePending=true;
                }
                Hub3DSideFrom=Hub3DSide;
                Hub3DSideTarget=selectedSide();
                Hub3DSlideStart=now;
                Input.tap=false;
                Pointer.cancel_until_release();
            }
            Hub3DTrackingDrag=false;
            Hub3DDragging=false;
        }
    }
    const double sideTarget=focused?selectedSide():0.0;
    if(HubReducedMotion){
        Hub3DSide=Hub3DSideFrom=Hub3DSideTarget=sideTarget;
    }else if(!Hub3DDragging){
        if(sideTarget!=Hub3DSideTarget){
            Hub3DSideFrom=Hub3DSide;
            Hub3DSideTarget=sideTarget;
            Hub3DSlideStart=now;
        }
        const double progress=FMath::SmoothStep(0.0,1.0,(now-Hub3DSlideStart)/slideDuration);
        Hub3DSide=FMath::Lerp(Hub3DSideFrom,Hub3DSideTarget,progress);
    }
    const bool sliding=Hub3DDragging || !FMath::IsNearlyEqual(Hub3DSide,sideTarget,0.001);
    if(HubAreaSavePending && !sliding && !Hub3DTrackingDrag){
        HubAreaSavePending=false;
        SavePresentationPreferences();
    }
    Hub3DLabelOpacity=HubReducedMotion?1.f:FMath::FInterpConstantTo(
        Hub3DLabelOpacity,sliding?0.f:1.f,GetWorld()->GetDeltaSeconds(),8.f);
    const double terminalSide=TerminalSector==HubArea::Left?-1.0:TerminalSector==HubArea::Right?1.0:0.0;
    TerminalCameraSide=HubReducedMotion?terminalSide:FMath::FInterpTo(
        TerminalCameraSide,terminalSide,static_cast<double>(GetWorld()->GetDeltaSeconds()),6.0);
    const double centerWeight=focused?1.0-FMath::SmoothStep(0.0,1.0,FMath::Abs(Hub3DSide)):0.0;
    const double leftShift=HubTerminalHD && focused?FMath::Max(0.,-double(Hub3DSide)):0.;
    const FVector plazaEye(focused?-1060-250*centerWeight+leftShift*115:portraitPanorama?-1780:-1520,Hub3DSide*470-150*centerWeight+leftShift*320,
        focused?298.0-22.0*centerWeight:305.0);
    FVector plazaLook(785,Hub3DSide*850-62*centerWeight,focused?368.0:380.0);
    if(HubUrbanScale){
        plazaLook.Z+=focused?140:240;
        if(focused && Hub3DSide<0){plazaLook.Y+=Hub3DSide*(HubTerminalHD?1470:625);}
        if(HubTerminalHD && focused){plazaLook.Y+=centerWeight*445.+FMath::Max(0.,double(Hub3DSide))*770.;}
    }
#if WITH_EDITOR
    if(HubScaleStudy()){
        const auto& m=Study();
        const double side=focused?Hub3DSide*3250:0;
        const FVector eye=m.Origin+FVector(focused?-4350:-8500,side,220);
        camera->SetAspectRatio(focused ? 9.f/16.f : 16.f/9.f);
        camera->SetFieldOfView((focused?72.f:78.f)/HubZoom.Current);
        Hub3DCamera->SetActorLocationAndRotation(PlazaOrigin+eye,FRotator(focused?12:12.5,0,0));
        if(HubYoungWolf){
            HubYoungWolf->GetOwner()->SetActorLocation(PlazaOrigin+eye+FVector(focused?1050:2300,-170,HubWalk.BaseZ-220));
        }
        return true;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("HubShoulderQA"))){
        const FVector shoulder(-525,-37,151);
        Hub3DCamera->SetActorLocationAndRotation(PlazaOrigin+shoulder,(plazaLook-shoulder).Rotation());
        return true;
    }
#endif
    FVector eye=FMath::Lerp(plazaEye,HubTerminalHD?FVector(2250,1110+TerminalCameraSide*125,310):FVector(390,-82+TerminalCameraSide*125,318),blend);
    FVector look=FMath::Lerp(plazaLook,HubTerminalHD?FVector(HubStation::Front,HubStation::Centre+TerminalCameraSide*180,710):FVector(960,TerminalCameraSide*180,275),blend);
    if(following){
        FVector nearEye,nearLook;
        follow.Pose(HubWalk.Feet,focused || portraitPanorama,frameDt,HubReducedMotion,nearEye,nearLook);
        const double t=FMath::SmoothStep(0.,1.,follow.Blend);
        // UE maintains vertical FOV here. Keeping the portrait sensor in a wide
        // window would magnify the horizontal angle and shrink the wolf.
        const double aspect=double(Canvas->SizeX)/FMath::Max(1,Canvas->SizeY);
        if(HubWalk.Modular && HubWalk.Feet.X>4500.){
            nearEye.Y=FMath::Clamp(nearEye.Y,1080.,2220.);
        }
        HubViews.Apply(HubWalk,focused?9./16.:aspect,nearEye,nearLook);
        if(!focused){camera->SetAspectRatio(float(FMath::Lerp(9./16.,aspect,t)));}
        const double followFov=focused?57.:portraitPanorama?65.:
            FMath::RadiansToDegrees(2.*FMath::Atan(aspect*FMath::Tan(FMath::DegreesToRadians(25.))));
        const double fov=FMath::Lerp(baseFov,followFov,t);
        camera->SetFieldOfView(static_cast<float>(FMath::RadiansToDegrees(2.*FMath::Atan(
            FMath::Tan(FMath::DegreesToRadians(fov*.5))/FMath::Lerp(HubZoom.Current,1.,HubViews.High)))));
        // Interpolate around the target rather than flying through it after a half turn.
        const FVector from=eye-look,to=nearEye-nearLook;
        const FRotator heading=from.Rotation()+(to.Rotation()-from.Rotation()).GetNormalized()*t;
        look=FMath::Lerp(look,nearLook,t);
        eye=look+heading.Vector()*FMath::Lerp(from.Size(),to.Size(),t);
    }
#if WITH_EDITOR
    if(followTest && (followFrame==90 || followFrame==145 || followFrame==180)){
        const bool home=followFrame==180;
        FVector2D base=FVector2D::ZeroVector,top=FVector2D::ZeroVector;
        const FVector floorPoint=PlazaOrigin+FVector(HubWalk.Feet,4);
        const bool visible=PlayerOwner->ProjectWorldLocationToScreen(floorPoint,base) &&
            PlayerOwner->ProjectWorldLocationToScreen(floorPoint+FVector(0,0,165),top);
        int32 pixelsX=0,pixelsY=0;
        PlayerOwner->GetViewportSize(pixelsX,pixelsY);
        const double portion=visible?(base.Y-top.Y)/FMath::Max(1,pixelsY):0.;
        const bool framed=visible && base.Y<.91*pixelsY && top.Y>.14*pixelsY &&
            base.X>.08*pixelsX && base.X<.92*pixelsX && portion>.18;
        const bool stable=home?(!following && eye.Equals(plazaEye,0.1)):
            (framed && follow.Blend==1. && HubWalk.Feet.Equals(FVector2D(-470,115),1.) &&
             FMath::IsNearlyEqual(follow.Yaw,followFrame==90?0.:90.,.1) &&
             FVector2D::Distance(FVector2D(look),HubWalk.Feet)<60 && eye.Z>165.);
        UE_LOG(LogTemp,Display,TEXT("LOBO_FOLLOW frame=%d stable=%d arm=%.3f portion=%.3f"),followFrame,stable,follow.Arm,portion);
    }
#endif
    Hub3DCamera->SetActorLocationAndRotation(PlazaOrigin+eye,(look-eye).Rotation());
    return true;
}

void AProbeArenaHUD::RestoreHub3DCamera()
{
    HubZoom=FProbeHubZoom{};
    HubFollow=FProbeHubFollow{};
    HideTerminalWorldDock();
    UpdateHubAmbientActors(false);
    HubPlazaWeather.Hide();
    RestoreHubSun();
    if(Hub3DCamera && PlayerOwner->GetViewTarget()==Hub3DCamera && IsValid(Hub3DOriginalCamera)){
        PlayerOwner->SetViewTarget(Hub3DOriginalCamera);
        Hub3DApproach=0;
        Hub3DTrackingDrag=Hub3DDragging=false;
    }
}

void AProbeArenaHUD::CreateHubSky()
{
    auto* material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Hub/SceneArt/M_HubSky.M_HubSky"));
    auto* sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(!material || !sphere){return;}
#if WITH_EDITOR
    if(FApp::CanEverRender()){material->EnsureIsComplete();}
#endif
    auto* dome=GetWorld()->SpawnActor<AStaticMeshActor>(PlazaOrigin,FRotator::ZeroRotator);
    if(!dome){return;}
    auto* mesh=dome->GetStaticMeshComponent();
    mesh->SetMobility(EComponentMobility::Movable);
    mesh->SetStaticMesh(sphere);
    mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    mesh->SetCastShadow(false);
    dome->SetActorScale3D(FVector(1000.0));
    dome->SetActorHiddenInGame(true);
    HubSkyMaterial=mesh->CreateDynamicMaterialInstance(0,material);
    if(!HubSkyMaterial){dome->Destroy();return;}
    HubSkyDome=dome;
    for(TActorIterator<AVolumetricCloud> cloud(GetWorld());cloud;++cloud){
        if(!cloud->IsHidden()){HubOriginalClouds.Add(*cloud);}
    }
    UE_LOG(LogTemp,Display,TEXT("HUB_SKY_DOME_READY"));
}

void AProbeArenaHUD::RestoreHubSun()
{
    if(IsValid(Hub3DCamera)){
        if(auto* fog=Hub3DCamera->FindComponentByClass<UExponentialHeightFogComponent>()){fog->SetVisibility(false);}
    }
    if(HubSkyDome && !HubSkyDome->IsHidden()){
        HubSkyDome->SetActorHiddenInGame(true);
        for(const auto& cloud:HubOriginalClouds){
            if(auto* actor=cloud.Get()){actor->SetActorHiddenInGame(false);}
        }
    }
    if(!HubSunInUse || !HubSun){return;}
    HubSunInUse=false;
    HubSun->SetActorRotation(HubSunBaseRotation);
    auto* sun=HubSun->FindComponentByClass<UDirectionalLightComponent>();
    sun->SetLightColor(HubSunBaseColor);
    sun->SetIntensity(HubSunBaseIntensity);
}

void AProbeArenaHUD::UpdateHub3DAtmosphere()
{
    struct Lighting {
        FLinearColor light;
        float intensity;
        FRotator sunAngle;
        float exposure;
        float saturation;
        float fill;
    };
    static const Lighting periods[]={
        {{1.f,0.73f,0.51f},0.61f,{-16,-110,0},-0.45f,1.02f,0.63f},
        {{1.f,0.87f,0.65f},0.90f,{-40,-42,0},-0.14f,1.04f,1.15f},
        {{1.f,0.56f,0.34f},0.48f,{-13,110,0},-0.60f,1.04f,0.58f},
        {{0.58f,0.72f,1.f},0.27f,{3,125,0},-0.14f,0.97f,0.85f}
    };
    const int32 timePeriod=ResolveHubTimePeriod();
    const auto& period=periods[timePeriod-1];
    const float storm=FMath::SmoothStep(.55f,1.f,HubRainAmount);
    if(auto* fog=Hub3DCamera->FindComponentByClass<UExponentialHeightFogComponent>()){
        const FLinearColor haze=timePeriod==4?FLinearColor(.034f,.079f,.165f):
            (timePeriod==2?FLinearColor(.23f,.36f,.53f):FLinearColor(.30f,.235f,.28f));
        const FLinearColor stormHaze=timePeriod==4?FLinearColor(.048f,.086f,.142f):FLinearColor(.133f,.184f,.244f);
        fog->SetFogInscatteringColor(FMath::Lerp(haze,stormHaze,storm));
        fog->SetFogDensity(.18f+.085f*storm);
        fog->SetVisibility(true);
    }
#if PLATFORM_ANDROID || PLATFORM_IOS
    // Mobile QA uses a different exposure response from the desktop renderer.
    static const float mobileSun[]={1.6f,2.3f,1.35f,0.55f};
    static const float mobileFill[]={0.20f,0.21f,0.18f,0.15f};
#endif
    const float weather=HubWeatherPreview==2?1.f:HubWeatherPreview==1?0.55f:0.f;
    const float blend=HubReducedMotion?1.f:FMath::Clamp(GetWorld()->GetDeltaSeconds()*4.f,0.f,1.f);
    HubRainAmount=FMath::Lerp(HubRainAmount,weather,blend);
    if(HubPlazaStone){
        const float wetnessSpeed=HubRainAmount>HubStoneWetness?1.6f:0.24f;
        HubStoneWetness=HubReducedMotion?HubRainAmount:
            FMath::FInterpTo(HubStoneWetness,HubRainAmount,GetWorld()->GetDeltaSeconds(),wetnessSpeed);
        HubPlazaStone->SetScalarParameterValue(TEXT("Umidade"),HubStoneWetness);
    }
    if(!HubReducedMotion && Flow.screen()==rpg::presentation::UiScreen::Hub){
        HubAmbientElapsed+=GetWorld()->GetDeltaSeconds();
    }
    if(HubFountainWater){
        HubFountainWater->SetScalarParameterValue(TEXT("MotionSeconds"),HubReducedMotion?0.f:HubAmbientElapsed);
    }

    const int32 quality=HubDetailLevel();
    static const float practicalLevels[]={0.46f,0.03f,0.74f,1.f};
    const float practicalLevel=FMath::Max(practicalLevels[timePeriod-1],HubRainAmount*.53f+storm*.29f);
    // Shared sky tint for the pool and glazed stone. Alpha gates lamp streaks on low detail.
    static const FLinearColor skyColors[]={
        {.20f,.125f,.10f},{.16f,.245f,.34f},{.225f,.10f,.07f},{.026f,.064f,.135f}
    };
    FLinearColor skyTint=FMath::Lerp(skyColors[timePeriod-1],FLinearColor(.056f,.089f,.14f),HubRainAmount*.55f);
    skyTint.A=quality>0 && HubUrbanLights.Num()>=4?practicalLevel:0.f;
    if(HubPlazaStone){HubPlazaStone->SetVectorParameterValue(TEXT("PlazaSky"),skyTint);}
    if(HubFountainWater){
        HubFountainWater->SetVectorParameterValue(TEXT("PlazaSky"),skyTint);
        HubFountainWater->SetScalarParameterValue(TEXT("Umidade"),HubRainAmount);
    }
    if(HubUrbanSignal){
        const float pulse=HubReducedMotion?0.f:0.07f*FMath::Sin(HubAmbientElapsed*0.86f);
        HubUrbanSignal->SetScalarParameterValue(TEXT("Intensidade"),0.32f+practicalLevel*1.05f+pulse);
    }
    for(int32 i=0;i<HubUrbanLights.Num();++i){
        auto* light=HubUrbanLights[i].Get();
        if(!light){continue;}
        // The lightest profile keeps the emissive geometry and one practical near the plaza.
        const bool budgetAllows=quality>=2 || (quality==1 && i<3) || i==0;
        const float target=budgetAllows?practicalLevel*(i+1==HubUrbanLights.Num()?1050.f:1850.f):0.f;
        if(!FMath::IsNearlyEqual(light->Intensity,target,0.5f)){
            light->SetIntensity(FMath::Lerp(light->Intensity,target,blend));
        }
    }
    if(Flow.screen()==rpg::presentation::UiScreen::Hub){
        HubPlazaWeather.Update(GetWorld()->GetDeltaSeconds(),HubRainAmount,HubReducedMotion,quality);
    }else{
        HubPlazaWeather.Hide();
    }

    if(HubSkyDome && HubSkyMaterial){
        if(HubSkyDome->IsHidden()){
            HubSkyDome->SetActorHiddenInGame(false);
            for(const auto& cloud:HubOriginalClouds){
                if(auto* actor=cloud.Get()){actor->SetActorHiddenInGame(true);}
            }
        }
        static const FVector2D skyProfiles[]={{0.52,0.62},{1.0,0.0},{0.38,0.86},{0.0,0.0}};
        HubSkyLighting=FMath::Lerp(HubSkyLighting,skyProfiles[timePeriod-1],static_cast<double>(blend));
        HubSkyMaterial->SetScalarParameterValue(TEXT("Daylight"),static_cast<float>(HubSkyLighting.X));
        HubSkyMaterial->SetScalarParameterValue(TEXT("Warmth"),static_cast<float>(HubSkyLighting.Y));
        HubSkyMaterial->SetScalarParameterValue(TEXT("Weather"),HubRainAmount);
        const FVector2D cloudOffset=HubPlazaWeather.GetCloudOffset();
        HubSkyMaterial->SetVectorParameterValue(TEXT("PlazaCloudOffset"),FLinearColor(cloudOffset.X,cloudOffset.Y,0,0));
        HubSkyMaterial->SetScalarParameterValue(TEXT("MoonPhase"),static_cast<float>(HubMoonPhase()));
    }

    if(HubSun){
        HubSunInUse=true;
        auto* sun=HubSun->FindComponentByClass<UDirectionalLightComponent>();
        const FRotator sunAngle=period.sunAngle;
        const auto currentAngle=HubSun->GetActorRotation();
        if(!currentAngle.Equals(sunAngle,0.08f)){
            const auto angle=FQuat::Slerp(currentAngle.Quaternion(),sunAngle.Quaternion(),blend);
            HubSun->SetActorRotation(angle);
        }
#if PLATFORM_ANDROID || PLATFORM_IOS
        const float lux=mobileSun[timePeriod-1]*(1.f-weather*0.65f);
#else
        const float daylight=FMath::Max(5.f,HubSunBaseIntensity);
        const float lux=daylight*period.intensity*(1.f-weather*0.65f);
#endif
        if(!FMath::IsNearlyEqual(sun->Intensity,lux,0.01f)){
            sun->SetIntensity(FMath::Lerp(sun->Intensity,lux,blend));
        }
        const auto skyLight=HubSunBaseColor*FMath::Lerp(period.light,FLinearColor(0.47f,0.60f,0.82f),weather*0.75f);
        const auto currentColor=sun->GetLightColor();
        if(!currentColor.Equals(skyLight,0.005f)){sun->SetLightColor(FMath::Lerp(currentColor,skyLight,blend));}
    }

    auto* view=Hub3DCamera->GetCameraComponent();
    view->PostProcessBlendWeight=1.f;
    auto& atmosphere=view->PostProcessSettings;
    if(!atmosphere.bOverride_AutoExposureBias){atmosphere.AutoExposureBias=0.f;}
    if(!atmosphere.bOverride_ColorSaturation){atmosphere.ColorSaturation=FVector4(1,1,1,1);}
    atmosphere.bOverride_AutoExposureBias=true;
    atmosphere.bOverride_ColorSaturation=true;
    atmosphere.bOverride_BloomIntensity=true;
    atmosphere.BloomIntensity=timePeriod==4?0.18f:0.13f;
    atmosphere.bOverride_MotionBlurAmount=true;
    atmosphere.MotionBlurAmount=0.f;
    atmosphere.AutoExposureBias=FMath::Lerp(atmosphere.AutoExposureBias,period.exposure-weather*.47f+storm*.14f,blend);
    atmosphere.ColorSaturation.W=FMath::Lerp(atmosphere.ColorSaturation.W,
        double(period.saturation*(1.f-weather*0.33f)),double(blend));

    if(HubAtmosphereLight && HubAtmosphereLight->Mobility!=EComponentMobility::Static){
#if PLATFORM_ANDROID || PLATFORM_IOS
        const float target=HubAtmosphereBaseIntensity*mobileFill[timePeriod-1]*(1.f-weather*.38f+storm*.10f);
#else
        const float target=HubAtmosphereBaseIntensity*period.fill*(1.f-weather*.47f+storm*.19f);
#endif
        const FLinearColor plazaFill=timePeriod==4?FLinearColor(0.64f,0.76f,1.f):FLinearColor(0.63f,0.79f,1.f);
        const auto color=HubAtmosphereBaseColor*FMath::Lerp(plazaFill,FLinearColor(0.56f,0.72f,1.f),weather*0.65f);
        if(!FMath::IsNearlyEqual(HubAtmosphereLight->Intensity,target,0.5f)){
            HubAtmosphereLight->SetIntensity(FMath::Lerp(HubAtmosphereLight->Intensity,target,blend));
        }
        const auto current=HubAtmosphereLight->GetLightColor();
        if(!current.Equals(color,0.005f)){HubAtmosphereLight->SetLightColor(FMath::Lerp(current,color,blend));}
    }
}

void AProbeArenaHUD::DrawHub3DWeather(const rpg::presentation::Rect& scene)
{
    if(scene.width<32 || scene.height<32){return;}

    if(!HubSkyMaterial && ResolveHubTimePeriod()==4){
        // Fallback celestial details for a project without the sky material.
        const float visibility=FMath::Clamp(1.f-HubRainAmount*1.65f,0.f,1.f);
        if(visibility>0.01f){
            const double skyHeight=scene.height*0.24;
            for(int32 index=0;index<55;++index){
                const double offset=FMath::Frac(0.12+index*0.61803398875);
                const double along=offset-Hub3DSide*0.13;
                const double x=scene.x+scene.width*(along-FMath::FloorToDouble(along));
                const double y=scene.y+skyHeight*(0.07+0.88*FMath::Frac(index*0.41421356237));
                const float size=index%11==0?2.f:1.f;
                DrawRect(FLinearColor(0.78f,0.87f,1.f,visibility*(index%11==0?0.82f:0.42f)),
                    x,y,size,size);
            }
            const double phase=HubMoonPhase();
            const double terminator=FMath::Cos(phase*UE_TWO_PI);
            const double centerX=scene.x+scene.width*(0.74-Hub3DSide*0.14);
            const double centerY=scene.y+skyHeight*0.50;
            const double radius=FMath::Clamp(scene.width*0.027,8.0,25.0);
            constexpr int32 bands=40;
            const double step=2.0*radius/bands;
            for(int32 band=0;band<bands;++band){
                const double y=(band+0.5)*step-radius;
                const double edge=FMath::Sqrt(radius*radius-y*y);
                const double litWidth=(1.0-terminator)*edge;
                if(litWidth<0.2){continue;}
                const double left=phase<0.5?centerX-edge:centerX+edge-litWidth;
                DrawRect(FLinearColor(0.87f,0.91f,1.f,visibility*0.92f),
                    left,centerY+y-step*0.5,litWidth,step);
            }
        }
    }

}

const rpg::presentation::HubHotspot* AProbeArenaHUD::DrawHubEntrances(
    const rpg::presentation::Rect& scene,const rpg::presentation::Rect& actions,const rpg::presentation::Rect& toggle)
{
    using namespace rpg::presentation;
    const auto doors=HubWalk.Doors();
    const bool canUse=InputWindowActive && PopupLines.IsEmpty() && HubNavigationAction==INDEX_NONE &&
        !HubZoom.Captured && !Input.cancelled && !HubFollow.Dragged && HubViews.Stable();
    const auto button=[&](Rect area,const FString& label,bool hot){
        DrawRect(FLinearColor(.008f,.032f,.068f,.94f),area.x,area.y,area.width,area.height);
        DrawRect(hot?FLinearColor(1.f,.65f,.16f):FLinearColor(.05f,.7f,.82f),
            area.x,area.y+area.height-2,area.width,2);
        float w=0,h=0;
        GetTextSize(label,w,h,HubBodyFont);
        const float scale=FMath::Min(.9f,float((area.width-12)/FMath::Max(1.f,w)));
        DrawText(label,FColor::White,area.x+(area.width-w*scale)*.5,area.y+(area.height-h*scale)*.5,HubBodyFont,scale);
        return canUse && pointer_clicked(Input,area);
    };
    const auto findLink=[&](const char* id)->const HubHotspot*{
        for(const auto& link:HubLinks){if(link.id==id){return &link;}}
        return nullptr;
    };
    const double left=scene.x+8,space=toggle.x-left-6;
    if(space<toggle.height){return nullptr;}
    const Rect menu{left,toggle.y,FMath::Min(116.,space),toggle.height};
    if(button(menu,HubWalk.Destinations?TEXT("Fechar"):TEXT("Ir até"),false)){
        HubWalk.Destinations=!HubWalk.Destinations;
        HubFollow.CancelDrag();
        Input.tap=false;
        return nullptr;
    }
    if(HubWalk.Destinations){
        const double width=FMath::Min(430.,scene.width-16);
        const double x=scene.x+(scene.width-width)*.5;
        const double pitch=toggle.height+4;
        const double room=menu.y-FMath::Max(scene.y,actions.y+actions.height)-5;
        const int rows=FMath::Clamp(FMath::FloorToInt(room/pitch),1,4);
        const int cols=(doors.Num()+rows-1)/rows;
        for(int i=0;i<doors.Num();++i){
            const auto& door=doors[i];
            const auto* link=findLink(door.Id);
            if(!link){continue;}
            const Rect tile{x+(i%cols)*width/cols,menu.y-(rows-i/cols)*pitch,width/cols-4,toggle.height};
            if(button(tile,UTF8_TO_TCHAR(link->label.c_str()),HubWalk.Near(door.At))){
                if(FVector2D::Distance(HubWalk.Feet,door.At)<8){HubWalk.Route.Reset();}
                else if(!HubWalk.Go(door.At)){continue;}
                HubWalk.Destinations=false;
                Input.tap=false;
                return nullptr;
            }
        }
        return nullptr;
    }
    bool overButton=contains(toggle,Input.x,Input.y) || contains(toggle,Input.origin_x,Input.origin_y) ||
                    contains(menu,Input.x,Input.y) || contains(menu,Input.origin_x,Input.origin_y);
#if PLATFORM_WINDOWS
    if(HubWalk.Modular && menu.y-menu.height-6>actions.y+actions.height){
        const bool back=HubWalk.Feet.X>16500 || (!HubWalk.Route.IsEmpty() && HubWalk.Route[0].X>16500);
        const Rect trip{menu.x,menu.y-menu.height-6,menu.width,menu.height};
        // Reserve the centre for the existing Entrar button when near a door.
        const bool near=doors.ContainsByPredicate([&](const auto& door){return HubWalk.Near(door.At);});
        const Rect lane{trip.x,trip.y-(near && scene.width<522?menu.height+4:0.),trip.width,trip.height};
        if(button(lane,back?TEXT("Praça frontal"):TEXT("Rodoviária"),true)){
            const FVector2D goal=back?FVector2D(4610,1640):FVector2D(17200,1650);
            if(HubWalk.Go(goal) && HubWalk.Feet.X>4500 && !HubViews.Overview()){
                HubFollow.Yaw=back?180.:0.;
                if(HubViews.Eyes()){HubViews.EyeYaw=HubFollow.Yaw;}
            }
            Input.tap=false;
            return nullptr;
        }
        overButton|=contains(lane,Input.x,Input.y) || contains(lane,Input.origin_x,Input.origin_y);
    }
    const auto hit=[&](const Rect& area){
        return contains(area,Input.x,Input.y) || contains(area,Input.origin_x,Input.origin_y);
    };
    const double gap=toggle.x-menu.x-menu.width-10;
    if(gap>=toggle.height){
        const Rect view{menu.x+menu.width+5,menu.y,FMath::Min(145.,gap),menu.height};
        const TCHAR* next=HubViews.Eyes()?TEXT("Elevada"):HubViews.Overview()?TEXT("3ª pessoa"):TEXT("1ª pessoa");
        if(button(view,view.width<88?FString(TEXT("V")):FString(TEXT("V · "))+next,false)){
            HubViews.Next(HubFollow.Yaw);
            HubFollow.CancelDrag();
            Input.tap=false;
            return nullptr;
        }
        overButton|=hit(view);
    }
    const double top=FMath::Max(scene.y,actions.y+actions.height)+10;
    const double bottom=menu.y-menu.height-12;
    const double side=FMath::Min(144.,FMath::Min(scene.width*.26,(bottom-top)*.4));
    const Rect radar{left,top,side,side};
    const auto active=[&](FVector2D at){return !HubWalk.Route.IsEmpty() && HubWalk.Route[0].Equals(at,.1);};
    const FLinearColor cyan(.04f,.89f,1.f),gold(1.f,.59f,.09f);
    if(side>=80){
        // Local map, forward up. Distant doors stay visible on the perimeter.
        overButton|=hit(radar);
        DrawRect(FLinearColor(.005f,.025f,.06f,.84f),left,top,side,side);
        const FVector2D mid(left+side*.5,top+side*.5);
        const double radius=side*.42;
        const double bearing=HubViews.Bearing(HubFollow.Yaw);
        const auto orient=[&](FVector2D delta){
            const FVector2D v=delta.GetRotated(-bearing);
            return FVector2D(v.Y,-v.X);
        };
        const auto plot=[&](FVector2D pos){
            const auto v=orient(pos-HubWalk.Feet);
            return mid+v*(radius/FMath::Max(1520.,v.Size()));
        };
        const auto line=[&](FVector2D a,FVector2D b,FLinearColor color,float thickness){
            DrawLine(a.X,a.Y,b.X,b.Y,color,thickness);
        };
        const FLinearColor grid(.14f,.47f,.62f,.72f);
        for(int i=0;i<32;++i){
            line(mid+FVector2D(0,-radius).GetRotated(i*11.25),
                 mid+FVector2D(0,-radius).GetRotated((i+1)*11.25),grid,1);
        }
        const auto north=orient({1,0}),east=orient({0,1});
        line(mid-north*radius,mid+north*radius,grid,1);
        line(mid-east*radius,mid+east*radius,grid,1);
        const auto n=mid+north*(radius-9);
        DrawText(TEXT("N"),FColor::White,n.X-4,n.Y-7,HubBodyFont,.65f);
        FVector2D prev=mid;
        for(int32 j=HubWalk.Route.Num()-1;j>=0;--j){
            const auto p=plot(HubWalk.Route[j]);
            line(prev,p,gold,2);
            prev=p;
            if((p-mid).Size()>=radius-.1){break;}
        }
        for(const auto& door:doors){
            const auto p=plot(door.At);
            const bool hot=active(door.At) || HubWalk.Near(door.At);
            const double size=hot?8.:5.;
            DrawRect(hot?gold:FLinearColor::White,p.X-size*.5,p.Y-size*.5,size,size);
        }
        // The mesh faces local +Y at yaw zero. In first person the gaze is independent.
        const double heading=HubViews.Eyes()?HubViews.EyeYaw:HubWalk.Yaw+90.;
        const FVector2D nose=mid+orient(FVector2D(1,0).GetRotated(heading))*8.;
        const auto wing=(nose-mid).GetRotated(125.);
        line(mid+wing,nose,cyan,3);
        line(mid+wing.GetRotated(110.),nose,cyan,3);
        DrawRect(cyan,left,top+side-2,side,2);
    }
    if(HubViews.Overview() && HubViews.Stable() && bottom>top){
        // Move only the labels when two doors project onto one another.
        const double tileW=FMath::Min(110.,(scene.width-24)/3.);
        const double tileH=menu.height;
        const double xmax=scene.x+scene.width-8-tileW,ymax=bottom-tileH;
        TArray<Rect,TInlineAllocator<16>> occupied;
        if(side>=80){occupied.Add(radar);}
        const auto project=[&](FVector2D at,FVector2D& pos){
            FVector2D px;
            if(!PlayerOwner->ProjectWorldLocationToScreen(PlazaOrigin+FVector(at,HubWalk.Height(at)+85),px)){return false;}
            const auto point=viewport_to_canvas(px.X,px.Y,CanvasCoordinates);
            if(!point){return false;}
            pos=FVector2D(point->x,point->y);
            return true;
        };
        FVector2D wolf;
        if(project(HubWalk.Feet,wolf)){occupied.Add(Rect{wolf.X-14,wolf.Y-18,28,36});}
        for(const auto& door:doors){
            FVector2D at;
            if(project(door.At,at)){occupied.Add(Rect{at.X-7,at.Y-7,14,14});}
        }
        struct FPin {Rect Area;int Index;};
        TArray<FPin,TInlineAllocator<7>> pins;
        if(tileW>=48 && ymax>=top){
            for(int i=0;i<doors.Num();++i){
                FVector2D anchor;
                if(!project(doors[i].At,anchor) || !findLink(doors[i].Id)){continue;}
                // Fan the close plaza labels outwards, keeping views of the doors clear.
                const auto& id=findLink(doors[i].Id)->id;
                const bool narrow=scene.width<scene.height;
                FVector2D offset(0,-tileH*1.25);
                if(id=="lab-exp"){offset={-tileW,-tileH*.6};}
                else if(id=="plaza"){offset={-tileW,narrow?tileH:0.};}
                else if(id=="games"){offset={narrow?-tileW*.55:0.,-tileH*2.1};}
                else if(id=="arena-pvp"){offset=narrow?FVector2D(15,-tileH*1.25):FVector2D(tileW,-25);}
                else if(id=="pub"){offset=narrow?FVector2D(0,tileH*1.55):FVector2D(tileW,0);}
                const FVector2D preferred=anchor+offset;
                double best=DBL_MAX;
                Rect place{};
                const double stepY=FMath::Max((ymax-top)/24.,(tileH+6)/3.);
                const double stepX=FMath::Max((xmax-left)/32.,(tileW+6)/4.);
                for(double y=top;y<=ymax;y+=stepY){
                    for(double x=left;x<=xmax;x+=stepX){
                        const double cost=FVector2D::DistSquared(preferred,FVector2D(x+tileW*.5,y+tileH*.5));
                        if(cost>=best || occupied.ContainsByPredicate([&](const Rect& r){
                            return x<r.x+r.width+3 && x+tileW+3>r.x && y<r.y+r.height+3 && y+tileH+3>r.y;
                        })){continue;}
                        place={x,y,tileW,tileH};
                        best=cost;
                    }
                }
                if(best==DBL_MAX){continue;}
                occupied.Add(place);
                pins.Add(FPin{place,i});
                const auto tint=active(doors[i].At)?gold:cyan;
                DrawLine(anchor.X,anchor.Y,place.x+tileW*.5,place.y+tileH*.5,tint,1.6f);
                DrawRect(tint,anchor.X-3,anchor.Y-3,6,6);
            }
        }
#if WITH_EDITOR
        if(HubViewsFrame==142){
            int32 clear=0;
            for(const auto& pin:pins){
                FVector2D at;
                if(project(doors[pin.Index].At,at) && contains(scene,at.X,at.Y) && at.Y>top && at.Y<menu.y &&
                   !contains(radar,at.X,at.Y) && !pins.ContainsByPredicate([&](const FPin& item){
                       return contains(item.Area,at.X,at.Y);
                   })){++clear;}
            }
            UE_LOG(LogTemp,Display,TEXT("LOBO_VIEWS pins=%d clear=%d"),pins.Num(),clear);
        }
#endif
        for(const auto& pin:pins){
            const auto& door=doors[pin.Index];
            const auto* link=findLink(door.Id);
            overButton|=hit(pin.Area);
            bool pick=button(pin.Area,UTF8_TO_TCHAR(link->label.c_str()),active(door.At) || HubWalk.Near(door.At));
#if WITH_EDITOR
            if(HubViewsFrame==160 && link->id=="terminal"){pick=true;}
#endif
            if(pick){
                if(FVector2D::Distance(HubWalk.Feet,door.At)<8){HubWalk.Route.Reset();}
                else{HubWalk.Go(door.At);}
                Input.tap=false;
                return nullptr;
            }
        }
    }
#endif
    for(const auto& door:doors){
        if(!HubWalk.Near(door.At)){continue;}
        const auto* link=findLink(door.Id);
        if(!link){continue;}
        const double width=FMath::Min(248.,scene.width-16);
        const Rect enter{scene.x+(scene.width-width)*.5,menu.y-menu.height-6,width,menu.height};
        const FString text=FString(TEXT("Entrar · "))+UTF8_TO_TCHAR(link->label.c_str());
        bool confirm=button(enter,text,true) || (canUse && !SearchActive && PlayerOwner->WasInputKeyJustPressed(EKeys::E));
        overButton|=contains(enter,Input.x,Input.y) || contains(enter,Input.origin_x,Input.origin_y);
#if WITH_EDITOR
        if(HubEntranceTest() && link->id==HubEntranceTest() && HubWalk.TestStep==1){
            UE_LOG(LogTemp,Display,TEXT("LOBO_DOOR arrived=%s floor=%.0f"),UTF8_TO_TCHAR(door.Id),HubWalk.Height(HubWalk.Feet));
            confirm=true;
            HubWalk.TestStep=2;
        }
        if(HubEntranceTest() && HubWalk.TestStep==2 && !HubWalk.Resume && !confirm){
            const bool match=HubWalk.Feet.Equals(door.At,.1) &&
                FMath::IsNearlyEqual(HubFollow.Yaw,HubWalk.SavedYaw,.01) &&
                FMath::IsNearlyEqual(HubFollow.Elevation,HubWalk.SavedElevation,.01) &&
                FMath::IsNearlyEqual(HubZoom.Target,HubWalk.SavedZoom,.01);
            UE_LOG(LogTemp,Display,TEXT("LOBO_DOOR returned=%d"),match);
            HubWalk.TestStep=3;
        }
#endif
        if(confirm){
            HubWalk.Resume=true;
            HubWalk.SavedYaw=HubFollow.Yaw;
            HubWalk.SavedElevation=HubFollow.Elevation;
            HubWalk.SavedZoom=HubZoom.Target;
            HubFollow.CancelDrag();
            Input.tap=false;
            Pointer.cancel_until_release();
            return link;
        }
        break;
    }
    if(!HubFollow.Dragged && HubViews.Stable() && !overButton){DrawHubWalk(scene,actions);}
    return nullptr;
}

const rpg::presentation::HubHotspot* AProbeArenaHUD::DrawHub3DScene(const rpg::presentation::Rect& scene,bool focused,const rpg::presentation::Rect& actions)
{
    using namespace rpg::presentation;
    if(Flow.screen()!=UiScreen::Hub || Hub3DApproach>0.01 || Hub3DLabelOpacity<=0.f){return nullptr;}
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("HubHideSigns"))){return nullptr;}
#endif
    const bool interactive=Hub3DLabelOpacity>=1.f && !Hub3DDragging;
    TMap<FName,FVector> editableAnchors;
    if(GetWorld()->GetMapName().EndsWith(TEXT("EditableHub"))){
        for(TActorIterator<ATargetPoint> it(GetWorld());it;++it){
            if(it->Tags.Num()==2 && it->Tags[0]==FName(TEXT("HubDestination"))){
                editableAnchors.Add(it->Tags[1],it->GetActorLocation());
            }
        }
    }
    const auto* uiSettings=GetDefault<UUserInterfaceSettings>();
    const double minimumTouch=48.0*FMath::Max(1.f,uiSettings->GetDPIScaleBasedOnSize(
        FIntPoint(Canvas->SizeX,Canvas->SizeY)));
    constexpr double edgeMargin=8.0;
    const Rect available{scene.x+edgeMargin,scene.y+edgeMargin,scene.width-2.0*edgeMargin,scene.height-2.0*edgeMargin};
    if(available.width<minimumTouch || available.height<minimumTouch){return nullptr;}
    TArray<Rect,TInlineAllocator<8>> targets;
    targets.Add(actions);
    const double followWidth=FMath::Max(124.,minimumTouch);
    const Rect toggle{available.x+available.width-followWidth,available.y+available.height-minimumTouch,
                      followWidth,minimumTouch};
    bool offer=HubYoungWolf && HubStride && available.width>=followWidth && toggle.y>=actions.y+actions.height;
#if WITH_EDITOR
    offer=offer && !HubScaleStudy() && !FParse::Param(FCommandLine::Get(),TEXT("HubShoulderQA"));
#endif
    if(offer){
        targets.Add(toggle);
        const FString label=HubFollow.Enabled?TEXT("Navegar"):TEXT("Seguir Felipe");
        float w=0,h=0;
        GetTextSize(label,w,h,HubBodyFont);
        const float scale=FMath::Min(.85f,float((toggle.width-12)/FMath::Max(1.f,w)));
        DrawRect(FLinearColor(.01f,.04f,.08f,.85f),toggle.x,toggle.y,toggle.width,toggle.height);
        DrawRect(FLinearColor(.02f,.65f,.82f),toggle.x,toggle.y+toggle.height-2,toggle.width,2);
        DrawText(label,FColor::White,toggle.x+(toggle.width-w*scale)*.5,toggle.y+(toggle.height-h*scale)*.5,HubBodyFont,scale);
        if(interactive && InputWindowActive && PopupLines.IsEmpty() && pointer_clicked(Input,toggle)){
            HubWalk.Destinations=false;
            HubFollow.Set(!HubFollow.Enabled);
            Input.tap=false;
            Pointer.cancel_until_release();
            return nullptr;
        }
    }
    if(HubFollow.Enabled || HubFollow.Blend>0){
        if(!offer){HubFollow.Set(false);}
        if(HubFollow.Enabled && HubFollow.Blend==1.){
            return DrawHubEntrances(scene,actions,toggle);
        }
        return nullptr;
    }
    const HubHotspot* selected=nullptr;
    for(std::size_t index=0;index<HubLinks.size();++index){
        const auto& link=HubLinks[index];
        const DestinationAnchor* anchor=nullptr;
        for(const auto& candidate:DestinationAnchors){
            if(candidate.id==link.id){anchor=&candidate;break;}
        }
        if(!anchor || (focused && anchor->area!=HubArea)){continue;}
        FVector2D projected;
        const auto* placed=editableAnchors.Find(FName(UTF8_TO_TCHAR(link.id.c_str())));
        FVector marker=placed?*placed:PlazaOrigin+anchor->point;
#if WITH_EDITOR
        if(HubUrbanScale && link.id=="lab-exp"){marker.Z-=140;}
        if(HubTerminalHD && link.id=="terminal"){marker=PlazaOrigin+FVector(HubStation::Front,HubStation::Centre,1410);}
        if(HubTerminalHD && link.id=="library"){marker=PlazaOrigin+FVector(HubStation::LibraryX,HubStation::LibraryY,2600);}
        else if(HubUrbanScale && link.id=="library"){marker=PlazaOrigin+Study().Live+FVector(0,-3166,2650);}
#endif
        if(!PlayerOwner->ProjectWorldLocationToScreen(marker,projected)){continue;}
        // Offset only the UI anchor. Leave the destination and the station's fanlight in place.
        if(link.id=="terminal"){projected.Y-=focused?17.0:22.0;}
        const auto point=viewport_to_canvas(projected.X,projected.Y,CanvasCoordinates);
        if(!point || !contains(scene,point->x,point->y)){continue;}
        FString label(UTF8_TO_TCHAR(link.label.c_str()));
        if(link.id=="terminal"){label+=TEXT(" · História");}
        const bool events=link.id=="lab-exp" && link.route==HubRoute::SpecialEvent;
        if(events){label+=TEXT(" · Eventos");}
        float width=0,height=0;
        GetTextSize(label,width,height,HubLabelFont?HubLabelFont.Get():HubTitleFont.Get());
        constexpr double textInset=27.0;
        const float scale=FMath::Min(focused?0.62f:0.54f,
            static_cast<float>((available.width-textInset-9.0)/FMath::Max(width,1.f)));
        const double badgeWidth=FMath::Max(minimumTouch,width*scale+textInset+9.0);
        const double badgeHeight=FMath::Max(24.0,height*scale+7.0);
        const double hitHeight=FMath::Max(minimumTouch,badgeHeight);
        const double preferredX=point->x-badgeWidth*(events && !focused?0.75:0.5);
        const double maxX=available.x+available.width-badgeWidth;
        const auto collides=[&](const Rect& box){
            return Algo::AnyOf(targets,[&](const Rect& other){
                return box.x<other.x+other.width+3.0 && box.x+box.width+3.0>other.x &&
                    box.y<other.y+other.height+3.0 && box.y+box.height+3.0>other.y;
            });
        };
        Rect target{0,0,badgeWidth,hitHeight};
        bool found=false;
        for(const double offset:{0.,-1.,1.,-2.,2.,-3.,3.}){
            target.y=FMath::Clamp(point->y-hitHeight/2.0+offset*(hitHeight+4.0),
                available.y,available.y+available.height-hitHeight);
            // Try sliding along the facade before moving to another row.
            for(double shift:{0.,-0.35,0.35}){
                target.x=FMath::Clamp(preferredX+shift*badgeWidth,available.x,maxX);
                if(!collides(target)){found=true;break;}
            }
            if(found){break;}
        }
        if(!found){continue;}
        targets.Add(target);
        const double x=target.x;
        const double y=target.y+(hitHeight-badgeHeight)/2.0;
        const bool hover=interactive && InputWindowActive && contains(target,Input.x,Input.y);
        const float opacity=Hub3DLabelOpacity;
        FLinearColor accent=link.id=="terminal"?FLinearColor(1.f,.70f,.21f):
            events?FLinearColor(.28f,1.f,.66f):link.id=="library"?FLinearColor(.72f,.46f,1.f):FLinearColor(.12f,.85f,.96f);
        accent.A=(hover?1.f:.84f)*opacity;
        const FVector2D center(x+badgeWidth/2.0,y+badgeHeight/2.0);
        if(!contains({x,y,badgeWidth,badgeHeight},point->x,point->y)){
            const double connectorX=FMath::Clamp(point->x,x+3.0,x+badgeWidth-3.0);
            const double connectorY=FMath::Clamp(point->y,y,y+badgeHeight);
            DrawLine(connectorX,connectorY,point->x,point->y,accent,1.f);
            DrawRect(accent,point->x-1.5,point->y-1.5,3,3);
        }
        DrawRect(FLinearColor(0.02f,0.05f,0.09f,(hover?0.92f:0.76f)*opacity),x,y,badgeWidth,badgeHeight);
        DrawRect(accent,x,y,2.0,badgeHeight);
        DrawRect(accent,x,y,10.0,1.5);
        DrawRect(accent,x+badgeWidth-10.0,y+badgeHeight-1.5,10.0,1.5);
        DrawRect(accent,x+badgeWidth-1.5,y+badgeHeight-7,1.5,7);
        DrawRect(FLinearColor(0.25f,0.58f,0.68f,0.34f*opacity),x,y+badgeHeight-1.0,badgeWidth,1.0);
        const double iconX=x+14.0, iconY=center.Y;
        const auto line=[&](double x1,double y1,double x2,double y2){
            DrawLine(iconX+x1,iconY+y1,iconX+x2,iconY+y2,accent,1.3f);
        };
        const auto outline=[&](double left,double top,double right,double bottom){
            line(left,top,right,top);line(right,top,right,bottom);
            line(right,bottom,left,bottom);line(left,bottom,left,top);
        };
        if(link.id=="terminal"){
            outline(-5,-6,5,3);line(-4,6,-2,3);line(4,6,2,3);line(-4,-1,4,-1);
        }else if(link.id=="library"){
            outline(-6,-5,6,5);line(0,-5,0,5);line(-4,-2,-2,-2);line(2,-2,4,-2);
        }else if(link.id=="lab-exp"){
            line(-2,-6,2,-6);line(-2,-6,-2,-1);line(2,-6,2,-1);
            line(-2,-1,-6,5);line(2,-1,6,5);line(-6,5,6,5);
        }else if(link.id=="plaza"){
            line(-6,4,6,4);line(-4,4,-2,0);line(4,4,2,0);line(0,4,0,-6);
            line(-4,-2,0,-6);line(0,-6,4,-2);
        }else if(link.id=="games"){
            outline(-7,-4,7,4);line(-5,0,-1,0);line(-3,-2,-3,2);line(3,-1,5,-1);
        }else if(link.id=="pub"){
            line(-5,-5,5,-5);line(-5,-5,0,0);line(5,-5,0,0);line(0,0,0,5);line(-3,5,3,5);
        }else{
            line(-5,-5,5,5);line(5,-5,-5,5);line(-6,2,-2,6);line(2,6,6,2);
        }
        DrawAnimatedHubLabel(link,index,label,x+textInset,center.Y-height*scale/2.0,scale,width,height,hover,opacity);
        if(interactive && pointer_clicked(Input,target)){selected=&link;}
#if WITH_EDITOR
        if(interactive && HubTerminalHD && FParse::Param(FCommandLine::Get(),TEXT("HubRailQA"))){
            // Report only actually projected, non-overlapping hit areas once per view.
            static TSet<FString> logged;
            const TCHAR* view=!focused?TEXT("Panorama"):HubArea==HubArea::Left?TEXT("Left"):
                              HubArea==HubArea::Right?TEXT("Right"):TEXT("Center");
            const FString id=FString(view)+TEXT("/")+UTF8_TO_TCHAR(link.id.c_str());
            if(!logged.Contains(id)){
                UE_LOG(LogTemp,Display,TEXT("LOBO_TER_SIGN %s"),*id);
                logged.Add(id);
            }
        }
#endif
#if WITH_EDITOR
        // Only drive a rendered, hit-testable sign in an isolated offscreen test.
        if(interactive && HubTerminalHD && link.id=="terminal" && link.route==HubRoute::Terminal &&
           FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
           FParse::Param(FCommandLine::Get(),TEXT("HubTicketsQA"))){
            static int32 ready=0;
            ++ready;
            if(ready==190){
                UE_LOG(LogTemp,Display,TEXT("LOBO_TER_QA sign=terminal"));
                selected=&link;
            }
            if(ready==205){UE_LOG(LogTemp,Display,TEXT("LOBO_TER_QA back=hub"));}
        }
#endif
    }
    if(interactive && !selected){DrawHubWalk(scene,actions);}
    return selected;
}
