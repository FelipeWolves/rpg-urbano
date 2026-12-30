#include "ProbeArena.h"
#include "ProbeCastModels.h"
#include "ProbeJackkyMotion.h"
#include "ProbeInventory.h"
#include "ProbeSceneArt.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/SceneCapture2D.h"
#include "Animation/SkeletalMeshActor.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/World.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "EngineUtils.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "rpg/hub_style.hpp"
#include "rpg/reference_encounter.hpp"
#include <algorithm>

bool BuildPubInterior(UWorld& world,const FVector& origin,double stageShift,UMaterialInterface* material);

namespace {
using namespace rpg::atlas;
using rpg::presentation::Rect;

const FVector LibraryOrigin(35000,0,0);
const FVector PubOrigin(47000,0,0);
constexpr double PubStageShift=86.0;
const FVector PubDestinations[]={{830,-506,252},{1220,0,310},{990,430+PubStageShift,258}};
const FVector LibraryDestinations[]={{920,-520,345},{1560,0,310},{920,520,345}};

bool BuildLibraryInterior(UWorld& world,UMaterialInterface* material,
    TObjectPtr<UMaterialInstanceDynamic>& glassTint,TObjectPtr<UPointLightComponent>& skylight,
    TObjectPtr<UInstancedStaticMeshComponent>& rainOnGlass)
{
    auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* scene=world.SpawnActor<AActor>();
    if(!cube || !cylinder || !scene){if(scene){scene->Destroy();}return false;}

    const auto group=[&](UStaticMesh* mesh,FLinearColor color){
        auto* parts=NewObject<UInstancedStaticMeshComponent>(scene);
        scene->AddInstanceComponent(parts);
        if(scene->GetRootComponent()){parts->SetupAttachment(scene->GetRootComponent());}
        else{scene->SetRootComponent(parts);scene->SetActorLocation(LibraryOrigin);}
        parts->SetStaticMesh(mesh);
        parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(material){
            auto* finish=UMaterialInstanceDynamic::Create(material,parts);
            finish->SetVectorParameterValue(TEXT("Color"),color);
            parts->SetMaterial(0,finish);
        }
        parts->RegisterComponent();
        return parts;
    };
    auto* stone=group(cube,{0.52f,0.33f,0.20f});
    auto* tile=group(cube,{0.24f,0.17f,0.12f});
    auto* trim=group(cube,{0.73f,0.48f,0.22f});
    auto* wood=group(cube,{0.20f,0.085f,0.048f});
    auto* column=group(cylinder,{0.70f,0.48f,0.32f});
    auto* glass=group(cube,{0.25f,0.58f,0.77f});
    glassTint=Cast<UMaterialInstanceDynamic>(glass->GetMaterial(0));
    auto* rain=group(cube,{0.31f,0.52f,0.68f});
    rainOnGlass=rain;
    rain->SetVisibility(false);
    rain->SetCastShadow(false);
    if(auto* windowLight=world.SpawnActor<APointLight>(LibraryOrigin+FVector(780,0,643),FRotator::ZeroRotator)){
        skylight=windowLight->FindComponentByClass<UPointLightComponent>();
        if(skylight){
            skylight->SetMobility(EComponentMobility::Movable);
            skylight->SetAttenuationRadius(1450.f);
            skylight->SetCastShadows(false);
            skylight->SetIntensity(0.f);
        }
    }
    auto* mortar=group(cube,{0.32f,0.23f,0.17f});
    auto* agedStone=group(cube,{0.60f,0.46f,0.32f});
    auto* darkOak=group(cube,{0.125f,0.065f,0.037f});
    auto* brass=group(cylinder,{0.65f,0.36f,0.11f});
    auto* amber=group(cube,{1.f,0.60f,0.24f});
    auto* parchment=group(cube,{0.76f,0.59f,0.37f});
    auto* rug=group(cube,{0.29f,0.073f,0.063f});
    UInstancedStaticMeshComponent* books[]={
        group(cube,{0.37f,0.14f,0.12f}),group(cube,{0.17f,0.31f,0.25f}),
        group(cube,{0.18f,0.25f,0.39f}),group(cube,{0.59f,0.37f,0.16f})
    };
    const auto part=[](UInstancedStaticMeshComponent* style,FVector location,FVector scale,FRotator rotation={}){
        style->AddInstance(FTransform(rotation,location,scale));
    };

    part(stone,{780,0,-24},{18,15,0.4});
    part(mortar,{1610,0,350},{0.4,15,7});
    for(int32 row=0;row<14;++row){
        for(int32 block=-7;block<=7;++block){
            const double y=block*94.0+(row%2)*47.0;
            const bool weathered=(row*7+block*block)%5<2;
            part(weathered?agedStone:stone,{1589.0-(row+block*block)%4,y,25+row*50.0},{0.12,0.91,0.46});
        }
    }
    part(rug,{930,0,4},{8.8,2.32,0.05});
    for(const double border:{-109.0,109.0}){
        part(trim,{930,border,7},{8.7,0.038,0.02});
    }
    for(const double border:{495.0,1365.0}){
        part(trim,{border,0,7},{0.038,2.16,0.02});
    }

    auto* bookcaseMesh=scene_art::Load(TEXT("LibraryBookcase"));
    auto* archMesh=scene_art::Load(TEXT("LibraryArch"));
    auto* tableMesh=scene_art::Load(TEXT("LibraryTable"));
    constexpr int32 archBlocks=13;
    const auto arch=[&](FVector center,double radius,double yaw){
        const FVector along=FRotator(0,yaw,0).Vector();
        for(int32 block=0;block<archBlocks;++block){
            const double radians=(block+0.5)*UE_PI/archBlocks;
            const FVector position=center+along*(radius*FMath::Cos(radians))+
                FVector(0,0,radius*FMath::Sin(radians));
            part(block%3==0?agedStone:stone,position,
                {radius*UE_PI/archBlocks/100+0.03,0.42,0.30},
                FRotator(90+FMath::RadiansToDegrees(radians),yaw,0));
        }
        part(trim,center+FVector(0,0,radius),{0.32,0.48,0.42},FRotator(0,yaw,0));
    };
    for(int32 row=0;row<10;++row){
        for(int32 lane=-3;lane<=3;++lane){
            part((row+lane)%2==0?tile:stone,{row*165.0,lane*190.0,0},{1.63,1.88,0.06});
        }
    }
    for(const double side:{-1.0,1.0}){
        part(stone,{810,side*744,345},{17,0.45,6.9});
        part(trim,{815,side*605,510},{16.1,0.14,0.15});
        for(int32 bay=0;bay<4;++bay){
            const double depth=330+bay*335.0;
            const bool hasArch=scene_art::Place(*scene,archMesh,
                {depth+10,side*592,4},{58,318,680},90);
            const bool hasBookcase=scene_art::Place(*scene,bookcaseMesh,
                {depth,side*672,4},{92,287,505},side>0?-90:90);
            if(!hasArch){
                part(column,{depth-144,side*592,273},{0.54,0.54,5.2});
                part(stone,{depth-144,side*592,28},{0.89,0.89,0.42});
                part(trim,{depth-144,side*592,529},{0.92,0.92,0.27});
            }

            part(wood,{depth,side*710,260},{2.72,0.34,4.95});
            if(!hasArch){
                arch({depth+23.5,side*592,522},166.0,0.0);
                part(agedStone,{depth-144,side*592,66},{0.75,0.75,0.21});
                part(agedStone,{depth-144,side*592,493},{0.72,0.72,0.21});
            }

            if(!hasBookcase){
                for(const double edge:{-132.0,132.0}){
                    part(darkOak,{depth+edge,side*630,267},{0.16,0.17,4.96});
                }
                for(int32 shelf=0;shelf<5;++shelf){
                    const double height=54+98.0*shelf;
                    part(trim,{depth,side*664,height},{2.76,0.79,0.10});
                    for(int32 book=0;book<9;++book){
                        const double bookHeight=32+(book*13+shelf*7+bay*11)%43;
                        part(books[(book+shelf+bay)%4],
                            {depth-108+book*27.0,side*654,height+5+bookHeight/2},{0.22,0.32,bookHeight/100});
                    }
                }
            }

        }
        if(!scene_art::Place(*scene,tableMesh,{1030,side*390,5},{118,265,169},90)){
            part(wood,{1030,side*390,92},{2.65,1.1,0.13});
            part(darkOak,{1030,side*390,76},{2.43,0.96,0.17});
            part(parchment,{1010,side*381,101},{0.54,0.34,0.035},FRotator(0,side*17,0));
            part(darkOak,{1044,side*412,104},{0.35,0.24,0.10},FRotator(0,side*-12,0));
            part(parchment,{1044,side*412,108},{0.31,0.22,0.03},FRotator(0,side*-12,0));
            for(const double foot:{-105.0,105.0}){
                part(wood,{1030+foot,side*390,44},{0.16,0.86,0.92});
            }
        }

    }
    if(bookcaseMesh && archMesh && tableMesh){
        UE_LOG(LogTemp,Display,TEXT("LIBRARY_SCENE_ART_READY"));
    }
    part(wood,{1581,0,175},{0.14,2.65,3.38});
    arch({1554,0,326},151.0,90.0);
    part(trim,{1570,0,350},{0.27,3.06,0.24});
    for(int32 plank=-4;plank<=4;++plank){
        part(plank%2==0?wood:darkOak,{1569,plank*28.0,175},{0.13,0.26,3.23});
    }
    for(const double rail:{66.0,273.0}){
        part(darkOak,{1559,0,rail},{0.16,2.56,0.20});
        for(const double pin:{-106.0,-54.0,54.0,106.0}){
            part(brass,{1549,pin,rail},{0.075,0.075,0.07},FRotator(90,0,0));
        }
    }
    part(brass,{1548,-23,166},{0.15,0.15,0.06},FRotator(90,0,0));
    part(brass,{1548,23,166},{0.15,0.15,0.06},FRotator(90,0,0));
    for(const double side:{-1.0,1.0}){
        part(trim,{1570,side*146,174},{0.26,0.19,3.52});
        part(glass,{1590,side*360,426},{0.13,2.20,2.38});
    }
    for(int32 beam=0;beam<6;++beam){
        const double depth=beam*294.0;
        part(trim,{depth,0,682},{0.22,14.8,0.21});
        part(glass,{depth+140,0,699},{2.8,4.6,0.08});
        for(int32 drop=0;drop<9;++drop){
            part(rain,{depth+24+drop*26.0,0,694.3},{0.012,0.32,0.007});
        }
    }
    for(const double depth:{255.0,760.0,1290.0}){
        part(trim,{depth,0,589},{0.20,0.20,1.75});
        part(brass,{depth,0,502},{1.12,1.12,0.10});
        for(int32 branch=0;branch<6;++branch){
            const double yaw=branch*60.0;
            const FVector direction=FRotator(0,yaw,0).Vector();
            const FVector lamp=FVector(depth,0,512)+direction*47.0;
            part(brass,lamp,{0.17,0.17,0.13});
            part(amber,lamp+FVector(0,0,15),{0.085,0.085,0.18});
            part(trim,FVector(depth,0,537)+direction*26.0,{0.60,0.035,0.04},FRotator(-32,yaw,0));
        }
        auto* light=world.SpawnActor<APointLight>(LibraryOrigin+FVector(depth,0,480),FRotator::ZeroRotator);
        if(auto* lamp=light?light->FindComponentByClass<UPointLightComponent>():nullptr){
            lamp->SetMobility(EComponentMobility::Movable);
            lamp->SetLightColor(FLinearColor(1.f,0.81f,0.59f));
            lamp->SetIntensity(42000.f);
            lamp->SetAttenuationRadius(990.f);
        }
    }
    return true;
}

FString AtlasText(std::u8string_view value){
    const FUTF8ToTCHAR converted(value.data(),static_cast<int32>(value.size()));
    return FString(converted.Length(),converted.Get());
}

FString EntryName(std::string_view id){
    const auto entries=qa_entries();
    const auto entry=std::ranges::find(entries,id,&Entry::id);
    return entry==entries.end()?TEXT("Entrada desconhecida"):AtlasText(entry->name);
}

FString CorrelationTitle(std::string_view id){
    const auto links=qa_correlations();
    const auto link=std::ranges::find(links,id,&Correlation::id);
    return link==links.end()?TEXT("Vínculo desconhecido"):AtlasText(link->title);
}

FString RewardText(const Reward& reward){
    const TCHAR* kind=reward.kind==RewardKind::CharacterToken?TEXT("Ficha"):
        reward.kind==RewardKind::Item?TEXT("Item"):TEXT("Buff");
    return FString::Printf(TEXT("%s • %u × %s"),kind,reward.quantity,UTF8_TO_TCHAR(std::string(reward.id).c_str()));
}

const TCHAR* CorrelationStatus(CorrelationState state){
    switch(state){
    case CorrelationState::Locked:return TEXT("Bloqueado");
    case CorrelationState::Available:return TEXT("Disponível");
    case CorrelationState::Claimed:return TEXT("Resgatado");
    default:return TEXT("Desconhecido");
    }
}
}

void AProbeArenaHUD::BackFromAtlasQa(){
    if(AtlasGalleryOpen){CloseAtlasGallery();}
    else if(StoryCoverPanelOpen){StoryCoverPanelOpen=false;}
    else if(LibraryBooksOpen){LibraryBooksOpen=false;}
    else if(AtlasSelection){AtlasSelection.reset();}
    else if(LibraryAtlasOpen){LibraryAtlasOpen=false;}
    else{AtlasQaOpen=false;LibraryFocusInitialized=false;Flow.back(false,false);}
    Pointer.cancel_until_release();
}

void AProbeArenaHUD::DrawAtlasQa(const Rect& safe){
    LoadStoryQaProgress();
    const auto entries=qa_entries();
    const auto links=qa_correlations();
    DrawRect(FLinearColor(0.016f,0.029f,0.055f),0,0,Canvas->SizeX,Canvas->SizeY);

    if(AtlasGalleryOpen){DrawAtlasGallery(safe);return;}

    if(AtlasSelection){
        const auto index=*AtlasSelection;
        TArray<FString> details;
        FString title,action;
        std::string_view id;
        if(AtlasTab==AtlasQaTab::Catalog){
            const auto& entry=entries[index];
            id=entry.id;
            title=AtlasText(entry.name);
            const TCHAR* kind=entry.kind==EntryKind::Character?TEXT("Personagem"):
                entry.kind==EntryKind::Faction?TEXT("Facção"):TEXT("Evento");
            details.Add(FString(kind)+TEXT(" • ")+(AtlasProgress.registered(id)?TEXT("Registrado"):TEXT("Ainda não registrado")));
            details.Add(AtlasText(entry.biography));
            if(!entry.faction.empty()){details.Add(TEXT("Afiliação: ")+EntryName(entry.faction));}
            details.Add(TEXT("Por que está no Atlas: ")+AtlasText(entry.relevance));
            for(const auto& link:links){
                if(std::ranges::find(link.entries,id)!=link.entries.end()){
                    details.Add(TEXT("Conto fictício: ")+AtlasText(link.story)+TEXT(" / ")+AtlasText(link.title));
                }
            }
            if(!AtlasProgress.registered(id)){action=TEXT("Simular registro");}
        }else{
            const auto& link=links[index];
            id=link.id;
            title=AtlasText(link.title);
            const auto status=AtlasProgress.state(id);
            details.Add(CorrelationStatus(status));
            details.Add(TEXT("Conto fictício: ")+AtlasText(link.story));
            for(const auto entry:link.entries){
                details.Add(EntryName(entry)+(AtlasProgress.registered(entry)?TEXT(" • Registrado"):TEXT(" • Falta registrar")));
            }
            for(const auto prereq:link.prerequisites){
                details.Add(CorrelationTitle(prereq)+(AtlasProgress.state(prereq)==CorrelationState::Claimed?
                    TEXT(" • Resgatado"):TEXT(" • Falta resgatar")));
            }
            if(link.requires_physical_cover){
                details.Add(AtlasProgress.physical_cover_registered()?TEXT("Edição física do Livro 1 • Desbloqueada"):
                    TEXT("Edição física do Livro 1 • Falta desbloquear"));
            }
            details.Add(TEXT("Recompensa simulada: ")+RewardText(link.reward));
            if(status==CorrelationState::Available){action=TEXT("Resgatar em QA");}
        }
        if(!LiteraryQaStatus.IsEmpty()){details.Add(LiteraryQaStatus);}
        const int32 result=DrawInfoPanel(title,details,AtlasDetailPage,!action.IsEmpty(),action,TEXT("Voltar à lista"));
        if(result==1){BackFromAtlasQa();}
        if(result==2){
            auto next=AtlasProgress;
            const bool changed=AtlasTab==AtlasQaTab::Catalog?next.register_entry(id):next.claim(id).has_value();
            if(changed){SaveLiteraryQaProgress(StoryCoverQa,next);}
            AtlasDetailPage=0;
            Pointer.cancel_until_release();
        }
        return;
    }

    if(safe.width<235 || safe.height<330){
        DrawText(TEXT("Amplie a janela. Esc volta ao Hub."),FColor::White,safe.x,safe.y);
        return;
    }

    const auto label=[&](const FString& text,const Rect& bounds,FColor color){
        float width=0,height=0;
        GetTextSize(text,width,height,HubBodyFont);
        const float scale=FMath::Min3(1.f,float(bounds.width)/FMath::Max(width,1.f),float(bounds.height)/FMath::Max(height,1.f));
        DrawText(text,color,bounds.x,bounds.y,HubBodyFont,scale);
    };
    const auto button=[&](const FString& text,const Rect& bounds,bool selected=false){
        const bool hover=InputWindowActive && rpg::presentation::contains(bounds,Input.x,Input.y);
        DrawRect(selected || hover?FLinearColor(0.10f,0.31f,0.42f):FLinearColor(0.055f,0.10f,0.17f),
            bounds.x,bounds.y,bounds.width,bounds.height);
        label(text,{bounds.x+8,bounds.y+8,bounds.width-16,bounds.height-16},FColor::White);
        return rpg::presentation::pointer_clicked(Input,bounds);
    };
    const double width=FMath::Min(760.0,safe.width-20);
    const double x=safe.x+(safe.width-width)/2;
    label(TEXT("BIBLIOTECA • ALA GERAL / QA"),{x,safe.y+6,width,26},FColor::Cyan);
    constexpr double buttonHeight=42,gap=5;
    const int32 columns=width>=580?5:3;
    const double buttonWidth=(width-gap*(columns-1))/columns;
    const double bottom=safe.y+safe.height-4;
    const double footer=bottom-(columns==5?buttonHeight:2*buttonHeight+gap);
    const auto navBounds=[&](int32 i){
        const int32 row=i/columns;
        const int32 inRow=FMath::Min(columns,5-row*columns);
        const double rowWidth=(width-gap*(inRow-1))/inRow;
        return Rect{x+(i%columns)*(rowWidth+gap),footer+row*(buttonHeight+gap),
            row==0?buttonWidth:rowWidth,buttonHeight};
    };
    const TCHAR* tabs[]={TEXT("Atlas Geral"),TEXT("Sociograma"),TEXT("Recibos de QA")};
    for(int32 i=0;i<3;++i){
        const auto tab=static_cast<AtlasQaTab>(i);
        if(button(tabs[i],navBounds(i),AtlasTab==tab)){
            AtlasTab=tab;Pointer.cancel_until_release();return;
        }
    }
    if(button(TEXT("Estante de contos"),navBounds(3))){
        LibraryAtlasOpen=false;LibraryBooksOpen=true;Pointer.cancel_until_release();return;
    }
    if(button(TEXT("Voltar à Biblioteca"),navBounds(4))){BackFromAtlasQa();return;}

    double y=safe.y+42;
    if(AtlasTab==AtlasQaTab::Catalog && footer-y>180){
        constexpr int32 portraitCount=UE_ARRAY_COUNT(AtlasCharacters);
        const double columnWidth=width/portraitCount;
        const double size=FMath::Min3(100.0,columnWidth-8.0,(footer-y-130)*0.65);
        label(TEXT("RETRATOS DO ELENCO"),{x,y,width,20},FColor::Cyan);
        for(int32 i=0;i<portraitCount;++i){
            const double left=x+i*columnWidth+(columnWidth-size)*0.5;
            if(auto* portrait=*AtlasCharacters[i].Portrait?BattlePortrait(AtlasCharacters[i].Portrait):nullptr){
                DrawTexture(portrait,left,y+23,size,size,0,0,1,1,FLinearColor::White,BLEND_Translucent);
            }
            if(!*AtlasCharacters[i].Portrait){
                DrawRect(FLinearColor(0.045f,0.10f,0.16f),left,y+23,size,size);
                label(TEXT("3D"),{left+size*0.30,y+23+size*0.35,size*0.66,size*0.55},FColor::Cyan);
            }
            const Rect portraitBounds{x+i*columnWidth,y+21,columnWidth,size+27};
            label(AtlasCharacters[i].Name,{x+i*columnWidth+4,y+size+28,columnWidth-8,18},FColor::Cyan);
            if(rpg::presentation::pointer_clicked(Input,portraitBounds)){
                AtlasGalleryCharacter=i;
                AtlasGalleryVariant=0;
                AtlasGalleryOpen=true;
                Pointer.cancel_until_release();
                return;
            }
        }
        y+=size+52;
    }
    const bool catalog=AtlasTab==AtlasQaTab::Catalog;
    if(catalog && y==safe.y+42){
        constexpr int32 count=UE_ARRAY_COUNT(AtlasCharacters);
        const double tile=(width-(count-1)*gap)/count;
        for(int32 i=0;i<count;++i){
            if(button(AtlasCharacters[i].ShortName,{x+i*(tile+gap),y,tile,36})){
                AtlasGalleryCharacter=i;
                AtlasGalleryVariant=0;
                AtlasGalleryOpen=true;
                Pointer.cancel_until_release();
                return;
            }
        }
        y+=40;
    }
    const auto count=AtlasTab==AtlasQaTab::Receipts?AtlasProgress.receipts().size():catalog?entries.size():links.size();
    const double rowStep=FMath::Min(44.0,(footer-y-8)/FMath::Max(1.0,double(count)));
    if(AtlasTab==AtlasQaTab::Receipts){
        if(AtlasProgress.receipts().empty()){
            label(TEXT("Nenhum resgate nesta sessão."),{x,y,width,rowStep-4},FColor::White);
        }
        for(const auto& receipt:AtlasProgress.receipts()){
            label(CorrelationTitle(receipt.correlation)+TEXT(" • ")+RewardText(receipt.reward),{x,y,width,rowStep-4},FColor::White);
            y+=rowStep;
        }
    }else{
        for(std::size_t i=0;i<count;++i){
            const FString title=catalog?
                AtlasText(entries[i].name)+TEXT(" • ")+(AtlasProgress.registered(entries[i].id)?TEXT("Registrado"):TEXT("Ainda não registrado")):
                AtlasText(links[i].title)+TEXT(" • ")+CorrelationStatus(AtlasProgress.state(links[i].id));
            if(button(title,{x,y,width,rowStep-4})){
                AtlasSelection=i;AtlasDetailPage=0;Pointer.cancel_until_release();return;
            }
            y+=rowStep;
        }
    }
}

void AProbeArenaHUD::CloseAtlasGallery()
{
    if(IsValid(AtlasGalleryCamera)){AtlasGalleryCamera->Destroy();}
    if(IsValid(AtlasGalleryWolf)){AtlasGalleryWolf->Destroy();}
    AtlasGalleryCamera=nullptr;
    AtlasGalleryWolf=nullptr;
    AtlasGalleryRender=nullptr;
    AtlasGalleryOpen=AtlasGalleryMaximum=AtlasGalleryDragging=false;
    AtlasGalleryYaw=AtlasGalleryDragYaw=0;
    AtlasGalleryNextCapture=AtlasGalleryAnimationEnd=AtlasGalleryGestureUntil=0;
    AtlasGalleryAlternateGesture=false;
    AtlasStrideStart=-1;
}

void AProbeArenaHUD::DrawAtlasGallery(const Rect& safe)
{
    using namespace rpg::presentation;
    constexpr double margin=12;
    constexpr int32 characterCount=UE_ARRAY_COUNT(AtlasCharacters);
    const auto label=[&](const FString& value,const Rect& bounds,FColor color,float maximum=0.9f){
        float width=0,height=0;
        GetTextSize(value,width,height,HubBodyFont);
        const float scale=FMath::Min(maximum,float(bounds.width)/FMath::Max(width,1.f));
        DrawText(value,color,bounds.x,bounds.y,HubBodyFont,scale);
    };
    const auto button=[&](const FString& title,const Rect& rect,bool selected=false){
        const bool hover=InputWindowActive && contains(rect,Input.x,Input.y);
        DrawRect(selected || hover?FLinearColor(0.13f,0.30f,0.37f):FLinearColor(0.058f,0.115f,0.17f),
            rect.x,rect.y,rect.width,rect.height);
        label(title,{rect.x+9,rect.y+12,rect.width-18,rect.height},FColor::White);
        return pointer_clicked(Input,rect);
    };
    const Rect back{safe.x+margin,safe.y+8,100,48};
    if(button(TEXT("‹ Atlas"),back)){BackFromAtlasQa();return;}
    const int32 family=FMath::Clamp(AtlasGalleryCharacter,0,characterCount-1);
    TArray<const FAtlasCharacter*,TInlineAllocator<4>> variants{&AtlasCharacters[family]};
    for(const auto& entry:AtlasVariants){
        if(entry.Family==family){variants.Add(&entry.Appearance);}
    }
    if(family==4 && JackkyMotion::Load(JackkyClips,JackkyLoadAttempted)){variants.Add(&JackkyMotion::March);}
    variants.Sort([](const FAtlasCharacter& a,const FAtlasCharacter& b){return a.GalleryOrder<b.GalleryOrder;});
    AtlasGalleryVariant=FMath::Clamp(AtlasGalleryVariant,0,variants.Num()-1);
    const auto& character=*variants[AtlasGalleryVariant];
    const bool marching=&character==&JackkyMotion::March;
    const bool adultFelipe=&character==&AtlasCharacters[0];
    if(safe.width<236 || safe.height<340){return;}
    const double modeWidth=(safe.width-136)/2;
    const bool standardTab=button(TEXT("Modo Padrão"),{safe.x+118,safe.y+8,modeWidth,48},!AtlasGalleryClassic);
    const bool classicTab=button(TEXT("Modo Clássico"),{safe.x+124+modeWidth,safe.y+8,modeWidth,48},AtlasGalleryClassic);
    if(standardTab || classicTab){
        AtlasGalleryClassic=classicTab;
        Pointer.cancel_until_release();
    }

    const bool compact=safe.height>safe.width || (safe.width<700 && safe.height>=430);
    const bool inlineStats=compact || safe.height<430;
    const double contentTop=safe.y+(variants.Num()>1?114:64);
    const double trayY=safe.y+safe.height-78;
    const double contentWidth=safe.width-margin*2;
    const double stageWidth=compact?contentWidth:contentWidth*0.61;
    const double modelSpace=compact?trayY-contentTop-173:trayY-contentTop-24;
    const double size=FMath::Min(stageWidth,FMath::Max(64.0,modelSpace));
    const Rect modelRect{safe.x+margin+(stageWidth-size)*0.5,contentTop+(compact?0:(modelSpace-size)*0.5),size,size};
    const double panelX=compact?safe.x+margin:safe.x+margin+stageWidth+16;
    const double panelY=compact?modelRect.y+size+24:contentTop+(inlineStats?0:24);
    const double panelWidth=safe.x+safe.width-margin-panelX;

    const double gap=6;
    if(variants.Num()>1){
        const double width=(contentWidth-(variants.Num()-1)*gap)/variants.Num();
        for(int32 index=0;index<variants.Num();++index){
            const TCHAR* name=variants[index]->VariantLabel;
            if(button(name,{safe.x+margin+index*(width+gap),safe.y+61,width,48},index==AtlasGalleryVariant) &&
                index!=AtlasGalleryVariant){
                CloseAtlasGallery();
                AtlasGalleryVariant=index;
                AtlasGalleryOpen=true;
                Pointer.cancel_until_release();
                return;
            }
        }
    }
    const double tileWidth=(contentWidth-(characterCount-1)*gap)/characterCount;
    for(int32 index=0;index<characterCount;++index){
        const auto& option=AtlasCharacters[index];
        const Rect tile{safe.x+margin+index*(tileWidth+gap),trayY,tileWidth,66};
        const bool selected=index==AtlasGalleryCharacter;
        const bool hover=InputWindowActive && contains(tile,Input.x,Input.y);
        DrawRect(selected || hover?FLinearColor(0.10f,0.26f,0.34f):FLinearColor(0.04f,0.09f,0.14f),
            tile.x,tile.y,tile.width,tile.height);
        if(selected){DrawRect(HubCyan,tile.x,tile.y,tile.width,2);}
        if(auto* portrait=*option.Portrait?BattlePortrait(option.Portrait):nullptr){
            const double icon=FMath::Min(tile.width-8,39.0);
            DrawTexture(portrait,tile.x+(tile.width-icon)*0.5,tile.y+4,icon,icon,0,0,1,1,FLinearColor::White,BLEND_Translucent);
        }else{
            label(TEXT("3D"),{tile.x+8,tile.y+12,tile.width-16,26},FColor::Cyan,0.76f);
        }
        label(option.ShortName,{tile.x+6,tile.y+45,tile.width-12,20},selected?FColor::Cyan:FColor::White,0.77f);
        if(!selected && pointer_clicked(Input,tile)){
            CloseAtlasGallery();
            AtlasGalleryCharacter=index;
            AtlasGalleryVariant=0;
            AtlasGalleryOpen=true;
            Pointer.cancel_until_release();
            return;
        }
    }

    if(*character.StaticPreview){
        if(auto* preview=LoadObject<UTexture2D>(nullptr,character.StaticPreview)){
            DrawTexture(preview,modelRect.x,modelRect.y,size,size,0,0,1,1,FLinearColor::White,BLEND_Opaque);
        }
        return;
    }
    const FVector galleryOrigin(56000,0,1200);
    const bool youngWolf=FCString::Strcmp(character.Mesh,BallStoryWolf.Mesh)==0;
    if(!AtlasGalleryCamera){
        auto* model=LoadObject<USkeletalMesh>(nullptr,character.Mesh);
        if(model){
            const FVector& origin=galleryOrigin;
            const auto bounds=model->GetBounds();
            AtlasGalleryYaw=character.GalleryYaw;
            AtlasGalleryHorizontalPivot=FVector(bounds.Origin.X,bounds.Origin.Y,0);
            const FRotator facing(0,AtlasGalleryYaw,0);
            AtlasGalleryWolf=GetWorld()->SpawnActor<ASkeletalMeshActor>(
                origin-facing.RotateVector(AtlasGalleryHorizontalPivot),facing);
            const FVector center=origin+FVector(0,0,bounds.Origin.Z);
            // Fit height and the widest point of a full rotation, including the mesh's depth.
            const FVector extent=bounds.BoxExtent;
            const double radius=FVector2D(extent.X+FMath::Abs(bounds.Origin.X),extent.Y+FMath::Abs(bounds.Origin.Y)).Size();
            const double halfFrame=FMath::Max(extent.Z,radius);
            const double distance=FMath::Max(100.0,halfFrame/FMath::Tan(FMath::DegreesToRadians(19.0))*((youngWolf || marching)?1.18:1.10)+radius*0.25);
            const FVector camera=center+FVector(0,-distance,extent.Z*0.04);
            AtlasGalleryCamera=GetWorld()->SpawnActor<ASceneCapture2D>(camera,(center-camera).Rotation());
            if(!AtlasGalleryWolf || !AtlasGalleryCamera){BackFromAtlasQa();return;}
            auto* visual=AtlasGalleryWolf->GetSkeletalMeshComponent();
            visual->SetSkeletalMeshAsset(model);
            if(marching){JackkyMotion::Pose(visual,JackkyClips);}
            if(marching || model->GetName()==TEXT("SK_JackkySmart")){visual->SetForcedLOD(1);}
            if(adultFelipe && !FParse::Param(FCommandLine::Get(),TEXT("AtlasJacketOriginal"))){
                if(auto* jacket=LoadObject<UMaterialInterface>(nullptr,
                    TEXT("/Game/Characters/Lobo/Base/M_Lobo_Atlas_Jaqueta.M_Lobo_Atlas_Jaqueta"))){
                    visual->SetMaterial(0,jacket);
                    UE_LOG(LogTemp,Display,TEXT("ATLAS_FELIPE_JACKET_FINISH"));
                }
            }
            visual->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
            visual->bComponentUseFixedSkelBounds=true;
            visual->SetBoundsScale(1.35f);
            visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            AtlasGalleryRender=NewObject<UTextureRenderTarget2D>(this);
            AtlasGalleryRender->InitCustomFormat(512,512,PF_B8G8R8A8,false);
            auto* capture=AtlasGalleryCamera->GetCaptureComponent2D();
            capture->TextureTarget=AtlasGalleryRender;
            capture->CaptureSource=SCS_FinalColorLDR;
            capture->FOVAngle=38;
            capture->bCaptureEveryFrame=false;
            capture->bCaptureOnMovement=false;
            capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
            capture->ShowOnlyActorComponents(AtlasGalleryWolf);
            capture->ShowFlags.SetFog(false);
            capture->ShowFlags.SetBloom(false);
            capture->ShowFlags.SetEyeAdaptation(false);
            capture->ShowFlags.SetAtmosphere(false);
            struct GalleryLight {
                FVector Offset;
                float Intensity;
                FColor Color;
            };
            const GalleryLight standardLights[]{
                {{-170,-240,170},4500,FColor::White},
                {{165,-150,65},4500,FColor::White},
                {{30,230,180},4500,FColor::White}
            };
            const GalleryLight felipeLights[]{
                {{-140,-245,205},5200,FColor(255,241,220)},
                {{160,-190,85},2450,FColor(216,233,255)},
                {{65,165,160},4600,FColor(175,210,255)}
            };
            const auto& lights=AtlasGalleryCharacter==0?felipeLights:standardLights;
            for(const auto& setup:lights){
                auto* light=NewObject<UPointLightComponent>(AtlasGalleryCamera);
                AtlasGalleryCamera->AddInstanceComponent(light);
                light->SetMobility(EComponentMobility::Movable);
                light->SetIntensity(setup.Intensity);
                light->SetLightColor(setup.Color);
                light->SetAttenuationRadius(800);
                light->SetupAttachment(capture);
                light->SetWorldLocation(center+setup.Offset);
                light->RegisterComponent();
            }
            AtlasGalleryAnimationEnd=GetWorld()->GetTimeSeconds()+3.0;
            capture->CaptureScene();
            UE_LOG(LogTemp,Display,TEXT("ATLAS_GALLERY_READY %s mesh=%s yaw=%.0f ordem=%d"),character.ShortName,*model->GetName(),AtlasGalleryYaw,character.GalleryOrder+1);
        }
    }
    if(AtlasGalleryRender && AtlasGalleryWolf){
        const double now=GetWorld()->GetTimeSeconds();
        bool capture=false;
        auto* visual=AtlasGalleryWolf->GetSkeletalMeshComponent();
        if(AtlasGalleryGestureUntil>0 && now>=AtlasGalleryGestureUntil){
            visual->SetAnimation(nullptr);
            visual->RefreshBoneTransforms();
            AtlasGalleryGestureUntil=0;
            capture=true;
        }
        if(Input.cancelled){AtlasGalleryDragging=false;}
        if(Input.pressed && contains(modelRect,Input.x,Input.y)){
            AtlasGalleryDragging=true;
            AtlasGalleryDragYaw=AtlasGalleryYaw;
        }
        if(AtlasGalleryDragging && (Input.down || Input.released)){
            const double dx=Input.x-Input.origin_x;
            if(FMath::Abs(dx)>5){
                AtlasGalleryYaw=FMath::UnwindDegrees(AtlasGalleryDragYaw-float(dx*0.95));
                const FRotator previous=AtlasGalleryWolf->GetActorRotation();
                const FRotator next(0,AtlasGalleryYaw,0);
                const FVector pivot=AtlasGalleryWolf->GetActorLocation()+previous.RotateVector(AtlasGalleryHorizontalPivot);
                AtlasGalleryWolf->SetActorLocationAndRotation(pivot-next.RotateVector(AtlasGalleryHorizontalPivot),next);
                capture=true;
            }
            if(Input.released){
                AtlasGalleryDragging=false;
                if(marching){
                    if(Input.tap && contains(modelRect,Input.x,Input.y) && !HubReducedMotion && AtlasStrideStart<0){
                        AtlasStrideStart=now;
                    }
                }else if(Input.tap && contains(modelRect,Input.x,Input.y) && !HubReducedMotion){
                    const TCHAR* clip=AtlasGalleryAlternateGesture && *character.AlternateGesture?
                        character.AlternateGesture:character.GalleryAnimation?character.GalleryAnimation:character.Animation;
                    if(auto* anim=*clip?LoadObject<UAnimSequence>(nullptr,clip):nullptr;
                        anim && anim->GetSkeleton()==visual->GetSkeletalMeshAsset()->GetSkeleton()){
                        visual->PlayAnimation(anim,false);
                        AtlasGalleryGestureUntil=now+anim->GetPlayLength();
                        AtlasGalleryAnimationEnd=AtlasGalleryGestureUntil+0.1;
                        AtlasGalleryAlternateGesture=!AtlasGalleryAlternateGesture;
                    }
                }
            }
        }
        if(marching){
#if WITH_EDITOR
            const bool autoStride=FParse::Param(FCommandLine::Get(),TEXT("JackkyMotionQA")) &&
                FParse::Param(FCommandLine::Get(),TEXT("AtlasGalleryQA"));
            if(autoStride && !HubReducedMotion && AtlasStrideStart<0 && now>AtlasGalleryAnimationEnd){
                AtlasStrideStart=now;
            }
#endif
            if(AtlasStrideStart>=0){
                const auto sample=HubReducedMotion?JackkyMotion::FSample{}:
                    JackkyMotion::Stride(JackkyClips,now-AtlasStrideStart,AtlasGalleryAlternateGesture);
                JackkyMotion::Pose(visual,JackkyClips,sample);
                AtlasGalleryAnimationEnd=now+0.2;
                if(sample.Clip==JackkyMotion::Idle){
                    AtlasStrideStart=-1;
                    if(!HubReducedMotion){AtlasGalleryAlternateGesture=!AtlasGalleryAlternateGesture;}
#if WITH_EDITOR
                    if(autoStride && !HubReducedMotion && !AtlasGalleryAlternateGesture){
                        UE_LOG(LogTemp,Display,TEXT("JACKKY_P208_COMPLETE"));
                        FPlatformMisc::RequestExit(false);
                    }
#endif
                }
            }
        }
        const auto* visibleMaterial=AtlasGalleryWolf->GetSkeletalMeshComponent()->GetMaterial(0);
        if(visibleMaterial && visibleMaterial->IsCompiling()){
            // Refresh once compilation completes, even if the model is idle.
            AtlasGalleryAnimationEnd=FMath::Max(AtlasGalleryAnimationEnd,now+0.15);
        }
        if((capture && Input.released) || (now>=AtlasGalleryNextCapture && (capture || now<=AtlasGalleryAnimationEnd))){
            // The run offsets the pelvis even with a stationary root. Anchor only the
            // gallery actor in XY, preserving vertical stride and the shared combat clip.
            if(youngWolf){
                FVector pivot=AtlasGalleryHorizontalPivot;
                const int32 pelvis=visual->GetBoneIndex(TEXT("pelvis"));
                if(AtlasGalleryGestureUntil>0 && pelvis!=INDEX_NONE){
                    const FVector rest=visual->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(pelvis).GetOrigin();
                    const FVector current=visual->GetBoneTransform(pelvis,FTransform::Identity).GetLocation();
                    pivot+=FVector(current.X-rest.X,current.Y-rest.Y,0);
                }
                AtlasGalleryWolf->SetActorLocation(galleryOrigin-AtlasGalleryWolf->GetActorQuat().RotateVector(pivot));
            }
            AtlasGalleryCamera->GetCaptureComponent2D()->CaptureScene();
            AtlasGalleryNextCapture=now+1.0/30.0;
        }
        DrawTexture(AtlasGalleryRender,modelRect.x,modelRect.y,size,size,0,0,1,1,FLinearColor::White,BLEND_Opaque);
        const TCHAR* clip=character.GalleryAnimation?character.GalleryAnimation:character.Animation;
        label(marching && !HubReducedMotion?
            (AtlasStrideStart>=0?TEXT("Arraste para girar"):AtlasGalleryAlternateGesture?
                TEXT("Arraste para girar · toque para andar"):TEXT("Arraste para girar · toque para correr")):
            HubReducedMotion || !*clip?TEXT("Arraste para girar"):TEXT("Arraste para girar · toque para animar"),
            {modelRect.x+6,modelRect.y+size+2,modelRect.width-12,18},FColor(171,200,215),0.68f);
    }else{
        DrawText(TEXT("Modelo 3D indisponível"),FColor::White,modelRect.x,modelRect.y+10,HubBodyFont,0.8f);
    }
    const bool classic=AtlasGalleryClassic;
    const auto* stats=ProbeAtlasStats(family,classic);
    const FColor accent=classic?FColor(255,210,131):FColor::Cyan;
    const FString title=FString(character.Name)+
        (classic?TEXT(" · Memória · Lab-Exp"):TEXT(" · Coleção · Padrão"));
    label(title,{panelX,panelY,panelWidth,21},accent,0.86f);
    if(!stats){
        label(TEXT("Atributos em preparação para este modo"),{panelX,panelY+26,panelWidth,22},FColor::White);
        return;
    }
    double row=panelY+25;
    const bool wolf=!classic && family==0;
    if(wolf){
        const double optionWidth=FMath::Min(150.0,(panelWidth-8)*0.5);
        if(button(TEXT("Tutorial · Mín."),{panelX,row,optionWidth,48},!AtlasGalleryMaximum)){AtlasGalleryMaximum=false;}
        if(button(TEXT("Piloto · Máx."),{panelX+optionWidth+8,row,optionWidth,48},AtlasGalleryMaximum)){AtlasGalleryMaximum=true;}
        static const auto tutorial=standard_tutorial_definition().stage.squad.front();
        if(!AtlasGalleryMaximum){stats=&tutorial;}
        row+=52;
    }
    const double statWidth=panelWidth/(inlineStats?(classic?4.0:3.0):1.0);
    const auto stat=[&](const TCHAR* name,long long value,int32 index){
        const double x=panelX+(inlineStats?index*statWidth:0);
        const double y=row+(inlineStats?0:index*23);
        label(FString::Printf(TEXT("%s  %lld"),name,value),{x,y,statWidth-5,22},FColor::White,0.83f);
    };
    stat(TEXT("PV"),stats->max_health,0);
    stat(TEXT("ATQ"),stats->attack,1);
    stat(TEXT("Vel."),stats->speed,2);
    if(classic){stat(TEXT("SP"),stats->classic_max_sp,3);}
    const double detail=row+(inlineStats?24:(classic?96:73));
    label(classic?TEXT("Escala de treino · Equipamento fixo"):
          wolf && !AtlasGalleryMaximum?TEXT("PV base · A Bola Perdida 1-2"):TEXT("Escala de teste · Relíquias e conjuntos"),
          {panelX,detail,panelWidth,20},accent,0.75f);
    if(wolf && !AtlasGalleryMaximum){
        label(TutorialCompleted.standard && StormSealEquipped?TEXT("Selo equipado · +5% de PV na fase"):TEXT("Selo · espaço livre"),
              {panelX,detail+20,panelWidth,20},FColor::White,0.79f);
    }
}

void AProbeArenaHUD::RestoreInteriorCamera()
{
    if(InteriorCamera && InteriorPreviousCamera && PlayerOwner && PlayerOwner->GetViewTarget()==InteriorCamera){
        PlayerOwner->SetViewTarget(InteriorPreviousCamera);
    }
    InteriorPreviousCamera=nullptr;
}

void AProbeArenaHUD::SetSceneFogHidden(bool hidden)
{
    if(SceneFogHidden==hidden){return;}
    SceneFogHidden=hidden;
    if(hidden){
        for(TActorIterator<AExponentialHeightFog> it(GetWorld());it;++it){
            if(auto* fog=it->FindComponentByClass<UExponentialHeightFogComponent>();fog && fog->IsVisible()){
                HiddenSceneFog.Add(fog);
                fog->SetVisibility(false);
            }
        }
    }else{
        for(const auto& fog:HiddenSceneFog){
            if(auto* component=fog.Get()){component->SetVisibility(true);}
        }
        HiddenSceneFog.Reset();
    }
}

void AProbeArenaHUD::UpdateLibraryAtmosphere(double delta)
{
    struct WindowLight {
        FLinearColor glass;
        FLinearColor light;
        float intensity;
        float exposure;
    };
    static const WindowLight periods[]={
        {{0.54f,0.40f,0.35f},{1.f,0.77f,0.58f},38000.f,-0.18f},
        {{0.25f,0.58f,0.77f},{0.80f,0.91f,1.f},69000.f,0.10f},
        {{0.64f,0.28f,0.14f},{1.f,0.55f,0.31f},30000.f,-0.28f},
        {{0.045f,0.085f,0.23f},{0.34f,0.51f,1.f},4200.f,-0.82f}
    };
    const auto& period=periods[ResolveHubTimePeriod()-1];
    const float rain=HubWeatherPreview==2?1.f:HubWeatherPreview==1?0.60f:0.f;
    const float blend=HubReducedMotion?1.f:FMath::Clamp(float(delta)*5.f,0.f,1.f);
    if(LibraryGlassTint){
        const FName key(TEXT("Color"));
        FLinearColor current;
        LibraryGlassTint->GetVectorParameterValue(FMaterialParameterInfo(key),current);
        const auto target=FMath::Lerp(period.glass,FLinearColor(0.11f,0.16f,0.24f),rain*0.70f);
        if(!current.Equals(target,0.002f)){
            LibraryGlassTint->SetVectorParameterValue(key,FMath::Lerp(current,target,blend));
        }
    }
    if(LibrarySkylight){
        const float lux=period.intensity*(1.f-rain*0.72f);
        LibrarySkylight->SetIntensity(FMath::Lerp(LibrarySkylight->Intensity,lux,blend));
        LibrarySkylight->SetLightColor(FMath::Lerp(LibrarySkylight->GetLightColor(),
            FMath::Lerp(period.light,FLinearColor(0.49f,0.62f,0.81f),rain*0.64f),blend));
    }
    auto& exposure=InteriorCamera->GetCameraComponent()->PostProcessSettings;
    exposure.AutoExposureBias=FMath::Lerp(exposure.AutoExposureBias,period.exposure-rain*0.28f,blend);

    if(!LibraryRainOnGlass){return;}
    LibraryRainOnGlass->SetVisibility(rain>0.f);
    if(rain<=0.f){return;}
    TArray<FTransform> streaks;
    const int32 count=LibraryRainOnGlass->GetInstanceCount();
    streaks.Reserve(count);
    const double time=HubReducedMotion?0.0:GetWorld()->GetTimeSeconds()*(0.65+0.7*rain);
    for(int32 index=0;index<count;++index){
        const int32 pane=index/9,slot=index%9;
        const double x=pane*294.0+17.0+slot*30.0;
        const double y=-194.0+388.0*FMath::Frac(index*0.61803398875+time);
        // The streaks sit on the visible face of the roof panes. They never fall into the room.
        const double length=slot<6?0.18+0.29*rain:0.40*FMath::Max(0.f,(rain-0.60f)/0.40f);
        streaks.Emplace(FRotator(0,-13,0),FVector(x,y,694.3),FVector(0.016,length,0.008));
    }
    LibraryRainOnGlass->BatchUpdateInstancesTransforms(0,streaks,false,true,true);
}

bool AProbeArenaHUD::UpdateInteriorCamera(bool pub,bool focused,int32 area,double drag,double delta)
{
    auto& built=pub?PubInteriorBuilt:LibraryInteriorBuilt;
    const FVector& origin=pub?PubOrigin:LibraryOrigin;
    if(!built){
        auto* material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        FLinearColor parameter;
        if(!material || !material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")),parameter)){
            material=TargetMarkerMaterial.Get();
        }
        built=pub?BuildPubInterior(*GetWorld(),origin,PubStageShift,material):BuildLibraryInterior(*GetWorld(),material,LibraryGlassTint,LibrarySkylight,LibraryRainOnGlass);
        if(!built){return false;}
    }
    if(!InteriorCamera){
        InteriorCamera=GetWorld()->SpawnActor<ACameraActor>();
        if(!InteriorCamera){return false;}
        InteriorCamera->GetCameraComponent()->SetConstraintAspectRatio(false);
    }
    const bool entering=PlayerOwner->GetViewTarget()!=InteriorCamera;
    if(entering){
        auto* camera=InteriorCamera->GetCameraComponent();
        camera->PostProcessBlendWeight=1.f;
        auto& exposure=camera->PostProcessSettings;
        exposure.bOverride_AutoExposureBias=true;
        exposure.bOverride_ColorContrast=pub;
        exposure.bOverride_VignetteIntensity=pub;
        exposure.AutoExposureBias=pub?-1.3f:0.f;
        if(pub){
            exposure.ColorContrast=FVector4(1.f,1.f,1.f,1.12f);
            exposure.VignetteIntensity=0.26f;
        }
    }
    if(!pub){UpdateLibraryAtmosphere(delta);}
    const double side=focused?FMath::Clamp(area-1.0-drag,-1.25,1.25):0.0;
    const FVector location=origin+FVector(focused?170:-250,side*(pub?190:250),pub?214:255);
    FVector target=origin+FVector(focused?(pub?1040:1120):1290,side*(pub?560:590),pub?246:280);
    if(focused && pub){target.Y+=FMath::Max(0.0,side)*PubStageShift;}
    if(focused && area==1){target.Z=origin.Z+(pub?275:310);}
    const FRotator rotation=(target-location).Rotation();
    const float fov=focused?48.f:76.f;
    if(entering || HubReducedMotion){
        InteriorCamera->SetActorLocationAndRotation(location,rotation);
        InteriorCamera->GetCameraComponent()->SetFieldOfView(fov);
    }else{
        InteriorCamera->SetActorLocationAndRotation(
            FMath::VInterpTo(InteriorCamera->GetActorLocation(),location,delta,7.0),
            FMath::RInterpTo(InteriorCamera->GetActorRotation(),rotation,delta,7.0));
        auto* camera=InteriorCamera->GetCameraComponent();
        camera->SetFieldOfView(FMath::FInterpTo(camera->FieldOfView,fov,float(delta),7.f));
    }
    if(entering){
        InteriorPreviousCamera=PlayerOwner->GetViewTarget();
        PlayerOwner->SetViewTarget(InteriorCamera);
    }
    return true;
}

void AProbeArenaHUD::DrawInteriorPanorama(const Rect& safe,rpg::presentation::Device device,bool pub){
    using namespace rpg::presentation;
    enum class Destination { Atlas, Compendiums, Correlations };
    struct LibraryLink {
        Destination destination;
        rpg::presentation::HubArea area;
        HubHotspot hotspot;
        const TCHAR* title;
    };
    static const LibraryLink libraryLinks[]={
        {Destination::Atlas,HubArea::Left,{"library-atlas","Atlas",HubRoute::Unavailable,0.18,0.26,{0.055,0.20,0.25,0.12}},TEXT("Atlas Geral")},
        {Destination::Compendiums,HubArea::Center,{"library-books","Compendios",HubRoute::Unavailable,0.638,0.48,{0.55,0.42,0.176,0.15}},TEXT("Compêndios")},
        {Destination::Correlations,HubArea::Right,{"library-correlations","Correlacoes",HubRoute::Unavailable,0.852,0.51,{0.74,0.45,0.224,0.14}},TEXT("Sociograma")}
    };
    static const LibraryLink pubLinks[]={
        {Destination::Atlas,HubArea::Left,{"pub-board","Quadro Negro",HubRoute::Unavailable,0.14,0.43,{0.06,0.33,0.16,0.2}},TEXT("Quadro Negro")},
        {Destination::Compendiums,HubArea::Center,{"pub-bar","Bar",HubRoute::Unavailable,0.40,0.47,{0.34,0.38,0.12,0.17}},TEXT("Bar")},
        {Destination::Correlations,HubArea::Right,{"pub-performance","Performance",HubRoute::Unavailable,0.79,0.45,{0.74,0.36,0.16,0.18}},TEXT("Performance")}
    };
    const auto& links=pub?pubLinks:libraryLinks;
    const rpg::presentation::HubRegions regions=pub?
        rpg::presentation::HubRegions{{0,0,0.27,1},{0.28,0,0.27,1},{0.73,0,0.27,1}}:
        rpg::presentation::HubRegions{{0,0,0.37,1},{0.453,0,0.37,1},{0.63,0,0.37,1}};
    auto& texture=pub?PubPanorama:LibraryPanorama;
    auto& checked=pub?PubPanoramaChecked:LibraryPanoramaChecked;
    if(!checked){
        checked=true;
        texture=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/(pub?
            TEXT("Presentation/assets/runtime/pub/pub-panorama.jpg"):
            TEXT("Presentation/assets/runtime/story/biblioteca-panorama.png")));
    }
    auto& selectedArea=pub?PubArea:LibraryArea;
    auto& selectedView=pub?PubView:LibraryView;
    auto& focusInitialized=pub?PubFocusInitialized:LibraryFocusInitialized;
    auto& focusX=pub?PubFocusX:LibraryFocusX;
    auto& linkHover=pub?PubLinkHover:LibraryLinkHover;

    auto& interior3D=pub?Pub3DEnabled:Library3DEnabled;
    const bool use3D=interior3D;
    if(!use3D){DrawRect(FLinearColor(0.024f,0.017f,0.014f),0,0,Canvas->SizeX,Canvas->SizeY);}
    if(safe.width<200 || safe.height<200){return;}
    const double navigationY=safe.y+safe.height-46;
    const Rect scene{safe.x,safe.y+37,safe.width,navigationY-safe.y-43};
    const auto button=[&](const TCHAR* title,const Rect& r,bool active=false){
        const bool hover=InputWindowActive && contains(r,Input.x,Input.y);
        DrawRect(active || hover?FLinearColor(0.32f,0.21f,0.10f,0.95f):FLinearColor(0.085f,0.059f,0.039f,0.92f),
            r.x,r.y,r.width,r.height);
        float w=0,h=0;GetTextSize(title,w,h,HubBodyFont);
        const float scale=FMath::Min3(1.f,float(r.width-10)/FMath::Max(1.f,w),float(r.height-8)/FMath::Max(1.f,h));
        DrawText(title,FLinearColor(1.f,0.88f,0.61f),r.x+(r.width-w*scale)*0.5,
            r.y+(r.height-h*scale)*0.5,HubBodyFont,scale);
        return pointer_clicked(Input,r);
    };
    if(use3D){
        const FLinearColor bar(0.035f,0.023f,0.017f,0.92f);
        DrawRect(bar,0,0,Canvas->SizeX,scene.y);
        const double footer=scene.y+scene.height;
        DrawRect(bar,0,footer,Canvas->SizeX,Canvas->SizeY-footer);
    }
    if(button(use3D?TEXT("Ver em 2D"):TEXT("Ver em 3D"),
        {safe.x+safe.width-110,safe.y,108,34})){
        interior3D=!interior3D;
        if(!interior3D){RestoreInteriorCamera();}
        Pointer.cancel_until_release();
        return;
    }
    DrawText(pub?TEXT("PUB"):TEXT("BIBLIOTECA"),FLinearColor(1.f,0.79f,0.42f),safe.x+8,safe.y+4,HubTitleFont);
    const auto setArea=[&](int32 index){
        selectedArea=index==0?HubArea::Left:index==1?HubArea::Center:HubArea::Right;
        selectedView=HubView::Focused;
    };
    const double width=(safe.width-16)/5;
    const auto nav=[&](int32 i){return Rect{safe.x+i*(width+4),navigationY,width,42};};
    const bool focused=selectedView==HubView::Focused || (selectedView==HubView::Auto &&
        (device==Device::Mobile || scene.width/scene.height<HubAspectThreshold));
    const TCHAR* areaLabels[]={TEXT("Esquerda"),TEXT("Centro"),TEXT("Direita")};
    const int32 area=selectedArea==HubArea::Left?0:selectedArea==HubArea::Center?1:2;
    for(int32 i=0;i<3;++i){
        if(button(areaLabels[i],nav(i),focused && i==area)){
            setArea(i);Pointer.cancel_until_release();return;
        }
    }
    if(button(focused?TEXT("Panorama"):TEXT("Focar área"),nav(3))){
        selectedView=focused?HubView::Panoramic:HubView::Focused;
        focusInitialized=false;Pointer.cancel_until_release();return;
    }
    if(button(TEXT("Voltar"),nav(4))){if(pub){BackFromPubQa();}else{BackFromAtlasQa();}return;}
    const auto openLink=[&](int32 index){
        if(pub){
            if(index==0){PubBoardOpen=true;}else{PubPreview=index;}
            Pointer.cancel_until_release();
            return;
        }
        const auto destination=links[index].destination;
        LibraryBooksOpen=destination==Destination::Compendiums;
        LibraryAtlasOpen=!LibraryBooksOpen;
        AtlasTab=destination==Destination::Correlations?AtlasQaTab::Correlations:AtlasQaTab::Catalog;
        Pointer.cancel_until_release();
    };
    if(!texture && !use3D){
        DrawText(TEXT("Panorama indisponível"),FLinearColor::White,scene.x+8,scene.y+8,HubBodyFont);
        for(int32 i=0;i<3;++i){
            if(focused && links[i].area!=selectedArea){continue;}
            if(button(links[i].title,{scene.x+8,scene.y+38+i*36,scene.width-16,32})){
                openLink(i);return;
            }
        }
        return;
    }

    auto plan=plan_hub(texture?PixelSize{uint32(texture->GetSizeX()),uint32(texture->GetSizeY())}:PixelSize{1678,937},
        {uint32(scene.width),uint32(scene.height)},device,selectedArea,selectedView,HubAspectThreshold,regions);
    plan.content.x+=scene.x;
    plan.content.y+=scene.y;
    if(use3D){plan.content=scene;}
    const float delta=FMath::Min(GetWorld()->GetDeltaSeconds(),0.1f);
    const double dx=Input.x-Input.origin_x,dy=Input.y-Input.origin_y;
    const bool dragging=plan.view==HubView::Focused && !Input.cancelled &&
        (Input.down || Input.released) && contains(plan.content,Input.origin_x,Input.origin_y) &&
        FMath::Abs(dx)>12 && FMath::Abs(dx)>1.25*FMath::Abs(dy);
    if(plan.view==HubView::Focused){
        const bool left=InputWindowActive && PlayerOwner->WasInputKeyJustPressed(EKeys::Left);
        const bool right=InputWindowActive && PlayerOwner->WasInputKeyJustPressed(EKeys::Right);
        if(left || right || (dragging && Input.released && FMath::Abs(dx)>=FMath::Max(30.0,plan.content.width*0.15))){
            setArea(FMath::Clamp(area+((left || (!right && dx>0))?-1:1),0,2));
            Pointer.cancel_until_release();
        }
        const double target=selectedArea==HubArea::Left?regions.left.x:
            selectedArea==HubArea::Center?regions.center.x:regions.right.x;
        if(!focusInitialized || HubReducedMotion){
            focusX=target;
            focusInitialized=true;
        }else if(dragging && Input.down){
            focusX=FMath::Clamp(target-dx*plan.source_uv.width/plan.content.width,0.0,1.0-plan.source_uv.width);
        }else{
            focusX=FMath::FInterpTo(focusX,target,double(delta),10.0);
        }
        plan.source_uv.x=focusX;
    }
    const auto& image=plan.content;
    const auto& uv=plan.source_uv;
    if(use3D){
        const int32 cameraArea=selectedArea==HubArea::Left?0:selectedArea==HubArea::Center?1:2;
        const double drag=dragging && Input.down && !HubReducedMotion?dx/image.width:0.0;
        if(!UpdateInteriorCamera(pub,focused,cameraArea,drag,delta)){
            interior3D=false;
            return;
        }
    }else{DrawTexture(texture.Get(),image.x,image.y,image.width,image.height,
        uv.x,uv.y,uv.width,uv.height,FLinearColor::White,BLEND_Opaque);}

    auto* font=HubLabelFont?HubLabelFont.Get():HubTitleFont.Get();
    for(int32 i=0;i<3;++i){
        const auto& link=links[i];
        if(plan.view==HubView::Focused && link.area!=selectedArea){continue;}
        auto projected=use3D?std::optional<ProjectedHotspot>{}:project_hotspot(plan,link.hotspot);
        if(use3D){
            FVector2D point;
            if(PlayerOwner->ProjectWorldLocationToScreen((pub?PubOrigin:LibraryOrigin)+(pub?PubDestinations[i]:LibraryDestinations[i]),point)){
                if(const auto mapped=viewport_to_canvas(point.X,point.Y,CanvasCoordinates)){
                    projected=ProjectedHotspot{{},mapped->x,mapped->y};
                }
            }
        }
        if(!projected){continue;}
        float w=0,h=0;GetTextSize(link.title,w,h,font);
        const float scale=FMath::Min(1.06f,float(image.width-20)/FMath::Max(1.f,w));
        const double motion=label_motion(GetWorld()->GetTimeSeconds(),HubReducedMotion,i*0.65).offset_y;
        const double x=FMath::Clamp(projected->label_x-w*scale*0.5,image.x+8,image.x+image.width-w*scale-8);
        const double y=use3D?FMath::Clamp(projected->label_y-h*scale*0.5+motion,
            image.y+8,image.y+image.height-h*scale-8):projected->label_y-h*scale*0.5+motion;
        const Rect hit{x-8,y-8,w*scale+16,h*scale+16};
        const bool hover=InputWindowActive && !dragging && contains(hit,Input.x,Input.y);
        auto& fade=linkHover[i];
        fade=HubReducedMotion?(hover?1.f:0.f):FMath::FInterpTo(fade,hover?1.f:0.f,delta,9.f);
        const float radius=FMath::Lerp(1.2f,2.5f,fade);
        for(const auto& offset:{FVector2D(-1,0),FVector2D(1,0),FVector2D(0,-1),FVector2D(0,1)}){
            DrawText(link.title,FLinearColor(0.94f,0.57f,0.20f,FMath::Lerp(0.07f,0.26f,fade)),
                x+offset.X*radius,y+offset.Y*radius,font,scale);
        }
        DrawText(link.title,FLinearColor(0.11f,0.055f,0.021f,0.72f),x+1,y+1,font,scale);
        DrawText(link.title,FMath::Lerp(FLinearColor(0.79f,0.58f,0.29f),FLinearColor(1.f,0.84f,0.54f),fade),
            x,y,font,scale);
        if(!dragging && pointer_clicked(Input,hit)){
            openLink(i);return;
        }
    }
}