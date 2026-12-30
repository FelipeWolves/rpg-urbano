#pragma once
#include "CoreMinimal.h"

// EditableHub's upper pedestrian deck, centimetres relative to PlazaOrigin.
// Obstacles include clearance for the torso. No collision queries on decorative meshes.
struct FProbeHubWalk
{
    struct FBlock { double X,Y,HalfX,HalfY,Height; };
    inline static constexpr FBlock Blocks[]={
        {-425,-345,195,195,250}, // fountain and ring
        {210,105,229,277,265},   // games kiosk
        {-170,-330,65,138,90},{280,-730,127,96,90},{360,600,124,77,90}, // benches
        {145,-480,99,99,240},{145,580,99,99,240},{-703,-965,70,70,240},
        {455,-765,70,70,240},{490,670,70,70,240},
        {-710,-555,52,52,210},{305,-1020,52,52,210},{386,562,52,52,210},
        {-165,-606,115,70,95},{668,-770,123,104,95},{573,706,115,87,95},
        {659,-225,68,62,175},{734,-982,70,65,175},{455,-1285,106,99,155},
        {730,352,88,130,175},{680,-1230,284,290,300},{835,935,365,365,300}
    };
    FVector2D Feet{-412,-105};
    TArray<FVector2D> Route;
    double Yaw=110,Speed=0,Phase=0,Weight=0,BaseZ=0;
    bool Running=false;

    static bool Inside(FVector2D p)
    {
        return p.X>=-780 && p.X<=752 && p.Y>=-1430 && p.Y<=560;
    }

    // Slab intersection. For a screen ray, reject hits on the front of a prop
    // even if extending the ray to the paving would land beyond it.
    static bool Clear(FVector2D a,FVector2D b,double eyeZ=0)
    {
        if(!Inside(b)){return false;}
        const FVector2D delta=b-a;
        for(const FBlock& block:Blocks){
            double lo=0,hi=1;
            const auto axis=[&](double origin,double step,double half){
                if(FMath::Abs(step)<1.e-8){return FMath::Abs(origin)<=half;}
                const double mid=-origin/step,radius=half/FMath::Abs(step);
                lo=FMath::Max(lo,mid-radius);
                hi=FMath::Min(hi,mid+radius);
                return lo<=hi;
            };
            if(axis(a.X-block.X,delta.X,block.HalfX) &&
               axis(a.Y-block.Y,delta.Y,block.HalfY) && eyeZ*(1-hi)<=block.Height){return false;}
        }
        return true;
    }

    // Visibility graph evaluated only on a new destination. Each segment must
    // clear every expanded obstacle, including on diagonal corner approaches.
    bool Go(FVector2D goal)
    {
        if(!Clear(goal,goal) || FVector2D::Distance(Feet,goal)<8){return false;}
        TArray<FVector2D> nodes{Feet,goal};
        if(!Clear(Feet,goal)){
            for(const auto& box:Blocks){
                for(int dx:{-1,1}){for(int dy:{-1,1}){
                    FVector2D corner(box.X+dx*(box.HalfX+3),box.Y+dy*(box.HalfY+3));
                    if(Clear(corner,corner)){nodes.Add(corner);}
                }}
            }
        }
        TArray<double> distance;
        TArray<int32> parent;
        TBitArray<> visited(false,nodes.Num());
        distance.Init(1.e12,nodes.Num());
        parent.Init(INDEX_NONE,nodes.Num());
        distance[0]=0;
        for(;;){
            int32 at=INDEX_NONE;
            double best=1.e12;
            for(int32 i=0;i<nodes.Num();++i){
                if(!visited[i] && distance[i]<best){best=distance[i];at=i;}
            }
            if(at==INDEX_NONE){return false;}
            if(at==1){break;}
            visited[at]=true;
            for(int32 i=1;i<nodes.Num();++i){
                if(visited[i]){continue;}
                const double next=best+FVector2D::Distance(nodes[at],nodes[i]);
                if(next<distance[i] && Clear(nodes[at],nodes[i])){
                    distance[i]=next;
                    parent[i]=at;
                }
            }
        }
        Route.Reset();
        for(int32 i=1;i!=0;i=parent[i]){Route.Add(nodes[i]);}
        Running=distance[1]>=340;
        return true;
    }

    void Advance(double seconds)
    {
        const double dt=FMath::Clamp(seconds,0.0,0.08);
        if(!Route.IsEmpty()){
            const FVector2D delta=Route.Last()-Feet;
            const double length=delta.Size();
            const double target=FMath::Min(Running?345.0:158.0,
                FMath::Sqrt(2000.0*length+(Route.Num()>1?110.0*110.0:0.0)));
            Speed=FMath::FInterpConstantTo(Speed,target,dt,1050.0);
            const double heading=FMath::RadiansToDegrees(FMath::Atan2(delta.Y,delta.X))-90;
            Yaw+=FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw,heading),-640*dt,640*dt);
            const double step=FMath::Min(length,Speed*dt);
            Phase=FMath::Fmod(Phase+step/245.0,1.0);
            if(step>=length){Feet=Route.Pop(EAllowShrinking::No);}
            else{Feet+=delta*(step/length);}
        }
        if(Route.IsEmpty()){Speed=0;}
        Weight=FMath::FInterpConstantTo(Weight,FMath::Min(1.0,Speed/205.0),dt,6.0);
    }
};
