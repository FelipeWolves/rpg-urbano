#pragma once

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"

namespace scene_art {
inline UStaticMesh* Load(const TCHAR* name)
{
    const auto path=FString::Printf(TEXT("/Game/Hub/SceneArt/SM_%s.SM_%s"),name,name);
    return LoadObject<UStaticMesh>(nullptr,*path,nullptr,LOAD_NoWarn);
}

inline bool Place(AActor& actor,UStaticMesh* mesh,FVector foot,FVector size,double yaw=0.0, UMaterialInterface* finish=nullptr, int32 finishSlot=0)
{
    if(!mesh || !actor.GetRootComponent()){return false;}
    const FBox bounds=mesh->GetBoundingBox();
    const FVector extent=bounds.GetSize();
    if(extent.GetMin()<=UE_KINDA_SMALL_NUMBER){return false;}

#if WITH_EDITOR
    // These meshes are loaded on entry. Resolve editor preview shaders before the first draw.
    if(FApp::CanEverRender()){
        const auto& slots=mesh->GetStaticMaterials();
        for(int32 index=0;index<slots.Num();++index){
            auto* material=index==finishSlot && finish?finish:slots[index].MaterialInterface.Get();
            if(material){material->EnsureIsComplete();}
        }
    }
#endif
    const FVector scale=size/extent;
    const FRotator rotation(0,yaw,0);
    const FVector pivot(bounds.GetCenter().X,bounds.GetCenter().Y,bounds.Min.Z);
    auto* part=NewObject<UStaticMeshComponent>(&actor);
    actor.AddInstanceComponent(part);
    part->SetupAttachment(actor.GetRootComponent());
    part->SetStaticMesh(mesh);
    if(finish){part->SetMaterial(finishSlot,finish);}
    part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    part->SetRelativeTransform(FTransform(rotation,foot-rotation.RotateVector(pivot*scale),scale));
    part->RegisterComponent();
    return true;
}
}
