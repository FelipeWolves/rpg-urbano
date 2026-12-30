#pragma once

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

// Provisional mechanical couriers. Local plaza coordinates, no pawn, navigation or hit proxies.
namespace HubCouriers {
enum Finish : int32 { Ink, Bronze, Enamel, Lens, Count };
inline const FName Layers[]={TEXT("CourierInk"),TEXT("CourierBronze"),TEXT("CourierEnamel"),TEXT("CourierLens")};

inline void Create(AActor& owner,FVector origin,TFunctionRef<UMaterialInterface*(FLinearColor,float)> finish,
                   UMaterialInterface* signal)
{
    auto* sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(!sphere){return;}
    UMaterialInterface* materials[]={finish({.038f,.052f,.09f},.57f),finish({.86f,.49f,.135f},.38f),
        finish({.045f,.42f,.46f},.37f),signal?signal:finish({.18f,.93f,1.f},.2f)};
    for(int i=0;i<Count;++i){
        auto* layer=NewObject<UInstancedStaticMeshComponent>(&owner,Layers[i]);
        owner.AddInstanceComponent(layer);
        // Share visibility and lifetime with the ambient actor, never its train transform.
        layer->SetAbsolute(true,true,true);
        layer->SetWorldLocation(origin);
        layer->SetMobility(EComponentMobility::Movable);
        layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        layer->SetCanEverAffectNavigation(false);
        layer->SetCastShadow(i!=Lens);
        layer->SetStaticMesh(sphere);
        layer->SetMaterial(0,materials[i]);
        layer->RegisterComponent();
    }
}

struct FRoute { FVector A,B; double Offset,Travel,Rest; };
inline const FRoute Routes[]={
    {{-273,135,1.25},{-273,447,1.25},.3,4.2,3.6},
    {{-103,-735,1.25},{-103,-1125,1.25},5.6,5.4,4.4}
};
struct FParts {
    TArray<FTransform> Instances[Count];
    void Pose(int index,double clock,bool reduced)
    {
        const auto& path=Routes[index];
        const double half=path.Travel+path.Rest;
        const double phase=FMath::Fmod(clock+path.Offset,2.*half);
        const bool returning=phase>=half;
        const double local=returning?phase-half:phase;
        const double u=FMath::Clamp(local/path.Travel,0.,1.);
        // Ramp speed over the first and last tenth. Gait and root share the same distance.
        const double progress=reduced?.46:(u<.1?5.*u*u:u>.9?.9-5.*(1.-u)*(1.-u):u-.05)/.9;
        const FVector from=returning?path.B:path.A,to=returning?path.A:path.B;
        const FVector center=FMath::Lerp(from,to,progress);
        const double rest=FMath::Clamp((local-path.Travel)/path.Rest,0.,1.);
        const double turn=reduced?.5:FMath::SmoothStep(.09,.36,rest)*.5+FMath::SmoothStep(.76,.98,rest)*.5;
        const double yaw=(to-from).Rotation().Yaw+((to.Y>from.Y)?180.:-180.)*turn;
        const FQuat facing=FRotator(0,yaw,0).Quaternion();
        const auto add=[&](Finish layer,FVector point,FVector size,FRotator rot=FRotator::ZeroRotator){
            Instances[layer].Emplace(facing*rot.Quaternion(),center+facing.RotateVector(point),size*.01);
        };
        const auto link=[&](Finish layer,FVector a,FVector b,double diameter){
            add(layer,(a+b)*.5,{(b-a).Size()+diameter*.55,diameter,diameter},(b-a).Rotation());
        };
        const int steps=index?15:12;
        const double step=reduced?0.:steps*progress;
        const double swing=FMath::Sin(UE_PI*step);
        const double lift=FMath::Abs(swing);
        const double breath=reduced?0.:.85*FMath::Sin(clock*2.+index);
        const double hip=44.+lift*2.;
        const double chest=hip+20.+breath;
        add(Ink,{0,0,hip},{27,35,20});
        add(Enamel,{0,0,chest},{34,44,46});
        add(Bronze,{0,0,chest-12},{36,44,8});
        add(Ink,{-17,0,chest},{18,38,39});
        add(Bronze,{-22,0,chest+7},{13,39,14});
        link(Bronze,{14,-13,chest+13},{14,13,chest-13},4.);
        add(Bronze,{0,0,chest+18},{41,47,10});
        const double look=reduced?0.:FMath::Sin(UE_PI*rest)*FMath::Sin(2.*UE_PI*rest)*32.;
        const FQuat gaze=FRotator(0,look,0).Quaternion();
        const auto head=[&](Finish layer,FVector offset,FVector size,FRotator rot=FRotator::ZeroRotator){
            add(layer,FVector(0,0,chest+38)+gaze.RotateVector(offset),size,(gaze*rot.Quaternion()).Rotator());
        };
        head(index?Enamel:Bronze,{0,0,0},{46,52,43});
        head(Ink,{12,0,0},{29,49,33});
        for(double side:{-1.,1.}){
            head(Bronze,{-4,side*17,19},{11,11,24},FRotator(0,0,side*23));
            head(Ink,{0,side*24,0},{16,8,19});
            head(Lens,{25,side*9,1},{5,6,12});
            const double y=side*11.;
            // Swing one boot while the other holds a fixed world contact.
            const int k=FMath::Min(steps-1,FMath::FloorToInt(step));
            const bool moving=(k%2==0)==(side>0.);
            const double plant=moving?FMath::Lerp(double(FMath::Max(0,k-1)),double(FMath::Min(steps,k+1)),
                FMath::SmoothStep(0.,1.,step-k)):double(k)+FMath::SmoothStep(0.,.09,rest);
            const double footX=reduced?0.:(plant-step)*(path.B-path.A).Size()/steps;
            const double settle=FMath::Sin(UE_PI*FMath::Min(1.,rest/.09));
            const double footZ=6.+(reduced?0.:moving?lift*9.:settle*5.);
            const FVector ankle(footX,y,footZ),pivot(0,y,hip);
            const FVector leg=pivot-ankle;
            const FVector knee=(pivot+ankle)*.5+FVector(leg.Z,0,-leg.X).GetSafeNormal()*
                FMath::Sqrt(FMath::Max(0.,24.*24.-leg.SizeSquared()*.25));
            link(Ink,pivot,knee,10.);
            link(Bronze,knee,ankle,11.);
            add(Ink,knee,FVector(13));
            add(Ink,ankle+FVector(4,0,0),{24,15,12});
            const FVector shoulder(0,side*24,chest+9);
            const double stride=reduced?0.:side*FMath::Sin(UE_PI*(step-.5))*FMath::Min(1.,FMath::Min(step,steps-step));
            const FVector elbow=shoulder+FVector(-5.-stride*9.,side*2,-16.);
            const FVector hand=elbow+FVector(8.-stride*7.,0,-13.+lift*2.);
            link(Ink,shoulder,elbow,10.);
            link(Enamel,elbow,hand,13.);
            add(Bronze,shoulder,FVector(15));
            add(Ink,hand,FVector(12));
        }
    }
};

inline void Update(AActor& owner,double clock,bool reduced,int detail)
{
    TInlineComponentArray<UInstancedStaticMeshComponent*> layers(&owner);
    if(layers.Num()!=Count){return;}
    static const FName paused(TEXT("CouriersPaused"));
    if(reduced && layers[0]->ComponentHasTag(paused)){return;}
    if(reduced){layers[0]->ComponentTags.AddUnique(paused);}
    else if(layers[0]->ComponentHasTag(paused)){layers[0]->ComponentTags.Remove(paused);}
    FParts parts;
    const int people=detail==0?1:2;
    for(int i=0;i<people;++i){parts.Pose(i,clock,reduced);}
    for(auto* layer:layers){
        for(int i=0;i<Count;++i){
            if(layer->GetFName()!=Layers[i]){continue;}
            auto& values=parts.Instances[i];
            if(layer->GetInstanceCount()!=values.Num()){
                layer->ClearInstances();
                layer->AddInstances(values,false,false,false);
                if(i==Ink){UE_LOG(LogTemp,Display,TEXT("LOBO_HUB_COURIERS count=%d reduced=%d"),people,reduced?1:0);}
            }else{
                layer->BatchUpdateInstancesTransforms(0,values,false,true,true);
            }
            break;
        }
    }
}
}
