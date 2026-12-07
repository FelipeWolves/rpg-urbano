#include "ProbeArena.h"
#include "Engine/Canvas.h"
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
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include <algorithm>

namespace {
using namespace rpg::presentation;
FString ShelfText(std::u8string_view value){
    const FUTF8ToTCHAR converted(value.data(),static_cast<int32>(value.size()));
    return FString(converted.Length(),converted.Get());
}
}

void AProbeArenaHUD::BackFromStoryQa(){
    if(StoryQaSelection){StoryQaSelection.reset();}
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

void AProbeArenaHUD::DrawStoryShelf(const rpg::presentation::Rect& safe){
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
        const double tutorialWidth=StoryQaFromTerminal?(width-8)*0.56:0;
        if(StoryQaFromTerminal && button(TEXT("A Bola Perdida"),{x,footer-52,tutorialWidth,46})){
            StartStandardTutorial();
            return;
        }
        const double qaOffset=StoryQaFromTerminal?tutorialWidth+8:0;
        if(button(TEXT("Fases do catálogo (QA)"),{x+qaOffset,footer-46,width-qaOffset,39})){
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
                LoadStoryPhasePlan(chapter);Pointer.cancel_until_release();return;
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
    LocalTextOverlay.Reset();
    if(restoreFocus){
        Pointer.cancel_until_release();
        if(FSlateApplication::IsInitialized()){FSlateApplication::Get().SetAllUserFocusToGameViewport();}
    }
}