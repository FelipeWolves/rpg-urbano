#include "ProbeArena.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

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

void AProbeArenaHUD::BackFromPubQa(){
    if(PubHistoryOpen){PubHistoryOpen=false;}
    else if(PubSelection){PubSelection.reset();}
    else{PubQaOpen=false;Flow.back(false,false);}
    Pointer.cancel_until_release();
}

void AProbeArenaHUD::DrawPubQa(const Rect& safe){
    DrawRect(FLinearColor(0.042f,0.024f,0.020f),0,0,Canvas->SizeX,Canvas->SizeY);
    if(PubHistoryOpen){
        TArray<FString> rows=PubHistory;
        if(rows.IsEmpty()){rows.Add(TEXT("Nenhuma caçada registrada."));}
        if(DrawInfoPanel(TEXT("Histórico de caçadas · QA"),rows,PubHistoryPage,false,{},TEXT("Voltar ao quadro"))==1){
            BackFromPubQa();
        }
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
    if(button(TEXT("Voltar ao Hub"),{x,safe.y+safe.height-48,half,44})){BackFromPubQa();return;}
    if(button(TEXT("Histórico de caçadas"),{x+half+6,safe.y+safe.height-48,half,44})){
        LoadPubHistory();PubHistoryOpen=true;PubHistoryPage=0;Pointer.cancel_until_release();
    }
}
