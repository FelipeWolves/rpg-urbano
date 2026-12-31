#pragma once
#include "ProbeHubWalk.h"

// Third-person bearing is kept separately so looking around never reorients Felipe.
struct FProbeHubViews
{
    enum class EMode : uint8 { Shoulder, Eyes, Overview };
    EMode Mode=EMode::Shoulder;
    double EyeYaw=0,Pitch=0,First=0,High=0;
    bool Eyes() const {return Mode==EMode::Eyes;}
    bool Overview() const {return Mode==EMode::Overview;}
    bool Stable() const {return First==(Eyes()?1.:0.) && High==(Overview()?1.:0.);}
    double Bearing(double shoulder) const {return Overview()?0.:Eyes()?EyeYaw:shoulder;}

    void Next(double shoulder)
    {
        if(!Stable()){return;}
        if(Mode==EMode::Shoulder){Mode=EMode::Eyes;EyeYaw=shoulder;Pitch=-5.;}
        else{Mode=Eyes()?EMode::Overview:EMode::Shoulder;}
    }

    void Rotate(FVector2D delta,double width,double height)
    {
        EyeYaw=FRotator::NormalizeAxis(EyeYaw+180.*delta.X/FMath::Max(1.,width));
        Pitch=FMath::Clamp(Pitch-100.*delta.Y/FMath::Max(1.,height),-72.,74.);
    }

    void Tick(double dt,bool reduced)
    {
        const double step=reduced?1.:FMath::Min(1.,dt*2.35);
        First=FMath::Clamp(First+(Eyes()?step:-step),0.,1.);
        High=FMath::Clamp(High+(Overview()?step:-step),0.,1.);
    }

    void Apply(const FProbeHubWalk& walk,double aspect,FVector& eye,FVector& look) const
    {
        if(First==0 && High==0){return;}
        const double a=FMath::SmoothStep(0.,1.,First);
        const double b=FMath::SmoothStep(0.,1.,High);
        const double c=FMath::Max(0.,1.-a-b);
        const FVector head(walk.Feet,walk.Height(walk.Feet)+150.);
        const FVector centre=walk.District?FVector(1510,-2530,0):FVector(0,-40,0);
        // The narrow sensor already has a much wider vertical field of view.
        const double range=(walk.District?9080.:2820.)*FMath::Max(1.,.66/aspect);
        const FRotator aerial(-58,0,0);
        const FVector highEye=centre-aerial.Vector()*range;
        const FQuat base=(look-eye).Rotation().Quaternion();
        const FQuat firstView=FRotator(Pitch,EyeYaw,0).Quaternion();
        const FQuat low=FQuat::Slerp(base,firstView,a/FMath::Max(1.e-6,a+c));
        eye=eye*c+head*a+highEye*b;
        look=eye+FQuat::Slerp(low,aerial.Quaternion(),b).GetForwardVector()*450.;
    }
};
