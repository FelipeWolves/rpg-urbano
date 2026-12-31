#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ProbeSceneArt.h"

// TER-HD-01: coordinates in centimetres in the plaza frame. The one-piece mesh
// includes the roof garden and both decks. Do not stretch it to the study box.
namespace HubStation {
constexpr double Width=17000, Front=5250, Centre=1650, Base=-80;
constexpr double LibraryX=4200, LibraryY=-7080;
constexpr double MonoZ=2500, TrainZ=1900, WheelOffset=104;
constexpr double MonoX=Front+4350, TrainX=Front+3770;
constexpr double MonoDoor=Centre-5290, TrainDoor=Centre+5640;
constexpr double Limit=19200;

struct Line {
    double X, Z, Door, Direction, HalfLength, Rate;
    double Position(double seconds) const {
        // Ease into each terminus, with a pause before changing direction.
        const double phase=Rate*seconds+(Direction<0?.69:.96);
        const double u=FMath::SmoothStep(-.90,.90,-FMath::Cos(phase));
        return FMath::Lerp(Door+Direction*(HalfLength+45),Direction*(Limit-HalfLength-80),u);
    }
    FVector Point(double seconds) const {return {X,Position(seconds),Z};}
};
constexpr Line Mono{MonoX,MonoZ,MonoDoor,-1,1020,.205};
constexpr Line Regional{TrainX,TrainZ,TrainDoor,1,1140,.267};

// Isolated editor study. Use the common Blender pivot (front apron, centreline, grade).
inline bool StudyEnabled(){
#if WITH_EDITOR
    static const bool enabled=FParse::Param(FCommandLine::Get(),TEXT("TerminalModular"));
    return enabled;
#else
    return false;
#endif
}

inline bool PlaceStudy(AActor& owner){
    const TCHAR* names[]={TEXT("fachada"),TEXT("atrio"),TEXT("onibus")};
    UStaticMesh* pieces[3]{};
    for(int i=0;i<3;++i){
        const FString path=FString::Printf(TEXT("/Game/Hub/TerHD/Mod01/%s/SM_%s.SM_%s"),names[i],names[i],names[i]);
        pieces[i]=LoadObject<UStaticMesh>(nullptr,*path,nullptr,LOAD_NoWarn);
        if(!pieces[i] || !pieces[i]->GetMaterial(0) || pieces[i]->GetMaterial(0)->GetName()!=FString(TEXT("M_"))+names[i]+TEXT("HD")){
            UE_LOG(LogTemp,Warning,TEXT("LOBO_MOD missing=%s"),names[i]);
            return false;
        }
    }
    for(auto* piece:pieces){
        const auto box=piece->GetBoundingBox();
        const FVector foot=FVector(Front,Centre,0)+FVector(-box.GetCenter().Y,box.GetCenter().X,box.Min.Z);
        if(!scene_art::Place(owner,piece,foot,box.GetSize(),90.)){return false;}
    }
    UE_LOG(LogTemp,Display,TEXT("LOBO_MOD assembled=3 depth=110 exit=120"));
    return true;
}

inline bool Place(AActor& owner){
    if(StudyEnabled()){return PlaceStudy(owner);}
    auto* mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Hub/TerHD/SM_TerHD_Full.SM_TerHD_Full"),nullptr,LOAD_NoWarn);
    if(!mesh || !mesh->GetMaterial(0) || mesh->GetMaterial(0)->GetName()!=TEXT("M_TerHD")){return false;}
    const FVector ext=mesh->GetBoundingBox().GetSize();
    if(!ext.Equals(FVector(17500,7766.32,4305.05),2.)){return false;}
    const FVector size=ext*(Width/ext.X);
    return scene_art::Place(owner,mesh,FVector(Front+size.Y*.5,Centre,Base),size,90.);
}

// Match the generated map by original pivots, not an actor name or broad spatial area.
inline bool OldPiece(FVector p,TConstArrayView<FVector> track){
    static const FVector pivots[]={
        {1600,980,360},{1630,980,748},
        {1080,0,230},{890,0,460},{914,0,194},{914,0,437},{923,0,82},
        {1090,-700,157},{1080,-714,318},{900,-550,450},
        {1057.5,-1012.5,311},{945,-1350,301},{675,-1700,293},{945,-1350,150.5}
    };
    for(const auto& at:pivots){if(p.Equals(at,.5)){return true;}}
    for(double y:{-430.,-220.,220.,430.}){if(p.Equals({900,y,225},.5)){return true;}}
    for(int i=-2;i<=2;++i){if(p.Equals({924,220.*i,315},.5)){return true;}}
    for(int i=-3;i<3;++i){if(p.Equals({916,220.*i+110,314},.5)){return true;}}
    for(int i=1;i<track.Num();++i){
        const FVector mid=(track[i-1]+track[i])*.5;
        const FVector normal=FVector::CrossProduct(FVector::UpVector,track[i]-track[i-1]).GetSafeNormal();
        if(p.Equals(mid,.5) || p.Equals(mid+normal*41+FVector(0,0,33),.5) ||
           p.Equals(mid-normal*41+FVector(0,0,33),.5)){return true;}
        if(i>=2 && p.Equals({mid.X,mid.Y,(mid.Z+(mid.X<100 && mid.Y>630?-150.:0.))*.5},.5)){return true;}
    }
    return false;
}

using Batch=UInstancedStaticMeshComponent;
inline void Box(Batch* layer,double x,double y,double floor,double dx,double dy,double dz){
    layer->AddInstance(FTransform(FRotator::ZeroRotator,FVector(x,y,floor+dz*.5),FVector(dx,dy,dz)/100.));
}

inline void Tracks(Batch* frame,Batch* stone,Batch* copper,Batch* metal){
    // Cover the uneven tops of the scanned stubs with level running surfaces.
    // Overlap the end of the exported decks so neither line has a visible joint.
    const double endMono=Centre-Width*.5+40;
    const double endRail=Centre+Width*.5-440;
    Box(stone,MonoX,(endMono-Limit)*.5,MonoZ-255,740,Limit+endMono,164);
    Box(frame,MonoX,(MonoDoor-Limit)*.5,MonoZ-91,410,Limit+MonoDoor,91);
    Box(copper,MonoX-211,(MonoDoor-Limit)*.5,MonoZ-50,14,Limit+MonoDoor,16);
    const double middle=TrainX+303;
    Box(stone,middle,(endRail+Limit)*.5,TrainZ-318,1590,Limit-endRail,214);
    Box(frame,middle,(TrainDoor+Limit)*.5,TrainZ-104,1560,Limit-TrainDoor,62);
    for(int i=0;i<2;++i){
        const double x=TrainX+i*606;
        for(double y=TrainDoor+55;y<Limit;y+=105){Box(copper,x,y,TrainZ-42,346,30,14);}
        for(double side:{-1.,1.}){
            Box(metal,x+side*WheelOffset,(TrainDoor+Limit)*.5,TrainZ-28,20,Limit-TrainDoor,28);
        }
    }
    for(const auto& line:{Mono,Regional}){
        const bool mono=line.Direction<0;
        const double x=mono?MonoX:middle, z=mono?MonoZ-255:TrainZ-318;
        for(double d=mono?8050.:10700.;d<Limit;d+=1800){
            Box(stone,x,d*line.Direction,-10,mono?330:510,235,z-145);
            Box(frame,x,d*line.Direction,z-155,mono?680:1430,310,155);
        }
    }
}

inline void District(Batch* paving,Batch* dark,Batch* trim,Batch* bronze,Batch* blocks,Batch* windows,
                     Batch* glow,Batch* warm,Batch* tiles,FVector tileScale,FVector tileTop,int quality){
    // Low continuous foundation. Preserve the sunken pub, stairs and existing walkable terrace.
    Box(dark,5300,0,-430,28000,48000,258);
    Box(paving,8300,0,-170,14200,43000,166);
    Box(paving,1050,-400,-170,640,3820,166);
    Box(paving,500,-4250,-170,1600,5400,166);
    Box(dark,-470,2010,-173,1160,1200,22);
    Box(trim,115,1830,-170,35,850,166);
    // A lower promenade behind the pub, then a retaining wall to the east terrace.
    Box(dark,-380,4190,-174,1040,5480,23);
    Box(paving,675,4380,-170,1090,5900,166);
    Box(trim,118,4090,-172,27,5370,173);
    for(int i=0;i<12;++i){
        Box(dark,2250+i*250.,4640,-3,243,5200,5);
        Box(paving,2250+i*250.,4640,2,237,5100,2);
    }
    // Carry stone across the east overlook. Below the wall keep the Pub level separate.
    for(int row=0;row<6;++row){
        for(int col=0;col<15;++col){
            const double x=185+row*111., y=1450+col*106.+(row%2)*35.;
            if(quality>0 && tiles){
                tiles->AddInstance(FTransform(FRotator::ZeroRotator,FVector(x,y,1.25)-tileTop,tileScale));
            }else{Box(paving,x,y,-3,107,102,4);}
        }
    }
    for(int i=0;i<12;++i){
        const double y=1530+i*146.;
        Box(dark,122,y,-6,32,143,12);
        Box(trim,107,y,-146,13,130,121);
        Box(dark,130,y,3,11,11,85);
        Box(bronze,130,y,84,12,148,8);
        Box(paving,-441,y,-154,1040,139,5);
    }
    // Extend the original bevelled paving grid up to the station forecourt.
    for(int row=15;row<=54;++row){
        const double x=-822+111.*row;
        for(int col=-4;col<30;++col){
            if(row<20 && col>=27){continue;}
            if(StudyEnabled() && row>=47 && col>=23){continue;}
            const double y=-1452+106.*col+(row%2)*35.;
            if(tiles && (quality>0 || (col>10 && col<19))){
                tiles->AddInstance(FTransform(FRotator::ZeroRotator,FVector(x,y,1.25)-tileTop,tileScale));
            }else{Box(paving,x,y,-3,107,102,4);}
        }
    }
    // Forecourt, raised kerbs and transverse paving at the two street edges.
    for(double side:{-1.,1.}){
        const double length=StudyEnabled() && side>0?3450.:4490.;
        Box(dark,825+length*.5,side*1820,1.5,length,85,2);
        Box(bronze,825+length*.5,side*1820,3.5,length,6,1);
        for(int i=0;i<14;++i){
            const double x=1030+i*314.;
            if(StudyEnabled() && side>0 && x+154>4280){break;}
            Box(trim,x,side*1910,0,308,110,14);
        }
    }
    for(int i=0;i<13;++i){
        const double x=1300+300.*i;
        Box(dark,x,-4580,-3,294,5400,4);
        Box(paving,x,-4580,1,284,5300,2);
    }
    if(!StudyEnabled()) for(int step=0;step<6;++step){
        Box(trim,Front-450+step*110,Centre+150,0,114,3250-step*40,15*(step+1));
    }
    if(StudyEnabled()){
        // Continuous paving through both thresholds. Keep the rear skyline beyond the bus bays.
        Box(paving,11000,Centre,-26,13400,1350,26);
        Box(dark,4330,Centre,-6,92,1350,8);
        Box(bronze,4350,Centre,2,9,1350,1);
        for(int i=0;i<133;++i){
            const double x=4400.+100*i;
            Box(trim,x,Centre,-4,98,780,5);
            for(double s:{-1.,1.}){
                Box(bronze,x,Centre+s*390,1,99,6,1);
                if(tiles && quality>0){
                    for(double offset:{444.,548.}){
                        tiles->AddInstance(FTransform(FRotator::ZeroRotator,
                            FVector(x,Centre+s*offset,1.5)-tileTop*FVector(.92,1,1),tileScale*FVector(.92,1,1)));
                    }
                }else{Box(paving,x,Centre+s*496,0,99,202,1);}
                Box(dark,x,Centre+s*643,0,99,88,32);
                Box(bronze,x,Centre+s*600,22,98,4,3);
                if(i%4==0){Box(glow,x,Centre+s*597,8,44,4,10);}
            }
        }
        for(double x:{6450.,6960.,16200.,16600.}){
            for(double s:{-1.,1.}){
                Box(dark,x,Centre+s*654,0,55,55,615);
                Box(bronze,x-28,Centre+s*645,0,4,12,577);
                Box(glow,x,Centre+s*625,35,11,4,508);
            }
            Box(dark,x,Centre,575,55,1340,58);
            Box(warm,x,Centre,573,12,1200,3);
        }
    }
    // Three depth bands. Side streets leave both rail corridors clear.
    for(int i=0;i<8;++i){
        // Low buildings on the Pub side, with shop fronts below the train's sight line.
        const double x=140.+i*620., y=3770.+(i%2)*235.;
        const double h=320.+(i*5%4)*63.;
        Box(dark,x,y,-10,590,950,h+10);
        Box(trim,x,y,h,606,975,28);
        Box(blocks,x,y+32,h+28,434,610,64);
        Box(trim,x,y-488,198,600,47,21);
        for(int bay=-2;bay<=2;++bay){
            Box(windows,x+bay*107,y-480,30,96,19,163);
            Box(windows,x+bay*107,y-480,h-90,81,18,69);
            if((bay+i)%3==0){Box(warm,x+bay*107,y-496,45,81,7,115);}
        }
    }
    for(int side:{-1,1}){
        for(int i=0;i<10;++i){
            const double x=800+i*1240., y=side*(i<5?8100.+i*1480.:17800.+(i%3)*800.);
            const double height=(side>0 && i<5)?640.+(i%3)*155.:1020+((i*5+side+6)%7)*400.;
            Box(blocks,x,y,-172,1120,1450,height+172);
            Box(trim,x,y,height,1150,1490,55);
            Box(dark,x,y,height+55,770,920,158);
            for(int j=0;j<height/350.-1;++j){
                const double z=210+j*350.;
                Box(windows,x,y-side*732,z,990,18,134);
                Box(windows,x-566,y,z,18,1280,134);
                if(quality>0){
                    Box((i+j)%2?glow:warm,x-580,y-380+(j%4)*220,z+8,14,146,89);
                    Box((i+j)%3?warm:glow,x-325+(j%3)*240,y-side*748,z+12,169,15,84);
                }
            }
        }
    }
    for(int i=-13;i<=13;++i){
        const double x=(StudyEnabled() && i>=-2 && i<=4?25200.:15800.)+(i&1)*1950., y=i*1520.;
        const double h=3560+((i+13)*7%13)*530.+FMath::Sin(i*1.8)*1060.;
        Box(blocks,x,y,-175,1350,1470,h+175);
        Box(dark,x,y,h,950,1040,290);
        if(i%3==0){Box(trim,x,y,h+285,380,490,310);}
        for(double sign:{-1.,1.}){Box(dark,x-682,y+sign*616.,0,38,52,h);}
        if(i%4==1){Box(glow,x-705,y-594,h*.55,18,28,h*.40);}
        for(int floor=0;floor<h/590.-1;floor++){
            Box(windows,x-682,y,210+floor*590.,20,1270,128);
            if(quality>0){
                for(int bay=-2;bay<=2;++bay){
                    if((floor*11+bay*7+i*3)%5==0 || (floor+i+bay)%7==0){
                        Box((bay+floor)%3?warm:glow,x-700,y+bay*211.,235+floor*590.,18,172,81);
                    }
                }
            }
        }
    }
}
}
