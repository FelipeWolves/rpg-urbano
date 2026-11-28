#include "ProbeArena.h"
#include "Engine/Canvas.h"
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
    else if(StoryCoverPanelOpen){StoryCoverPanelOpen=false;}
    else if(StoryShelfChapter){StoryShelfChapter.reset();}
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

void AProbeArenaHUD::DrawStoryShelf(const Rect& safe){
    LoadStoryQaProgress();
    const auto& books=story_books();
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
        details.Add(TEXT("Fases a definir. Os encontros deste conto serão abertos aqui."));
        if(DrawInfoPanel(ShelfText(chapter.title),details,StoryShelfDetailPage,false,{},TEXT("Voltar aos contos"))==1){
            BackFromStoryQa();
        }
        return;
    }
    if(safe.width<235 || safe.height<345){
        DrawText(TEXT("Amplie a janela para ver os livros. Esc volta."),FColor::White,safe.x,safe.y);
        return;
    }
    const auto label=[&](const FString& value,const Rect& bounds,FColor ink,float limit=1.f){
        float width=0,height=0;GetTextSize(value,width,height,HubBodyFont);
        const float scale=FMath::Min3(limit,float(bounds.width)/FMath::Max(width,1.f),float(bounds.height)/FMath::Max(height,1.f));
        DrawText(value,ink,bounds.x,bounds.y,HubBodyFont,scale);
    };
    const auto button=[&](const FString& value,const Rect& r){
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
        label(TEXT("MODO HISTÓRIA · ESTANTE"),{x,safe.y+10,width,32},FColor::Cyan,1.15f);
        const int32 columns=width>=640?5:3;
        const int32 rows=(static_cast<int32>(books.size())+columns-1)/columns;
        const double cardWidth=(width-(columns-1)*8)/columns;
        const double cardHeight=FMath::Min(315.0,(footer-top-10-(rows-1)*8)/rows);
        for(std::size_t i=0;i<books.size();++i){
            const auto& book=books[i];
            const double left=x+(i%columns)*(cardWidth+8);
            const double y=top+(i/columns)*(cardHeight+8);
            const Rect card{left,y,cardWidth,cardHeight};
            const bool hover=InputWindowActive && contains(card,Input.x,Input.y);
            DrawRect(hover?FLinearColor(0.10f,0.22f,0.28f):FLinearColor(0.04f,0.075f,0.12f),left,y,cardWidth,cardHeight);
            auto* texture=book.book==1 && StoryCoverQa.physical_selected()?
                StoryPhysicalCover.Get():LoadStoryAuthorCover(book.book);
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
                StoryShelfChapter=static_cast<std::size_t>(i);StoryShelfDetailPage=0;Pointer.cancel_until_release();return;
            }
        }
        if(first>0 && button(TEXT("Anteriores"),{x+width*0.36,footer,width*0.28,42})){
            StoryShelfFirst=FMath::Max(0,first-capacity);Pointer.cancel_until_release();return;
        }
        if(first+capacity<count && button(TEXT("Mais contos"),{x+width*0.71,footer,width*0.29,42})){
            StoryShelfFirst=FMath::Min(first+capacity,count-capacity);Pointer.cancel_until_release();return;
        }
    }
    if(button(StoryShelfBook?TEXT("Voltar à estante"):StoryQaFromTerminal?TEXT("Voltar ao Terminal"):TEXT("Voltar ao Hub"),{x,footer,width*0.33,42})){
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
