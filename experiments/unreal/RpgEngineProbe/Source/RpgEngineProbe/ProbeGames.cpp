#include "ProbeArena.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "MediaPlayer.h"
#include "MediaSoundComponent.h"
#include "Misc/CoreDelegates.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/Paths.h"

namespace {
using rpg::presentation::Rect;
constexpr uint8 North=1,East=2,South=4,West=8;
struct TrackPiece { int32 column,row; uint8 ports,initialTurns; };
constexpr TrackPiece pieces[]={
    {0,0,East|West,1}, {1,0,South|West,2}, {1,1,North|South,1},
    {1,2,North|East,3}, {2,2,East|West,1}
};

uint8 RotatedPorts(uint8 ports,uint8 turns){
    return static_cast<uint8>(((ports<<turns)|(ports>>(4-turns)))&15);
}
}

void AProbeArenaHUD::BackFromGames(){
    if(RhythmOpen){RhythmOpen=false;StopRhythmAudio();}
    else if(SnakeOpen){ResetSnake();SnakeOpen=false;}
    else if(FusionOpen){FusionOpen=false;}
    else if(PicturePuzzleOpen){PicturePuzzleOpen=false;}
    else if(TrackPuzzleOpen){TrackPuzzleOpen=false;}
    else{GamesOpen=false;Flow.back(false,false);}
    Pointer.cancel_until_release();
}

void AProbeArenaHUD::DrawGames(const Rect& safe){
    using namespace rpg::presentation;
    if(RhythmOpen){DrawRhythm(safe);return;}
    if(SnakeOpen){DrawSnake(safe);return;}
    DrawRect(FLinearColor(0.024f,0.034f,0.055f),0,0,Canvas->SizeX,Canvas->SizeY);
    if(safe.width<200 || safe.height<320){return;}
    const double width=FMath::Min(safe.width-24,540.0);
    const double x=safe.x+(safe.width-width)*0.5,y=safe.y+10;
    const auto label=[&](const TCHAR* value,const Rect& bounds,FLinearColor color){
        float w=0,h=0;GetTextSize(value,w,h,HubBodyFont);
        const float scale=FMath::Min3(1.f,float(bounds.width)/FMath::Max(w,1.f),float(bounds.height)/FMath::Max(h,1.f));
        DrawText(value,color,bounds.x,bounds.y,HubBodyFont,scale);
    };
    const auto button=[&](const TCHAR* value,const Rect& bounds){
        const bool hover=InputWindowActive && contains(bounds,Input.x,Input.y);
        DrawRect(hover?FLinearColor(0.18f,0.31f,0.39f):FLinearColor(0.082f,0.15f,0.22f),
            bounds.x,bounds.y,bounds.width,bounds.height);
        label(value,{bounds.x+8,bounds.y+8,bounds.width-16,bounds.height-12},FLinearColor::White);
        return pointer_clicked(Input,bounds);
    };
    const double footer=safe.y+safe.height-48;
    label(FusionOpen?TEXT("FUSÃO"):PicturePuzzleOpen?TEXT("QUEBRA-CABEÇA"):TrackPuzzleOpen?TEXT("CONEXÃO DE TRILHOS"):TEXT("GAMES"),{x,y,width,28},FLinearColor(0.48f,0.89f,0.95f));
    const auto resetPicture=[&]{
        PicturePieces={4,0,7,1,8,3,6,2,5};
        PictureSelection=INDEX_NONE;
    };
    if(PicturePuzzleOpen){
        const double half=(width-8)*0.5;
        if(button(TEXT("Voltar a Games"),{x,footer,half,42})){BackFromGames();return;}
        if(button(TEXT("Reiniciar"),{x+half+8,footer,half,42})){
            resetPicture();Pointer.cancel_until_release();return;
        }
        if(!PicturePuzzleArt){
            label(TEXT("Ilustração indisponível."),{x,y+34,width,25},FLinearColor::White);
            return;
        }
        bool solved=true;
        for(int32 i=0;i<9;++i){solved&=PicturePieces[i]==i;}
        label(solved?TEXT("Ilustração completa!"):TEXT("Selecione duas peças para trocar de lugar."),
            {x,y+33,width,23},solved?FLinearColor(0.50f,1.f,0.65f):FLinearColor::White);
        const double ratio=double(PicturePuzzleArt->GetSizeX())/PicturePuzzleArt->GetSizeY();
        const double boardWidth=FMath::Min(width,(footer-y-65)*ratio);
        const double tileWidth=boardWidth/3,tileHeight=tileWidth/ratio;
        const double left=x+(width-boardWidth)*0.5;
        for(int32 i=0;i<9;++i){
            const int32 piece=PicturePieces[i];
            const Rect r{left+(i%3)*tileWidth,y+58+(i/3)*tileHeight,tileWidth,tileHeight};
            const bool selected=PictureSelection==i;
            const double inset=selected?4.0:solved?0.0:1.0;
            if(selected){DrawRect(FLinearColor(1.f,0.70f,0.27f),r.x,r.y,r.width,r.height);}
            DrawTexture(PicturePuzzleArt.Get(),r.x+inset,r.y+inset,r.width-2*inset,r.height-2*inset,
                (piece%3)/3.f,(piece/3)/3.f,1.f/3,1.f/3,FLinearColor::White,BLEND_Opaque);
            if(!solved && pointer_clicked(Input,r)){
                if(PictureSelection==INDEX_NONE){PictureSelection=i;}
                else{std::swap(PicturePieces[PictureSelection],PicturePieces[i]);PictureSelection=INDEX_NONE;}
                Pointer.cancel_until_release();return;
            }
        }
        return;
    }
    const auto resetFusion=[&]{
        FusionPieces.fill(2);
        FusionSelection=INDEX_NONE;
    };
    if(FusionOpen){
        const double half=(width-8)*0.5;
        if(button(TEXT("Voltar a Games"),{x,footer,half,42})){BackFromGames();return;}
        if(button(TEXT("Reiniciar"),{x+half+8,footer,half,42})){
            resetFusion();Pointer.cancel_until_release();return;
        }
        const bool solved=std::find(FusionPieces.begin(),FusionPieces.end(),32)!=FusionPieces.end();
        label(solved?TEXT("Peça de nível 32 criada!"):TEXT("Una peças iguais em qualquer posição. Mova para casas vazias vizinhas."),
            {x,y+31,width,22},solved?FLinearColor(0.50f,1.f,0.65f):FLinearColor::White);
        if(!solved){label(TEXT("Meta: 32"),{x,y+53,width,17},FLinearColor(0.48f,0.89f,0.95f));}
        const double cell=FMath::Min3(90.0,width/4,(footer-y-80)/4);
        const double left=x+(width-4*cell)*0.5;
        for(int32 i=0;i<16;++i){
            const Rect r{left+(i%4)*cell,y+73+(i/4)*cell,cell-2,cell-2};
            const int32 value=FusionPieces[i];
            const bool selected=FusionSelection==i;
            const FLinearColor base=value?FMath::Lerp(FLinearColor(0.10f,0.27f,0.32f),
                FLinearColor(0.61f,0.32f,0.18f),value/32.f):FLinearColor(0.058f,0.081f,0.12f);
            DrawRect(selected?FLinearColor(0.64f,0.43f,0.14f):base,r.x,r.y,r.width,r.height);
            if(value){
                const auto caption=FString::FromInt(value);
                label(*caption,{r.x+8,r.y+8,r.width-16,r.height-16},FLinearColor::White);
            }
            if(solved || !pointer_clicked(Input,r)){continue;}
            const int32 from=FusionSelection;
            const bool canMerge=from!=INDEX_NONE && from!=i && value==FusionPieces[from];
            const bool canMove=from!=INDEX_NONE && !value &&
                FMath::Abs(from%4-i%4)+FMath::Abs(from/4-i/4)==1;
            if(canMerge || canMove){
                FusionPieces[i]+=FusionPieces[from];
                FusionPieces[from]=0;
                FusionSelection=INDEX_NONE;
            }else{
                FusionSelection=value && from!=i?i:INDEX_NONE;
            }
            Pointer.cancel_until_release();return;
        }
        return;
    }
    if(!TrackPuzzleOpen){

        if(button(TEXT("Conexão de Trilhos"),{x,y+40,width,42})){
            for(int32 i=0;i<UE_ARRAY_COUNT(pieces);++i){TrackTurns[i]=pieces[i].initialTurns;}
            TrackPuzzleOpen=true;Pointer.cancel_until_release();return;
        }
        if(button(TEXT("Quebra-cabeça da Biblioteca"),{x,y+88,width,42})){
            if(!PicturePuzzleArt){
                PicturePuzzleArt=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/
                    TEXT("Presentation/assets/runtime/story/biblioteca-panorama.png"));
            }
            resetPicture();PicturePuzzleOpen=true;Pointer.cancel_until_release();return;
        }
        if(button(TEXT("Fusão"),{x,y+136,width,42})){
            resetFusion();FusionOpen=true;Pointer.cancel_until_release();return;
        }
        if(button(TEXT("Cobrinha"),{x,y+184,width,36})){
            ResetSnake();SnakeOpen=true;Pointer.cancel_until_release();return;
        }
        if(button(TEXT("Ritmo"),{x,y+226,width,36})){
            RhythmOpen=true;RhythmRunning=false;RhythmNote=RhythmHits=0;RhythmFeedback.Reset();
            LoadRhythmChart();
            Pointer.cancel_until_release();return;
        }
        if(button(TEXT("Voltar ao Hub"),{x,footer,width,42})){BackFromGames();}
        return;
    }

    bool solved=true;
    for(int32 i=0;i<UE_ARRAY_COUNT(pieces);++i){
        solved &= RotatedPorts(pieces[i].ports,TrackTurns[i])==pieces[i].ports;
    }
    label(solved?TEXT("Rota conectada!"):TEXT("Gire os trilhos para conectar as duas estações."),
        {x,y+35,width,23},solved?FLinearColor(0.50f,1.f,0.65f):FLinearColor::White);
    const double cell=FMath::Min3(105.0,(width-38)/3,(footer-y-73)/3);
    const double boardX=x+(width-3*cell)*0.5,boardY=y+62;
    const FLinearColor station(0.96f,0.56f,0.24f);
    DrawRect(station,boardX-13,boardY+cell*0.5-8,12,16);
    DrawRect(station,boardX+cell*3+1,boardY+cell*2.5-8,12,16);
    const FLinearColor ballast(0.25f,0.19f,0.15f);
    const FLinearColor rail=solved?FLinearColor(0.52f,1.f,0.68f):FLinearColor(0.85f,0.71f,0.51f);
    for(int32 i=0;i<UE_ARRAY_COUNT(pieces);++i){
        const auto& piece=pieces[i];
        const Rect tile{boardX+piece.column*cell,boardY+piece.row*cell,cell,cell};
        const bool hover=InputWindowActive && contains(tile,Input.x,Input.y);
        DrawRect(hover?FLinearColor(0.18f,0.27f,0.31f):FLinearColor(0.088f,0.13f,0.17f),
            tile.x+1,tile.y+1,cell-2,cell-2);
        const double cx=tile.x+cell*0.5,cy=tile.y+cell*0.5;
        const auto ports=RotatedPorts(piece.ports,TrackTurns[i]);
        const FVector2D directions[]={{0,-1},{1,0},{0,1},{-1,0}};
        for(int32 d=0;d<UE_ARRAY_COUNT(directions);++d){
            if(!(ports&(1<<d))){continue;}
            const auto axis=directions[d];
            const FVector2D across(-axis.Y,axis.X);
            const FVector2D center(cx,cy),end=center+axis*(cell*0.5);
            DrawLine(center.X,center.Y,end.X,end.Y,ballast,cell*0.22);
            for(float side:{-1.f,1.f}){
                const auto offset=across*(side*cell*0.067);
                DrawLine(center.X+offset.X,center.Y+offset.Y,end.X+offset.X,end.Y+offset.Y,rail,2.f);
            }
        }
        if(!solved && pointer_clicked(Input,tile)){
            TrackTurns[i]=(TrackTurns[i]+1)%4;Pointer.cancel_until_release();return;
        }
    }
    const double half=(width-8)*0.5;
    if(button(TEXT("Voltar a Games"),{x,footer,half,42})){BackFromGames();return;}
    if(button(TEXT("Reiniciar"),{x+half+8,footer,half,42})){
        for(int32 i=0;i<UE_ARRAY_COUNT(pieces);++i){TrackTurns[i]=pieces[i].initialTurns;}
        Pointer.cancel_until_release();
    }
}
void AProbeArenaHUD::ResetSnake(){
    SnakeBody={FIntPoint(4,4),FIntPoint(3,4),FIntPoint(2,4)};
    SnakeDirection=FIntPoint(1,0);
    SnakeFood=FIntPoint(7,4);
    SnakeRunning=false;
    SnakeEnded=false;
}

void AProbeArenaHUD::DrawSnake(const Rect& safe){
    using namespace rpg::presentation;
    constexpr int32 size=10;
    DrawRect(FLinearColor(0.024f,0.034f,0.055f),0,0,Canvas->SizeX,Canvas->SizeY);
    if(safe.width<200 || safe.height<320){SnakeRunning=false;return;}
    const double now=GetWorld()->GetTimeSeconds();
    if(!InputWindowActive){SnakeRunning=false;}
    const double width=FMath::Min(safe.width-24,460.0);
    const double x=safe.x+(safe.width-width)*0.5,y=safe.y+8;
    const double footer=safe.y+safe.height-46;
    const auto button=[&](const TCHAR* title,const Rect& r){
        const bool hover=InputWindowActive && contains(r,Input.x,Input.y);
        DrawRect(hover?FLinearColor(0.18f,0.31f,0.39f):FLinearColor(0.082f,0.15f,0.22f),r.x,r.y,r.width,r.height);
        float w=0,h=0;GetTextSize(title,w,h,HubBodyFont);
        const float scale=FMath::Min(0.92f,float(r.width-6)/FMath::Max(1.f,w));
        DrawText(title,FLinearColor::White,r.x+(r.width-w*scale)*0.5,r.y+(r.height-h*scale)*0.5,HubBodyFont,scale);
        return pointer_clicked(Input,r);
    };
    const double action=(width-8)/3;
    if(button(TEXT("Voltar"),{x,footer,action,40})){BackFromGames();return;}
    if(button(TEXT("Reiniciar"),{x+action+4,footer,action,40})){
        ResetSnake();Pointer.cancel_until_release();return;
    }
    if(!SnakeEnded && button(SnakeRunning?TEXT("Pausar"):TEXT("Jogar"),{x+2*(action+4),footer,action,40})){
        SnakeRunning=!SnakeRunning;SnakeNextStep=now+0.24;Pointer.cancel_until_release();return;
    }
    const TCHAR* arrows[]={TEXT("<"),TEXT("^"),TEXT("v"),TEXT(">")};
    const FKey keys[]={EKeys::Left,EKeys::Up,EKeys::Down,EKeys::Right};
    const FIntPoint directions[]={{-1,0},{0,-1},{0,1},{1,0}};
    const double directionWidth=(width-12)/4;
    for(int32 i=0;i<4;++i){
        const bool clicked=button(arrows[i],{x+i*(directionWidth+4),footer-47,directionWidth,40});
        if(SnakeRunning && (clicked || (InputWindowActive && PlayerOwner->WasInputKeyJustPressed(keys[i])))){
            if(SnakeBody[0]+directions[i]!=SnakeBody[1]){SnakeDirection=directions[i];}
            if(clicked){Pointer.cancel_until_release();}
        }
    }
    const double cell=FMath::Min(width,footer-y-103)/size;
    const double boardX=x+(width-cell*size)*0.5,boardY=y+48;
    const Rect board{boardX,boardY,cell*size,cell*size};
    if(SnakeRunning && (Input.down || Input.released) && !Input.cancelled && contains(board,Input.origin_x,Input.origin_y)){
        const double dx=Input.x-Input.origin_x,dy=Input.y-Input.origin_y;
        if(FMath::Max(FMath::Abs(dx),FMath::Abs(dy))>=FMath::Clamp(cell*0.60,14.0,28.0)){
            const FIntPoint direction=FMath::Abs(dx)>FMath::Abs(dy)?
                FIntPoint(dx>0?1:-1,0):FIntPoint(0,dy>0?1:-1);
            if(SnakeBody[0]+direction!=SnakeBody[1]){SnakeDirection=direction;}
            Pointer.cancel_until_release();
        }
    }
    if(SnakeRunning && now>=SnakeNextStep){
        SnakeNextStep=now+0.24;
        const FIntPoint next=SnakeBody[0]+SnakeDirection;
        const bool growing=next==SnakeFood;
        const int32 hit=SnakeBody.Find(next);
        if(next.X<0 || next.X>=size || next.Y<0 || next.Y>=size ||
            (hit!=INDEX_NONE && (growing || hit!=SnakeBody.Num()-1))){
            SnakeEnded=true;SnakeRunning=false;
        }else{
            if(!growing){SnakeBody.Pop();}
            SnakeBody.Insert(next,0);
            if(growing && SnakeBody.Num()==size*size){SnakeEnded=true;SnakeRunning=false;}
            else if(growing){
                const int32 start=FMath::RandRange(0,size*size-1);
                for(int32 i=0;i<size*size;++i){
                    const int32 index=(start+i)%(size*size);
                    const FIntPoint candidate(index%size,index/size);
                    if(!SnakeBody.Contains(candidate)){SnakeFood=candidate;break;}
                }
            }
        }
    }
    DrawText(TEXT("COBRINHA"),FLinearColor(0.48f,0.89f,0.95f),x,y,HubBodyFont);
    const TCHAR* status=SnakeEnded?(SnakeBody.Num()==size*size?TEXT("Tabuleiro completo"):TEXT("Fim da rodada")):
        SnakeRunning?TEXT("Em jogo"):TEXT("Pronto");
    DrawText(FString::Printf(TEXT("%s · Pontos %d"),status,SnakeBody.Num()-3),FLinearColor::White,x,y+24,HubBodyFont,0.8f);
    const auto tile=[&](FIntPoint pos,FLinearColor color){
        DrawRect(color,boardX+pos.X*cell,boardY+pos.Y*cell,cell-1,cell-1);
    };
    for(int32 row=0;row<size;++row){
        for(int32 column=0;column<size;++column){tile({column,row},FLinearColor(0.063f,0.105f,0.14f));}
    }
    tile(SnakeFood,FLinearColor(1.f,0.62f,0.23f));
    for(int32 i=SnakeBody.Num()-1;i>=0;--i){
        tile(SnakeBody[i],i==0?FLinearColor(0.48f,0.96f,0.70f):FLinearColor(0.14f,0.56f,0.47f));
    }
}
void AProbeArenaHUD::DrawRhythm(const Rect& safe){
    using namespace rpg::presentation;
    const auto& chart=RhythmChart;
    const int32 count=chart.Num();
    constexpr double window=0.17,lookAhead=1.15;
    DrawRect(FLinearColor(0.024f,0.034f,0.055f),0,0,Canvas->SizeX,Canvas->SizeY);
    if(safe.width<200 || safe.height<320 || !InputWindowActive){StopRhythmAudio();}
    if(safe.width<200 || safe.height<320){return;}
    const double width=FMath::Min(safe.width-24,480.0);
    const double x=safe.x+(safe.width-width)*0.5,y=safe.y+8,footer=safe.y+safe.height-46;
    const auto button=[&](const TCHAR* title,const Rect& r){
        const bool hover=InputWindowActive && contains(r,Input.x,Input.y);
        DrawRect(hover?FLinearColor(0.18f,0.31f,0.39f):FLinearColor(0.082f,0.15f,0.22f),r.x,r.y,r.width,r.height);
        float w=0,h=0;GetTextSize(title,w,h,HubBodyFont);
        const float scale=FMath::Min(0.90f,float(r.width-10)/FMath::Max(1.f,w));
        DrawText(title,FLinearColor::White,r.x+(r.width-w*scale)*0.5,r.y+(r.height-h*scale)*0.5,HubBodyFont,scale);
        return pointer_clicked(Input,r);
    };
    const double half=(width-8)*0.5;
    if(button(TEXT("Voltar"),{x,footer,half,40})){BackFromGames();return;}
    if(chart.IsEmpty()){
        DrawText(TEXT("Mapa de notas indisponível."),FLinearColor::White,x,y+32,HubBodyFont,0.82f);
        if(button(TEXT("Tentar novamente"),{x+half+8,footer,half,40})){
            LoadRhythmChart();Pointer.cancel_until_release();
        }
        return;
    }
    const double now=GetWorld()->GetTimeSeconds();
    if(button(RhythmRunning || RhythmNote>0?TEXT("Recomeçar"):TEXT("Jogar"),{x+half+8,footer,half,40})){
        StopRhythmAudio();
        RhythmStart=now;RhythmNote=RhythmHits=0;RhythmFeedback.Reset();
        RhythmRunning=RhythmAudioFile.IsEmpty() || StartRhythmAudio();
        if(!RhythmRunning){RhythmFeedback=TEXT("Faixa musical indisponível");}
        Pointer.cancel_until_release();return;
    }
    double elapsed=now-RhythmStart;
    bool clockReady=RhythmRunning;
    if(RhythmPlayer){
        if(RhythmPlayer->IsPlaying()){
            RhythmMediaStarted=true;
            elapsed=RhythmPlayer->GetTime().GetTotalSeconds();
        }else{
            clockReady=false;
            if(RhythmPlayer->HasError() || (RhythmMediaStarted && !RhythmPlayer->IsBuffering()) ||
                (!RhythmMediaStarted && FPlatformTime::Seconds()-RhythmMediaRequested>10)){
                RhythmFeedback=RhythmMediaStarted?TEXT("A faixa terminou antes da sequência"):
                    TEXT("Faixa musical indisponível");
                StopRhythmAudio();
            }
        }
    }
    const double padY=footer-65,top=y+66;
    const FKey keys[]={EKeys::D,EKeys::F,EKeys::J,EKeys::K};
    const TCHAR* labels[]={TEXT("D"),TEXT("F"),TEXT("J"),TEXT("K")};
    constexpr int32 lanes=UE_ARRAY_COUNT(keys);
    constexpr double gap=4;
    const double padWidth=(width-gap*(lanes-1))/lanes;
    const auto pad=[&](int32 lane){
        return Rect{x+lane*(padWidth+gap),padY,padWidth,50};
    };
    int32 heldLane=INDEX_NONE;
    if((Input.down || Input.pressed) && !Input.cancelled && contains(Rect{x,padY,width,50},Input.x,Input.y)){
        heldLane=FMath::Clamp(FMath::FloorToInt((Input.x-x)/(padWidth+gap)),0,lanes-1);
    }
    if(Input.pressed || heldLane!=RhythmPointerLane){RhythmPointerConsumed=false;}
    RhythmPointerLane=heldLane;
    if(clockReady){
        while(RhythmNote<count && elapsed>chart[RhythmNote].time+window){
            ++RhythmNote;RhythmFeedback=TEXT("Perdeu a batida");
        }
        for(int32 lane=0;lane<lanes && RhythmNote<count;++lane){
            const bool key=InputWindowActive && PlayerOwner->WasInputKeyJustPressed(keys[lane]);
            const auto& note=chart[RhythmNote];
            const bool touched=heldLane==lane && !RhythmPointerConsumed && (Input.pressed || note.lane==lane);
            if((touched || key) && FMath::Abs(elapsed-note.time)<=window){
                if(touched){RhythmPointerConsumed=true;}
                const bool hit=note.lane==lane;
                RhythmHits+=hit?1:0;
                RhythmFeedback=hit?TEXT("Acertou!"):TEXT("Faixa incorreta");
                ++RhythmNote;break;
            }
        }
        if(RhythmNote==count){StopRhythmAudio();RhythmFeedback=TEXT("Sequência concluída");}
    }
    DrawText(TEXT("RITMO"),FLinearColor(0.48f,0.89f,0.95f),x,y,HubBodyFont);
    DrawText(TEXT("Toque ou deslize na barra no ritmo"),FLinearColor::White,x,y+25,HubBodyFont,0.82f);
    const TCHAR* feedback=RhythmPlayer && !clockReady?TEXT("Carregando faixa..."):*RhythmFeedback;
    const auto score=FString::Printf(TEXT("%d / %d acertos  %s"),RhythmHits,count,feedback);
    DrawText(score,FLinearColor(0.7f,0.87f,0.95f),x,y+45,HubBodyFont,0.80f);
    for(int32 lane=0;lane<lanes;++lane){
        const Rect& r=pad(lane);
        DrawRect(FLinearColor(0.052f,0.081f,0.12f),r.x,top,r.width,padY-top);
        const bool timing=RhythmRunning && clockReady && RhythmNote<count && chart[RhythmNote].lane==lane &&
            FMath::Abs(chart[RhythmNote].time-elapsed)<=window;
        DrawRect(timing?FLinearColor(0.24f,0.74f,0.67f):FLinearColor(0.11f,0.22f,0.32f),r.x,r.y,r.width,r.height);
        float keyWidth=0,keyHeight=0;
        GetTextSize(labels[lane],keyWidth,keyHeight,HubBodyFont);
        DrawText(labels[lane],FLinearColor::White,r.x+(r.width-keyWidth)*0.5,
            r.y+(r.height-keyHeight)*0.5,HubBodyFont);
    }
    if(!RhythmRunning || !clockReady){return;}
    for(int32 i=RhythmNote;i<count;++i){
        const auto& note=chart[i];
        const double until=note.time-elapsed;
        if(until>lookAhead){break;}
        if(HubReducedMotion && i!=RhythmNote){break;}
        const Rect& r=pad(note.lane);
        const double progress=FMath::Clamp(1.0-until/lookAhead,0.0,1.0);
        const double noteY=HubReducedMotion?top+12:FMath::Lerp(top,padY-12,progress);
        DrawRect(FLinearColor(0.32f,0.75f,0.90f),r.x+5,noteY,r.width-10,9);
    }
}
bool AProbeArenaHUD::LoadRhythmChart(){
    RhythmChart.Reset();
    RhythmAudioFile.Reset();
    FString text;
    if(!FFileHelper::LoadFileToString(text,*(FPaths::ProjectContentDir()/
        TEXT("Presentation/data/presentation/rhythm-pilot.json")))){return false;}
    TSharedPtr<FJsonObject> root;
    if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(text),root) || !root){return false;}
    double version=0;
    const TArray<TSharedPtr<FJsonValue>>* notes=nullptr;
    if(!root->TryGetNumberField(TEXT("schemaVersion"),version) || version!=1 ||
        !root->TryGetArrayField(TEXT("notes"),notes) || !notes || notes->IsEmpty()){return false;}

    TArray<RhythmChartNote> parsed;
    parsed.Reserve(notes->Num());
    double previousMs=-1;
    for(const auto& value:*notes){
        const TSharedPtr<FJsonObject>* entry=nullptr;
        double ms=0,lane=0;
        if(!value || !value->TryGetObject(entry) || !entry || !*entry ||
            !(*entry)->TryGetNumberField(TEXT("timeMs"),ms) ||
            !(*entry)->TryGetNumberField(TEXT("lane"),lane) ||
            !FMath::IsFinite(ms) || ms<0 || FMath::FloorToDouble(ms)!=ms || ms<=previousMs ||
            !FMath::IsFinite(lane) || lane<1 || lane>4 || FMath::FloorToDouble(lane)!=lane){return false;}
        parsed.Add({ms/1000.0,static_cast<int32>(lane)-1});
        previousMs=ms;
    }
    FString audioFile;
    if(root->HasField(TEXT("audioFile"))){
        if(!root->TryGetStringField(TEXT("audioFile"),audioFile) || audioFile.Len()>96){return false;}
        for(const TCHAR ch:audioFile){
            if(!((ch>=TEXT('A') && ch<=TEXT('Z')) || (ch>=TEXT('a') && ch<=TEXT('z')) ||
                (ch>=TEXT('0') && ch<=TEXT('9')) || ch==TEXT('-') || ch==TEXT('_') || ch==TEXT('.'))){return false;}
        }
        if(!audioFile.IsEmpty() && (FPaths::GetBaseFilename(audioFile).IsEmpty() ||
            !(audioFile.EndsWith(TEXT(".mp4"),ESearchCase::CaseSensitive) ||
              audioFile.EndsWith(TEXT(".mp3"),ESearchCase::CaseSensitive)))){return false;}
    }
    RhythmAudioFile=MoveTemp(audioFile);
    RhythmChart=MoveTemp(parsed);
    return true;
}
bool AProbeArenaHUD::StartRhythmAudio(){
    const FString path=FPaths::ProjectContentDir()/TEXT("Presentation/assets/runtime/games")/RhythmAudioFile;
    RhythmPlayer=NewObject<UMediaPlayer>(this);
    RhythmPlayer->PlayOnOpen=true;
    RhythmPlayer->SetLooping(false);
    RhythmSound=NewObject<UMediaSoundComponent>(this);
    RhythmSound->SetMediaPlayer(RhythmPlayer);
    RhythmSound->RegisterComponent();
    RhythmMediaRequested=FPlatformTime::Seconds();
    if(!RhythmPlayer->OpenFile(path)){StopRhythmAudio();return false;}
    FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this,&AProbeArenaHUD::StopRhythmAudio);
    return true;
}

void AProbeArenaHUD::StopRhythmAudio(){
    RhythmRunning=false;
    if(!RhythmPlayer && !RhythmSound){return;}
    FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
    if(RhythmSound){RhythmSound->SetMediaPlayer(nullptr);RhythmSound->DestroyComponent();RhythmSound=nullptr;}
    if(RhythmPlayer){RhythmPlayer->Close();RhythmPlayer=nullptr;}
    RhythmMediaStarted=false;
}