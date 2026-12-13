#pragma once

#include "Animation/AnimInstance.h"
#include "ProbeAttackAnimation.generated.h"

class UAnimSequence;

// Samples two clips at the presentation timeline's time. Combat events use their own clock.
UCLASS(Transient)
class UProbeAttackAnimation : public UAnimInstance
{
    GENERATED_BODY()

public:
    void KeepClips(UAnimSequence* idle,UAnimSequence* run,UAnimSequence* claw);
    void SetSamples(UAnimSequence* first,double firstTime,UAnimSequence* second,double secondTime,float secondWeight);

protected:
    FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    void DestroyAnimInstanceProxy(FAnimInstanceProxy* proxy) override;

private:
    friend class FProbeAttackAnimationProxy;
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Clips;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> First;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Second;
    double FirstTime=0.0;
    double SecondTime=0.0;
    float SecondWeight=0.f;
};
