#pragma once
#include "ProbeHubWalk.h"

// Local space of the upper deck. The decorative meshes have no collision.
// Use the same conservative footprint as walking, from the actor out to the eye.
struct FProbeHubFollow
{
    bool Enabled=false, Orbit=false, Finger=false, Dragged=false;
    double Blend=0, Yaw=0, Elevation=16, Arm=1;
    FVector2D Last=FVector2D::ZeroVector, Lag=FVector2D::ZeroVector;

    void CancelDrag(){Orbit=Finger=Dragged=false;}

    void Set(bool active)
    {
        Enabled=active;
        CancelDrag();
        if(active && Blend==0){
            Yaw=0; Elevation=16; Arm=1; Lag=FVector2D::ZeroVector;
        }
    }

    void Rotate(FVector2D delta,double width,double height)
    {
        Yaw=FRotator::NormalizeAxis(Yaw+180*delta.X/FMath::Max(width,1.0));
        Elevation=FMath::Clamp(Elevation+90*delta.Y/FMath::Max(height,1.0),8.0,52.0);
    }

    static double Clearance(FVector pivot,FVector offset)
    {
        double fraction=1;
        for(const auto& box:FProbeHubWalk::Blocks){
            double lo=0,hi=fraction;
            const auto clip=[&](double start,double step,double half){
                if(FMath::Abs(step)<1.e-8){return FMath::Abs(start)<=half;}
                const double middle=-start/step,radius=half/FMath::Abs(step);
                lo=FMath::Max(lo,middle-radius);
                hi=FMath::Min(hi,middle+radius);
                return lo<=hi;
            };
            if(clip(pivot.X-box.X,offset.X,box.HalfX) &&
               clip(pivot.Y-box.Y,offset.Y,box.HalfY) &&
               pivot.Z+offset.Z*lo<=box.Height+12){
                fraction=FMath::Max(0.,lo-0.012);
            }
        }
        return fraction;
    }

    void Pose(FVector2D feet,bool portrait,double dt,bool reduced,FVector& eye,FVector& look)
    {
        const double ease=reduced?1.:1.-FMath::Exp(-12.*dt);
        Lag+= (feet-Lag)*ease;
        const FVector2D drift=(Lag-feet).GetSafeNormal()*FMath::Min(22.,(Lag-feet).Size());
        Lag=feet+drift;
        const FVector pivot(feet,116+FProbeHubWalk::Height(feet));
        const FRotator orbit(-Elevation,Yaw,0);
        const FVector side=FRotator(0,Yaw,0).RotateVector(FVector(0,portrait?32:54,0));
        const FVector offset=-orbit.Vector()*(portrait?320.:510.)+side+FVector(drift,0);
        const double safe=Clearance(pivot,offset);
        // Pull in immediately. Ease back out to avoid a snap on leaving a corner.
        Arm=FMath::Min(safe,FMath::Lerp(Arm,safe,ease));
        // As the boom shortens, rise above the wolf instead of entering its mesh.
        const double lift=1.-FMath::SmoothStep(0.,portrait?285.:425.,Arm*offset.Size2D());
        eye=pivot+offset*Arm+FVector(0,0,lift*(portrait?300.:415.));
        look=pivot+side*Arm+FVector(0,0,portrait?0.:6.);
    }
};
