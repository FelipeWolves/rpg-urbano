#pragma once
#include "CoreMinimal.h"

// EditableHub pedestrian surfaces, centimetres relative to PlazaOrigin.
// Obstacles include clearance for the torso. No collision queries on decorative meshes.
struct FProbeHubWalk
{
    struct FBlock { double X,Y,HalfX,HalfY,Height; };
    inline static constexpr FBlock Blocks[]={
        {-425,-345,195,195,250}, // fountain and ring
        {210,105,229,277,265},   // games kiosk
        {-170,-330,65,138,90},{280,-730,127,96,90},{194,1180,124,77,90}, // benches
        {145,-480,99,99,240},{145,580,99,99,240},{-703,-965,70,70,240},
        {455,-765,70,70,240},{490,670,70,70,240},
        {-710,-555,52,52,210},{305,-1020,52,52,210},{386,562,52,52,210},
        {-165,-606,115,70,95},{668,-770,123,104,95},{573,706,115,87,95},
        {659,-225,68,62,175},{734,-982,70,65,175},{455,-1285,106,99,155},
        {730,352,88,130,175},{680,-1230,284,290,300},{835,935,365,365,300},
        {110,728,127,40,125},{458,728,104,48,125},{215,1080,129,42,125},
        {-420,886,54,54,95},{-260,1150,202,245,42},{-415,1312,73,70,-55},
        {-353,626,453,22,4}
    };
    FVector2D Feet{-412,-105};
    TArray<FVector2D> Route;
    double Yaw=110,Speed=0,Phase=0,Weight=0,BaseZ=0;
    bool Running=false;

    bool District=false, Destinations=false, Resume=false, Modular=false;
    double SavedZoom=1,SavedYaw=0,SavedElevation=16;
#if WITH_EDITOR
    int32 TestStep=0;
#endif
    struct FFloor {double Left,Right,MinY,MaxY; bool Urban=false; bool Study=false;};
    inline static constexpr FFloor Floors[]={
        {-780,752,-1430,560},                     // upper plaza
        {152,430,415,974},                        // opening in the railing
        {-312,310,820,878},                       // stair, away from the canopy
        {-710,-250,684,876},{-710,-507,696,1340}, // landing and front of Pub
        {710,4660,-550,1690,true},                // HD station forecourt
        {4500,17250,1350,1950,true,true},          // optional central aisle only
        {1780,3960,-6980,0,true}                  // west street, between rows of lights
    };

    static double Height(FVector2D p)
    {
        if(p.Y<630 || p.X>=97){return 0;}
        // Continuous foot path through the six tread centres, 150 cm total drop.
        return -150.*FMath::Clamp((70.-p.X)/324.,0.,1.);
    }

    bool Inside(FVector2D p) const
    {
        for(const auto& f:Floors){
            if((!f.Study || Modular) && (!f.Urban || District) && p.X>=f.Left && p.X<=f.Right && p.Y>=f.MinY && p.Y<=f.MaxY){return true;}
        }
        return false;
    }

    // The union of the floor rectangles must cover the entire step, not only
    // its endpoints. Never cut across the drop beside the stairs.
    bool Supported(FVector2D a,FVector2D b) const
    {
        const FVector2D d=b-a;
        double covered=0;
        for(int pass=0;pass<UE_ARRAY_COUNT(Floors);++pass){
            const double before=covered;
            for(const auto& f:Floors){
                if((f.Urban && !District) || (f.Study && !Modular)){continue;}
                double lo=0,hi=1;
                const auto clip=[&](double pos,double step,double start,double end){
                    if(FMath::Abs(step)<1.e-9){return pos>=start && pos<=end;}
                    const double u=(start-pos)/step,v=(end-pos)/step;
                    lo=FMath::Max(lo,FMath::Min(u,v));
                    hi=FMath::Min(hi,FMath::Max(u,v));
                    return lo<=hi;
                };
                if(clip(a.X,d.X,f.Left,f.Right) && clip(a.Y,d.Y,f.MinY,f.MaxY) && lo<=covered+1.e-9){
                    covered=FMath::Max(covered,hi);
                    if(covered>=1.){return true;}
                }
            }
            if(covered==before){break;}
        }
        return false;
    }

    struct FDoor { const char* Id; FVector2D At; };
    TArray<FDoor,TInlineAllocator<7>> Doors() const
    {
        return {FDoor{"terminal",District?FVector2D(4610,1640):FVector2D(717,25)},
            FDoor{"library",District?FVector2D(3900,-6900):FVector2D(706,-562)},
            FDoor{"lab-exp",{305,-1140}},FDoor{"plaza",{-681,-335}},
            FDoor{"games",{-97,85}},FDoor{"arena-pvp",{390,910}},FDoor{"pub",{-564,1150}}};
    }

    bool Near(FVector2D at) const
    {
        return Route.IsEmpty() && Speed==0 && FVector2D::Distance(Feet,at)<=106 &&
            FMath::Abs(Height(Feet)-Height(at))<30 && Clear(Feet,at);
    }


    // Slab intersection. For a screen ray, reject hits on the front of a prop
    // even if extending the ray to the paving would land beyond it.
    bool Clear(FVector2D a,FVector2D b,bool screen=false,double eyeZ=0) const
    {
        if(!Inside(b) || (!screen && !Supported(a,b))){return false;}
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
               axis(a.Y-block.Y,delta.Y,block.HalfY) &&
               (!screen || FMath::Lerp(eyeZ,Height(b)+2,hi)<=block.Height)){return false;}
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
            const FVector2D portals[]={{287,450},{285,712},{285,846},{-285,848},{-560,751},
                {740,60},{1370,90},{1990,-320},{3600,-6000}};
            if(Modular){nodes.Add(FVector2D(4610,1640));}
            for(const auto& p:portals){if(Clear(p,p)){nodes.Add(p);}}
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

    // Manual steering uses the same deck, body margins and stride as a click.
    // Stop just before a blocked segment, then slide along the free axis.
    FVector2D Slide(FVector2D step) const
    {
        if(Clear(Feet,Feet+step)){return Feet+step;}
        double low=0,high=1;
        for(int i=0;i<9;++i){
            const double mid=(low+high)*.5;
            if(Clear(Feet,Feet+step*mid)){low=mid;}else{high=mid;}
        }
        const FVector2D edge=Feet+step*low;
        const FVector2D slideX(Feet.X+step.X,edge.Y),slideY(edge.X,Feet.Y+step.Y);
        if(Clear(edge,slideX)){return slideX;}
        if(Clear(edge,slideY)){return slideY;}
        return edge;
    }

    void Face(FVector2D direction,double dt)
    {
        const double heading=FMath::RadiansToDegrees(FMath::Atan2(direction.Y,direction.X))-90;
        Yaw+=FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw,heading),-640*dt,640*dt);
    }

    void Advance(double seconds,FVector2D axes=FVector2D::ZeroVector,double viewYaw=0,bool sprint=false)
    {
        const double dt=FMath::Clamp(seconds,0.0,0.08);
        const FVector2D start=Feet;
        const bool manual=!axes.IsNearlyZero();
        if(manual){
            Route.Reset();
            Running=sprint;
            const FVector2D direction=axes.GetSafeNormal().GetRotated(viewYaw);
            Speed=FMath::FInterpConstantTo(Speed,Running?345.:158.,dt,1050.);
            Feet=Slide(direction*(Speed*dt));
            const FVector2D travelled=Feet-start;
            if(travelled.SizeSquared()<1.e-6){Speed=0;}
            else{Face(travelled,dt);}
        }else if(!Route.IsEmpty()){
            const FVector2D delta=Route.Last()-Feet;
            const double length=delta.Size();
            const double target=FMath::Min(Running?345.0:158.0,
                FMath::Sqrt(2000.0*length+(Route.Num()>1?110.0*110.0:0.0)));
            Speed=FMath::FInterpConstantTo(Speed,target,dt,1050.0);
            Face(delta,dt);
            const double step=FMath::Min(length,Speed*dt);
            if(step>=length){Feet=Route.Pop(EAllowShrinking::No);}
            else{Feet+=delta*(step/length);}
        }
        if(!manual && Route.IsEmpty()){Speed=0;}
        const double stride=FVector2D::Distance(start,Feet);
        Phase=FMath::Fmod(Phase+stride/245.0,1.0);
        const double actual=manual && dt>0?stride/dt:Speed;
        Weight=FMath::FInterpConstantTo(Weight,FMath::Min(1.0,actual/205.0),dt,6.0);
    }
};
