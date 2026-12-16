#pragma once
#include "ProbeBattleDraft.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

namespace LoboGallery
{
inline constexpr auto Section=TEXT("Lobo.BossGallery");
inline constexpr auto Key=TEXT("Kouryshuu");

inline bool ReadOfficial(FProbeBossVisual& visual)
{
    FString value;
    if(!GConfig || !GConfig->GetString(Section,Key,value,GGameIni)){return false;}
    TArray<FString> parts;
    value.ParseIntoArray(parts,TEXT("|"),false);
    if(parts.Num()!=10){return false;}
    float fields[10]{};
    constexpr float low[]={0,0,0,-180,0.35f,-1,15,0,0,0.1f};
    constexpr float high[]={1,1,90,180,3,1,85,3,3,2};
    for(int32 i=0;i<10;++i){
        if(!parts[i].IsNumeric() || !LexTryParseString(fields[i],*parts[i]) ||
           !FMath::IsFinite(fields[i]) || fields[i]<low[i] || fields[i]>high[i]){return false;}
    }
    visual.Hologram=fields[0]!=0;visual.Rotate=fields[1]!=0;
    visual.Speed=fields[2];visual.Yaw=fields[3];visual.Distance=fields[4];
    visual.Height=fields[5];visual.Fov=fields[6];visual.Glow=fields[7];
    visual.Scan=fields[8];visual.Opacity=fields[9];
    return true;
}

#if WITH_EDITOR
// Only an explicit authoring action can change the project default.
inline bool Publish(const FProbeBossVisual& v)
{
    const FString file=FPaths::ProjectConfigDir()/TEXT("DefaultGame.ini");
    const FString value=FString::Printf(TEXT("%d|%d|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f"),
        int32(v.Hologram),int32(v.Rotate),v.Speed,v.Yaw,v.Distance,v.Height,v.Fov,v.Glow,v.Scan,v.Opacity);
    FConfigFile update;
    update.SetString(Section,Key,*value);
    if(!update.UpdateSinglePropertyInSection(*file,Key,Section)){return false;}
    FConfigFile check;
    check.Read(file);
    FString actual;
    if(!check.GetString(Section,Key,actual) || actual!=value){return false;}
    GConfig->SetString(Section,Key,*value,GGameIni);
    return true;
}
#endif
}
