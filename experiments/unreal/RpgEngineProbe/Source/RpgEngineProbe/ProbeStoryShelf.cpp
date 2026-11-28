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
    if(button(StoryQaFromLibrary?TEXT("Voltar à Biblioteca"):StoryShelfBook?TEXT("Voltar à estante"):StoryQaFromTerminal?TEXT("Voltar ao Terminal"):TEXT("Voltar ao Hub"),{x,footer,width*0.33,42})){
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

void AProbeArenaHUD::DrawLibraryBooks(const Rect& safe,bool mobile){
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
    const auto label=[&](const FString& value,const Rect& r,FColor ink,float limit=1.f){
        float width=0,height=0;GetTextSize(value,width,height,HubBodyFont);
        const float scale=FMath::Min3(limit,float(r.width)/FMath::Max(width,1.f),float(r.height)/FMath::Max(height,1.f));
        DrawText(value,ink,r.x,r.y,HubBodyFont,scale);
    };
    const auto button=[&](const FString& value,const Rect& r,bool primary=false){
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
    label(TEXT("BIBLIOTECA · ESTANTE DE CONTOS"),{x+98,y+8,width-108,27},FColor::Cyan,1.25f);
    const double panelWidth=compact?width:FMath::Clamp(width*0.42,260.0,560.0);
    const double shelfWidth=compact?width:width-panelWidth-12;
    const double shelfHeight=compact?bodyHeight-153:bodyHeight;
    const Rect shelf{x,y+50,shelfWidth,shelfHeight};
    const double panelHeight=compact?145:FMath::Min(286.0,bodyHeight);
    const Rect panel{compact?x:x+shelfWidth+12,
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
    const double arrowY=shelf.y+(shelf.height-44)*0.5;
    const bool previous=first>0 && button(TEXT("<"),{shelf.x,arrowY,38,44});
    const bool next=first<maxFirst && button(TEXT(">"),{shelf.x+shelf.width-38,arrowY,38,44});
    const bool swipe=Input.released && !Input.cancelled && contains(shelf,Input.origin_x,Input.origin_y) &&
        FMath::Abs(dx)>=32 && FMath::Abs(dx)>FMath::Abs(dy);
    if(previous || next || swipe){
        LibraryFirstBook=FMath::Clamp(first+((previous || (swipe && dx>0))?-1:1),0,maxFirst);
        if(LibraryFirstBook!=first){
            LibrarySelectedBook=books[LibraryFirstBook+(next || (swipe && dx<0)?visible-1:0)].book;
        }
        Pointer.cancel_until_release();return;
    }

    const double bookGap=compact?0.0:22.0;
    const double slotWidth=(shelf.width-88-bookGap*(visible-1))/visible;
    const double coverHeight=shelf.height*(compact?0.84:0.78);
    constexpr FLinearColor coverGlows[]={
        FLinearColor(0.20f,0.38f,1.00f), // Volume 1 · azul
        FLinearColor(1.00f,0.61f,0.17f), // Volume 2 · âmbar
        FLinearColor(0.30f,0.77f,0.28f), // Volume 3 · verde
        FLinearColor(0.62f,0.46f,1.00f), // Volume 4 · violeta
        FLinearColor(0.97f,0.29f,0.19f)  // Volume 5 · vermelho
    };
    for(int32 slot=0;slot<visible;++slot){
        const auto& book=books[first+slot];
        auto* texture=LoadStoryDisplayCover(book.book);
        const double ratio=texture?double(texture->GetSizeX())/texture->GetSizeY():0.70;
        const double w=0.70*FMath::Min(slotWidth*(compact?0.86:0.92),coverHeight*ratio);
        const double h=w/ratio;
        const double centerX=shelf.x+44+slot*(slotWidth+bookGap)+slotWidth*0.5;
        const Rect cover{centerX-w*0.5,shelf.y+(shelf.height-h)*0.5,w,h};
        const bool active=LibrarySelectedBook==book.book;
        const bool hover=InputWindowActive && contains(cover,Input.x,Input.y);
        const auto& glow=coverGlows[book.book-1];
        const float glowStrength=active?0.075f:hover?0.040f:0.022f;
        const int32 haloRadius=active?18:12;
        for(int32 spread=haloRadius;spread>=2;spread-=2){
            DrawRect(FLinearColor(0,0,0,0.045f),cover.x-spread+3,cover.y-spread+5,
                w+2*spread,h+2*spread);
            const float alpha=glowStrength*FMath::Lerp(1.25f,0.75f,float(spread-2)/float(haloRadius-2));
            DrawRect(FLinearColor(glow.R,glow.G,glow.B,alpha),cover.x-spread,cover.y-spread,
                w+2*spread,h+2*spread);
        }
        if(texture){
            DrawTexture(texture,cover.x,cover.y,w,h,0,0,1,1,FLinearColor::White,BLEND_Opaque);
        }else{
            DrawRect(FLinearColor(0.035f,0.063f,0.105f,0.88f),cover.x,cover.y,w,h);
            label(FString::Printf(TEXT("Volume %u"),book.book),{cover.x+8,cover.y+h*0.5,w-16,22},FColor::White);
        }
        if(pointer_clicked(Input,cover)){LibrarySelectedBook=book.book;Pointer.cancel_until_release();}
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