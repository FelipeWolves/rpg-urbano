#include "ProbeArena.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "rpg/hub_style.hpp"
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
    const bool catalog=AtlasTab==AtlasQaTab::Catalog;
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

void AProbeArenaHUD::DrawLibraryPanorama(const Rect& safe,rpg::presentation::Device device){
    using namespace rpg::presentation;
    enum class Destination { Atlas, Compendiums, Correlations };
    struct LibraryLink {
        Destination destination;
        rpg::presentation::HubArea area;
        HubHotspot hotspot;
        const TCHAR* title;
    };
    static const LibraryLink links[]={
        {Destination::Atlas,HubArea::Left,{"library-atlas","Atlas",HubRoute::Unavailable,0.18,0.26,{0.055,0.20,0.25,0.12}},TEXT("Atlas Geral")},
        {Destination::Compendiums,HubArea::Center,{"library-books","Compendios",HubRoute::Unavailable,0.638,0.48,{0.55,0.42,0.176,0.15}},TEXT("Compêndios")},
        {Destination::Correlations,HubArea::Right,{"library-correlations","Correlacoes",HubRoute::Unavailable,0.852,0.51,{0.74,0.45,0.224,0.14}},TEXT("Sociograma")}
    };
    constexpr rpg::presentation::HubRegions regions{{0,0,0.37,1},{0.453,0,0.37,1},{0.63,0,0.37,1}};
    if(!LibraryPanoramaChecked){
        LibraryPanoramaChecked=true;
        LibraryPanorama=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/
            TEXT("Presentation/assets/runtime/story/biblioteca-panorama.png"));
    }
    DrawRect(FLinearColor(0.024f,0.017f,0.014f),0,0,Canvas->SizeX,Canvas->SizeY);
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
    DrawText(TEXT("BIBLIOTECA"),FLinearColor(1.f,0.79f,0.42f),safe.x+8,safe.y+4,HubTitleFont);
    const auto setArea=[&](int32 index){
        LibraryArea=index==0?HubArea::Left:index==1?HubArea::Center:HubArea::Right;
        LibraryView=HubView::Focused;
    };
    const double width=(safe.width-16)/5;
    const auto nav=[&](int32 i){return Rect{safe.x+i*(width+4),navigationY,width,42};};
    const bool focused=LibraryView==HubView::Focused || (LibraryView==HubView::Auto &&
        (device==Device::Mobile || scene.width/scene.height<HubAspectThreshold));
    const TCHAR* areaLabels[]={TEXT("Esquerda"),TEXT("Centro"),TEXT("Direita")};
    const int32 area=LibraryArea==HubArea::Left?0:LibraryArea==HubArea::Center?1:2;
    for(int32 i=0;i<3;++i){
        if(button(areaLabels[i],nav(i),focused && i==area)){
            setArea(i);Pointer.cancel_until_release();return;
        }
    }
    if(button(focused?TEXT("Panorama"):TEXT("Focar área"),nav(3))){
        LibraryView=focused?HubView::Panoramic:HubView::Focused;
        LibraryFocusInitialized=false;Pointer.cancel_until_release();return;
    }
    if(button(TEXT("Voltar"),nav(4))){BackFromAtlasQa();return;}
    const auto openLink=[&](Destination destination){
        LibraryBooksOpen=destination==Destination::Compendiums;
        LibraryAtlasOpen=!LibraryBooksOpen;
        AtlasTab=destination==Destination::Correlations?AtlasQaTab::Correlations:AtlasQaTab::Catalog;
        Pointer.cancel_until_release();
    };
    if(!LibraryPanorama){
        DrawText(TEXT("Panorama indisponível"),FLinearColor::White,scene.x+8,scene.y+8,HubBodyFont);
        for(int32 i=0;i<3;++i){
            if(button(links[i].title,{scene.x+8,scene.y+38+i*36,scene.width-16,32})){
                openLink(links[i].destination);return;
            }
        }
        return;
    }

    auto plan=plan_hub({uint32(LibraryPanorama->GetSizeX()),uint32(LibraryPanorama->GetSizeY())},
        {uint32(scene.width),uint32(scene.height)},device,LibraryArea,LibraryView,HubAspectThreshold,regions);
    plan.content.x+=scene.x;
    plan.content.y+=scene.y;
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
        const double target=LibraryArea==HubArea::Left?regions.left.x:
            LibraryArea==HubArea::Center?regions.center.x:regions.right.x;
        if(!LibraryFocusInitialized || HubReducedMotion){
            LibraryFocusX=target;
            LibraryFocusInitialized=true;
        }else if(dragging && Input.down){
            LibraryFocusX=FMath::Clamp(target-dx*plan.source_uv.width/plan.content.width,0.0,1.0-plan.source_uv.width);
        }else{
            LibraryFocusX=FMath::FInterpTo(LibraryFocusX,target,double(delta),10.0);
        }
        plan.source_uv.x=LibraryFocusX;
    }
    const auto& image=plan.content;
    const auto& uv=plan.source_uv;
    DrawTexture(LibraryPanorama.Get(),image.x,image.y,image.width,image.height,
        uv.x,uv.y,uv.width,uv.height,FLinearColor::White,BLEND_Opaque);

    auto* font=HubLabelFont?HubLabelFont.Get():HubTitleFont.Get();
    for(int32 i=0;i<3;++i){
        const auto& link=links[i];
        if(plan.view==HubView::Focused && link.area!=LibraryArea){continue;}
        const auto projected=project_hotspot(plan,link.hotspot);
        if(!projected){continue;}
        float w=0,h=0;GetTextSize(link.title,w,h,font);
        const float scale=FMath::Min(1.06f,float(image.width-20)/FMath::Max(1.f,w));
        const double motion=label_motion(GetWorld()->GetTimeSeconds(),HubReducedMotion,i*0.65).offset_y;
        const double x=FMath::Clamp(projected->label_x-w*scale*0.5,image.x+8,image.x+image.width-w*scale-8);
        const double y=projected->label_y-h*scale*0.5+motion;
        const Rect hit{x-8,y-8,w*scale+16,h*scale+16};
        const bool hover=InputWindowActive && !dragging && contains(hit,Input.x,Input.y);
        auto& fade=LibraryLinkHover[i];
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
            openLink(link.destination);return;
        }
    }
}