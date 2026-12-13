#include "ProbeAttackAnimation.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"

class FProbeAttackAnimationProxy : public FAnimInstanceProxy
{
public:
    explicit FProbeAttackAnimationProxy(UProbeAttackAnimation* animation):FAnimInstanceProxy(animation){}

    void PreUpdate(UAnimInstance* instance,float deltaSeconds) override
    {
        FAnimInstanceProxy::PreUpdate(instance,deltaSeconds);
        const auto& animation=*CastChecked<UProbeAttackAnimation>(instance);
        First=animation.First;
        Second=animation.Second;
        FirstTime=animation.FirstTime;
        SecondTime=animation.SecondTime;
        SecondWeight=animation.SecondWeight;
    }

    bool Evaluate(FPoseContext& output) override
    {
        if(!First){return false;}
        FAnimationPoseData outputData(output);
        if(Second && SecondWeight>=1.f){
            Second->GetAnimationPose(outputData,FAnimExtractContext(SecondTime));
            return true;
        }
        First->GetAnimationPose(outputData,FAnimExtractContext(FirstTime));
        if(Second && SecondWeight>0.f){
            FPoseContext secondPose(output);
            FAnimationPoseData secondData(secondPose);
            Second->GetAnimationPose(secondData,FAnimExtractContext(SecondTime));
            FAnimationRuntime::BlendTwoPosesTogetherInPlace(outputData,secondData,1.f-SecondWeight);
#if WITH_EDITOR
            if(!ReportedBlend){
                ReportedBlend=true;
                UE_LOG(LogTemp,Display,TEXT("FELIPE_A1_EVALUATED_BLEND"));
            }
#endif
        }
        return true;
    }

private:
    const UAnimSequence* First=nullptr;
    const UAnimSequence* Second=nullptr;
    double FirstTime=0.0;
    double SecondTime=0.0;
    float SecondWeight=0.f;
#if WITH_EDITOR
    bool ReportedBlend=false;
#endif
};

void UProbeAttackAnimation::KeepClips(UAnimSequence* idle,UAnimSequence* run,UAnimSequence* claw)
{
    Clips={idle,run,claw};
}

void UProbeAttackAnimation::SetSamples(UAnimSequence* first,double firstTime,UAnimSequence* second,double secondTime,float secondWeight)
{
    First=first;
    Second=second;
    FirstTime=firstTime;
    SecondTime=secondTime;
    SecondWeight=secondWeight;
}

FAnimInstanceProxy* UProbeAttackAnimation::CreateAnimInstanceProxy()
{
    return new FProbeAttackAnimationProxy(this);
}

void UProbeAttackAnimation::DestroyAnimInstanceProxy(FAnimInstanceProxy* proxy)
{
    delete proxy;
}
