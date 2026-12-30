#pragma once
#include "CoreMinimal.h"

struct FProbeHubZoom
{
    static constexpr double Max=1.35;
    double Current=1.0, Target=1.0;
    double Previous=0.0;
    bool Captured=false, Blocked=false;

    // Consume the entire contact sequence, including the last finger's release.
    bool Update(bool pair,bool anyTouch,bool valid,double distance,int32 wheel)
    {
        if(pair){
            Captured=true;
            if(!valid || distance<8.0){Blocked=true;}
            if(!Blocked && Previous>0.0){
                Target=FMath::Clamp(Target*distance/Previous,1.0,Max);
            }
            Previous=distance;
            return true;
        }
        if(Captured){
            Previous=0.0;
            if(!anyTouch){Captured=Blocked=false;}
            return true;
        }
        if(!anyTouch && wheel){
            Target=FMath::Clamp(Target*FMath::Pow(1.10,double(wheel)),1.0,Max);
            return true;
        }
        return false;
    }

    void Tick(double dt,bool reduced)
    {
        Current=reduced?Target:FMath::Lerp(Current,Target,1.0-FMath::Exp(-16.0*dt));
        if(FMath::Abs(Target-Current)<0.0001){Current=Target;}
    }
};