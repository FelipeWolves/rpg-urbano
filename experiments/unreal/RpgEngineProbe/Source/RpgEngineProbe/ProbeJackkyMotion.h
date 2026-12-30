#pragma once
#include "ProbeCastModels.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"

namespace JackkyMotion {
inline constexpr FAtlasCharacter March{TEXT("Jackky · Marcha"),TEXT("Jackky"),TEXT("CHAR_JACKKY"),
    TEXT("/Game/Characters/Elenco/JackkyP208/SK_Jackky_Ensaio.SK_Jackky_Ensaio"),
    TEXT(""),nullptr,TEXT(""),TEXT(""),TEXT("Marcha"),3,180.f};
enum Phase : int32 { Idle, Start, Run, Stop, WalkStart, Walk, WalkStop, Count };
using FClips=TArray<TObjectPtr<UAnimSequence>>;

// Only the local editor has access to this trial. Keep the original cast on a clean checkout.
inline bool Load(FClips& clips,bool& attempted)
{
#if WITH_EDITOR
    if(attempted){return clips.Num()==Count;}
    attempted=true;
    if(FParse::Param(FCommandLine::Get(),TEXT("SemMarchaJackky")) ||
       !FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(March.Mesh)))){return false;}
    auto* model=LoadObject<USkeletalMesh>(nullptr,March.Mesh);
    if(!model || !model->GetSkeleton() || model->GetMorphTargets().Num()<6){return false;}
    for(const auto* name:{TEXT("Idle"),TEXT("Start"),TEXT("Run"),TEXT("Stop"),TEXT("WalkStart"),TEXT("Walk"),TEXT("WalkStop")}){
        const FString path=FString::Printf(TEXT("/Game/Characters/Elenco/JackkyP208/AN_Jackky_%s"),name);
        auto* clip=FPackageName::DoesPackageExist(path)?LoadObject<UAnimSequence>(nullptr,*(path+TEXT(".AN_Jackky_")+name)):nullptr;
        if(!clip || clip->GetSkeleton()!=model->GetSkeleton() || clip->GetPlayLength()<=0 || clip->RateScale<=0){
            clips.Reset();
            return false;
        }
        clips.Add(clip);
    }
    UE_LOG(LogTemp,Display,TEXT("JACKKY_P208_READY clips=%d morphs=%d"),clips.Num(),model->GetMorphTargets().Num());
    return true;
#else
    return false;
#endif
}

struct FSample { Phase Clip=Idle; float Fraction=0; };
inline FSample Stride(const FClips& clips,double elapsed,bool walk)
{
    const int32 first=walk?WalkStart:Start;
    for(int32 i=first;i<first+3;++i){
        const double duration=clips[i]->GetPlayLength()/clips[i]->RateScale;
        if(elapsed<duration){return {static_cast<Phase>(i),static_cast<float>(elapsed/duration)};}
        elapsed-=duration;
    }
    return {};
}

// Drive the pose from the same clock as the gallery capture or the existing combat cue.
inline void Pose(USkeletalMeshComponent* body,const FClips& clips,FSample sample={})
{
    auto* clip=clips[sample.Clip].Get();
    auto* node=body->GetSingleNodeInstance();
    if(!node || node->GetCurrentAsset()!=clip){
        body->PlayAnimation(clip,false);
        node=body->GetSingleNodeInstance();
        if(!node){return;}
        node->SetPlaying(false);
        UE_LOG(LogTemp,Display,TEXT("JACKKY_P208_POSE %s"),*clip->GetName());
    }else if(sample.Clip==Idle){return;}
    node->SetPosition(sample.Fraction*clip->GetPlayLength(),false);
}
}
