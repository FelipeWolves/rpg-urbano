#include "ProbeArena.h"
#include "ProbeSceneArt.h"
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
#include "Components/VolumetricCloudComponent.h"
#include "Engine/World.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#if WITH_EDITOR
#include "Materials/MaterialInstanceConstant.h"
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
    const FVector track[]={{930,365,378},{865,610,369},{655,835,359},
        {355,1045,350},{30,1230,342},{-410,1430,334}};
    for(int i=1;i<UE_ARRAY_COUNT(track);++i){
        const FVector start=track[i-1],end=track[i];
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
void BuildHubExteriorDetails(UWorld& world,TFunctionRef<UMaterialInterface*(FLinearColor,float)> finish,
    TObjectPtr<UMaterialInstanceDynamic>& fountainWater,TObjectPtr<UMaterialInstanceDynamic>& plazaStone,
    FProbePlazaWeather& plazaWeather)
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
    for(int32 row=0;row<15;++row){
        for(int32 col=0;col<17;++col){
            const double x=-822+row*111.0;
            const double y=-1452+col*106.0+(row%2)*35.0;
            if((x<138 && y>570) || FVector2D(x+425,y+345).SizeSquared()<FMath::Square(153.0)){continue;}
            const double walkCenter=FMath::GetMappedRangeValueClamped(FVector2D(-535,710),FVector2D(-345,-90),x);
            if(stonePavers && row>0 && FMath::Abs(y-walkCenter)<245.0){
                put(stonePavers,FVector(x,y,1.25)-slabTop,slabScale);
                ++refinedTiles;
            }else{
                put((row*17+col*11)%7<3?darkPavers:palePavers,{x,y,-0.5},{1.08,1.02,0.035});
            }
        }
    }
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
    const bool hasLibraryFacade=scene_art::Place(*details,scene_art::Load(TEXT("HubLibraryFacade")),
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

    for(int32 level=0;level<5;++level){
        onFacade(limestone,library,-35,{-198-level*24.0,0,49-level*10.0},{0.40,5.65+level*0.16,0.14});
    }
    if(!hasLibraryFacade){
        for(const double y:{-164.0,164.0}){
            put(limestone,library+FRotator(0,-35,0).RotateVector(FVector(-171,y,492)),{0.19,3.75,0.19},
                FRotator(0,-35,FMath::Sign(y)*22));
        }
    }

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

    // Fabric canopy and grouped windows give the lower Pub a distinct front.
    for(int32 panel=0;panel<12;++panel){
        const double y=1028+panel*22.0;
        put(panel%2==0?wine:canvas,{-447,y,23},{0.66,0.215,0.07},FRotator(20,0,0));
        put(panel%2==0?wine:canvas,{-478,y,6},{0.045,0.212,0.14});
    }
    for(const double y:{1037.0,1263.0}){
        put(lampGlass,{-424,y,-57},{0.045,0.72,0.52});
        put(iron,{-431,y,-57},{0.065,0.06,0.62});
        put(iron,{-432,y,-56},{0.065,0.73,0.051});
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
    for(const FVector lamp:{FVector(-710,-555,0),FVector(50,-620,0),FVector(386,562,0),FVector(-420,886,-150)}){
        put(iron,lamp+FVector(0,0,90),{0.11,0.11,1.8});
        put(iron,lamp+FVector(0,0,13),{0.26,0.26,0.24});
        put(lampGlass,lamp+FVector(0,0,191),{0.21,0.21,0.30});
        put(iron,lamp+FVector(0,0,211),{0.29,0.29,0.10});
    }
}
}

bool AProbeArenaHUD::UpdateHub3D(bool focused)
{
    if(!Hub3DEnabled){RestoreHub3DCamera();return false;}
    if(!Hub3DConfigured){
        Hub3DConfigured=true;
        Hub3DCamera=GetWorld()->SpawnActor<ACameraActor>();
        if(!Hub3DCamera){return false;}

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
        BuildHubExteriorDetails(*GetWorld(),finish,HubFountainWater,HubPlazaStone,HubPlazaWeather);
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
    camera->SetFieldOfView(focused?HubPortraitFov:55.f);
    if(PlayerOwner->GetViewTarget()!=Hub3DCamera){
        Hub3DOriginalCamera=PlayerOwner->GetViewTarget();
        PlayerOwner->SetViewTarget(Hub3DCamera);
    }
    using namespace rpg::presentation;
    UpdateHub3DAtmosphere();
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
    const double target=approaching && TerminalShortcutOpen?1.0:0.0;
    Hub3DApproach=HubReducedMotion?target:FMath::FInterpConstantTo(Hub3DApproach,target,static_cast<double>(GetWorld()->GetDeltaSeconds()),1.35);
    const double blend=FMath::SmoothStep(0.0,1.0,Hub3DApproach);
    const auto selectedSide=[&](){return HubArea==HubArea::Left?-1.0:HubArea==HubArea::Right?1.0:0.0;};
    const double now=GetWorld()->GetTimeSeconds();
    constexpr double slideDuration=0.45;
    const double width=FMath::Min(static_cast<double>(Canvas->SizeX),Canvas->SizeY*9.0/16.0);
    const double height=static_cast<double>(Canvas->SizeY);
    const Rect portrait{(Canvas->SizeX-width)*0.5,(Canvas->SizeY-height)*0.5,width,height};
    if(!focused || HubReducedMotion || Flow.screen()!=UiScreen::Hub || width<=0){
        Hub3DTrackingDrag=false;
        Hub3DDragging=false;
    }else if(Input.pressed && contains(portrait,Input.x,Input.y)){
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
                Hub3DSide=FMath::Clamp(Hub3DDragOrigin-dx/width,-1.0,1.0);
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
                    SavePresentationPreferences();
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
    Hub3DLabelOpacity=HubReducedMotion?1.f:FMath::FInterpConstantTo(
        Hub3DLabelOpacity,sliding?0.f:1.f,GetWorld()->GetDeltaSeconds(),8.f);
    const double terminalSide=TerminalSector==HubArea::Left?-1.0:TerminalSector==HubArea::Right?1.0:0.0;
    TerminalCameraSide=HubReducedMotion?terminalSide:FMath::FInterpTo(
        TerminalCameraSide,terminalSide,static_cast<double>(GetWorld()->GetDeltaSeconds()),6.0);
    const double centerWeight=focused?1.0-FMath::Abs(Hub3DSide):0.0;
    const FVector plazaEye(focused?-1060-250*centerWeight:-1520,Hub3DSide*470-150*centerWeight,
        focused?298.0-22.0*centerWeight:305.0);
    const FVector plazaLook(785,Hub3DSide*850-62*centerWeight,focused?368.0:380.0);
    const FVector eye=FMath::Lerp(plazaEye,FVector(390,-82+TerminalCameraSide*125,318),blend);
    const FVector look=FMath::Lerp(plazaLook,FVector(960,TerminalCameraSide*180,275),blend);
    Hub3DCamera->SetActorLocationAndRotation(PlazaOrigin+eye,(look-eye).Rotation());
    return true;
}

void AProbeArenaHUD::RestoreHub3DCamera()
{
    HideTerminalWorldDock();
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
        {{1.f,0.93f,0.82f},0.91f,{-40,-42,0},-0.10f,1.f,0.78f},
        {{1.f,0.56f,0.34f},0.48f,{-13,110,0},-0.60f,1.04f,0.58f},
        {{0.53f,0.70f,1.f},0.24f,{3,125,0},-0.32f,0.90f,0.67f}
    };
    const int32 timePeriod=ResolveHubTimePeriod();
    const auto& period=periods[timePeriod-1];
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
        HubFountainWater->SetScalarParameterValue(TEXT("MotionSeconds"),HubAmbientElapsed);
    }

    if(Flow.screen()==rpg::presentation::UiScreen::Hub){
        int32 quality=2;
#if PLATFORM_ANDROID
        static const auto* effects=IConsoleManager::Get().FindConsoleVariable(TEXT("sg.EffectsQuality"));
        quality=effects?effects->GetInt():1;
#endif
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
    atmosphere.BloomIntensity=0.22f;
    atmosphere.bOverride_MotionBlurAmount=true;
    atmosphere.MotionBlurAmount=0.f;
    atmosphere.AutoExposureBias=FMath::Lerp(atmosphere.AutoExposureBias,period.exposure-weather*0.64f,blend);
    atmosphere.ColorSaturation.W=FMath::Lerp(atmosphere.ColorSaturation.W,
        double(period.saturation*(1.f-weather*0.33f)),double(blend));

    if(HubAtmosphereLight && HubAtmosphereLight->Mobility!=EComponentMobility::Static){
#if PLATFORM_ANDROID || PLATFORM_IOS
        const float target=HubAtmosphereBaseIntensity*mobileFill[timePeriod-1]*(1.f-weather*0.38f);
#else
        const float target=HubAtmosphereBaseIntensity*period.fill*(1.f-weather*0.47f);
#endif
        const FLinearColor plazaFill=timePeriod==4?FLinearColor(1.f,0.67f,0.39f):FLinearColor(0.78f,0.87f,1.f);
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

const rpg::presentation::HubHotspot* AProbeArenaHUD::DrawHub3DScene(const rpg::presentation::Rect& scene,bool focused)
{
    using namespace rpg::presentation;
    if(Flow.screen()!=UiScreen::Hub || Hub3DApproach>0.01 || Hub3DLabelOpacity<=0.f){return nullptr;}
    const bool interactive=Hub3DLabelOpacity>=1.f && !Hub3DDragging;
    TMap<FName,FVector> editableAnchors;
    if(GetWorld()->GetMapName().EndsWith(TEXT("EditableHub"))){
        for(TActorIterator<ATargetPoint> it(GetWorld());it;++it){
            if(it->Tags.Num()==2 && it->Tags[0]==FName(TEXT("HubDestination"))){
                editableAnchors.Add(it->Tags[1],it->GetActorLocation());
            }
        }
    }
    for(std::size_t index=0;index<HubLinks.size();++index){
        const auto& link=HubLinks[index];
        const DestinationAnchor* anchor=nullptr;
        for(const auto& candidate:DestinationAnchors){
            if(candidate.id==link.id){anchor=&candidate;break;}
        }
        if(!anchor || (focused && anchor->area!=HubArea)){continue;}
        FVector2D projected;
        const auto* placed=editableAnchors.Find(FName(UTF8_TO_TCHAR(link.id.c_str())));
        if(!PlayerOwner->ProjectWorldLocationToScreen(placed?*placed:PlazaOrigin+anchor->point,projected)){continue;}
        const auto point=viewport_to_canvas(projected.X,projected.Y,CanvasCoordinates);
        if(!point || !contains(scene,point->x,point->y)){continue;}
        const auto upper=hub_uppercase(link.label);
        const FString label=UTF8_TO_TCHAR(upper.c_str());
        float width=0,height=0;
        GetTextSize(label,width,height,HubLabelFont?HubLabelFont.Get():HubTitleFont.Get());
        constexpr double sideMargin=8.0;
        if(scene.width<=48.0+2.0*sideMargin){continue;}
        const Rect labelArea{scene.x+sideMargin,scene.y,scene.width-2.0*sideMargin,scene.height};
        const float fittedScale=FMath::Min(1.f,static_cast<float>((labelArea.width-16.0)/FMath::Max(width,1.f)));
        const float scale=(focused?0.76f:0.56f)*fittedScale;
        const double labelWidth=width*scale;
        // Give the Library sign clearance from the Terminal in the wide view.
        const double labelCenterX=point->x-(!focused && anchor->area==HubArea::Left && link.id=="library"?26.0:0.0);
        const double labelX=FMath::Clamp(labelCenterX-labelWidth/2.0,labelArea.x+8.0,labelArea.x+labelArea.width-labelWidth-8.0);
        const double hitWidth=width*fittedScale+16.0;
        const auto target=minimum_target({labelX+(labelWidth-hitWidth)/2.0,point->y-24.0,hitWidth,48.0},labelArea);
        if(!target){continue;}
        const bool hover=interactive && InputWindowActive && contains(*target,Input.x,Input.y);
        DrawAnimatedHubLabel(link,index,label,labelX,point->y-height*scale/2.0,scale,width,height,hover,Hub3DLabelOpacity);
        if(interactive && pointer_clicked(Input,*target)){return &link;}
    }
    return nullptr;
}
