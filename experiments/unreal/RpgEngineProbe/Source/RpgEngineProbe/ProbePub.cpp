#include "ProbeArena.h"
#include "ProbeSceneArt.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace {
using namespace rpg::hunt;
using rpg::presentation::Rect;
constexpr Profile profile{12,12};

const TCHAR* ThreatLabel(Threat threat){
    switch(threat){
    case Threat::Below:return TEXT("Abaixo do nível");
    case Threat::Balanced:return TEXT("Equilibrada");
    case Threat::Risky:return TEXT("Arriscada");
    }
    return TEXT("Indefinida");
}
}

bool BuildPubInterior(UWorld& world,const FVector& origin,double stageShift,UMaterialInterface* material)
{
    auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if(!cube || !cylinder){return false;}
    auto* room=world.SpawnActor<AActor>();
    if(!room){return false;}
    auto* root=NewObject<USceneComponent>(room);
    room->SetRootComponent(root);
    room->AddInstanceComponent(root);
    root->RegisterComponent();
    room->SetActorLocation(origin);
    const auto group=[&](UStaticMesh* mesh,FLinearColor color){
        auto* parts=NewObject<UInstancedStaticMeshComponent>(room);
        room->AddInstanceComponent(parts);
        parts->SetupAttachment(root);
        parts->SetStaticMesh(mesh);
        parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(auto* tint=material?UMaterialInstanceDynamic::Create(material,parts):nullptr){
            tint->SetVectorParameterValue(TEXT("Color"),color);
            parts->SetMaterial(0,tint);
        }
        parts->RegisterComponent();
        return parts;
    };
    const auto surface=[&](UStaticMesh* mesh,FLinearColor color){
        constexpr float ambient=0.44f;
        return group(mesh,{color.R*ambient,color.G*ambient,color.B*ambient,color.A});
    };
    auto* mortar=surface(cube,{0.105f,0.063f,0.045f});
    auto* brick=surface(cube,{0.31f,0.16f,0.101f});
    auto* agedBrick=surface(cube,{0.41f,0.235f,0.148f});
    auto* oak=surface(cube,{0.27f,0.131f,0.055f});
    auto* walnut=surface(cube,{0.126f,0.062f,0.032f});
    auto* chalkboard=surface(cube,{0.042f,0.051f,0.047f});
    auto* brass=surface(cylinder,{0.66f,0.37f,0.12f});
    auto* amber=group(cube,{0.98f,0.59f,0.20f});
    auto* wine=surface(cube,{0.22f,0.042f,0.055f});
    auto* bottleGreen=surface(cylinder,{0.106f,0.26f,0.143f});
    auto* bottleAmber=surface(cylinder,{0.43f,0.22f,0.072f});
    auto* steel=surface(cylinder,{0.31f,0.34f,0.41f});
    const auto put=[](UInstancedStaticMeshComponent* style,FVector position,FVector scale,FRotator rotation={}){
        style->AddInstance(FTransform(rotation,position,scale));
    };

    put(walnut,{640,42,-17},{17.8,13.84,0.32});
    put(mortar,{1430,42,260},{0.4,13.84,5.2});
    for(const double side:{-1.0,1.0}){
        const double wallShift=side>0?84.0:0.0;
        put(mortar,{650,side*642+wallShift,260},{16.2,0.34,5.2});
        for(int32 row=0;row<13;++row){
            for(int32 index=0;index<20;++index){
                const double x=-120+index*77.0+(row%2)*36.0;
                put((index*7+row*3)%5==0?agedBrick:brick,
                    {x,side*620+wallShift,22+row*39.0},{0.74,0.13,0.36});
            }
        }
    }
    for(int32 row=0;row<13;++row){
        for(int32 index=-8;index<=9;++index){
            put((index*index+row)%4==0?agedBrick:brick,
                {1407,index*73.0+(row%2)*34.0,22+row*39.0},{0.13,0.70,0.36});
        }
    }
    for(int32 board=-12;board<=14;++board){
        put(board%3==0?walnut:oak,{641,board*48.0,3},{17.55,0.465,0.075});
    }
    put(walnut,{640,42,540},{18.0,13.84,0.29});
    for(const double x:{-10.,290.,600.,910.,1220.}){
        put(oak,{x,42,505},{0.29,13.58,0.28});
        for(const double side:{-1.0,1.0}){
            put(walnut,{x,side*506+(side>0?84:0),448},{0.26,2.65,0.22},FRotator(0,0,29*side));
        }
    }

    const bool hasBoard=scene_art::Place(*room,scene_art::Load(TEXT("PubBoard")),
        {809,-569,120},{25,415,270},90);
    const bool hasBar=scene_art::Place(*room,scene_art::Load(TEXT("PubBar")),
        {1238,0,5},{310,490,376},180);
    const bool hasStage=scene_art::Place(*room,scene_art::Load(TEXT("PubStage")),
        {1025,447+stageShift,53},{64,208,166},180);
    if(hasBoard && hasBar && hasStage){
        UE_LOG(LogTemp,Display,TEXT("PUB_SCENE_ART_READY"));
    }

    // Left wall chalkboard, mounted in a thick timber frame.
    if(!hasBoard){
        put(walnut,{809,-599,253},{4.15,0.23,2.70});
        put(chalkboard,{809,-584,253},{3.80,0.12,2.38});
        for(const double z:{124.0,382.0}){
            put(oak,{809,-575,z},{4.09,0.21,0.15});
        }
        for(const double x:{608.0,1010.0}){
            put(oak,{x,-575,253},{0.16,0.21,2.62});
        }
        put(oak,{809,-563,124},{4.04,0.32,0.08});
    }

    // Centre counter, brass rails and staggered bottles on the back shelves.
    if(!hasBar){
        put(walnut,{1165,0,64},{1.05,4.50,1.22});
        put(oak,{1121,0,132},{2.03,4.76,0.22});
        put(brass,{1106,0,36},{0.09,0.09,4.50},FRotator(0,0,90));
        for(int32 panel=-3;panel<=3;++panel){
            put(oak,{1108,panel*62.0,70},{0.09,0.57,0.94});
        }
        for(int32 shelf=0;shelf<3;++shelf){
            const double height=179+shelf*76.0;
            put(walnut,{1377,0,height},{0.62,4.50,0.115});
            for(int32 bottle=-6;bottle<=6;++bottle){
                const double y=bottle*32.0;
                const double h=28+(bottle*bottle+shelf*7)%23;
                auto* glass=(bottle+shelf)%2==0?bottleGreen:bottleAmber;
                put(glass,{1356,y,height+6+h/2},{0.125,0.125,h/100});
                put(glass,{1356,y,height+9+h},{0.061,0.061,0.09});
            }
        }
    }

    for(const double y:{-178.0,-92.0,92.0,178.0}){
        put(brass,{1030,y,38},{0.10,0.10,0.66});
        put(oak,{1030,y,74},{0.41,0.41,0.12});
    }

    // Right platform, curtain folds and microphone beneath the stage lights.
    put(walnut,{1070,447+stageShift,22},{4.56,3.22,0.40});
    put(oak,{1065,448+stageShift,46},{4.65,3.22,0.12});
    put(oak,{818,440+stageShift,15},{0.57,2.22,0.24});
    for(int32 fold=0;fold<10;++fold){
        put(wine,{1280-(fold%2)*10.0,296+stageShift+fold*31.0,240},{0.15,0.32,3.70});
    }
    if(!hasStage){
        put(steel,{1015,436+stageShift,75},{0.45,0.45,0.08});
        put(steel,{1015,436+stageShift,141},{0.052,0.052,1.31});
        put(steel,{1005,436+stageShift,210},{0.14,0.14,0.22},FRotator(0,0,-28));
    }

    for(const FVector table:{FVector(355,-320,0),FVector(408,318,0),FVector(655,103,0)}){
        put(walnut,table+FVector(0,0,42),{0.20,0.20,0.79});
        put(oak,table+FVector(0,0,83),{1.20,1.08,0.11});
        for(const double offset:{-81.,81.}){
            put(walnut,table+FVector(0,offset,35),{0.30,0.35,0.68});
            put(oak,table+FVector(0,offset,44),{0.49,0.45,0.095});
        }
    }
    const auto lamp=[&](FVector position,FLinearColor color,float intensity){
        put(brass,position+FVector(0,0,23),{0.32,0.32,0.14});
        put(amber,position+FVector(0,0,13),{0.16,0.16,0.15});
        auto* light=world.SpawnActor<APointLight>(origin+position,FRotator::ZeroRotator);
        if(auto* point=light?light->FindComponentByClass<UPointLightComponent>():nullptr){
            point->SetMobility(EComponentMobility::Movable);
            point->SetLightColor(color);
            point->SetIntensity(intensity);
            point->SetAttenuationRadius(350.f);
        }
    };
    lamp({794,-499,417},{1.f,0.65f,0.35f},5200.f);
    lamp({1156,0,413},{1.f,0.72f,0.41f},7400.f);
    lamp({990,425+stageShift,421},{0.68f,0.79f,1.f},13500.f);
    lamp({377,22,423},{1.f,0.73f,0.55f},2400.f);
    return true;
}

void AProbeArenaHUD::BackFromPubQa(){
    if(PubHistoryOpen && PubHistoryEntry!=INDEX_NONE){PubHistoryEntry=INDEX_NONE;}
    else if(PubHistoryOpen){PubHistoryOpen=false;}
    else if(PubSelection){PubSelection.reset();}
    else if(PubBoardOpen){PubBoardOpen=false;}
    else if(PubPreview!=INDEX_NONE){PubPreview=INDEX_NONE;}
    else{PubQaOpen=false;PubFocusInitialized=false;Flow.back(false,false);}
    Pointer.cancel_until_release();
}

void AProbeArenaHUD::DrawPubQa(const Rect& safe){
    DrawRect(FLinearColor(0.042f,0.024f,0.020f),0,0,Canvas->SizeX,Canvas->SizeY);
    if(PubPreview!=INDEX_NONE){
        int32 page=0;
        if(DrawInfoPanel(PubPreview==1?TEXT("Bar"):TEXT("Performance"),
            {TEXT("Em breve")},page,false,FString(),TEXT("Voltar ao Pub"))==1){BackFromPubQa();}
        return;
    }
    if(PubHistoryOpen && PubHistory.IsValidIndex(PubHistoryEntry)){
        TArray<FString> fields;
        PubHistory[PubHistoryEntry].ParseIntoArray(fields,TEXT(" · "),false);
        TArray<FString> details;
        if(fields.Num()>=2){
            details.Add(TEXT("Resultado: ")+fields[1]);
            details.Add(fields.Num()>2 && fields[2]==TEXT("Recibo de QA")?
                TEXT("Recibo de QA concedido nesta tentativa."):TEXT("Nenhum recibo foi concedido nesta tentativa."));
        }else{
            details.Add(PubHistory[PubHistoryEntry]);
        }
        if(DrawInfoPanel(fields.Num()>=2?fields[0]:TEXT("Tentativa de caçada"),details,PubHistoryDetailPage,false,
            {},TEXT("Voltar ao histórico"))==1){BackFromPubQa();}
        return;
    }
    if(PubSelection){
        const auto index=*PubSelection;
        const auto& contract=qa_contracts[index];
        const auto conditions=assess(contract,profile);
        const bool ready=conditions.account_met && conditions.team_met;
        TArray<FString> details;
        details.Add(UTF8_TO_TCHAR(contract.briefing));
        details.Add(FString(TEXT("Pista: "))+UTF8_TO_TCHAR(contract.location));
        details.Add(FString::Printf(TEXT("Nível da caçada %u. Ameaça para a conta: %s. Para a equipe: %s."),
            contract.level,ThreatLabel(conditions.account),ThreatLabel(conditions.team)));
        details.Add(FString::Printf(TEXT("Para iniciar: conta nível %u (%s) e média da equipe %u (%s)."),
            contract.min_account,conditions.account_met?TEXT("atendido"):TEXT("pendente"),
            contract.min_team,conditions.team_met?TEXT("atendido"):TEXT("pendente")));
        details.Add(PubBoard.received(index)?TEXT("Recibo de QA já registrado nesta sessão."):
            TEXT("Uma conclusão bem-sucedida registra um recibo de QA nesta sessão."));
        const int32 result=DrawInfoPanel(UTF8_TO_TCHAR(contract.title),details,PubDetailPage,ready,
            TEXT("Iniciar caçada"),TEXT("Voltar ao quadro"));
        if(result==1){BackFromPubQa();return;}
        if(result!=2){return;}
        using namespace rpg::presentation;
        const auto kind=contract.encounter==Encounter::Ritual?PveLabKind::Ritual:PveLabKind::Phased;
        auto battle=std::make_unique<PveVisualSession>(pve_lab_definition(kind));
        if(!PubBoard.start(index,profile)){return;}
        if(!Flow.enter_arena(false)){PubBoard.finish(false);return;}
        PubQaBattle=MoveTemp(battle);
        SelectedPveLab=kind;
        PveActive=true;SelectedSlot=0;SelectedTarget.Empty();HasActionFeedback=false;
        Gesture.cancel();Pointer.cancel_until_release();RefreshArenaActors();
        NextAutomatic=GetWorld()->GetTimeSeconds()+0.5;
        return;
    }

    if(safe.width<235 || safe.height<330){
        DrawText(TEXT("Amplie a janela. Esc volta ao Hub."),FColor::White,safe.x,safe.y);
        return;
    }
    const auto label=[&](const FString& value,const Rect& bounds,FColor color,float limit=1.f){
        float w=0,h=0;GetTextSize(value,w,h,HubBodyFont);
        const float scale=FMath::Min3(limit,float(bounds.width)/FMath::Max(1.f,w),float(bounds.height)/FMath::Max(1.f,h));
        DrawText(value,color,bounds.x,bounds.y,HubBodyFont,scale);
    };
    const auto button=[&](const FString& value,const Rect& bounds){
        const bool hover=InputWindowActive && rpg::presentation::contains(bounds,Input.x,Input.y);
        DrawRect(hover?FLinearColor(0.31f,0.19f,0.08f):FLinearColor(0.13f,0.079f,0.06f),
            bounds.x,bounds.y,bounds.width,bounds.height);
        label(value,{bounds.x+8,bounds.y+9,bounds.width-16,bounds.height-17},FColor::White);
        return rpg::presentation::pointer_clicked(Input,bounds);
    };
    const double width=FMath::Min(740.0,safe.width-20),x=safe.x+(safe.width-width)*0.5;
    if(PubHistoryOpen){
        const double y=safe.y+8,footer=safe.y+safe.height-48,half=(width-6)*0.5;
        const TCHAR* outcomes[]={TEXT("Todos os resultados"),TEXT("Vitória"),TEXT("Derrota"),TEXT("Abandono")};
        const FString hunt=PubHistoryHuntFilter>0?
            FString(UTF8_TO_TCHAR(qa_contracts[PubHistoryHuntFilter-1].title)):FString();
        const FString outcome=PubHistoryOutcomeFilter?FString(outcomes[PubHistoryOutcomeFilter]):FString();
        label(TEXT("HISTÓRICO DE CAÇADAS · QA"),{x,y,width,27},FColor::Orange,1.15f);
        if(button(hunt.IsEmpty()?FString(TEXT("Todas as caçadas")):hunt,{x,y+34,half,42})){
            PubHistoryHuntFilter=(PubHistoryHuntFilter+1)%(static_cast<int32>(qa_contracts.size())+1);
            PubHistoryPage=0;Pointer.cancel_until_release();return;
        }
        if(button(outcomes[PubHistoryOutcomeFilter],{x+half+6,y+34,half,42})){
            PubHistoryOutcomeFilter=(PubHistoryOutcomeFilter+1)%UE_ARRAY_COUNT(outcomes);
            PubHistoryPage=0;Pointer.cancel_until_release();return;
        }

        TArray<int32> matches;
        for(int32 i=0;i<PubHistory.Num();++i){
            TArray<FString> fields;
            PubHistory[i].ParseIntoArray(fields,TEXT(" · "),false);
            if((hunt.IsEmpty() || (fields.Num()>=2 && fields[0]==hunt)) &&
                (outcome.IsEmpty() || (fields.Num()>=2 && fields[1]==outcome))){matches.Add(i);}
        }
        const double listY=y+110;
        constexpr double step=44;
        const int32 capacity=FMath::Max(1,FMath::FloorToInt((footer-listY)/step));
        const int32 last=FMath::Max(0,(matches.Num()-1)/capacity);
        PubHistoryPage=FMath::Clamp(PubHistoryPage,0,last);
        label(FString::Printf(TEXT("%d tentativa(s) · página %d/%d"),matches.Num(),PubHistoryPage+1,last+1),
            {x,y+82,width,22},FColor::White);
        const int32 first=PubHistoryPage*capacity;
        for(int32 i=first;i<FMath::Min(first+capacity,matches.Num());++i){
            if(button(PubHistory[matches[i]],{x,listY+(i-first)*step,width,40})){
                PubHistoryEntry=matches[i];PubHistoryDetailPage=0;Pointer.cancel_until_release();return;
            }
        }
        if(matches.IsEmpty()){
            label(TEXT("Nenhuma tentativa com estes filtros."),{x,listY,width,25},FColor::White);
        }
        const double nav=(width-8)/3;
        if(button(TEXT("Voltar ao quadro"),{x,footer,nav,44})){BackFromPubQa();return;}
        if(PubHistoryPage>0 && button(TEXT("Anteriores"),{x+nav+4,footer,nav,44})){
            --PubHistoryPage;Pointer.cancel_until_release();return;
        }
        if(PubHistoryPage<last && button(TEXT("Mais tentativas"),{x+2*(nav+4),footer,nav,44})){
            ++PubHistoryPage;Pointer.cancel_until_release();
        }
        return;
    }
    label(TEXT("PUB • QUADRO NEGRO / QA"),{x,safe.y+8,width,27},FColor::Orange,1.15f);
    label(FString::Printf(TEXT("Perfil de QA · Conta %u · Equipe média %u"),profile.account_level,profile.team_average),
        {x,safe.y+40,width,23},FColor::White,0.9f);
    const double top=safe.y+72;
    for(std::size_t i=0;i<qa_contracts.size();++i){
        const auto& contract=qa_contracts[i];
        const auto requirements=assess(contract,profile);
        const TCHAR* status=PubBoard.received(i)?TEXT("Recibo de QA registrado"):
            requirements.account_met && requirements.team_met?ThreatLabel(requirements.team):TEXT("Requisitos pendentes");
        if(button(FString(UTF8_TO_TCHAR(contract.title))+TEXT(" · ")+status,{x,top+i*48,width,42})){
            PubSelection=i;PubDetailPage=0;Pointer.cancel_until_release();return;
        }
    }
    label(PubStatus,{x,top+150,width,25},FColor::Orange);
    const double half=(width-6)*0.5;
    if(button(TEXT("Voltar ao Pub"),{x,safe.y+safe.height-48,half,44})){BackFromPubQa();return;}
    if(button(TEXT("Histórico de caçadas"),{x+half+6,safe.y+safe.height-48,half,44})){
        LoadPubHistory();PubHistoryOpen=true;PubHistoryPage=0;Pointer.cancel_until_release();
    }
}
