#include "ProbeArena.h"
#include "Engine/Canvas.h"
#include <algorithm>

namespace {
using namespace rpg::atlas;
using rpg::presentation::Rect;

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
    if(StoryCoverPanelOpen){StoryCoverPanelOpen=false;}
    else if(AtlasSelection){AtlasSelection.reset();}
    else{AtlasQaOpen=false;Flow.back(false,false);}
    Pointer.cancel_until_release();
}

void AProbeArenaHUD::DrawAtlasQa(const Rect& safe){
    LoadStoryQaProgress();
    const auto entries=qa_entries();
    const auto links=qa_correlations();
    DrawRect(FLinearColor(0.016f,0.029f,0.055f),0,0,Canvas->SizeX,Canvas->SizeY);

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
    const double tabWidth=(width-8)/3;
    const TCHAR* tabs[]={TEXT("Atlas Geral"),TEXT("Árvores de Correlação"),TEXT("Recibos de QA")};
    for(int32 i=0;i<3;++i){
        const auto tab=static_cast<AtlasQaTab>(i);
        if(button(tabs[i],{x+i*(tabWidth+4),safe.y+36,tabWidth,44},AtlasTab==tab)){
            AtlasTab=tab;Pointer.cancel_until_release();return;
        }
    }
    double y=safe.y+94;
    constexpr double rowStep=44;
    if(AtlasTab==AtlasQaTab::Receipts){
        if(AtlasProgress.receipts().empty()){
            label(TEXT("Nenhum resgate nesta sessão."),{x,y,width,36},FColor::White);
        }
        for(const auto& receipt:AtlasProgress.receipts()){
            label(CorrelationTitle(receipt.correlation)+TEXT(" • ")+RewardText(receipt.reward),{x,y,width,36},FColor::White);
            y+=rowStep;
        }
    }else{
        const bool catalog=AtlasTab==AtlasQaTab::Catalog;
        const auto count=catalog?entries.size():links.size();
        for(std::size_t i=0;i<count;++i){
            const FString title=catalog?
                AtlasText(entries[i].name)+TEXT(" • ")+(AtlasProgress.registered(entries[i].id)?TEXT("Registrado"):TEXT("Ainda não registrado")):
                AtlasText(links[i].title)+TEXT(" • ")+CorrelationStatus(AtlasProgress.state(links[i].id));
            if(button(title,{x,y,width,40})){
                AtlasSelection=i;AtlasDetailPage=0;Pointer.cancel_until_release();return;
            }
            y+=rowStep;
        }
    }
    const double footer=safe.y+safe.height-48;
    if(button(TEXT("Voltar ao Hub"),{x,footer,(width-8)*0.5,44})){BackFromAtlasQa();return;}
    if(button(TEXT("Capas do Livro 1 (QA)"),{x+(width+8)*0.5,footer,(width-8)*0.5,44})){
        StoryCoverPanelOpen=true;
        Pointer.cancel_until_release();
    }
}
