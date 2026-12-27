#include "ProbeArena.h"
#include "BossGalleryWidget.h"
#include "ProbeGalleryConfig.h"
#include "Engine/Canvas.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#if WITH_EDITOR
#include "Misc/CommandLine.h"
#include "Sound/SoundWave.h"
#include "Misc/Parse.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/SceneCapture2D.h"
#endif

using namespace rpg::presentation;

void AProbeArenaHUD::EnsureAuthoringSave()
{
    if(AuthoringLoaded){return;}
    AuthoringLoaded=true;
    AuthoringSave=UProbeAuthoringSave::Load();
    if(!AuthoringSave){AuthoringStatus=TEXT("Arquivo de autoria indisponível. As alterações originais foram preservadas.");}
}

void AProbeArenaHUD::SelectAuthoringNode(int32 node)
{
    EnsureAuthoringSave();
    AuthoringNode=FMath::Clamp(node,3,10);
    AuthoringWave=0;
    const auto* saved=AuthoringSave?AuthoringSave->Phases.Find(AuthoringNode):nullptr;
    AuthoringDraft=saved?*saved:FProbeAuthoredPhase{};
    if(!AuthoringDraft.BuildPreview()){AuthoringDraft=FProbeAuthoredPhase{};}
    AuthoringStatus=saved?TEXT("Fase publicada neste nó."):TEXT("Rascunho local.");
}

void AProbeArenaHUD::OpenPhaseAuthoring(bool fromStory)
{
    AuthoringFromStory=fromStory;
    AuthoringPanel=EAuthoringPanel::Phase;
    SelectAuthoringNode(AuthoringNode);
    HideHubNavigation();
    Pointer.cancel_until_release();
}

void AProbeArenaHUD::OpenDragonAuthoring()
{
    EnsureAuthoringSave();
    DragonFromGallery=BossGalleryWidget!=nullptr;
    OpenBossGallery();
    if(!BossGalleryWidget){AuthoringStatus=TEXT("A vitrine do Kouryshuu está indisponível.");return;}
    DragonDraft=EffectiveBossVisual(*CastChecked<UBossGalleryWidget>(BossGalleryWidget));
    if(AuthoringSave && AuthoringSave->HasBossVisual){DragonDraft=AuthoringSave->BossVisual;}
    AuthoringFromStory=false;
    AuthoringPanel=EAuthoringPanel::Dragon;
    AuthoringDragonPage=0;
    AuthoringStatus=TEXT("Rascunho local · A vitrine usa o padrão do projeto.");
    ResetBossGalleryPreview();
    SelectGalleryKouryshuu();
    BossGalleryWidget->SetVisibility(ESlateVisibility::Collapsed);
    Pointer.cancel_until_release();
}

void AProbeArenaHUD::CloseAuthoring()
{
    if(AuthoringPanel==EAuthoringPanel::Dragon && DragonFromGallery && BossGalleryWidget){
        AuthoringPanel=EAuthoringPanel::None;
        ResetBossGalleryPreview();
        SelectGalleryKouryshuu();
        BossGalleryWidget->SetVisibility(ESlateVisibility::Visible);
        Pointer.cancel_until_release();
        return;
    }
    const bool menu=(AuthoringPanel==EAuthoringPanel::Phase && !AuthoringFromStory) || AuthoringPanel==EAuthoringPanel::Dragon;
    if(AuthoringPanel==EAuthoringPanel::Dragon){CloseBossGallery();}
    AuthoringPanel=menu?EAuthoringPanel::Menu:EAuthoringPanel::None;
    Pointer.cancel_until_release();
}

bool AProbeArenaHUD::PublishAuthoredPhase()
{
    EnsureAuthoringSave();
    if(!AuthoringSave || !UProbeAuthoringSave::IsStoryNode(AuthoringNode) || !AuthoringDraft.BuildPreview()){
        AuthoringStatus=TEXT("Confira as ondas e o armazenamento local.");return false;
    }
    auto* updated=DuplicateObject(AuthoringSave.Get(),this);
    updated->Phases.Add(AuthoringNode,AuthoringDraft);
    if(!updated->Store()){AuthoringStatus=TEXT("Não foi possível publicar neste aparelho.");return false;}
    AuthoringSave=updated;
    AuthoringStatus=FString::Printf(TEXT("Fase publicada no nó %02d do mapa local."),AuthoringNode);
    return true;
}

bool AProbeArenaHUD::SaveDragonVisual()
{
    EnsureAuthoringSave();
    if(!AuthoringSave){AuthoringStatus=TEXT("Arquivo de autoria indisponível.");return false;}
    auto* updated=DuplicateObject(AuthoringSave.Get(),this);
    updated->BossVisual=DragonDraft;
    updated->HasBossVisual=true;
    if(!updated->Store()){AuthoringStatus=TEXT("Não foi possível salvar a vitrine.");return false;}
    AuthoringSave=updated;
    AuthoringStatus=TEXT("Vitrine salva neste aparelho.");
    return true;
}

FProbeBossVisual AProbeArenaHUD::EffectiveBossVisual(const UBossGalleryWidget& widget) const
{
    if(AuthoringPanel==EAuthoringPanel::Dragon){return DragonDraft;}
    FProbeBossVisual visual;
    if(LoboGallery::ReadOfficial(visual)){return visual;}
    visual.Hologram=widget.bUseHologram;
    visual.Rotate=widget.bAutoRotate;
    visual.Speed=widget.RotationSpeed;
    visual.Yaw=widget.InitialYaw;
    visual.Distance=widget.DistanceScale;
    visual.Height=widget.FocusHeight;
    visual.Fov=widget.FieldOfView;
    return visual;
}

bool AProbeArenaHUD::OpenAuthoredStoryMap()
{
    const auto chapters=story_chapters(1);
    for(std::size_t i=0;i<chapters.size();++i){
        if(chapters[i].id!="a-bola-perdida"){continue;}
        if(Flow.screen()!=UiScreen::Location && !Flow.open_location()){return false;}
        StoryQaOpen=true;
        if(!AuthoringFromStory){StoryQaFromLibrary=StoryQaFromTerminal=false;}
        StoryShelfBook=1;
        StoryShelfChapter=i;
        AuthoringPanel=EAuthoringPanel::None;
        Pointer.cancel_until_release();
        return true;
    }
    return false;
}

bool AProbeArenaHUD::StartAuthoredPhase(int32 node,bool draft)
{
    EnsureAuthoringSave();
    const auto* phase=draft?&AuthoringDraft:AuthoringSave?AuthoringSave->Phases.Find(node):nullptr;
    if(!UProbeAuthoringSave::IsStoryNode(node) || !phase){return false;}
    auto preview=phase->BuildPreview();
    if(!preview || !Flow.enter_arena(preview->finished())){return false;}
    AuthoringPanel=EAuthoringPanel::None;
    AuthoringBattle=draft?EAuthoringBattle::Editor:EAuthoringBattle::Story;
    if(!draft){AuthoringFromStory=true;}
    AuthoringNode=node;
    Waves=std::move(preview);
    WavesActive=true;
    TutorialActive=PveActive=SequenceActive=SharedActive=false;
    DraftTitle=FString::Printf(TEXT("A Bola Perdida · Fase %02d · Teste local"),node);
    RestoreHub3DCamera();
    HideHubNavigation();
    Gesture.cancel();
    Pointer.cancel_until_release();
    SelectedSlot=0;
    SelectedTarget.Empty();
    HasActionFeedback=false;
    RefreshArenaActors();
    NextAutomatic=GetWorld()->GetTimeSeconds()+0.5;
    Message=TEXT("Conclua as ondas dentro do limite de ações.");
    return true;
}

void AProbeArenaHUD::ReturnFromAuthoredBattle()
{
    const bool editor=AuthoringBattle==EAuthoringBattle::Editor;
    const auto hud=Waves->hud();
    const bool victory=hud.finished && hud.objective_met;
    AuthoringBattle=EAuthoringBattle::None;
    WavesActive=false;
    DraftTitle.Reset();
    Flow.acknowledge_new_attempt();
    RefreshArenaActors();
    if(editor){
        if(AuthoringFromStory){Flow.open_location();}
        AuthoringPanel=EAuthoringPanel::Phase;
        AuthoringStatus=victory?TEXT("Vitória na fase de teste."):TEXT("Teste encerrado. Ajuste a fase e tente de novo.");
    }else{
        OpenAuthoredStoryMap();
        BallStoryStatus=victory?TEXT("Fase local concluída."):TEXT("Fase local encerrada.");
    }
    Pointer.cancel_until_release();
}

void AProbeArenaHUD::DrawGameAuthoring()
{
    const bool dragon=AuthoringPanel==EAuthoringPanel::Dragon;
    const auto frame=plan_hub_frame({static_cast<uint32>(Canvas->SizeX),static_cast<uint32>(Canvas->SizeY)},0,HubInsets);
    if(!frame){return;}
    const Rect safe=frame->safe;
    DrawRect(FLinearColor(0.023f,0.05f,0.091f),0,0,Canvas->SizeX,Canvas->SizeY);
    const double width=FMath::Min(safe.width-20.0,740.0);
    const double x=safe.x+(safe.width-width)*0.5;
    const double top=safe.y+8;
    const double bottom=safe.y+safe.height-8;
    const auto text=[&](const FString& label,double left,double y,double available,float scale=0.86f,FColor color=FColor::White){
        float w=0,h=0;
        GetTextSize(label,w,h,HubBodyFont);
        DrawText(label,color,left,y,HubBodyFont,FMath::Min(scale,float(available)/FMath::Max(w,1.f)));
    };
    const auto button=[&](double left,double y,double size,const FString& label,bool active=true){
        const Rect area{left,y,size,48};
        const bool hover=active && InputWindowActive && contains(area,Input.x,Input.y);
        DrawRect(hover?FLinearColor(0.12f,0.33f,0.45f):FLinearColor(0.065f,0.16f,0.24f),left,y,size,48);
        text(label,left+8,y+13,size-16,0.82f,active?FColor::White:FColor(134,155,171));
        return active && InputWindowActive && pointer_clicked(Input,area);
    };
    const double half=(width-8)/2;
    if(button(x,top,90,TEXT("‹ Voltar")) || PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)){
        CloseAuthoring();return;
    }
    const TCHAR* title=dragon?TEXT("Kouryshuu"):AuthoringPanel==EAuthoringPanel::Phase?TEXT("Editor de fases"):TEXT("Editar jogo");
    text(title,x+104,top+11,width-106,1.05f,FColor(157,231,246));
    if(width<270 || bottom-top<(dragon?460:440)){
        text(TEXT("Amplie a área para editar."),x,top+56,width);
        return;
    }
    if(AuthoringPanel==EAuthoringPanel::Menu){
        if(button(x,top+66,width,TEXT("Editar fases · A Bola Perdida"))){OpenPhaseAuthoring(false);return;}
        if(button(x,top+122,width,TEXT("Editar Kouryshuu · Vitrine e efeitos"))){OpenDragonAuthoring();return;}
        if(!AuthoringStatus.IsEmpty()){text(AuthoringStatus,x,top+182,width);}
        return;
    }
    const auto stepper=[&](double y,const FString& label,const FString& value,bool minus=true,bool plus=true){
        DrawRect(FLinearColor(0.041f,0.103f,0.17f),x,y,width,48);
        text(label,x+9,y+13,width*0.56-10,0.82f);
        text(value,x+FMath::Min(x+width*0.57,x+width-146),y+13,FMath::Max(40.0,width*0.43-112),0.82f,FColor(171,233,247));
        if(button(x+width-101,y,48,TEXT("−"),minus)){return -1;}
        if(button(x+width-48,y,48,TEXT("+"),plus)){return 1;}
        return 0;
    };
    if(dragon){
        const double imageSize=FMath::Max(64.0,FMath::Min(width,FMath::Min(320.0,bottom-top-395.0)));
        if(BossGalleryRender){DrawTexture(BossGalleryRender,x+(width-imageSize)*0.5,top+52,imageSize,imageSize,0,0,1,1,FLinearColor::White,BLEND_Opaque);}
        double y=top+56+imageSize;
        const int32 page=AuthoringDragonPage;
        const double third=(width-12)/3;
        if(button(x,y,third,TEXT("Câmera"))){AuthoringDragonPage=0;return;}
        if(button(x+third+6,y,third,TEXT("Efeitos"))){AuthoringDragonPage=1;return;}
        if(button(x+2*(third+6),y,third,TEXT("Giro"))){AuthoringDragonPage=2;return;}
        y+=50;
        const auto adjust=[&](const TCHAR* label,float& field,float step,float min,float max){
            const int32 direction=stepper(y,label,FString::Printf(TEXT("%.2f"),field),field>min,field<max);
            y+=50;
            if(!direction){return false;}
            field=FMath::Clamp(field+direction*step,min,max);
            return true;
        };
        bool changed=false;
        if(page==0){
            changed=adjust(TEXT("Distância"),DragonDraft.Distance,0.10f,0.35f,3.f);
            changed|=adjust(TEXT("Altura do foco"),DragonDraft.Height,0.1f,-1.f,1.f);
            changed|=adjust(TEXT("Campo de visão"),DragonDraft.Fov,5.f,15.f,85.f);
        }else if(page==1){
            if(button(x,y,half,DragonDraft.Hologram?TEXT("Holograma ligado"):TEXT("Holograma desligado"))){DragonDraft.Hologram=!DragonDraft.Hologram;changed=true;}
            if(button(x+half+8,y,half,TEXT("Padrão do efeito"))){
                DragonDraft.Glow=DragonDraft.Scan=DragonDraft.Opacity=1.f;changed=true;
            }
            y+=50;
            changed|=adjust(TEXT("Brilho"),DragonDraft.Glow,0.25f,0.f,3.f);
            changed|=adjust(TEXT("Varredura"),DragonDraft.Scan,0.25f,0.f,3.f);
            changed|=adjust(TEXT("Opacidade"),DragonDraft.Opacity,0.1f,0.1f,2.f);
        }else{
            if(button(x,y,width,DragonDraft.Rotate?TEXT("Giro automático ligado"):TEXT("Giro automático desligado"))){DragonDraft.Rotate=!DragonDraft.Rotate;changed=true;}
            y+=50;
            changed|=adjust(TEXT("Velocidade"),DragonDraft.Speed,5.f,0.f,90.f);
            changed|=adjust(TEXT("Ângulo inicial"),DragonDraft.Yaw,15.f,-180.f,180.f);
        }
        if(changed){ResetBossGalleryPreview();SelectGalleryKouryshuu();return;}
        if(!AuthoringStatus.IsEmpty()){text(AuthoringStatus,x,bottom-73,width,0.74f);}
        if(button(x,bottom-48,half,TEXT("Salvar rascunho"))){SaveDragonVisual();return;}
#if WITH_EDITOR
        if(button(x+half+8,bottom-48,half,TEXT("Publicar no projeto"))){
            if(!SaveDragonVisual()){return;}
            AuthoringStatus=LoboGallery::Publish(DragonDraft)?TEXT("Padrão salvo para as próximas versões."):TEXT("Falha ao publicar. Rascunho preservado.");
            return;
        }
#else
        if(button(x+half+8,bottom-48,half,TEXT("Abrir oficial"))){
            if(Flow.screen()==UiScreen::Hub && !Flow.open_location()){return;}
            AuthoringPanel=EAuthoringPanel::None;
            if(Flow.screen()==UiScreen::Location){HubPanelRoute=HubRoute::Terminal;}
            ResetBossGalleryPreview();
            SelectGalleryKouryshuu();
            BossGalleryWidget->SetVisibility(ESlateVisibility::Visible);
            Pointer.cancel_until_release();
        }
#endif
        return;
    }

    double y=top+56;
    if(button(x,y,half,TEXT("Fase e publicação"))){AuthoringPhasePage=0;return;}
    if(button(x+half+8,y,half,TEXT("Ondas e inimigos"))){AuthoringPhasePage=1;return;}
    y+=50;
    if(AuthoringPhasePage==0){
        const int32 node=stepper(y,TEXT("Nó no mapa"),FString::Printf(TEXT("%02d"),AuthoringNode),AuthoringNode>3,AuthoringNode<10);
        if(node){SelectAuthoringNode(AuthoringNode+node);return;}
        y+=50;
        if(const int32 step=stepper(y,TEXT("Limite de ações"),FString::FromInt(AuthoringDraft.ActionLimit),AuthoringDraft.ActionLimit>1,AuthoringDraft.ActionLimit<200)){
            AuthoringDraft.ActionLimit=FMath::Clamp(AuthoringDraft.ActionLimit+step*5,1,200);return;
        }
        if(button(x,y+50,width,AuthoringDraft.RestoreTeam?TEXT("Recuperar equipe entre ondas: sim"):TEXT("Recuperar equipe entre ondas: não"))){
            AuthoringDraft.RestoreTeam=!AuthoringDraft.RestoreTeam;return;
        }
    }else{
        const double third=(width-12)/3;
        if(button(x,y,third,TEXT("‹ Onda"),AuthoringWave>0)){--AuthoringWave;return;}
        text(FString::Printf(TEXT("%d/%d"),AuthoringWave+1,AuthoringDraft.Waves.Num()),x+third+15,y+13,third-18);
        if(button(x+2*(third+6),y,third,TEXT("Onda ›"),AuthoringWave+1<AuthoringDraft.Waves.Num())){++AuthoringWave;return;}
        y+=50;
        auto& wave=AuthoringDraft.Waves[AuthoringWave];
        if(button(x,y,third,wave.Enemy==EProbeDraftEnemy::Eco1?TEXT("Eco 1"):TEXT("Eco 2"))){
            wave.Enemy=wave.Enemy==EProbeDraftEnemy::Eco1?EProbeDraftEnemy::Eco2:EProbeDraftEnemy::Eco1;return;
        }
        if(button(x+third+6,y,third,TEXT("+ Onda"),AuthoringDraft.Waves.Num()<5)){
            AuthoringDraft.Waves.Add(FProbeDraftWave{});AuthoringWave=AuthoringDraft.Waves.Num()-1;return;
        }
        if(button(x+2*(third+6),y,third,TEXT("Remover"),AuthoringDraft.Waves.Num()>1)){
            AuthoringDraft.Waves.RemoveAt(AuthoringWave);
            AuthoringWave=FMath::Min(AuthoringWave,AuthoringDraft.Waves.Num()-1);return;
        }
        y+=50;
        if(const int32 step=stepper(y,TEXT("PV do inimigo"),FString::FromInt(wave.Health),wave.Health>1,wave.Health<1000000)){
            wave.Health=FMath::Clamp(wave.Health+step*100,1,1000000);return;
        }
        y+=50;
        if(const int32 step=stepper(y,TEXT("Ataque do inimigo"),FString::FromInt(wave.Attack),wave.Attack>1,wave.Attack<100000)){
            wave.Attack=FMath::Clamp(wave.Attack+step*25,1,100000);return;
        }
    }
    if(!AuthoringStatus.IsEmpty()){text(AuthoringStatus,x,bottom-120,width,0.75f);}
    if(button(x,bottom-100,half,TEXT("Testar batalha"))){
        if(!StartAuthoredPhase(AuthoringNode,true)){AuthoringStatus=TEXT("Não foi possível abrir o teste.");}
        return;
    }
    if(button(x+half+8,bottom-100,half,TEXT("Publicar no nó"))){PublishAuthoredPhase();return;}
    if(button(x,bottom-48,width,TEXT("Abrir mapa do conto"))){OpenAuthoredStoryMap();}
}

#if WITH_EDITOR
bool AProbeArenaHUD::RunGameAuthoringSmoke(bool reopen)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("TerminalFlowSmoke"))){
        const auto frame=plan_hub_frame({static_cast<uint32>(Canvas->SizeX),static_cast<uint32>(Canvas->SizeY)},0,HubInsets);
        if(!frame || !Hub3DEnabled || !Flow.open_location()){return false;}
        const Rect safe=frame->safe;
        const bool portrait=safe.height>safe.width;
        HubView=portrait?HubView::Focused:HubView::Panoramic;
        HubPanelRoute=HubRoute::Terminal;
        const auto tap=[&](double x,double y){
            Input={};Input.tap=true;
            Input.x=Input.origin_x=x;Input.y=Input.origin_y=y;
            DrawHub();
            Input={};
        };
        const double width=FMath::Min(680.0,safe.width-20);
        const double x=portrait?safe.x+safe.width*1382/1675:safe.x+(safe.width+width)*.5-75;
        const double y=portrait?safe.y+(safe.height-52)*600/2545:safe.y+110;
        HubReducedMotion=false;
        tap(x,y);
        if(!Hub3DCamera || TerminalArtChecked || TerminalNav.labs_open()){return false;}
        // Skip elapsed time, then use the actual ticket and lab buttons.
        Hub3DApproach=1;
        tap(x,y);
        if(!TerminalNav.labs_open()){return false;}
        tap(safe.x+12+FMath::Min(400.0,safe.width-24)*.75,frame->header.y+344);
        if(TerminalNav.labs_open()){return false;}
        const double left=portrait?safe.x:safe.x+(safe.width-width)*.5;
        tap(left+24,safe.y+safe.height-24);
        if(Flow.screen()!=UiScreen::Hub){return false;}
        Hub3DApproach=0;
        HubReducedMotion=true;
        if(!Flow.open_location()){return false;}
        tap(x,y);
        if(!TerminalNav.labs_open() || Hub3DApproach!=1){return false;}
        UE_LOG(LogTemp,Display,TEXT("TERMINAL_FLOW_OK w=%d h=%d"),Canvas->SizeX,Canvas->SizeY);
        return true;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("PriorityOneSmoke"))){
        const auto frame=plan_hub_frame({static_cast<uint32>(Canvas->SizeX),static_cast<uint32>(Canvas->SizeY)},0,HubInsets);
        FProbeBossVisual official;
        if(!frame || !LoboGallery::ReadOfficial(official) || !Flow.open_location()){return false;}
        const auto before=Session.state();
        const auto profile=ReferenceProfile;
        HubPanelRoute=HubRoute::SpecialEvent;
        for(int32 attempt=0;attempt<2;++attempt){
            Input={};
            Input.tap=true;
            Input.origin_x=Input.x=frame->safe.x+frame->safe.width*.5;
            Input.origin_y=Input.y=frame->safe.y+FMath::Max(0.0,(frame->safe.height-204.0)*.5)+64;
            DrawHub();
            Input={};
            if(!ClassicLab || Flow.screen()!=UiScreen::Arena || Session.state().combat.profile!=rpg::CombatProfile::Classic){return false;}
            if(FParse::Param(FCommandLine::Get(),TEXT("ClassicLabViews"))){return true;}
            Session.tick_classic_atb(30,false,false);
            if(attempt==0){
                if(!Flow.pause() || !Flow.request_abandon() || !Flow.confirm_abandon()){return false;}
            }else if(!Flow.finish()){return false;}
            ReturnToHub();
            if(ClassicLab || ReferenceProfile!=profile || Flow.screen()!=UiScreen::Location ||
               Session.state().revision!=before.revision || Session.state().combat.profile!=before.combat.profile){return false;}
        }
        UE_LOG(LogTemp,Display,TEXT("P1_LAB_OK w=%d h=%d"),Canvas->SizeX,Canvas->SizeY);
        HubPanelRoute=HubRoute::Terminal;
        OpenBossGallery();
        if(!BossGalleryCamera || !FMath::IsNearlyEqual(BossGalleryCamera->GetCaptureComponent2D()->FOVAngle,official.Fov)){return false;}
        UE_LOG(LogTemp,Display,TEXT("P1_GALLERY_OK fov=%.1f"),official.Fov);
        return LoadObject<USoundWave>(nullptr,TEXT("/Game/Characters/Lobo/Jovem/S_BolaChute.S_BolaChute"))!=nullptr;
    }
    const auto WinAuthoringSmokeBattle=[&]{
        for(int32 i=0;i<36 && !Waves->finished();++i){
            const auto view=Waves->state();
            if(view.automatic){static_cast<void>(Waves->step_automatic());continue;}
            const auto targets=ActiveTargets(view,1);
            if(targets.empty() || !Waves->submit(view.revision,1,targets.front()).accepted()){return false;}
        }
        return Waves->hud().objective_met && Flow.finish();
    };
    constexpr int32 node=7;
    if(reopen && FParse::Param(FCommandLine::Get(),TEXT("GameAuthoringEditorPublication"))){
        EnsureAuthoringSave();
        const auto* saved=AuthoringSave?AuthoringSave->Phases.Find(node):nullptr;
        if(!saved || saved->Waves.Num()!=2 || saved->Waves[1].Enemy!=EProbeDraftEnemy::Eco2 ||
            saved->Waves[1].Attack!=3 || saved->ActionLimit!=12 || !saved->RestoreTeam){return false;}
        if(!OpenAuthoredStoryMap()){return false;}
        const auto frame=plan_hub_frame({static_cast<uint32>(Canvas->SizeX),static_cast<uint32>(Canvas->SizeY)},0,HubInsets);
        if(!frame){return false;}
        AuthoringSmokeTapNode=node;
        DrawBallStoryMap(frame->safe);
        if(AuthoringBattle!=EAuthoringBattle::Story || !WavesActive || !WinAuthoringSmokeBattle()){return false;}
        ReturnToHub();
        const bool returned=Flow.screen()==UiScreen::Location && StoryQaOpen && StoryShelfBook==1 &&
            BallStoryStatus==TEXT("Fase local concluída.");
        LoadBallStoryProgress();
        const bool passed=returned && BallStorySaveReadable && BallStoryCompleted==0;
        UE_LOG(LogTemp,Display,TEXT("EDITOR_PUBLISHED_PHASE_PLAYED node=07 returnedToMap=%d storyProgress=%d"),passed,BallStoryCompleted);
        return passed;
    }
    OpenPhaseAuthoring(false);
    SelectAuthoringNode(node);
    if(!AuthoringSave){return false;}
    if(!reopen){
        AuthoringDraft.Waves.SetNum(1);
        AuthoringDraft.Waves[0].Health=1;
        AuthoringDraft.Waves[0].Attack=1;
        AuthoringDraft.ActionLimit=12;
        if(!PublishAuthoredPhase() || !StartAuthoredPhase(node,true)){return false;}
        if(!WinAuthoringSmokeBattle()) {return false;}
        ReturnToHub();
        if(AuthoringPanel!=EAuthoringPanel::Phase){return false;}
        CloseAuthoring();
        OpenDragonAuthoring();
        if(AuthoringPanel!=EAuthoringPanel::Dragon || !BossGalleryRender){return false;}
        DragonDraft.Fov=52.f;
        DragonDraft.Glow=1.75f;
        DragonDraft.Scan=0.75f;
        DragonDraft.Opacity=0.8f;
        ResetBossGalleryPreview();
        SelectGalleryKouryshuu();
        if(!BossGalleryCamera || BossGalleryCamera->GetCaptureComponent2D()->FOVAngle!=52.f || !SaveDragonVisual()){return false;}
        CloseAuthoring();
        return true;
    }
    if(AuthoringDraft.ActionLimit!=12 || AuthoringDraft.Waves.Num()!=1 || AuthoringDraft.Waves[0].Health!=1 ||
        !OpenAuthoredStoryMap() || !StartAuthoredPhase(node,false)){return false;}
    if(!WinAuthoringSmokeBattle()) {return false;}
    ReturnToHub();
    if(Flow.screen()!=UiScreen::Location || !StoryQaOpen || StoryShelfBook!=1){return false;}
    LoadBallStoryProgress();
    if(BallStoryCompleted!=0){return false;}
    OpenDragonAuthoring();
    return AuthoringPanel==EAuthoringPanel::Dragon && BossGalleryCamera &&
        BossGalleryCamera->GetCaptureComponent2D()->FOVAngle==52.f && DragonDraft.Glow==1.75f &&
        DragonDraft.Scan==0.75f && DragonDraft.Opacity==0.8f;
}
#endif
