#include "ProbeArena.h"
#include "Blueprint/UserWidget.h"
#include "Components/StaticMeshComponent.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "MediaSoundComponent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Misc/ConfigCacheIni.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CoreDelegates.h"
#include "Misc/ConfigCacheIni.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Modules/ModuleManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
using namespace rpg::presentation;
namespace {
FString MediaString(const TSharedPtr<FJsonObject>& object,const TCHAR* key){FString value;if(!object || !object->TryGetStringField(key,value)){throw std::runtime_error("Campo textual de midia invalido.");}return value;}
double MediaNumber(const TSharedPtr<FJsonObject>& object,const TCHAR* key){double value=0;if(!object || !object->TryGetNumberField(key,value)){throw std::runtime_error("Campo numerico de midia invalido.");}return value;}
}
void AProbeArenaHUD::UpdateMobileOrientation(){
#if PLATFORM_ANDROID || PLATFORM_IOS
    auto orientation=EDeviceScreenOrientation::Portrait;
#if PLATFORM_ANDROID
    const auto screen=Flow.screen();
    const bool onPanoramicHub=HubEnabled && !IntroActive && HubView==HubView::Panoramic &&
        (screen==UiScreen::Hub || screen==UiScreen::Options);
    if(onPanoramicHub){orientation=EDeviceScreenOrientation::LandscapeLeft;}
#endif
    if(FPlatformMisc::GetAllowedDeviceOrientation()!=orientation){
        FPlatformMisc::SetAllowedDeviceOrientation(orientation);
        Gesture.cancel();
        Pointer.cancel_until_release();
        UE_LOG(LogTemp,Display,TEXT("LOBO_MOBILE_ORIENTATION landscape=%d"),orientation==EDeviceScreenOrientation::LandscapeLeft);
    }
#endif
}

void AProbeArenaHUD::StartIntro(){
    if(IntroActive || Flow.screen()!=UiScreen::Hub){return;}
    StopIntro();Gesture.cancel();Input={};
    // Local playback is shared by first arrival at the hub and manual replay.
    try{
        const FString root=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Presentation"));
        const FString catalogPath=root/TEXT("data/presentation/startup.json");
        const auto size=IFileManager::Get().FileSize(*catalogPath);
        FString json;TSharedPtr<FJsonObject> catalog;
        if(size<=0 || size>1024*1024 || !FFileHelper::LoadFileToString(json,*catalogPath) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json),catalog) || MediaNumber(catalog,TEXT("schemaVersion"))!=1){throw std::runtime_error("Catalogo de midia indisponivel.");}
        Variants variants;
        const TArray<TSharedPtr<FJsonValue>>* entries=nullptr;if(!catalog->TryGetArrayField(TEXT("assets"),entries)){throw std::runtime_error("Lista de midia ausente.");}
        for(const auto& entry:*entries){
            auto object=entry->AsObject();if(!object){continue;}
            const FString role=MediaString(object,TEXT("role"));
            if(role!=TEXT("IntroDesktop") && role!=TEXT("IntroMobile")){continue;}
            if(MediaString(object,TEXT("status"))!=TEXT("Ready")){continue;}
            const double w=MediaNumber(object,TEXT("width")),h=MediaNumber(object,TEXT("height"));
            if(!FMath::IsFinite(w) || !FMath::IsFinite(h) || w<1 || h<1 || w>8192 || h>8192 || w!=FMath::FloorToDouble(w) || h!=FMath::FloorToDouble(h)){throw std::runtime_error("Dimensoes de video invalidas.");}
            Asset asset{TCHAR_TO_UTF8(*MediaString(object,TEXT("id"))),TCHAR_TO_UTF8(*MediaString(object,TEXT("path"))),{static_cast<uint32>(w),static_cast<uint32>(h)}};
            validate_asset(asset);
            if(asset.id!=(role==TEXT("IntroMobile")?"intro-mobile":"intro-desktop")){throw std::runtime_error("ID de abertura invalido.");}
            auto& target=role==TEXT("IntroMobile")?variants.mobile:variants.desktop;
            if(target){throw std::runtime_error("Variante de video duplicada.");}target=std::move(asset);
        }
#if PLATFORM_ANDROID
        bool preferLandscape=false;
        GConfig->GetBool(TEXT("RpgPrototype"),TEXT("AndroidIntroPreferLandscape"),preferLandscape,GGameIni);
        const bool mobile=!preferLandscape;
#else
        FString requestedPresentation;
        const auto mode=FParse::Value(FCommandLine::Get(),TEXT("Presentation="),requestedPresentation)
            ? parse_presentation_mode(TCHAR_TO_UTF8(*requestedPresentation)).value_or(Preferences.mode)
            : Preferences.mode;
        const bool mobile=HubView==HubView::Focused || mode==PresentationMode::Mobile ||
            (Canvas && Canvas->SizeY>Canvas->SizeX);
#endif
        const auto* asset=select_variant(variants,mobile?Device::Mobile:Device::Desktop);
        if(!asset){throw std::runtime_error("Nenhuma abertura local cadastrada.");}
        const FString path=FPaths::ConvertRelativePathToFull(root/UTF8_TO_TCHAR(asset->relative_path.c_str()));
        if(!FPaths::IsUnderDirectory(path,root) || IFileManager::Get().FileSize(*path)<=0){throw std::runtime_error("Arquivo de abertura ausente.");}
        // Versioned per variant; checkpoint is separate from battle and UI preferences.
        IntroWatchPath=FPaths::ProjectSavedDir()/TEXT("Media")/(FString(UTF8_TO_TCHAR(asset->id.c_str()))+TEXT("-v1.flag"));
#if PLATFORM_ANDROID
        // Android loads this code from libUnreal.so, without a supported executable path.
        IntroWatchToken=TEXT("INTRO_V2_SEEN|")+FString(ANSI_TO_TCHAR(__DATE__ " " __TIME__));
        const bool canRememberIntro=true;
#else
        FString binary;
#if !IS_MONOLITHIC
        binary=FModuleManager::Get().GetModuleFilename(TEXT("RpgEngineProbe"));
#endif
        if(binary.IsEmpty() || !IFileManager::Get().FileExists(*binary)){binary=FPlatformProcess::ExecutablePath();}
        const auto stamp=IFileManager::Get().GetTimeStamp(*binary);
        IntroWatchToken=TEXT("INTRO_V2_SEEN|")+stamp.ToIso8601();
        const bool canRememberIntro=stamp!=FDateTime::MinValue();
#endif
        FString flag;const bool watched=canRememberIntro && IFileManager::Get().FileSize(*IntroWatchPath)<=256 && FFileHelper::LoadFileToString(flag,*IntroWatchPath) && flag==IntroWatchToken;
        IntroFlow.background(false);IntroTicket=IntroFlow.begin(*asset,watched);
        UE_LOG(LogTemp,Display,TEXT("INTRO_REQUEST ticket=%llu watched=%d asset=%s"),IntroTicket,watched?1:0,*FPaths::GetCleanFilename(path));
        IntroPlayer=NewObject<UMediaPlayer>(this);IntroPlayer->PlayOnOpen=false;IntroPlayer->SetLooping(false);
        IntroPlayer->OnEndReached.AddDynamic(this,&AProbeArenaHUD::IntroEnded);
        IntroTexture=NewObject<UMediaTexture>(this);IntroTexture->SetMediaPlayer(IntroPlayer);IntroTexture->UpdateResource();
        IntroSound=NewObject<UMediaSoundComponent>(this);IntroSound->SetMediaPlayer(IntroPlayer);IntroSound->RegisterComponent();if(GConfig && !GGameUserSettingsIni.IsEmpty()){
            GConfig->GetInt(TEXT("Lobo.IntroAudio"),TEXT("VolumePercent"),IntroVolumePercent,GGameUserSettingsIni);
        }
        IntroVolumePercent=FMath::Clamp(IntroVolumePercent,0,100);
        IntroSound->SetVolumeMultiplier(IntroVolumePercent/100.f);
        FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this,&AProbeArenaHUD::IntroDeactivate);
        FCoreDelegates::ApplicationHasReactivatedDelegate.AddUObject(this,&AProbeArenaHUD::IntroReactivate);
        IntroActive=true;IntroStarted=FPlatformTime::Seconds();IntroHold=-1;Pointer.cancel_until_release();
#if PLATFORM_ANDROID
        RestoreHub3DCamera();
        IntroAndroidOrientation=Orientation::Portrait;
        IntroRotationStarted=IntroStarted;
        UpdateMobileOrientation();
#endif
        if(!IntroPlayer->OpenFile(path)){IntroFlow.fail(IntroTicket,MediaFailure::OpenFailed);}
    }catch(const std::exception&){StopIntro();Message=TEXT("Abertura indisponível; hub preservado.");OpenInfo(TEXT("Mídia local"),{"Abertura indisponivel. Confira os arquivos locais; o hub continua acessivel."});}
}
void AProbeArenaHUD::IntroDeactivate(){if(IntroFlow.state()==MediaState::Playing){UE_LOG(LogTemp,Display,TEXT("INTRO_BACKGROUND_PAUSE ticket=%llu"),IntroTicket);}IntroFlow.background(true);IntroHold=-1;if(IntroPlayer){IntroPlayer->Pause();}}
void AProbeArenaHUD::IntroReactivate(){IntroFlow.background(false);}
void AProbeArenaHUD::IntroEnded(){IntroFlow.ended(IntroTicket);}
void AProbeArenaHUD::StopIntro(){
    FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);FCoreDelegates::ApplicationHasReactivatedDelegate.RemoveAll(this);
    if(IntroPlayer){IntroPlayer->OnEndReached.RemoveAll(this);IntroPlayer->Close();}
    if(IntroSound){IntroSound->SetMediaPlayer(nullptr);IntroSound->DestroyComponent();}
    if(IntroTexture){IntroTexture->SetMediaPlayer(nullptr);}
#if PLATFORM_ANDROID
    if(IntroActive){
        HubView=HubView::Focused;
        UpdateMobileOrientation();
        if(!IsActorBeingDestroyed()){SavePresentationPreferences();}
    }
    IntroAndroidOrientation=Orientation::Keep;
#endif
    IntroSound=nullptr;IntroTexture=nullptr;IntroPlayer=nullptr;IntroActive=false;IntroHold=-1;IntroFlow.cancel();IntroStartGate.reset();
}
namespace {
constexpr TCHAR CombatAudioSection[]=TEXT("Lobo.CombatAudio");
FString CombatAudioPath(){
#if PLATFORM_ANDROID
    const FString appData=FPaths::ProjectPersistentDownloadDir();
    if(!appData.IsEmpty()){return appData/TEXT("Presentation/combat-audio-v1.ini");}
#endif
    return FPaths::ProjectSavedDir()/TEXT("Presentation/combat-audio-v1.ini");
}
constexpr float KouryshuuBaseVolume=0.24f;
constexpr float KouryshuuDuckVolume=0.36f;
}

float AProbeArenaHUD::CombatAudioGain(int32 channel) const {
    return CombatAudioMuted?0.f:CombatMasterVolume*channel/10000.f;
}

float AProbeArenaHUD::CombatMusicGain() const{
    return CombatAudioGain(CombatMusicVolume)*(CombatMusicVolume/100.f);
}
void AProbeArenaHUD::LoadCombatAudioPreferences(){
    const FString path=CombatAudioPath();
    if(IFileManager::Get().FileExists(*path)){
        FConfigFile config;
        config.Read(path);
        config.GetInt(CombatAudioSection,TEXT("Master"),CombatMasterVolume);
        config.GetInt(CombatAudioSection,TEXT("Music"),CombatMusicVolume);
        config.GetInt(CombatAudioSection,TEXT("Effects"),CombatEffectsVolume);
        config.GetBool(CombatAudioSection,TEXT("Muted"),CombatAudioMuted);
    }else if(GConfig && !GGameUserSettingsIni.IsEmpty()){
        GConfig->GetInt(CombatAudioSection,TEXT("Master"),CombatMasterVolume,GGameUserSettingsIni);
        GConfig->GetInt(CombatAudioSection,TEXT("Music"),CombatMusicVolume,GGameUserSettingsIni);
        GConfig->GetInt(CombatAudioSection,TEXT("Effects"),CombatEffectsVolume,GGameUserSettingsIni);
        GConfig->GetBool(CombatAudioSection,TEXT("Muted"),CombatAudioMuted,GGameUserSettingsIni);
    }
    CombatMasterVolume=FMath::Clamp(CombatMasterVolume,0,100);
    CombatMusicVolume=FMath::Clamp(CombatMusicVolume,0,100);
    CombatEffectsVolume=FMath::Clamp(CombatEffectsVolume,0,100);
    UE_LOG(LogTemp,Display,TEXT("COMBAT_AUDIO_LOADED master=%d music=%d effects=%d muted=%d"),CombatMasterVolume,CombatMusicVolume,CombatEffectsVolume,CombatAudioMuted);
}

void AProbeArenaHUD::SaveCombatAudioPreferences(){
    if(KouryshuuMusic){KouryshuuMusic->SetVolumeMultiplier(KouryshuuBaseVolume*CombatMusicGain()*KouryshuuDuckingGain);}
    const FString path=CombatAudioPath();
    const FString temporary=path+TEXT(".tmp");
    const FString contents=FString::Printf(TEXT("[%s]\nMaster=%d\nMusic=%d\nEffects=%d\nMuted=%s\n"),
        CombatAudioSection,CombatMasterVolume,CombatMusicVolume,CombatEffectsVolume,CombatAudioMuted?TEXT("True"):TEXT("False"));
    auto& files=IFileManager::Get();
    files.MakeDirectory(*FPaths::GetPath(path),true);
    if(!FFileHelper::SaveStringToFile(contents,*temporary,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){
        UE_LOG(LogTemp,Warning,TEXT("COMBAT_AUDIO_SAVE_FAILED write"));
        return;
    }
    if(!files.Move(*path,*temporary,true)){
        UE_LOG(LogTemp,Warning,TEXT("COMBAT_AUDIO_SAVE_FAILED move"));
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("COMBAT_AUDIO_SAVED music_gain=%.3f effects_gain=%.3f"),CombatMusicGain(),CombatAudioGain(CombatEffectsVolume));
}

void AProbeArenaHUD::PlayCombatImpactSound(){
    const float gain=CombatAudioGain(CombatEffectsVolume);
    if(gain<=0.f){return;}
    // Reuse the local CC0 transient instead of relying on an uncooked engine test tone.
    if(auto* impact=LoadObject<USoundBase>(nullptr,TEXT("/Game/Characters/Lobo/Jovem/S_BolaChute.S_BolaChute"))){
        UGameplayStatics::PlaySound2D(this,impact,0.92f*gain,0.82f);
        UE_LOG(LogTemp,Verbose,TEXT("COMBAT_IMPACT gain=%.2f"),gain);
        if(KouryshuuMusic && CombatMusicGain()>0.f){
            KouryshuuDuckingUntil=GetWorld()->GetTimeSeconds()+0.34;
            KouryshuuDuckingGain=KouryshuuDuckVolume;
            KouryshuuMusic->SetVolumeMultiplier(KouryshuuBaseVolume*CombatMusicGain()*KouryshuuDuckingGain);
            UE_LOG(LogTemp,VeryVerbose,TEXT("KOURYSHUU_MUSIC_DUCK"));
        }
    }
}

void AProbeArenaHUD::DrawCombatAudioOptions(){
    const auto frame=plan_hub_frame({static_cast<uint32>(Canvas->SizeX),static_cast<uint32>(FMath::Max(400,Canvas->SizeY))},0,HubInsets);
    if(PlayerOwner->WasInputKeyJustPressed(EKeys::Escape) || Flow.screen()!=UiScreen::Arena){
        CombatAudioOptions=false;Pointer.cancel_until_release();return;
    }
    if(!frame){return;}
    const float width=FMath::Min(440.0,frame->safe.width-24.0);
    constexpr float height=348.f, touch=48.f;
    const float x=frame->safe.x+(frame->safe.width-width)*0.5;
    const float y=frame->safe.y+(frame->safe.height-height)*0.5;
    DrawRect(FLinearColor(0.022f,0.046f,0.073f,0.97f),x,y,width,height);
    DrawRect(HubCyan,x,y,width,2.f);
    DrawText(TEXT("Áudio de combate"),FColor::White,x+16,y+12,HubBodyFont);
    const auto button=[&](float bx,float by,float bw,const FString& label){
        const Rect rect{bx,by,bw,touch};
        const bool over=contains(rect,Input.x,Input.y);
        DrawRect(over?FLinearColor(0.14f,0.32f,0.39f):FLinearColor(0.08f,0.20f,0.32f),bx,by,bw,touch);
        DrawText(label,FColor::White,bx+12,by+14,HubBodyFont,0.8f);
        return pointer_clicked(Input,rect);
    };
    const auto row=[&](const TCHAR* label,int32& volume,float top){
        DrawText(FString::Printf(TEXT("%s  %d%%"),label,volume),FColor::White,x+16,top+14,HubBodyFont,0.85f);
        int32 delta=0;
        if(button(x+width-116.f,top,48.f,TEXT("−"))){delta=-10;}
        if(button(x+width-62.f,top,48.f,TEXT("+"))){delta=10;}
        const auto changed=FMath::Clamp(volume+delta,0,100);
        if(changed!=volume){volume=changed;SaveCombatAudioPreferences();}
    };
    row(TEXT("Geral"),CombatMasterVolume,y+46);
    row(TEXT("Música"),CombatMusicVolume,y+101);
    row(TEXT("Efeitos"),CombatEffectsVolume,y+156);
    if(button(x+14,y+211,width-28.f,CombatAudioMuted?TEXT("Mudo: ligado"):TEXT("Mudo: desligado"))){
        CombatAudioMuted=!CombatAudioMuted;
        SaveCombatAudioPreferences();
    }
    const float half=(width-34.f)*0.5f;
    if(button(x+14,y+272,half,TEXT("Testar efeito"))){PlayCombatImpactSound();}
    if(button(x+20+half,y+272,half,TEXT("Voltar"))){CombatAudioOptions=false;Pointer.cancel_until_release();}
}

void AProbeArenaHUD::UpdateKouryshuuMusic(){
    const auto screen=Flow.screen();
    const bool paused=screen==UiScreen::Pause || screen==UiScreen::AbandonConfirm;
    if(!IsKouryshuuScore() || (screen!=UiScreen::Arena && !paused)){
        StopKouryshuuMusic(true);
        return;
    }
    if(!KouryshuuMusicRequested && !paused){
        KouryshuuMusicRequested=true;
        auto* track=LoadObject<USoundWave>(nullptr,TEXT("/Game/Audio/Battle/spookloopable.spookloopable"));
        if(track){
            track->bLooping=true;
            track->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
            KouryshuuMusic=UGameplayStatics::CreateSound2D(this,track,KouryshuuBaseVolume*CombatMusicGain(),1.f,0.f,nullptr,false,false);
        }
        if(KouryshuuMusic){
            KouryshuuMusic->FadeIn(0.70f,1.f,0.f,EAudioFaderCurve::SCurve);
            UE_LOG(LogTemp,Display,TEXT("KOURYSHUU_MUSIC_START loop=1 duration=%.2f fade_in=0.70"),track->Duration);
        }else{UE_LOG(LogTemp,Warning,TEXT("KOURYSHUU_MUSIC_UNAVAILABLE"));}
    }
    if(KouryshuuMusic){
        KouryshuuMusic->SetPaused(paused);
        if(!paused){
            const bool ducking=GetWorld()->GetTimeSeconds()<KouryshuuDuckingUntil;
            const float target=ducking?KouryshuuDuckVolume:1.f;
            const float step=FMath::Min(GetWorld()->GetDeltaSeconds(),0.1f);
            const float next=FMath::FInterpConstantTo(KouryshuuDuckingGain,target,step,ducking?8.f:1.6f);
            if(next!=KouryshuuDuckingGain){
                KouryshuuDuckingGain=next;
                KouryshuuMusic->SetVolumeMultiplier(KouryshuuBaseVolume*CombatMusicGain()*next);
            }
        }
    }
}
void AProbeArenaHUD::StopKouryshuuMusic(bool fade){
    if(KouryshuuMusic){
        auto* music=KouryshuuMusic.Get();
        KouryshuuMusic=nullptr;
        const bool audible=CombatMusicGain()>0.f &&
            music->GetPlayState()!=EAudioComponentPlayState::Paused && music->IsPlaying();
        if(fade && audible){
            music->bAutoDestroy=true;
            music->FadeOut(0.50f,0.f,EAudioFaderCurve::SCurve);
            UE_LOG(LogTemp,Display,TEXT("KOURYSHUU_MUSIC_FADE_OUT duration=0.50"));
        }else{
            music->Stop();
            music->DestroyComponent();
            UE_LOG(LogTemp,Display,TEXT("KOURYSHUU_MUSIC_STOP"));
        }
    }
    KouryshuuMusicRequested=false;
    KouryshuuDuckingGain=1.f;
    KouryshuuDuckingUntil=0;
}
void AProbeArenaHUD::EndPlay(const EEndPlayReason::Type reason){
    CloseBossGallery();
    StopKouryshuuMusic();
    if(HubNavigationWidget){HubNavigationWidget->RemoveFromParent();}
    HideBattleBackdrop();
    if(BattleBackdrop){BattleBackdrop->GetOwner()->Destroy();}CloseStoryVideo(false);CloseLocalTextOverlay(false);CloseAtlasGallery();StopRhythmAudio();DestroyTargetMarker();StopIntro();Super::EndPlay(reason);}
void AProbeArenaHUD::DrawIntro(){
    const double now=FPlatformTime::Seconds();
    const bool focused=InputWindowActive;
    if(!focused){IntroDeactivate();}else{IntroReactivate();}
    if(IntroPlayer && IntroPlayer->HasError()){IntroFlow.fail(IntroTicket,MediaFailure::DecodeFailed);}
    if(IntroFlow.state()==MediaState::Preparing){
        if(now-IntroStarted>15){IntroFlow.fail(IntroTicket,MediaFailure::Timeout);}
        else if(IntroPlayer && IntroPlayer->IsReady()){
            const bool orientationSettled=IntroAndroidOrientation==Orientation::Keep ||
                (IntroAndroidOrientation==Orientation::Landscape?Canvas->SizeX>Canvas->SizeY:Canvas->SizeY>=Canvas->SizeX);
            // Fit into the available surface if the OS declines to rotate.
            if(!orientationSettled && now-IntroRotationStarted<3.0){return;}
            // Ready is not proof of playback. Keep preparing while asynchronous Play settles.
            if(IntroPlayer->IsPlaying() || !focused){
                IntroFlow.prepared(IntroTicket);
                UE_LOG(LogTemp,Display,TEXT("INTRO_PREPARED ticket=%llu state=%d attempts=%u"),IntroTicket,static_cast<int32>(IntroFlow.state()),IntroStartGate.attempts());
            }else if(IntroStartGate.should_request(IntroFlow.state(),true,false,focused,now)){
                const bool accepted=IntroPlayer->Play();
                UE_LOG(LogTemp,Display,TEXT("INTRO_START_REQUEST ticket=%llu attempt=%u accepted=%d"),IntroTicket,IntroStartGate.attempts(),accepted?1:0);
            }
        }
    }
    if(IntroFlow.return_to_hub()){
        UE_LOG(LogTemp,Display,TEXT("INTRO_TERMINAL ticket=%llu state=%d failure=%d"),IntroTicket,static_cast<int32>(IntroFlow.state()),static_cast<int32>(IntroFlow.failure()));
        const bool seen=IntroFlow.watched();const bool failed=IntroFlow.state()==MediaState::Failed;
        if(seen){IFileManager::Get().MakeDirectory(*FPaths::GetPath(IntroWatchPath),true);if(!FFileHelper::SaveStringToFile(IntroWatchToken,*IntroWatchPath,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){Message=TEXT("Vídeo visto; não foi possível salvar essa preferência.");}}
        StopIntro();
        Flow=ScreenFlow(UiScreen::Hub);
        Input={};
        Pointer.cancel_until_release();
        UE_LOG(LogTemp,Display,TEXT("INTRO_TO_HUB canvas=%dx%d"),Canvas->SizeX,Canvas->SizeY);
        DrawHub();
        if(failed){OpenInfo(TEXT("Mídia local"),{"Nao foi possivel reproduzir a abertura. Retorno seguro ao hub; video nao marcado como assistido."});}return;
    }
    DrawRect(FLinearColor(0.004f,0.005f,0.01f),0,0,Canvas->SizeX,Canvas->SizeY);
    const PixelSize viewport{static_cast<uint32>(Canvas->SizeX),static_cast<uint32>(Canvas->SizeY)};
    if (const auto plan=IntroFlow.layout(viewport,Device::Desktop,false); plan && IntroTexture) {
        const auto& content=plan->content;
        if (viewport.height>viewport.width && content.width>0 && content.height>0) {
            const double scale=FMath::Max(viewport.width/content.width,viewport.height/content.height);
            const float uWidth=viewport.width/(content.width*scale);
            const float vHeight=viewport.height/(content.height*scale);
            DrawTexture(IntroTexture,0,0,viewport.width,viewport.height,
                (1.f-uWidth)*0.5f,(1.f-vHeight)*0.5f,uWidth,vHeight,FLinearColor::White,BLEND_Opaque);
        } else {
            DrawTexture(IntroTexture,content.x,content.y,content.width,content.height,
                0,0,1,1,FLinearColor::White,BLEND_Opaque);
        }
    }
    const double margin=16;Rect skip{Canvas->SizeX-196.0-HubInsets.right,margin+HubInsets.top,180,48};
    const bool skipHovered=focused && contains(skip,Input.x,Input.y);
    DrawRect(skipHovered?FLinearColor(0.35f,0.22f,0.07f,0.95f):HubPanel,static_cast<float>(skip.x),static_cast<float>(skip.y),180,48);DrawText(IntroFlow.watched()?TEXT("Pular"):TEXT("Segure para pular"),FColor::White,static_cast<float>(skip.x+8),static_cast<float>(skip.y+10),HubBodyFont,0.8f);
    const double volumeX=margin+HubInsets.left;
    const double volumeY=skip.y+skip.height+8;
    const Rect quieter{volumeX,volumeY,46,44};
    const Rect louder{volumeX+142,volumeY,46,44};
    const auto volumeButton=[&](const Rect& rect,const TCHAR* label,bool enabled){
        const bool hover=enabled && focused && contains(rect,Input.x,Input.y);
        DrawRect(hover?FLinearColor(0.35f,0.22f,0.07f,0.95f):HubPanel,rect.x,rect.y,rect.width,rect.height);
        DrawText(label,enabled?FColor::White:FColor(150,150,150),rect.x+16,rect.y+8,HubBodyFont);
        return enabled && pointer_clicked(Input,rect);
    };
    DrawRect(HubPanel,volumeX+46,volumeY,96,44);
    DrawText(FString::Printf(TEXT("Som %d%%"),IntroVolumePercent),FColor::White,volumeX+51,volumeY+10,HubBodyFont,0.72f);
    const bool lower=volumeButton(quieter,TEXT("-"),IntroVolumePercent>0);
    const bool raise=volumeButton(louder,TEXT("+"),IntroVolumePercent<100);
    if(lower || raise){
        IntroVolumePercent=FMath::Clamp(IntroVolumePercent+(lower?-10:10),0,100);
        if(IntroSound){IntroSound->SetVolumeMultiplier(IntroVolumePercent/100.f);}
        if(GConfig && !GGameUserSettingsIni.IsEmpty()){
            GConfig->SetInt(TEXT("Lobo.IntroAudio"),TEXT("VolumePercent"),IntroVolumePercent,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
        Pointer.cancel_until_release();return;
    }
    const Rect volumeControls{volumeX,volumeY,188,44};
    const bool key=PlayerOwner->IsInputKeyDown(EKeys::Escape) || PlayerOwner->IsInputKeyDown(EKeys::SpaceBar);
    const bool held=focused && (key || (Input.down && contains(skip,Input.x,Input.y) && contains(skip,Input.origin_x,Input.origin_y)));
    if(held){if(IntroHold<0){IntroHold=now;}IntroFlow.skip(static_cast<uint64>((now-IntroHold)*1000));}else{IntroHold=-1;}
    if(IntroFlow.watched() && pointer_clicked(Input,skip)){IntroFlow.skip(0);}
    if(held && !IntroFlow.watched()){const float progress=static_cast<float>(FMath::Clamp((now-IntroHold)/0.8,0.0,1.0));DrawRect(FLinearColor(0.96f,0.62f,0.04f),static_cast<float>(skip.x),static_cast<float>(skip.y+43),180*progress,5);}
    if(IntroFlow.state()==MediaState::Paused){DrawText(TEXT("Toque para continuar"),FColor::White,volumeX,volumeY+54,HubBodyFont);if(focused && Input.tap && !contains(skip,Input.x,Input.y) && !contains(volumeControls,Input.x,Input.y) && IntroFlow.resume() && !IntroPlayer->Play()){IntroFlow.fail(IntroTicket,MediaFailure::OpenFailed);}}
    if(IntroFlow.state()==MediaState::Preparing){DrawText(TEXT("Preparando vídeo local..."),FColor::White,volumeX,volumeY+54,HubBodyFont);}
}
