#include "ProbeArena.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include <algorithm>

namespace {
using namespace rpg::presentation;
FString ShelfText(std::u8string_view value){
    const FUTF8ToTCHAR converted(value.data(),static_cast<int32>(value.size()));
    return FString(converted.Length(),converted.Get());
}

bool IsStoryPortraitImage(const FString& name)
{
    if(name.Len()<5 || name.Len()>96 || !name.EndsWith(TEXT(".png")) || name.Contains(TEXT(".."))){return false;}
    for(const TCHAR ch:name){
        if(!((ch>='a' && ch<='z') || (ch>='A' && ch<='Z') || (ch>='0' && ch<='9') ||
            ch=='-' || ch=='_' || ch=='.')){return false;}
    }
    return true;
}

template<int32 Size>
bool StoryPortraitNumbers(const FJsonObject& object,const TCHAR* key,double (&result)[Size])
{
    const TArray<TSharedPtr<FJsonValue>>* values=nullptr;
    if(!object.TryGetArrayField(key,values) || values->Num()!=Size){return false;}
    for(int32 i=0;i<Size;++i){
        if((*values)[i]->Type!=EJson::Number || !(*values)[i]->TryGetNumber(result[i]) ||
            !FMath::IsFinite(result[i])){return false;}
    }
    return true;
}

double StorySpriteFalloff(double value,double center,double radius)
{
    const double weight=FMath::Clamp(1.0-FMath::Abs(value-center)/radius,0.0,1.0);
    return weight*weight*(3.0-2.0*weight);
}

struct NarratorPose
{
    rpg::presentation::Rect Bounds;
    double Sway, Lift, LeftWave, RightWave, CrownWave, Blink;

    FVector2D Project(FVector2D uv) const
    {
        const double hairX=(uv.X-0.34)/0.42, hairY=uv.Y/0.128;
        const double left=StorySpriteFalloff(hairX,0.16,0.26)*StorySpriteFalloff(hairY,0.52,0.49);
        const double right=StorySpriteFalloff(hairX,0.92,0.20)*StorySpriteFalloff(hairY,0.42,0.41);
        const double crown=StorySpriteFalloff(hairX,0.47,0.43)*StorySpriteFalloff(hairY,0.04,0.28);
        const double wind=left*LeftWave+right*RightWave+crown*CrownWave;
        const double eye=(
            StorySpriteFalloff(uv.X,442.0/760.0,30.0/760.0)*StorySpriteFalloff(uv.Y,117.0/2069.0,20.0/2069.0)*(uv.Y-117.0/2069.0)+
            StorySpriteFalloff(uv.X,498.0/760.0,26.0/760.0)*StorySpriteFalloff(uv.Y,142.0/2069.0,19.0/2069.0)*(uv.Y-142.0/2069.0));
        return {
            Bounds.x+Bounds.width*(uv.X+Sway*(1.0-uv.Y)+0.018*wind),
            Bounds.y+Bounds.height*(uv.Y+Lift*(1.0-uv.Y)+0.006*wind-1.3*Blink*eye)
        };
    }
};

struct StorySpriteVertex
{
    FVector2D Position;
    FVector2D UV;
    FLinearColor Tint;
};

template<typename MakeVertex>
void DrawStorySpriteGrid(UCanvas& canvas,UTexture2D& art,int32 columns,int32 rows,MakeVertex makeVertex)
{
    TArray<StorySpriteVertex,TInlineAllocator<1100>> vertices;
    vertices.Reserve((columns+1)*(rows+1));
    for(int32 row=0;row<=rows;++row){
        for(int32 column=0;column<=columns;++column){
            vertices.Add(makeVertex(double(column)/columns,double(row)/rows));
        }
    }
    const auto triangle=[](const StorySpriteVertex& a,const StorySpriteVertex& b,const StorySpriteVertex& c){
        FCanvasUVTri tri;
        tri.V0_Pos=a.Position; tri.V0_UV=a.UV; tri.V0_Color=a.Tint;
        tri.V1_Pos=b.Position; tri.V1_UV=b.UV; tri.V1_Color=b.Tint;
        tri.V2_Pos=c.Position; tri.V2_UV=c.UV; tri.V2_Color=c.Tint;
        return tri;
    };
    TArray<FCanvasUVTri> triangles;
    triangles.Reserve(columns*rows*2);
    for(int32 row=0;row<rows;++row){
        for(int32 column=0;column<columns;++column){
            const int32 index=row*(columns+1)+column;
            const auto& a=vertices[index];
            const auto& b=vertices[index+1];
            const auto& c=vertices[index+columns+1];
            const auto& d=vertices[index+columns+2];
            if(a.Tint.A>0 || b.Tint.A>0 || c.Tint.A>0){triangles.Add(triangle(a,b,c));}
            if(b.Tint.A>0 || c.Tint.A>0 || d.Tint.A>0){triangles.Add(triangle(b,d,c));}
        }
    }
    if(triangles.IsEmpty()){return;}
    FCanvasTriangleItem item(triangles,art.GetResource());
    item.BlendMode=SE_BLEND_Translucent;
    canvas.DrawItem(item);
}

auto StoryWingOffset(double time,double lineAge)
{
    const double breath=FMath::Sin(time*2.15);
    const double reaction=FMath::Exp(-4.6*lineAge)*FMath::Sin(8.8*lineAge);
    const double drift=FMath::Sin(time*2.35);
    const double wingLeft=FMath::Sin(time*2.35-0.35);
    const double wingRight=FMath::Sin(time*2.35+0.45);
    const double fringe=FMath::Sin(time*3.5-0.8);
    return [=](double u,double v){
        // The ends lead the movement. Blend to zero near the shoulders and hands.
        const double leftWing=(1.0-FMath::SmoothStep(0.12,0.40,u))*
            (1.0-FMath::SmoothStep(0.58,0.70+0.09*(1.0-u),v));
        const double rightWing=FMath::SmoothStep(0.69,0.93,u)*(1.0-FMath::SmoothStep(0.68,0.80,v));
        const double fingers=StorySpriteFalloff(u,0.30,0.17)*StorySpriteFalloff(v,0.31,0.11);
        const double left=leftWing*(1.0-0.82*fingers);
        const double wings=left*wingLeft+rightWing*wingRight;
        const double tufts=StorySpriteFalloff(u,0.51,0.17)*StorySpriteFalloff(v,0.086,0.12)*fringe;
        const double tail=StorySpriteFalloff(u,0.25,0.19)*StorySpriteFalloff(v,0.68,0.17)*drift;
        const double x=u+(0.005*breath+0.010*reaction)*(1.0-v)
            +0.013*(rightWing*wingRight-left*wingLeft)+0.010*tail+0.006*tufts;
        const double y=v+(0.005*breath-0.010*reaction)*(1.0-v)
            +0.033*wings+0.014*tail+0.006*tufts;
        return FVector2D(x-u,y-v);
    };
}

void DrawNarratorFace(UCanvas& canvas,UTexture2D& face,const NarratorPose& pose,float alpha)
{
    if(!face.GetResource() || alpha<=0){return;}
    // Register the supplied expression art to the original 760x2069 portrait
    // by the pupils, nose and mouth. Feather only the expressive features.
    DrawStorySpriteGrid(canvas,face,24,24,[&](double u,double v){
        const FVector2D point(535+u*470,335+v*485);
        const auto patch=[&](FVector2D center,FVector2D radius,double slope){
            const double x=point.X-center.X;
            const FVector2D d(x/radius.X,(point.Y-center.Y-slope*x)/radius.Y);
            return 1.0-FMath::SmoothStep(0.46,1.0,d.Size());
        };
        const double eyes=FMath::Max(patch({684,446},{145,103},0.22),patch({892,530},{100,100},0.33));
        const double mouth=patch({756,721},{151,90},0.26);
        const double cheek=patch({598,626},{55,67},0.0);
        const float mask=static_cast<float>(FMath::Max3(eyes,mouth,cheek));
        const FVector2D bodyUV((272.0+0.252*point.X)/760.0,(-7.5+0.26*point.Y)/2069.0);
        return StorySpriteVertex{pose.Project(bodyUV),{point.X/1263.0,point.Y/1246.0},{1,1,1,alpha*mask}};
    });
}
}

void AProbeArenaHUD::BackFromStoryQa(){
    if(BallStoryResetOpen){BallStoryResetOpen=false;}
    else if(BallStoryIndex!=INDEX_NONE){BallStoryIndex=INDEX_NONE;}
    else if(StoryQaSelection){StoryQaSelection.reset();}
    else if(StoryQaPilotOpen){StoryQaPilotOpen=false;}
    else if(StoryCatalogQaOpen){StoryCatalogQaOpen=false;}
    else if(StoryCoverPanelOpen){StoryCoverPanelOpen=false;}
    else if(StoryShelfChapter){StoryShelfChapter.reset();}
    else if(StoryArchiveOpen){
        StoryArchiveOpen=false;StoryShelfBook=0;
        if(StoryQaFromLibrary){StoryQaFromLibrary=false;StoryQaOpen=false;AtlasQaOpen=true;}
    }
    else if(StoryQaFromLibrary){
        StoryQaFromLibrary=false;StoryQaOpen=false;StoryShelfBook=0;StoryShelfFirst=0;
        AtlasQaOpen=true;
    }
    else if(StoryShelfBook){StoryShelfBook=0;StoryShelfFirst=0;}
    else{
        StoryQaOpen=false;
        if(!StoryQaFromTerminal){Flow.back(false,false);}
        StoryQaFromTerminal=false;
    }
    Pointer.cancel_until_release();
}

UTexture2D* AProbeArenaHUD::LoadStoryAuthorCover(unsigned book){
    const auto index=book-1;
    if(StoryShelfCovers.IsEmpty()){StoryShelfCovers.SetNum(static_cast<int32>(StoryShelfCoverChecked.size()));}
    if(!StoryShelfCoverChecked[index]){
        StoryShelfCoverChecked[index]=true;
        const auto path=FString::Printf(TEXT("Presentation/assets/runtime/story/livro-%02u-autor.png"),book);
        StoryShelfCovers[index]=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/path);
    }
    return StoryShelfCovers[index].Get();
}

void AProbeArenaHUD::LoadStoryPortraits(const FString& presentation)
{
    const FString filename=presentation/TEXT("data/presentation/retratos-historia.json");
    FString content;
    double version=0;
    TSharedPtr<FJsonObject> catalog;
    const TArray<TSharedPtr<FJsonValue>>* characters=nullptr;
    const int64 bytes=IFileManager::Get().FileSize(*filename);
    StoryPortraits.Reset();
    if(bytes<=0 || bytes>262144 || !FFileHelper::LoadFileToString(content,*filename) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(content),catalog) || !catalog ||
        !catalog->TryGetNumberField(TEXT("schemaVersion"),version) || version!=1 ||
        !catalog->TryGetArrayField(TEXT("characters"),characters)){return;}
    for(const auto& value:*characters){
        const TSharedPtr<FJsonObject>* actor=nullptr;
        FString id;
        StoryPortrait profile;
        if(!value->TryGetObject(actor) || !*actor || !(*actor)->TryGetStringField(TEXT("id"),id) ||
            id.IsEmpty() || id.Len()>48 || StoryPortraits.Contains(id) ||
            !(*actor)->TryGetStringField(TEXT("image"),profile.Image) || !IsStoryPortraitImage(profile.Image)){continue;}
        (*actor)->TryGetStringField(TEXT("motion"),profile.Motion);
        const TSharedPtr<FJsonObject>* fallback=nullptr;
        if((*actor)->TryGetObjectField(TEXT("fallback"),fallback) && *fallback){
            (*fallback)->TryGetStringField(TEXT("image"),profile.Fallback);
            if(!IsStoryPortraitImage(profile.Fallback)){profile.Fallback.Reset();}
        }
        const TArray<TSharedPtr<FJsonValue>>* speakers=nullptr;
        if((*actor)->TryGetArrayField(TEXT("speakers"),speakers)){
            for(const auto& alias:*speakers){
                FString speaker;
                if(alias->TryGetString(speaker) && !speaker.IsEmpty()){profile.Speakers.Add(MoveTemp(speaker));}
            }
        }
        const TSharedPtr<FJsonObject>* expressions=nullptr;
        if((*actor)->TryGetObjectField(TEXT("expressions"),expressions) && *expressions){
            for(const auto& pair:(*expressions)->Values){
                const TSharedPtr<FJsonObject>* entry=nullptr;
                FString image;
                if(pair.Value->TryGetObject(entry) && *entry &&
                    (*entry)->TryGetStringField(TEXT("image"),image) && IsStoryPortraitImage(image)){
                    profile.Expressions.Add(FString(pair.Key),MoveTemp(image));
                }
            }
        }
        double face[4];
        if(StoryPortraitNumbers(**actor,TEXT("faceRect"),face) && face[0]>=0 && face[1]>=0 &&
            face[2]>0 && face[3]>0 && face[0]+face[2]<=1 && face[1]+face[3]<=1){
            profile.FaceRect=FVector4(face[0],face[1],face[2],face[3]);
        }
        const TArray<TSharedPtr<FJsonValue>>* regions=nullptr;
        if((*actor)->TryGetArrayField(TEXT("regions"),regions)){
            for(const auto& item:*regions){
                if(profile.Regions.Num()==12){break;}
                const TSharedPtr<FJsonObject>* region=nullptr;
                double center[2],radius[2],amplitude[2];
                if(!item->TryGetObject(region) || !*region ||
                    !StoryPortraitNumbers(**region,TEXT("center"),center) ||
                    !StoryPortraitNumbers(**region,TEXT("radius"),radius) ||
                    !StoryPortraitNumbers(**region,TEXT("amplitude"),amplitude)){continue;}
                double frequency=1.0,phase=0.0;
                (*region)->TryGetNumberField(TEXT("frequency"),frequency);
                (*region)->TryGetNumberField(TEXT("phase"),phase);
                profile.Regions.Add({
                    {FMath::Clamp(center[0],0.0,1.0),FMath::Clamp(center[1],0.0,1.0)},
                    {FMath::Clamp(radius[0],0.01,1.0),FMath::Clamp(radius[1],0.01,1.0)},
                    {FMath::Clamp(amplitude[0],-0.12,0.12),FMath::Clamp(amplitude[1],-0.12,0.12)},
                    FMath::Clamp(frequency,0.1,5.0),FMath::Clamp(phase,-6.29,6.29)
                });
            }
        }
        StoryPortraits.Add(MoveTemp(id),MoveTemp(profile));
    }
}

void AProbeArenaHUD::LoadStoryPortraitArt(const FString& actor)
{
    const auto* portrait=StoryPortraits.Find(actor);
    if(!portrait){return;}
    const FString art=FPaths::ProjectContentDir()/TEXT("Presentation/assets/runtime/story/bola-perdida");
    const auto load=[&](const FString& name,const FString& fallback){
        if(BallStoryArt.Contains(name)){return;}
        auto* texture=FImageUtils::ImportFileAsTexture2D(art/name);
        if(!texture && !fallback.IsEmpty()){texture=FImageUtils::ImportFileAsTexture2D(art/fallback);}
        BallStoryArt.Add(name,texture);
    };
    load(portrait->Image,portrait->Fallback);
    for(const auto& entry:portrait->Expressions){load(entry.Value,FString());}
}

bool AProbeArenaHUD::OpenBallStoryScene(bool onField){
    const FString presentation=FPaths::ProjectContentDir()/TEXT("Presentation");
    const FString path=presentation/(onField?TEXT("data/presentation/bola-perdida-football.json"):TEXT("data/presentation/bola-perdida-opening.json"));
    const int64 bytes=IFileManager::Get().FileSize(*path);
    FString json;
    TSharedPtr<FJsonObject> scene;
    const TArray<TSharedPtr<FJsonValue>>* lines=nullptr;
    double version=0;
    FString id,title;
    if(bytes<=0 || bytes>32768 || !FFileHelper::LoadFileToString(json,*path) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json),scene) || !scene ||
        !scene->TryGetNumberField(TEXT("schemaVersion"),version) || version!=1 ||
        !scene->TryGetStringField(TEXT("id"),id) || id!=(onField?TEXT("bola-perdida-1-2"):TEXT("bola-perdida-1-1")) ||
        !scene->TryGetStringField(TEXT("title"),title) || title.IsEmpty() || title.Len()>65 ||
        !scene->TryGetArrayField(TEXT("lines"),lines) || lines->IsEmpty() || lines->Num()>24){
        UE_LOG(LogTemp,Warning,TEXT("BALL_STORY_SCENE_UNAVAILABLE"));
        return false;
    }
    TArray<BallStoryLine> parsed;
    for(const auto& value:*lines){
        const TSharedPtr<FJsonObject>* line=nullptr;
        BallStoryLine data;
        if(!value->TryGetObject(line) || !line || !*line ||
            !(*line)->TryGetStringField(TEXT("speaker"),data.Speaker) || data.Speaker.IsEmpty() || data.Speaker.Len()>50 ||
            !(*line)->TryGetStringField(TEXT("text"),data.Text) || data.Text.IsEmpty() || data.Text.Len()>220 ||
            !(*line)->TryGetStringField(TEXT("expression"),data.Expression) || data.Expression.Len()>32){
            UE_LOG(LogTemp,Warning,TEXT("BALL_STORY_SCENE_INVALID_LINE"));
            return false;
        }
        if((*line)->HasField(TEXT("cue")) &&
           (!(*line)->TryGetStringField(TEXT("cue"),data.Cue) || data.Cue!=TEXT("kick"))){
            return false;
        }
        if((*line)->HasField(TEXT("actor")) &&
            (!(*line)->TryGetStringField(TEXT("actor"),data.Actor) || data.Actor.Len()>48)){return false;}
        parsed.Add(MoveTemp(data));
    }
    BallStoryLines=MoveTemp(parsed);
    BallStoryTitle=MoveTemp(title);
    const FString art=presentation/TEXT("assets/runtime/story/bola-perdida");
    const TCHAR* openingArt[]={TEXT("ceu-retrato.png"),TEXT("ceu-paisagem.png")};
    const TCHAR* fieldArt[]={TEXT("campo-retrato.jpg"),TEXT("campo-paisagem.jpg")};
    for(const TCHAR* name:(onField?MakeArrayView(fieldArt):MakeArrayView(openingArt))){
        if(!BallStoryArt.Contains(name)){BallStoryArt.Add(name,FImageUtils::ImportFileAsTexture2D(art/name));}
    }
    LoadStoryPortraits(presentation);
    for(auto& line:BallStoryLines){
        if(line.Actor.IsEmpty()){
            for(const auto& entry:StoryPortraits){
                if(entry.Value.Speakers.Contains(line.Speaker)){line.Actor=entry.Key;break;}
            }
        }
        LoadStoryPortraitArt(line.Actor);
    }
    BallStoryOnField=onField;
    BallStoryIndex=0;
    BallStorySceneStartedAt=BallStoryLineStartedAt=BallStoryPortraitStartedAt=GetWorld()->GetRealTimeSeconds();
    Pointer.cancel_until_release();
    UE_LOG(LogTemp,Display,TEXT("BALL_STORY_SCENE_OPEN id=%s lines=%d"),*id,BallStoryLines.Num());
    return true;
}

bool AProbeArenaHUD::DrawStoryPortrait(const rpg::presentation::Rect& safe,bool portrait,double panelY)
{
    const auto& line=BallStoryLines[BallStoryIndex];
    const auto* profile=StoryPortraits.Find(line.Actor);
    if(!profile || panelY-safe.y<=24){return false;}
    const auto texture=[&](const FString& name){return BallStoryArt.FindRef(name).Get();};
    auto* fullBody=texture(profile->Image);
    if(!fullBody || !fullBody->GetResource()){return false;}
    const bool sameActor=BallStoryIndex>0 && BallStoryLines[BallStoryIndex-1].Actor==line.Actor;
    const double now=GetWorld()->GetRealTimeSeconds();
    const double elapsed=FMath::Max(0.0,now-BallStorySceneStartedAt);
    const double lineAge=FMath::Max(0.0,now-BallStoryLineStartedAt);
    const double entranceAge=FMath::Max(0.0,now-BallStoryPortraitStartedAt);
    const bool animate=!(Preferences.reduced_motion || HubReducedMotionForced);
    if(profile->Motion==TEXT("narrador")){
        // Reserve the same space on every line so the body does not jump when the text wraps.
        const double foot=safe.y+safe.height-(portrait?232.0:204.0);
        const double fit=FMath::Min((foot-safe.y-24)/fullBody->GetSizeY(),
            safe.width*(portrait?0.68:0.40)/fullBody->GetSizeX());
        if(fit>0){
            const double w=fullBody->GetSizeX()*fit,h=fullBody->GetSizeY()*fit;
            const float appearance=animate?FMath::SmoothStep(0.0f,0.46f,static_cast<float>(entranceAge)):1.0f;
            const double breath=animate?FMath::Sin(elapsed*1.75):0.0;
            const double gesture=animate?FMath::Exp(-5.2*lineAge)*FMath::Sin(9.0*lineAge):0.0;
            const NarratorPose pose{
                {safe.x+safe.width*0.5-w*0.5,foot-h+(1.0-appearance)*14.0,w,h},
                0.006*breath+0.012*gesture,0.004*breath-0.010*gesture,
                animate?FMath::Sin(elapsed*3.05):0.0,animate?FMath::Sin(elapsed*3.05+1.5):0.0,
                animate?FMath::Sin(elapsed*2.7+0.7):0.0,
                animate?StorySpriteFalloff(FMath::Fmod(elapsed+1.7,4.65),4.48,0.11):0.0
            };
            if(animate){
                DrawStorySpriteGrid(*Canvas,*fullBody,24,40,[&](double u,double v){
                    // Allocate the upper third of the mesh to the head and hair.
                    const FVector2D uv(u,FMath::GetMappedRangeValueClamped(
                        v<0.35?FVector2D(0,0.35):FVector2D(0.35,1),
                        v<0.35?FVector2D(0,0.145):FVector2D(0.145,1),v));
                    return StorySpriteVertex{pose.Project(uv),uv,{1,1,1,appearance}};
                });
            }else{
                DrawTexture(fullBody,pose.Bounds.x,pose.Bounds.y,w,h,0,0,1,1,FLinearColor::White,BLEND_Translucent);
            }
            const auto faceFor=[&](int32 index)->UTexture2D*{
                return texture(profile->Expressions.FindRef(BallStoryLines[index].Expression));
            };
            auto* current=faceFor(BallStoryIndex);
            auto* previous=sameActor?faceFor(BallStoryIndex-1):current;
            const float transition=animate && previous!=current?
                FMath::SmoothStep(0.0f,0.22f,static_cast<float>(lineAge)):1.0f;
            if(previous && transition<1){DrawNarratorFace(*Canvas,*previous,pose,appearance*(1.0f-transition));}
            if(current){DrawNarratorFace(*Canvas,*current,pose,appearance*transition);}
        }
    }
    else{
        const double maxHeight=panelY-safe.y-24;
        const double fit=FMath::Min(maxHeight/fullBody->GetSizeY(),safe.width*(portrait?0.68:0.40)/fullBody->GetSizeX());
        const double w=fullBody->GetSizeX()*fit,h=fullBody->GetSizeY()*fit;
        const rpg::presentation::Rect area{safe.x+safe.width*0.5-w*0.5,panelY-h,w,h};
        const bool winged=profile->Motion==TEXT("asas");
        const auto wingOffset=StoryWingOffset(elapsed,lineAge);
        const float alpha=animate?FMath::SmoothStep(0.0f,0.34f,static_cast<float>(entranceAge)):1.0f;
        const double breathe=animate?FMath::Sin(elapsed*1.85):0.0;
        const double speak=animate?FMath::Exp(-5.2*lineAge)*FMath::Sin(8.5*lineAge):0.0;
        TArray<double,TInlineAllocator<12>> phases;
        for(const auto& region:profile->Regions){
            phases.Add(animate?FMath::Sin(elapsed*region.Frequency*2*UE_PI+region.Phase):0.0);
        }
        const auto project=[&](FVector2D uv){
            FVector2D offset=animate && winged?wingOffset(uv.X,uv.Y):
                FVector2D((0.006*breathe+0.010*speak)*(1.0-uv.Y),
                    (0.006*breathe-0.012*speak)*(1.0-uv.Y));
            for(int32 i=0;animate && i<profile->Regions.Num();++i){
                const auto& region=profile->Regions[i];
                const double weight=StorySpriteFalloff(uv.X,region.Center.X,region.Radius.X)*
                    StorySpriteFalloff(uv.Y,region.Center.Y,region.Radius.Y);
                offset+=region.Amplitude*(weight*phases[i]);
            }
            return FVector2D(area.x+w*(uv.X+offset.X),area.y+h*(uv.Y+offset.Y)+(1.0-alpha)*12.0);
        };
        if(animate){
            const int32 grid=profile->Regions.IsEmpty()?8:24;
            DrawStorySpriteGrid(*Canvas,*fullBody,winged?28:grid,winged?36:grid,[&](double u,double v){
                return StorySpriteVertex{project({u,v}),{u,v},{1,1,1,alpha}};
            });
        }else{
            DrawTexture(fullBody,area.x,area.y,w,h,0,0,1,1,FLinearColor::White,BLEND_Translucent);
        }
        const auto faceFor=[&](const BallStoryLine& entry){
            return texture(profile->Expressions.FindRef(entry.Expression));
        };
        const auto drawFace=[&](UTexture2D* face,float opacity){
            if(!face || !face->GetResource() || opacity<=0 || profile->FaceRect.Z<=0){return;}
            const FVector4 placement=profile->FaceRect;
            DrawStorySpriteGrid(*Canvas,*face,12,12,[&](double u,double v){
                const double edge=FMath::Min(FMath::Min(u,1.0-u),FMath::Min(v,1.0-v));
                const float mask=static_cast<float>(FMath::SmoothStep(0.0,0.12,edge));
                return StorySpriteVertex{project({placement.X+u*placement.Z,placement.Y+v*placement.W}),
                    {u,v},{1,1,1,alpha*opacity*mask}};
            });
        };
        auto* current=faceFor(line);
        auto* previous=sameActor?faceFor(BallStoryLines[BallStoryIndex-1]):current;
        const float transition=animate && previous!=current?
            FMath::SmoothStep(0.0f,0.22f,static_cast<float>(lineAge)):1.0f;
        if(transition<1){drawFace(previous,1.0f-transition);}
        drawFace(current,transition);
    }
    return true;
}

void AProbeArenaHUD::DrawBallStoryScene(const rpg::presentation::Rect& safe){
    const bool portrait=Canvas->SizeY>Canvas->SizeX || safe.width<600;
    DrawRect(FLinearColor(0.059f,0.09f,0.165f),0,0,Canvas->SizeX,Canvas->SizeY);
    const auto texture=[&](const TCHAR* name)->UTexture2D*{
        const auto* entry=BallStoryArt.Find(name);
        return entry?entry->Get():nullptr;
    };
    auto* sky=BallStoryOnField?texture(portrait?TEXT("campo-retrato.jpg"):TEXT("campo-paisagem.jpg")):
        texture(portrait?TEXT("ceu-retrato.png"):TEXT("ceu-paisagem.png"));
    if(sky){
        const double scale=FMath::Max(double(Canvas->SizeX)/sky->GetSizeX(),double(Canvas->SizeY)/sky->GetSizeY());
        const float u=Canvas->SizeX/(sky->GetSizeX()*scale);
        const float v=Canvas->SizeY/(sky->GetSizeY()*scale);
        DrawTexture(sky,0,0,Canvas->SizeX,Canvas->SizeY,(1-u)*0.5f,(1-v)*0.5f,u,v,FLinearColor::White,BLEND_Opaque);
    }
    const double margin=12;
    const double panelWidth=FMath::Min(940.0,safe.width-2*margin);
    const double panelX=safe.x+(safe.width-panelWidth)*0.5;
    const auto& line=BallStoryLines[BallStoryIndex];
    const float scale=FMath::Clamp(Preferences.text_percent/100.f,0.85f,1.20f);
    const auto wrapped=wrap_text(TCHAR_TO_UTF8(*line.Text),panelWidth-28,[&](std::string_view part){
        float width=0,height=0;
        const std::string value(part);
        GetTextSize(UTF8_TO_TCHAR(value.c_str()),width,height,HubBodyFont);
        return width*scale;
    });
    float textWidth=0,textHeight=0;
    GetTextSize(TEXT("Ág"),textWidth,textHeight,HubBodyFont);
    const double lineHeight=FMath::Max(22.0,double(textHeight*scale)+2);
    const double panelHeight=FMath::Max(portrait?212.0:184.0,132.0+lineHeight*wrapped.size());
    const double panelY=FMath::Max(safe.y+margin,safe.y+safe.height-panelHeight);
    DrawStoryPortrait(safe,portrait,panelY);
    const auto button=[&](const TCHAR* text,const rpg::presentation::Rect& area){
        const bool hover=InputWindowActive && contains(area,Input.x,Input.y);
        DrawRect(hover?FLinearColor(0.12f,0.33f,0.40f):FLinearColor(0.05f,0.17f,0.24f),area.x,area.y,area.width,area.height);
        DrawText(text,FColor::White,area.x+8,area.y+10,HubBodyFont,0.78f);
        return pointer_clicked(Input,area);
    };
    DrawRect(FLinearColor(0.03f,0.08f,0.15f,0.94f),panelX,panelY,panelWidth,safe.y+safe.height-panelY-margin);
    DrawRect(HubCyan,panelX,panelY,panelWidth,2);
    DrawText(BallStoryTitle,FColor(255,210,124),panelX+14,panelY+11,HubBodyFont,0.76f);
    DrawText(line.Speaker,FColor::Cyan,panelX+14,panelY+34,HubBodyFont,0.9f);
    double y=panelY+61;
    for(const auto& text:wrapped){DrawText(UTF8_TO_TCHAR(text.c_str()),FColor::White,panelX+14,y,HubBodyFont,scale);y+=lineHeight;}
    const bool last=BallStoryIndex+1==BallStoryLines.Num();
    const double controls=safe.y+safe.height-margin-52;
    if(button(TEXT("‹ Mapa"),{panelX+12,controls,100,48})){BackFromStoryQa();return;}
    if(last && !BallStoryOnField && !BallStoryStatus.IsEmpty()){
        DrawText(BallStoryStatus,FColor(255,188,152),panelX+14,controls-31,HubBodyFont,scale);
    }
    const TCHAR* next=last?(BallStoryOnField?TEXT("Combater"):TEXT("Concluir etapa")):TEXT("Avançar");
    if(button(next,{panelX+panelWidth-149,controls,137,48})){
        if(last){
            const int32 lastLine=BallStoryIndex;
            BallStoryIndex=INDEX_NONE;
            if(BallStoryOnField){
                if(!StartStandardTutorial(true)){
                    BallStoryStatus=TEXT("O encontro desta etapa não pôde ser carregado.");
                    Pointer.cancel_until_release();
                }
            }else{
                if(!CompleteBallStoryStage(1)){BallStoryIndex=lastLine;}
                Pointer.cancel_until_release();
            }
            return;
        }
        ++BallStoryIndex;
        BallStoryLineStartedAt=GetWorld()->GetRealTimeSeconds();
        if(BallStoryLines[BallStoryIndex].Actor!=BallStoryLines[BallStoryIndex-1].Actor){
            BallStoryPortraitStartedAt=BallStoryLineStartedAt;
        }
        if(BallStoryLines[BallStoryIndex].Cue==TEXT("kick")){
            const float gain=CombatAudioGain(CombatEffectsVolume);
            if(gain>0.f){
                if(auto* kick=LoadObject<USoundWave>(nullptr,TEXT("/Game/Characters/Lobo/Jovem/S_BolaChute.S_BolaChute"))){
                    UGameplayStatics::PlaySound2D(this,kick,gain*0.65f);
                }
            }
        }
        Pointer.cancel_until_release();
    }
}

void AProbeArenaHUD::DrawBallStoryMap(const rpg::presentation::Rect& safe){
    const bool portrait=Canvas->SizeY>Canvas->SizeX;
    const FString name=portrait?TEXT("mapa-retrato.png"):TEXT("mapa-paisagem.png");
    if(!BallStoryArt.Contains(name)){
        const FString path=FPaths::ProjectContentDir()/TEXT("Presentation/assets/runtime/story/bola-perdida")/name;
        BallStoryArt.Add(name,FImageUtils::ImportFileAsTexture2D(path));
        LoadBallStoryProgress();
        UE_LOG(LogTemp,Display,TEXT("BALL_STORY_MAP portrait=%d art=%d completed=%d"),portrait,BallStoryArt.FindRef(name)?1:0,BallStoryCompleted);
    }
    DrawRect(FLinearColor(0.025f,0.06f,0.12f),0,0,Canvas->SizeX,Canvas->SizeY);
    double artWidth=Canvas->SizeX,artHeight=Canvas->SizeY;
    if(auto* art=BallStoryArt.FindRef(name).Get()){
        // Preserve the composition so every marker stays over the same part of the artwork.
        const double scale=FMath::Min(artWidth/art->GetSizeX(),artHeight/art->GetSizeY());
        artWidth=art->GetSizeX()*scale;
        artHeight=art->GetSizeY()*scale;
        DrawTexture(art,(Canvas->SizeX-artWidth)*0.5,(Canvas->SizeY-artHeight)*0.5,
            artWidth,artHeight,0,0,1,1,FLinearColor::White,BLEND_Opaque);
    }
    if(safe.width<250 || safe.height<300){
        DrawText(TEXT("Amplie a janela para ver o mapa. Esc volta."),FColor::White,safe.x,safe.y,HubBodyFont);
        return;
    }
#if !UE_BUILD_SHIPPING
    if(BallStoryResetOpen){
        const TArray<FString> lines{
            TEXT("As cenas voltam a 0/10 e a cena 01 fica disponível."),
            TEXT("O selo e o equipamento ficam no inventário.")
        };
        const int32 action=DrawInfoPanel(TEXT("Zerar o caminho?"),lines,StoryShelfDetailPage,true,
            TEXT("Confirmar reset"),TEXT("Cancelar"));
        if(action!=0){
            BallStoryResetOpen=false;
            if(action==2){ResetBallStoryPath();}
            Pointer.cancel_until_release();
        }
        return;
    }
#endif
    const auto project=[&](FVector2D point){
        return FVector2D((Canvas->SizeX-artWidth)*0.5+point.X*artWidth,
            (Canvas->SizeY-artHeight)*0.5+point.Y*artHeight);
    };
    // These are scene markers for the current script. The first two retain their existing checkpoints.
    struct SceneMarker { const TCHAR* Title; FVector2D Portrait; FVector2D Landscape; };
    static const SceneMarker scenes[]={
        {TEXT("Um estranho encontro"),{0.401,0.887},{0.26367,0.84896}},
        {TEXT("O jogo de futebol"),{0.194,0.793},{0.14941,0.75000}},
        {TEXT("A proibição"),{0.489,0.713},{0.27051,0.68056}},
        {TEXT("O plano"),{0.790,0.595},{0.20508,0.61806}},
        {TEXT("A descida à Terra"),{0.357,0.548},{0.40234,0.52951}},
        {TEXT("Um encontro inesperado"),{0.122,0.464},{0.30371,0.44271}},
        {TEXT("A bola encontrada"),{0.413,0.397},{0.49414,0.33854}},
        {TEXT("De volta às nuvens"),{0.355,0.273},{0.67578,0.29688}},
        {TEXT("Uma estranha notícia"),{0.696,0.171},{0.76270,0.20313}},
        {TEXT("O retorno do narrador"),{0.859,0.316},{0.91602,0.42535}}
    };
    struct TrailBend { int32 DestinationScene; FVector2D Point; };
    static const TrailBend portraitBends[]={
        {2,{0.344,0.856}},
        {2,{0.265,0.824}},
        {3,{0.339,0.763}},
        {4,{0.615,0.665}},
        {4,{0.700,0.618}},
        {5,{0.639,0.589}},
        {5,{0.504,0.565}},
        {6,{0.185,0.518}},
        {6,{0.140,0.500}},
        {7,{0.167,0.436}},
        {7,{0.262,0.423}},
        {8,{0.294,0.374}},
        {8,{0.202,0.359}},
        {8,{0.241,0.331}},
        {8,{0.311,0.299}},
        {9,{0.482,0.228}},
        {9,{0.583,0.195}},
        {10,{0.728,0.201}},
        {10,{0.769,0.229}},
        {10,{0.785,0.267}},
        {10,{0.817,0.291}}
    };
    static const TrailBend landscapeBends[]={
        {2,{0.24023,0.82986}},
        {2,{0.21875,0.81424}},
        {2,{0.18848,0.79514}},
        {2,{0.16406,0.77431}},
        {3,{0.18164,0.73264}},
        {3,{0.21094,0.71528}},
        {3,{0.23340,0.72049}},
        {3,{0.25000,0.70833}},
        {4,{0.25586,0.66319}},
        {4,{0.23926,0.64583}},
        {4,{0.21973,0.63194}},
        {5,{0.23242,0.60069}},
        {5,{0.26563,0.58507}},
        {5,{0.29590,0.56597}},
        {5,{0.33789,0.55382}},
        {5,{0.37305,0.54167}},
        {6,{0.38184,0.50868}},
        {6,{0.34961,0.48785}},
        {6,{0.32520,0.47569}},
        {6,{0.31641,0.45833}},
        {7,{0.33105,0.45139}},
        {7,{0.37402,0.42535}},
        {7,{0.42383,0.40104}},
        {7,{0.46094,0.38368}},
        {7,{0.47949,0.35590}},
        {8,{0.52246,0.34375}},
        {8,{0.55566,0.32813}},
        {8,{0.60254,0.31771}},
        {8,{0.64160,0.30556}},
        {9,{0.69336,0.26389}},
        {9,{0.71484,0.24132}},
        {9,{0.73926,0.21875}},
        {10,{0.79004,0.25347}},
        {10,{0.82813,0.29861}},
        {10,{0.87012,0.34896}},
        {10,{0.90137,0.39236}}
    };
    const auto bends=portrait?MakeArrayView(portraitBends):MakeArrayView(landscapeBends);
    constexpr int32 sceneCount=UE_ARRAY_COUNT(scenes);
    constexpr int32 implementedCount=2;
    constexpr double touchRadius=26;
    FVector2D markers[sceneCount];
    const auto localPhase=[&](int32 index){
#if !UE_BUILD_SHIPPING
        EnsureAuthoringSave();
        return UProbeAuthoringSave::IsStoryNode(index+1) && AuthoringSave && AuthoringSave->Phases.Contains(index+1);
#else
        return false;
#endif
    };
#if !UE_BUILD_SHIPPING
    const rpg::presentation::Rect authoring{safe.x+safe.width-120,safe.y+safe.height-52,112,48};
    const bool editHover=InputWindowActive && contains(authoring,Input.x,Input.y);
    DrawRect(editHover?FLinearColor(0.12f,0.24f,0.34f,0.94f):FLinearColor(0.03f,0.08f,0.18f,0.76f),
        authoring.x,authoring.y,authoring.width,authoring.height);
    DrawText(TEXT("Editar fases"),FColor::White,authoring.x+7,authoring.y+13,HubBodyFont,0.72f);
    if(pointer_clicked(Input,authoring)){OpenPhaseAuthoring(true);return;}
#endif
    int32 hovered=INDEX_NONE;
    double closest=MAX_dbl;
    for(int32 i=0;i<sceneCount;++i){
        const auto anchor=project(portrait?scenes[i].Portrait:scenes[i].Landscape);
        const double x=FMath::Clamp(anchor.X,safe.x+touchRadius,safe.x+safe.width-touchRadius);
        const double y=FMath::Clamp(anchor.Y,safe.y+84.0,safe.y+safe.height-72);
        markers[i]=FVector2D(x,y);
    }
    auto mapInput=Input;
    bool mapInputActive=InputWindowActive;
#if WITH_EDITOR
    if(AuthoringSmokeTapNode>=1 && AuthoringSmokeTapNode<=sceneCount){
        const auto marker=markers[AuthoringSmokeTapNode-1];
        mapInput={};
        mapInput.x=mapInput.origin_x=marker.X;
        mapInput.y=mapInput.origin_y=marker.Y;
        mapInput.tap=true;
        mapInputActive=true;
        AuthoringSmokeTapNode=INDEX_NONE;
    }
#endif
    for(int32 i=0;i<sceneCount;++i){
        const double x=markers[i].X,y=markers[i].Y;
        if(mapInputActive && contains({x-touchRadius,y-touchRadius,2*touchRadius,2*touchRadius},mapInput.x,mapInput.y)){
            const double distance=FVector2D::DistSquared(markers[i],FVector2D(mapInput.x,mapInput.y));
            if(distance<closest){hovered=i;closest=distance;}
        }
    }
    const FLinearColor navy(0.03f,0.08f,0.18f,0.76f);
    const FLinearColor cyan(0.52f,0.91f,0.97f);
    const FLinearColor muted(0.54f,0.67f,0.77f,0.88f);
    const FLinearColor gold(1.f,0.82f,0.46f);
    int32 bendIndex=0;
    for(int32 i=1;i<sceneCount;++i){
        auto current=markers[i-1];
        const auto color=i<=BallStoryCompleted?cyan:muted;
        const auto connect=[&](const FVector2D& next){
            DrawLine(current.X,current.Y,next.X,next.Y,navy,3);
            DrawLine(current.X,current.Y,next.X,next.Y,color,1.25f);
            current=next;
        };
        while(bendIndex<bends.Num() && bends[bendIndex].DestinationScene==i+1){
            const auto& bend=bends[bendIndex++];
            connect(project(bend.Point));
        }
        connect(markers[i]);
    }
    const auto dot=[&](const FVector2D& center,double radius,const FLinearColor& color){
        FCanvasNGonItem item(center,FVector2D(radius,radius),24,color);
        item.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(item);
    };
    for(int32 i=0;i<sceneCount;++i){
        const auto point=markers[i];
        const bool done=i<BallStoryCompleted;
        const bool ready=(i<implementedCount && i<=BallStoryCompleted && BallStorySaveReadable) || localPhase(i);
        const FLinearColor color=done?gold:ready?cyan:muted;
        const double radius=i==hovered?9:ready?7:5;
        dot(point,radius+1.5,navy);
        dot(point,radius,color);
        if(!done){dot(point,radius-1.75,navy);}
        const FString number=FString::Printf(TEXT("%02d"),i+1);
        float w=0,h=0;
        GetTextSize(number,w,h,HubBodyFont,0.68f);
        const double textX=point.X-w*0.5;
        const double textY=point.Y-radius-h-3;
        DrawText(number,FColor(13,24,42),textX+1,textY+1,HubBodyFont,0.68f);
        DrawText(number,ready || done?FColor::White:FColor(212,227,241),textX,textY,HubBodyFont,0.68f);
    }
    if(hovered!=INDEX_NONE){
        const auto point=markers[hovered];
        const rpg::presentation::Rect hit{point.X-touchRadius,point.Y-touchRadius,2*touchRadius,2*touchRadius};
        if(pointer_clicked(mapInput,hit)){
            if(localPhase(hovered)){
                if(StartAuthoredPhase(hovered+1,false)){return;}
                BallStoryStatus=TEXT("Não foi possível abrir a fase local.");
            }else if(!BallStorySaveReadable){
                BallStoryStatus=TEXT("Progresso indisponível.");
            }else if(hovered>=implementedCount){
                BallStoryStatus=FString::Printf(TEXT("%02d · %s · Em preparação"),hovered+1,scenes[hovered].Title);
            }else if(hovered>BallStoryCompleted){
                BallStoryStatus=TEXT("Conclua a cena anterior para continuar.");
            }else if(OpenBallStoryScene(hovered==1)){
                BallStoryStatus.Reset();
                return;
            }else{
                BallStoryStatus=TEXT("Não foi possível abrir a cena.");
            }
            Pointer.cancel_until_release();
            return;
        }
    }
    DrawRect(navy,safe.x,safe.y,safe.width,57);
    const bool narrow=safe.width<310;
    DrawText(TEXT("A Bola Perdida"),FColor::White,safe.x+13,safe.y+4,HubBodyFont,narrow?0.82f:1.06f);
    DrawText(FString::Printf(TEXT("Volume 1 · %d/%d cenas"),BallStoryCompleted,sceneCount),
        FColor(172,230,251),safe.x+13,safe.y+30,HubBodyFont,narrow?0.66f:0.77f);
#if !UE_BUILD_SHIPPING
    if(BallStoryCompleted>0 && BallStorySaveReadable){
        const double width=narrow?106.0:126.0;
        const rpg::presentation::Rect reset{safe.x+safe.width-width-7,safe.y+4,width,48};
        const bool over=InputWindowActive && contains(reset,Input.x,Input.y);
        DrawRect(over?FLinearColor(0.12f,0.24f,0.34f,0.94f):FLinearColor(0.045f,0.12f,0.21f,0.78f),
            reset.x,reset.y,reset.width,reset.height);
        DrawText(TEXT("Zerar caminho"),FColor::White,reset.x+10,reset.y+13,HubBodyFont,narrow?0.67f:0.78f);
        if(pointer_clicked(Input,reset)){
            BallStoryResetOpen=true;
            StoryShelfDetailPage=0;
            Pointer.cancel_until_release();
            return;
        }
    }
#endif
    const rpg::presentation::Rect back{safe.x+8,safe.y+safe.height-52,112,48};
    DrawRect(navy,back.x,back.y,back.width,back.height);
    DrawText(TEXT("‹ Contos"),FColor::White,back.x+12,back.y+12,HubBodyFont,0.86f);
    if(pointer_clicked(Input,back)){BackFromStoryQa();return;}
    const FString hint=BallStoryStatus.IsEmpty() && hovered!=INDEX_NONE
        ? FString::Printf(TEXT("%02d · %s"),hovered+1,scenes[hovered].Title)
        : BallStoryStatus;
    if(!hint.IsEmpty()){
        double width=safe.width-back.width-28;
#if !UE_BUILD_SHIPPING
        width-=116;
#endif
        if(width<35){return;}
        float w=0,h=0;GetTextSize(hint,w,h,HubBodyFont);
        DrawRect(navy,back.x+back.width+6,back.y,width+8,48);
        DrawText(hint,FColor::White,back.x+back.width+10,back.y+14,HubBodyFont,
            FMath::Min(0.79f,float(width)/FMath::Max(w,1.f)));
    }
}

void AProbeArenaHUD::DrawStoryShelf(const rpg::presentation::Rect& safe){
    if(BallStoryIndex!=INDEX_NONE){DrawBallStoryScene(safe);return;}
    LoadStoryQaProgress();
    const auto& books=story_books();
    if(StoryCatalogQaOpen){
        const int32 total=StoryCatalogQaPhases.Num();
        int32 completed=0;
        while(completed<total && StoryCatalogQaCompleted.Contains(StoryCatalogQaPhases[completed].id)){++completed;}
        TArray<FString> details;
        if(total){
            details.Add(FString::Printf(TEXT("Fases concluídas: %d/%d · %.0f%%"),completed,total,100.0*completed/total));
        }
        for(int32 i=0;i<total;++i){
            details.Add(StoryCatalogQaPhases[i].title+
                (i<completed?TEXT(" · Concluída"):i==completed?TEXT(" · Disponível"):TEXT(" · Bloqueada")));
        }
        details.Add(StoryCatalogQaStatus);
        const bool available=StoryCatalogQaSaveReadable && completed<total;
        const auto result=DrawInfoPanel(TEXT("Fases do catálogo (QA)"),details,StoryCatalogQaPage,available,
            TEXT("Jogar fase disponível"),TEXT("Voltar à estante"));
        if(result==1){BackFromStoryQa();}
        if(result==2 && available){StartStoryCatalogQa(completed);}
        return;
    }
    if(StoryArchiveOpen && !StoryShelfChapter){DrawStoryArchive(safe);return;}
    const auto chapters=story_chapters(StoryShelfBook);
    DrawRect(FLinearColor(0.017f,0.027f,0.043f),0,0,Canvas->SizeX,Canvas->SizeY);
    if(StoryShelfChapter){
        const auto& chapter=chapters[*StoryShelfChapter];
        if(chapter.id=="a-bola-perdida"){DrawBallStoryMap(safe);return;}
        TArray<FString> details;
        if(chapter.dedicated){details.Add(TEXT("Conto dedicado"));}
        for(std::size_t i=0;i<chapter.part_titles.size();++i){
            const auto part=chapter.part_titles[i];
            details.Add(FString::Printf(TEXT("%s %d — %s"),chapter.scene_division?TEXT("Cena"):TEXT("Parte"),
                static_cast<int32>(i+1),part.empty()?TEXT("Nome a definir"):*ShelfText(part)));
        }
        if(StoryShelfPhaseDetails.IsEmpty()){
            details.Add(TEXT("Fases a definir. Os encontros deste conto serão abertos aqui."));
        }else{
            details.Add(FString::Printf(TEXT("Fases planejadas: %d"),StoryShelfPhaseDetails.Num()));
            details.Append(StoryShelfPhaseDetails);
        }
        const auto preview=FindStoryPreview(chapter.id);
        const int32 result=DrawInfoPanel(ShelfText(chapter.title),details,StoryShelfDetailPage,
            !preview.IsEmpty(),TEXT("Assistir prévia"),TEXT("Voltar aos contos"));
        if(result==1){BackFromStoryQa();}
        if(result==2){OpenStoryVideo(preview);Pointer.cancel_until_release();}
        return;
    }
    if(safe.width<235 || safe.height<345){
        DrawText(TEXT("Amplie a janela para ver os livros. Esc volta."),FColor::White,safe.x,safe.y);
        return;
    }
    const auto label=[&](const FString& value,const rpg::presentation::Rect& bounds,FColor ink,float limit=1.f){
        float width=0,height=0;GetTextSize(value,width,height,HubBodyFont);
        const float scale=FMath::Min3(limit,float(bounds.width)/FMath::Max(width,1.f),float(bounds.height)/FMath::Max(height,1.f));
        DrawText(value,ink,bounds.x,bounds.y,HubBodyFont,scale);
    };
    const auto button=[&](const FString& value,const rpg::presentation::Rect& r){
        const bool hover=InputWindowActive && contains(r,Input.x,Input.y);
        DrawRect(hover?FLinearColor(0.11f,0.28f,0.34f):FLinearColor(0.052f,0.09f,0.15f),r.x,r.y,r.width,r.height);
        label(value,{r.x+8,r.y+10,r.width-16,r.height-16},FColor::White);
        return pointer_clicked(Input,r);
    };
    const double width=FMath::Min(safe.width-20,1000.0);
    const double x=safe.x+(safe.width-width)*0.5;
    const double footer=safe.y+safe.height-50;
    const double top=safe.y+56;
    if((StoryCoverPanelOpen || StoryCoverQa.physical_selected()) && !StoryPhysicalCoverChecked){
        StoryPhysicalCoverChecked=true;
        StoryPhysicalCover=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/
            TEXT("Presentation/assets/runtime/story/livro-01-edicao-fisica.jpg"));
    }
    if(StoryCoverPanelOpen){
        const auto volume=story_qa_volume_progress(StoryQaProgress);
        label(TEXT("LIVRO 1 · CAPAS / QA"),{x,safe.y+10,width,32},FColor::Cyan,1.15f);
        const double half=(width-8)*0.5;
        const auto cover=[&](UTexture2D* texture,double left,const TCHAR* name){
            if(texture){
                const double scale=FMath::Min((half-8)/texture->GetSizeX(),110.0/texture->GetSizeY());
                const double w=scale*texture->GetSizeX(),h=scale*texture->GetSizeY();
                DrawTexture(texture,left+(half-w)*0.5,top,w,h,0,0,1,1,FLinearColor::White,BLEND_Opaque);
            }
            label(name,{left,top+112,half,20},FColor::White);
        };
        cover(LoadStoryAuthorCover(1),x,TEXT("Edição do autor"));
        cover(StoryPhysicalCover.Get(),x+half+8,TEXT("Edição física"));
        if(button(StoryCoverQa.physical_selected()?TEXT("Usar autor"):TEXT("Autor em uso"),{x,top+137,half,35})){
            if(StoryCoverQa.physical_selected()){
                auto next=StoryCoverQa;
                next.select_physical(false);
                SaveLiteraryQaProgress(next,AtlasProgress);
            }
            Pointer.cancel_until_release();return;
        }
        const TCHAR* action=StoryCoverQa.unlocked()?
            StoryCoverQa.physical_selected()?TEXT("Física em uso"):TEXT("Usar edição física"):
            (volume.complete() && StoryCoverQa.has_item)?TEXT("Desbloquear (1 item)"):TEXT("Edição física bloqueada");
        if(button(action,{x+half+8,top+137,half,35})){
            auto next=StoryCoverQa;
            if(!next.unlocked()){next.book_complete=volume.complete();}
            if(next.unlocked() && !next.physical_selected()){
                next.select_physical(true);
                SaveLiteraryQaProgress(next,AtlasProgress);
            }else if(next.unlock()){
                auto atlas=AtlasProgress;
                atlas.register_physical_cover();
                SaveLiteraryQaProgress(next,atlas);
            }
            Pointer.cancel_until_release();return;
        }
        if(!StoryCoverQa.unlocked()){
            label(FString::Printf(TEXT("Volume QA · %u/2 capítulos"),volume.completed_chapters()),
                {x,top+182,half,24},volume.complete()?FColor::Cyan:FColor::White);
            label(StoryCoverQa.has_item?TEXT("Item literário: 1"):TEXT("Vença o Guardião da Plataforma"),
                {x+half+8,top+182,half,24},StoryCoverQa.has_item?FColor::Cyan:FColor::White);
        }
        if(StoryCoverQa.unlocked()){
            label(TEXT("1 item consumido · trocas gratuitas"),{x,top+179,width,18},FColor::Cyan);
        }
        label(LiteraryQaStatus,{x,top+216,width,18},FColor::White);
        if(button(AtlasQaOpen?TEXT("Voltar à Biblioteca"):TEXT("Voltar ao Livro 1"),{x,footer,width*0.53,42})){
            if(AtlasQaOpen){BackFromAtlasQa();}
            else{BackFromStoryQa();}
        }
        return;
    }
    if(!StoryShelfBook){
        label(TEXT("MODO HISTÓRIA · ESTANTE"),{x,safe.y+10,width*0.58,32},FColor::Cyan,1.15f);
        if(button(TEXT("Buscar no acervo"),{x+width*0.60,safe.y+7,width*0.40,42})){
            StoryArchiveOpen=true;StoryArchivePage=0;Pointer.cancel_until_release();return;
        }
        const int32 columns=width>=640?5:3;
        const int32 rows=(static_cast<int32>(books.size())+columns-1)/columns;
        const double cardWidth=(width-(columns-1)*8)/columns;
        const double cardHeight=FMath::Min(315.0,(footer-top-56-(rows-1)*8)/rows);
        if(button(TEXT("Fases do catálogo (QA)"),{x,footer-46,width,39})){
            OpenStoryCatalogQa();Pointer.cancel_until_release();return;
        }
        for(std::size_t i=0;i<books.size();++i){
            const auto& book=books[i];
            const double left=x+(i%columns)*(cardWidth+8);
            const double y=top+(i/columns)*(cardHeight+8);
            const rpg::presentation::Rect card{left,y,cardWidth,cardHeight};
            const bool hover=InputWindowActive && contains(card,Input.x,Input.y);
            DrawRect(hover?FLinearColor(0.10f,0.22f,0.28f):FLinearColor(0.04f,0.075f,0.12f),left,y,cardWidth,cardHeight);
            auto* texture=LoadStoryDisplayCover(book.book);
            if(texture){
                const double scale=FMath::Min((cardWidth-12)/texture->GetSizeX(),(cardHeight-48)/texture->GetSizeY());
                const double coverWidth=texture->GetSizeX()*scale,coverHeight=texture->GetSizeY()*scale;
                DrawTexture(texture,left+(cardWidth-coverWidth)*0.5,y+6,coverWidth,coverHeight,0,0,1,1,FLinearColor::White,BLEND_Opaque);
            }
            label(FString::Printf(TEXT("Volume %u"),book.book),{left+6,y+cardHeight-40,cardWidth-12,19},FColor::White);
            const auto status=book.finished?FString::Printf(TEXT("%d contos"),static_cast<int32>(story_chapters(book.book).size())):
                FString(TEXT("Em andamento"));
            label(status,{left+6,y+cardHeight-20,cardWidth-12,16},FColor::Cyan,0.85f);
            if(pointer_clicked(Input,card)){
                StoryShelfBook=book.book;StoryShelfFirst=0;Pointer.cancel_until_release();return;
            }
        }
    }else{
        label(ShelfText(books[StoryShelfBook-1].title),{x,safe.y+10,StoryShelfBook==1?width*0.68:width,32},FColor::Cyan,1.15f);
        if(chapters.empty()){
            label(TEXT("Em andamento · Contos e fases a definir"),{x,top,width,36},FColor::White);
        }
        if(StoryShelfBook==1 && button(TEXT("Capas (QA)"),{x+width*0.71,safe.y+7,width*0.29,42})){
            StoryCoverPanelOpen=true;Pointer.cancel_until_release();return;
        }
        const int32 count=static_cast<int32>(chapters.size());
        constexpr double step=43;
        const int32 capacity=FMath::Max(1,FMath::FloorToInt((footer-top-8)/step));
        const int32 first=StoryShelfFirst=FMath::Clamp(StoryShelfFirst,0,FMath::Max(0,count-capacity));
        for(int32 i=first;i<FMath::Min(first+capacity,count);++i){
            const auto& chapter=chapters[i];
            FString title=ShelfText(chapter.title);
            if(chapter.dedicated){title+=TEXT(" · Dedicado");}
            if(button(title,{x,top+(i-first)*step,width,39})){
                StoryShelfChapter=static_cast<std::size_t>(i);StoryShelfDetailPage=0;
                if(chapter.id=="a-bola-perdida"){LoadBallStoryProgress();}
                else{LoadStoryPhasePlan(chapter);}
                Pointer.cancel_until_release();return;
            }
        }
        if(first>0 && button(TEXT("Anteriores"),{x+width*0.36,footer,width*0.28,42})){
            StoryShelfFirst=FMath::Max(0,first-capacity);Pointer.cancel_until_release();return;
        }
        if(first+capacity<count && button(TEXT("Mais contos"),{x+width*0.71,footer,width*0.29,42})){
            StoryShelfFirst=FMath::Min(first+capacity,count-capacity);Pointer.cancel_until_release();return;
        }
    }
    if(button(StoryQaFromLibrary?TEXT("‹ Compêndios"):StoryShelfBook?TEXT("‹ Compêndios"):StoryQaFromTerminal?TEXT("Voltar ao Terminal"):TEXT("Voltar ao Hub"),{x,footer,width*0.33,42})){
        BackFromStoryQa();return;
    }
    if(!StoryShelfBook){
        const auto& nodes=story_pilot_nodes();
        int32 total=0,completed=0;
        for(std::size_t i=0;i<nodes.size();++i){
            if(nodes[i].line && nodes[i].line!=StoryQaLine){continue;}
            ++total;
            if(StoryQaProgress.stars[i]>0){++completed;}
        }
        const auto volume=story_qa_volume_progress(StoryQaProgress);
        const auto pilot=FString::Printf(TEXT("Último Embarque (QA) · %d/%d fases · %u/2 capítulos"),completed,total,volume.completed_chapters());
        if(button(pilot,{x+width*0.36,footer,width*0.64,42})){
            StoryQaPilotOpen=true;Pointer.cancel_until_release();
        }
    }
}

UTexture2D* AProbeArenaHUD::LoadStoryDisplayCover(unsigned book){
    if(book==1 && StoryCoverQa.physical_selected()){
        if(!StoryPhysicalCoverChecked){
            StoryPhysicalCoverChecked=true;
            StoryPhysicalCover=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/
                TEXT("Presentation/assets/runtime/story/livro-01-edicao-fisica.jpg"));
        }
        if(StoryPhysicalCover){return StoryPhysicalCover.Get();}
    }
    return LoadStoryAuthorCover(book);
}

void AProbeArenaHUD::DrawLibraryBooks(const rpg::presentation::Rect& safe,bool mobile){
    LoadStoryQaProgress();
    const auto& books=story_books();
    if(books.empty()){return;}
    const bool compact=mobile || safe.width<safe.height*1.22 || safe.width<600;
    auto& background=compact?LibraryMobileBackground:LibraryDesktopBackground;
    if(!LibraryBackgroundChecked[compact]){
        LibraryBackgroundChecked[compact]=true;
        background=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/(compact?
            TEXT("Presentation/assets/runtime/story/biblioteca-estante-mobile.png"):
            TEXT("Presentation/assets/runtime/story/biblioteca-estante-desktop.png")));
    }
    DrawRect(FLinearColor(0.017f,0.027f,0.043f),0,0,Canvas->SizeX,Canvas->SizeY);
    if(background && Canvas->SizeX>0 && Canvas->SizeY>0){
        const double aspect=double(Canvas->SizeX)/Canvas->SizeY;
        const double imageAspect=double(background->GetSizeX())/background->GetSizeY();
        const double u=FMath::Min(1.0,aspect/imageAspect),v=FMath::Min(1.0,imageAspect/aspect);
        DrawTexture(background.Get(),0,0,Canvas->SizeX,Canvas->SizeY,(1-u)*0.5,(1-v)*0.5,u,v,
            FLinearColor::White,BLEND_Opaque);
    }
    const auto label=[&](const FString& value,const rpg::presentation::Rect& r,FColor ink,float limit=1.f){
        float width=0,height=0;GetTextSize(value,width,height,HubBodyFont);
        const float scale=FMath::Min3(limit,float(r.width)/FMath::Max(width,1.f),float(r.height)/FMath::Max(height,1.f));
        DrawText(value,ink,r.x,r.y,HubBodyFont,scale);
    };
    const auto button=[&](const FString& value,const rpg::presentation::Rect& r,bool primary=false){
        const bool hover=InputWindowActive && contains(r,Input.x,Input.y);
        DrawRect(hover?FLinearColor(0.12f,0.40f,0.48f):primary?FLinearColor(0.04f,0.29f,0.36f):
            FLinearColor(0.035f,0.07f,0.13f),r.x,r.y,r.width,r.height);
        label(value,{r.x+10,r.y+9,r.width-20,r.height-15},FColor::White);
        return pointer_clicked(Input,r);
    };
    if(safe.width<220 || safe.height<320){
        label(TEXT("Amplie a janela para ver a estante."),safe,FColor::White);
        return;
    }

    const double x=safe.x+12,y=safe.y+8,width=safe.width-24;
    const double bodyHeight=safe.height-64;
    DrawRect(FLinearColor(0.022f,0.047f,0.083f,0.94f),x,y,width,42);
    if(button(TEXT("Voltar"),{x,y,84,42})){BackFromAtlasQa();return;}
    const double searchWidth=FMath::Clamp(width*0.26,62.0,135.0);
    label(TEXT("BIBLIOTECA · ESTANTE DE CONTOS"),{x+92,y+8,width-100-searchWidth,27},FColor::Cyan,1.25f);
    if(button(TEXT("Buscar"),{x+width-searchWidth,y,searchWidth,42})){
        AtlasQaOpen=false;StoryQaOpen=true;StoryQaFromTerminal=false;StoryQaFromLibrary=true;
        StoryArchiveOpen=true;StoryArchivePage=0;StoryShelfBook=0;StoryShelfChapter.reset();
        Pointer.cancel_until_release();return;
    }
    const double panelWidth=compact?width:FMath::Clamp(width*0.42,260.0,560.0);
    const double shelfWidth=compact?width:width-panelWidth-12;
    const double shelfHeight=compact?bodyHeight-153:bodyHeight;
    const rpg::presentation::Rect shelf{x,y+50,shelfWidth,shelfHeight};
    const double panelHeight=compact?145:FMath::Min(286.0,bodyHeight);
    const rpg::presentation::Rect panel{compact?x:x+shelfWidth+12,
        compact?shelf.y+shelfHeight+8:shelf.y+(bodyHeight-panelHeight)*0.5,panelWidth,panelHeight};
    DrawRect(FLinearColor(0.012f,0.024f,0.046f,0.70f),panel.x,panel.y,panel.width,panel.height);
    for(int32 edge=1;edge<=8;++edge){
        DrawRect(FLinearColor(0.012f,0.024f,0.046f,float(9-edge)*0.053f),
            panel.x-edge,panel.y-edge,panel.width+edge*2,1);
        DrawRect(FLinearColor(0.012f,0.024f,0.046f,float(9-edge)*0.053f),
            panel.x-edge,panel.y+panel.height+edge-1,panel.width+edge*2,1);
    }

    const int32 count=static_cast<int32>(books.size());
    const int32 visible=compact?1:FMath::Min(2,count);
    const int32 maxFirst=count-visible;
    const int32 first=LibraryFirstBook=FMath::Clamp(LibraryFirstBook,0,maxFirst);
    const double dx=Input.x-Input.origin_x,dy=Input.y-Input.origin_y;
    const double now=GetWorld()->GetTimeSeconds();
    constexpr double duration=0.28,arrowSize=48.0;
    const auto arrow=[&](int32 direction, bool enabled){
        if(!enabled){return false;}
        const double ax=direction<0?shelf.x:shelf.x+shelf.width-arrowSize;
        const rpg::presentation::Rect hit{ax,shelf.y+(shelf.height-arrowSize)*0.5,arrowSize,arrowSize};
        const bool clicked=pointer_clicked(Input,hit);
        const bool hover=InputWindowActive && contains(hit,Input.x,Input.y);
        const double age=now-LibraryTransitionStart;
        const float pulse=LibraryTransitionStart>=0 && age<duration &&
            (LibraryFirstBook-LibraryOutgoingFirst)*direction>0?float(1.0-age/duration):0.f;
        const float cx=float(hit.x+arrowSize*0.5),cy=float(hit.y+arrowSize*0.5);
        const auto chevron=[&](FLinearColor color,float thickness){
            DrawLine(cx-direction*5,cy-10,cx+direction*6,cy,color,thickness);
            DrawLine(cx+direction*6,cy,cx-direction*5,cy+10,color,thickness);
        };
        DrawRect(FLinearColor(0.03f,0.08f,0.16f,0.82f),hit.x,hit.y,arrowSize,arrowSize);
        if(hover || clicked || pulse>0){chevron(FLinearColor(0.15f,0.55f,1.f,0.20f+pulse*0.55f),9.f);}
        chevron(hover || clicked || pulse>0?FLinearColor(0.30f,0.72f,1.f):FLinearColor::White,3.f);
        return clicked;
    };
    const bool fading=LibraryTransitionStart>=0 && now-LibraryTransitionStart<duration;
    const bool previous=arrow(-1,first>0 || (fading && LibraryOutgoingFirst>0));
    const bool next=arrow(1,first<maxFirst || (fading && LibraryOutgoingFirst<maxFirst));
    const bool horizontal=!Input.cancelled && contains(shelf,Input.origin_x,Input.origin_y) &&
        FMath::Abs(dx)>FMath::Abs(dy) && FMath::Abs(dx)>6;
    const bool swipe=Input.released && horizontal && FMath::Abs(dx)>=32;
    const double drag=horizontal && (Input.down || swipe) && !HubReducedMotion?
        FMath::Clamp(dx,-shelf.width*0.30,shelf.width*0.30):0.0;
    if(previous || next || swipe){
        const int32 direction=previous || (swipe && dx>0)?-1:1;
        LibraryFirstBook=FMath::Clamp(first+direction,0,maxFirst);
        if(LibraryFirstBook!=first){
            LibraryOutgoingFirst=first;
            LibraryTransitionStart=now;
            LibrarySlideOffset=swipe?drag:0.0;
            LibrarySelectedBook=books[LibraryFirstBook+(direction>0?visible-1:0)].book;
        }
        Pointer.cancel_until_release();
    }

    const double bookGap=compact?0.0:22.0;
    const double slotWidth=(shelf.width-2*arrowSize-bookGap*(visible-1))/visible;
    const double coverHeight=shelf.height*(compact?0.84:0.78);
    constexpr FLinearColor coverGlows[]={
        FLinearColor(0.20f,0.38f,1.00f), // Volume 1 · azul
        FLinearColor(1.00f,0.61f,0.17f), // Volume 2 · âmbar
        FLinearColor(0.30f,0.77f,0.28f), // Volume 3 · verde
        FLinearColor(0.62f,0.46f,1.00f), // Volume 4 · violeta
        FLinearColor(0.97f,0.29f,0.19f)  // Volume 5 · vermelho
    };
    const auto drawBooks=[&](int32 page,double offset,float opacity,bool interactive){
        for(int32 slot=0;slot<visible;++slot){
            const auto& book=books[page+slot];
            auto* texture=LoadStoryDisplayCover(book.book);
            const double ratio=texture?double(texture->GetSizeX())/texture->GetSizeY():0.70;
            const double w=0.70*FMath::Min(slotWidth*(compact?0.86:0.92),coverHeight*ratio);
            const double h=w/ratio;
            const double centerX=shelf.x+arrowSize+offset+slot*(slotWidth+bookGap)+slotWidth*0.5;
            const rpg::presentation::Rect cover{centerX-w*0.5,shelf.y+(shelf.height-h)*0.5,w,h};
            const double left=FMath::Max(cover.x,shelf.x+arrowSize);
            const double right=FMath::Min(cover.x+w,shelf.x+shelf.width-arrowSize);
            if(right<=left){continue;}
            const auto clippedRect=[&](FLinearColor ink,double xx,double yy,double ww,double hh){
                const double start=FMath::Max(xx,shelf.x+arrowSize),end=FMath::Min(xx+ww,shelf.x+shelf.width-arrowSize);
                if(end>start){DrawRect(ink,start,yy,end-start,hh);}
            };
            const bool active=LibrarySelectedBook==book.book;
            const bool hover=InputWindowActive && contains(cover,Input.x,Input.y);
            const auto& glow=coverGlows[book.book-1];
            const float glowStrength=active?0.075f:hover?0.040f:0.022f;
            const int32 haloRadius=active?18:12;
            for(int32 spread=haloRadius;spread>=2;spread-=2){
                clippedRect(FLinearColor(0,0,0,0.045f*opacity),cover.x-spread+3,cover.y-spread+5,
                    w+2*spread,h+2*spread);
                const float alpha=glowStrength*FMath::Lerp(1.25f,0.75f,float(spread-2)/float(haloRadius-2))*opacity;
                clippedRect(FLinearColor(glow.R,glow.G,glow.B,alpha),cover.x-spread,cover.y-spread,
                    w+2*spread,h+2*spread);
            }
            if(texture){
                DrawTexture(texture,left,cover.y,right-left,h,(left-cover.x)/w,0,(right-left)/w,1,FLinearColor(1,1,1,opacity),BLEND_Translucent);
            }else{
                clippedRect(FLinearColor(0.035f,0.063f,0.105f,0.88f*opacity),cover.x,cover.y,w,h);
                label(FString::Printf(TEXT("Volume %u"),book.book),{cover.x+8,cover.y+h*0.5,w-16,22},FColor(255,255,255,uint8(255*opacity)));
            }
            if(interactive && pointer_clicked(Input,cover)){LibrarySelectedBook=book.book;Pointer.cancel_until_release();}
        }
    };
    const double progress=HubReducedMotion || LibraryTransitionStart<0?1.0:
        FMath::Clamp((now-LibraryTransitionStart)/duration,0.0,1.0);
    if(progress<1.0 && LibraryOutgoingFirst>=0 && LibraryOutgoingFirst<=maxFirst){
        const double direction=LibraryFirstBook>LibraryOutgoingFirst?-1.0:1.0;
        const double travel=shelf.width*0.55;
        const double ease=1.0-FMath::Square(1.0-progress);
        const double slide=FMath::Lerp(LibrarySlideOffset,direction*travel,ease);
        drawBooks(LibraryOutgoingFirst,slide,float(1.0-ease),false);
        drawBooks(LibraryFirstBook,slide-direction*travel,float(ease),false);
    }else{
        drawBooks(LibraryFirstBook,drag,1.f,!swipe && !previous && !next);
    }

    const auto& book=books[LibrarySelectedBook-1];
    const auto chapters=story_chapters(book.book);
    const double left=panel.x+12,contentWidth=panel.width-24;
    label(ShelfText(book.title),{left,panel.y+10,contentWidth,26},FColor::White,1.35f);
    const auto status=book.finished?FString::Printf(TEXT("%d contos · Fases a definir"),static_cast<int32>(chapters.size())):
        FString(TEXT("Em andamento · Fases a definir"));
    label(status,{left,panel.y+39,contentWidth,19},FColor::Cyan);
    label(chapters.empty()?FString(TEXT("Capítulo atual · A definir")):
        FString(TEXT("Primeiro conto · "))+ShelfText(chapters.front().title),
        {left,panel.y+63,contentWidth,20},FColor::White);
    const double actionY=panel.y+panel.height-47;
    const double actionWidth=book.book==1?contentWidth*0.58:contentWidth;
    if(button(TEXT("Ir para aventura"),{left,actionY,actionWidth,38},true)){
        AtlasQaOpen=false;StoryQaOpen=true;StoryQaFromTerminal=false;StoryQaFromLibrary=true;
        StoryShelfBook=book.book;StoryShelfFirst=0;StoryShelfChapter.reset();
        Pointer.cancel_until_release();return;
    }
    if(book.book==1 && button(TEXT("Trocar capa (QA)"),{left+actionWidth+6,actionY,contentWidth-actionWidth-6,38})){
        StoryCoverPanelOpen=true;Pointer.cancel_until_release();
    }
}
void AProbeArenaHUD::LoadStoryPhasePlan(const rpg::presentation::StoryChapter& chapter){
    StoryShelfPhaseDetails.Reset();
    FString text;
    TSharedPtr<FJsonObject> root;
    double version=0;
    if(!FFileHelper::LoadFileToString(text,*(FPaths::ProjectContentDir()/
        TEXT("Presentation/data/presentation/story-phase-plan.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(text),root) || !root ||
        !root->TryGetNumberField(TEXT("schemaVersion"),version) || version!=1){return;}

    const TSharedPtr<FJsonObject>* chapters=nullptr;
    if(!root->TryGetObjectField(TEXT("chapters"),chapters) || !chapters || !*chapters){return;}
    const FUTF8ToTCHAR converted(chapter.id.data(),static_cast<int32>(chapter.id.size()));
    const FString chapterId(converted.Length(),converted.Get());
    const TArray<TSharedPtr<FJsonValue>>* phases=nullptr;
    if(!(*chapters)->TryGetArrayField(chapterId,phases) || !phases){return;}

    TArray<FString> details;
    TSet<FString> phaseIds;
    for(const auto& value:*phases){
        const TSharedPtr<FJsonObject>* phase=nullptr;
        FString id,title;
        double part=0;
        if(!value || !value->TryGetObject(phase) || !phase || !*phase ||
            !(*phase)->TryGetStringField(TEXT("id"),id) || id.IsEmpty() || phaseIds.Contains(id) ||
            !(*phase)->TryGetStringField(TEXT("title"),title) || title.TrimStartAndEnd().IsEmpty()){return;}
        if((*phase)->HasField(TEXT("part")) &&
            (!(*phase)->TryGetNumberField(TEXT("part"),part) || !FMath::IsFinite(part) ||
             part<1 || part>chapter.part_titles.size() || FMath::FloorToDouble(part)!=part)){return;}
        phaseIds.Add(id);
        const FString suffix=part>0?FString::Printf(TEXT(" · %s %d"),chapter.scene_division?TEXT("Cena"):TEXT("Parte"),
            static_cast<int32>(part)):FString();
        details.Add(FString::Printf(TEXT("%d. %s%s"),details.Num()+1,*title,*suffix));
    }
    StoryShelfPhaseDetails=MoveTemp(details);
}
void AProbeArenaHUD::DrawStoryArchive(const rpg::presentation::Rect& safe){
    using namespace rpg::presentation;
    DrawRect(FLinearColor(0.024f,0.038f,0.065f),0,0,Canvas->SizeX,Canvas->SizeY);
    if(safe.width<235 || safe.height<300){return;}
    const double width=FMath::Min(900.0,safe.width-24),x=safe.x+(safe.width-width)*0.5,y=safe.y+8;
    const double footer=safe.y+safe.height-48,third=(width-8)/3;
    const auto label=[&](const FString& title,const rpg::presentation::Rect& r,FLinearColor color){
        float w=0,h=0;GetTextSize(title,w,h,HubBodyFont);
        const float scale=FMath::Min3(1.f,float(r.width)/FMath::Max(1.f,w),float(r.height)/FMath::Max(1.f,h));
        DrawText(title,color,r.x,r.y,HubBodyFont,scale);
    };
    const auto button=[&](const FString& title,const rpg::presentation::Rect& r){
        const bool hover=InputWindowActive && contains(r,Input.x,Input.y);
        DrawRect(hover?FLinearColor(0.17f,0.34f,0.39f):FLinearColor(0.08f,0.15f,0.24f),r.x,r.y,r.width,r.height);
        label(title,{r.x+6,r.y+8,r.width-12,r.height-15},FLinearColor::White);
        return pointer_clicked(Input,r);
    };
    label(TEXT("ACERVO · CONTOS"),{x,y,width,26},FLinearColor(0.48f,0.89f,0.95f));
    if(button(TEXT("Buscar título"),{x,y+31,third,40})){OpenStorySearch();return;}
    if(button(StoryArchiveVolume?FString::Printf(TEXT("Volume %u"),StoryArchiveVolume):FString(TEXT("Todos os volumes")),
        {x+third+4,y+31,third,40})){
        StoryArchiveVolume=(StoryArchiveVolume+1)%static_cast<unsigned>(story_books().size()+1);
        StoryArchivePage=0;Pointer.cancel_until_release();return;
    }
    if(button(StoryArchiveDedicated?TEXT("Só dedicados"):TEXT("Todos os contos"),{x+2*(third+4),y+31,third,40})){
        StoryArchiveDedicated=!StoryArchiveDedicated;StoryArchivePage=0;Pointer.cancel_until_release();return;
    }
    struct Match { unsigned volume; std::size_t index; FString title; };
    TArray<Match> matches;
    for(const auto& book:story_books()){
        if(StoryArchiveVolume && StoryArchiveVolume!=book.book){continue;}
        const auto chapters=story_chapters(book.book);
        for(std::size_t i=0;i<chapters.size();++i){
            const auto& chapter=chapters[i];
            if(StoryArchiveDedicated && !chapter.dedicated){continue;}
            auto title=ShelfText(chapter.title);
            if(!StoryArchiveQuery.IsEmpty() && !title.Contains(StoryArchiveQuery,ESearchCase::IgnoreCase)){continue;}
            matches.Add({book.book,i,MoveTemp(title)});
        }
    }
    label(FString::Printf(TEXT("%d resultado(s)%s%s"),matches.Num(),StoryArchiveQuery.IsEmpty()?TEXT(""):TEXT(" · "),
        *StoryArchiveQuery),{x,y+78,width,22},FLinearColor(0.54f,0.84f,0.88f));
    constexpr double step=43;
    const int32 capacity=FMath::Max(1,FMath::FloorToInt((footer-y-109)/step));
    const int32 lastPage=FMath::Max(0,(matches.Num()-1)/capacity);
    StoryArchivePage=FMath::Clamp(StoryArchivePage,0,lastPage);
    const int32 first=StoryArchivePage*capacity;
    for(int32 i=first;i<FMath::Min(first+capacity,matches.Num());++i){
        const auto& item=matches[i];
        if(button(FString::Printf(TEXT("Vol. %u · %s"),item.volume,*item.title),{x,y+105+(i-first)*step,width,39})){
            StoryShelfBook=item.volume;StoryShelfChapter=item.index;StoryShelfDetailPage=0;
            LoadStoryPhasePlan(story_chapters(item.volume)[item.index]);Pointer.cancel_until_release();return;
        }
    }
    if(button(TEXT("Voltar"),{x,footer,third,42})){BackFromStoryQa();return;}
    if(StoryArchivePage>0 && button(TEXT("Anteriores"),{x+third+4,footer,third,42})){
        --StoryArchivePage;Pointer.cancel_until_release();return;
    }
    if(StoryArchivePage<lastPage && button(TEXT("Mais contos"),{x+2*(third+4),footer,third,42})){
        ++StoryArchivePage;Pointer.cancel_until_release();
    }
}

void AProbeArenaHUD::OpenStorySearch(){
    auto* viewport=GetWorld()->GetGameViewport();
    if(!viewport || LocalTextOverlay){return;}
    const auto input=SNew(SEditableTextBox).Text(FText::FromString(StoryArchiveQuery))
        .HintText(FText::FromString(TEXT("Título do conto")));
    LocalTextOverlay=SNew(SBorder).Padding(FMargin(20)).VAlign(VAlign_Center)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[input]
            + SVerticalBox::Slot().AutoHeight().Padding(0,8,0,0)
            [
                SNew(SButton).Text(FText::FromString(TEXT("Aplicar busca"))).OnClicked_Lambda([this,input]{
                    StoryArchiveQuery=input->GetText().ToString().TrimStartAndEnd().Left(100);
                    StoryArchivePage=0;CloseLocalTextOverlay();return FReply::Handled();
                })
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,6,0,0)
            [
                SNew(SButton).Text(FText::FromString(TEXT("Limpar busca"))).OnClicked_Lambda([this]{
                    StoryArchiveQuery.Reset();StoryArchivePage=0;CloseLocalTextOverlay();return FReply::Handled();
                })
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,6,0,0)
            [
                SNew(SButton).Text(FText::FromString(TEXT("Cancelar"))).OnClicked_Lambda([this]{
                    CloseLocalTextOverlay();return FReply::Handled();
                })
            ]
        ];
    Pointer.cancel_until_release();
    viewport->AddViewportWidgetContent(LocalTextOverlay.ToSharedRef(),90);
    FSlateApplication::Get().SetKeyboardFocus(input);
}

void AProbeArenaHUD::CloseLocalTextOverlay(bool restoreFocus){
    if(!LocalTextOverlay){return;}
    if(auto* world=GetWorld()){
        if(auto* viewport=world->GetGameViewport()){viewport->RemoveViewportWidgetContent(LocalTextOverlay.ToSharedRef());}
    }
    AboutSection=-3;
    LocalTextOverlay.Reset();
    if(restoreFocus){
        Pointer.cancel_until_release();
        if(FSlateApplication::IsInitialized()){FSlateApplication::Get().SetAllUserFocusToGameViewport();}
    }
}