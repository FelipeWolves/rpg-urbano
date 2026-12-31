#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GameFramework/GameModeBase.h"
#include "rpg/atlas.hpp"
#include "rpg/hunt_qa.hpp"
#include "rpg/battle_presentation.hpp"
#include "rpg/pve_visual.hpp"
#include "rpg/tutorial.hpp"
#include <array>
#include "rpg/startup_presentation.hpp"
#include "rpg/hub_style.hpp"
#include "ProbeHubZoom.h"
#include "ProbeHubWalk.h"
#include "ProbeHubFollow.h"
#include "ProbeHubViews.h"
#include "ProbePlazaWeather.h"
#include "ProbeBattleDraft.h"
#include "ProbeArena.generated.h"
UCLASS()
class RPGENGINEPROBE_API AProbeArenaHUD : public AHUD
{
    GENERATED_BODY()
public:
    AProbeArenaHUD();
    virtual void DrawHUD() override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type reason) override;
private:
    rpg::presentation::VisualSession Session;
    std::unique_ptr<rpg::presentation::TutorialSession> Tutorial;
    rpg::presentation::ClassicSearchSession Search;
    bool TutorialActive=false,SearchActive=false;
    rpg::presentation::TutorialCompletion TutorialCompleted;FString TutorialSaveStatus;
    void LoadTutorialProgress();
    bool StartStandardTutorial(bool ballStory=false);
    void DrawTutorialInventory(bool fromTutorial);
    bool SaveStormSealEquipment(bool equip);
    void RunBallStorySmoke(bool reopen);
    bool TutorialInventoryOpen=false;
    bool StormSealEquipped=false;
    bool StormSealSaveReadable=true;
    int32 TutorialInventoryPage=0;
    FString TutorialInventoryStatus;
    TArray<FString> StandardEquipmentLines;
    int32 SealBaseHP=0,SealBoostHP=0;
    void PrepareInventoryView();
    void RecordTutorialCompletion(bool classic);
    UPROPERTY(Transient) TMap<FString,TObjectPtr<UTexture2D>> UiTextures;
    UPROPERTY(Transient) TObjectPtr<UFont> HubLabelFont=nullptr;
    TMap<FString,float> HubLabelHover;
    TMap<FString,FVector4> LabelGlowGeometry;
    TMap<FString,FString> LabelGlowText;
    void LoadUiResources();
    UTexture2D* UiTexture(const FString& id)const;
    void DrawTutorialLesson();
    void DrawClassicSearch();
    rpg::presentation::ActionFeedback LastActionFeedback;
    bool HasActionFeedback=false;double VigilFlashUntil=0;FString VigilFlashActor;
    void ShowActionFeedback(const rpg::presentation::VisualResult& result);
    std::array<std::unique_ptr<rpg::presentation::SharedVisualSession>,2> SharedLabs;
    bool SharedActive=false,SharedGlobalSpecial=false;
    rpg::presentation::SharedVisualSession* ActiveShared(){return SharedLabs[SharedGlobalSpecial?1:0].get();}
    const rpg::presentation::SharedVisualSession* ActiveShared()const{return SharedLabs[SharedGlobalSpecial?1:0].get();}
    std::vector<std::string> ActiveTargets(const rpg::presentation::VisualState& view,std::uint32_t slot)const{return SharedActive?ActiveShared()->targets(slot):rpg::presentation::target_candidates(view,slot);}
    std::array<std::unique_ptr<rpg::presentation::PveVisualSession>,4> PveLabs;
    std::unique_ptr<rpg::presentation::PveVisualSession> StoryQaBattle,PubQaBattle;
    rpg::hunt::QaBoard PubBoard;
    std::optional<std::size_t> PubSelection;
    bool PubQaOpen=false,PubBoardOpen=false,Pub3DEnabled=false;
    int32 PubPreview=INDEX_NONE;
    bool PubPanoramaChecked=false,PubFocusInitialized=false;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> PubPanorama;
    rpg::presentation::HubArea PubArea=rpg::presentation::HubArea::Center;
    rpg::presentation::HubView PubView=rpg::presentation::HubView::Auto;
    double PubFocusX=0;
    float PubLinkHover[3]={};
    bool GamesOpen=false,TrackPuzzleOpen=false,PicturePuzzleOpen=false,FusionOpen=false,SnakeOpen=false,RhythmOpen=false;
    struct RhythmChartNote { double time; int32 lane; };
    TArray<RhythmChartNote> RhythmChart;
    bool LoadRhythmChart();
    FString RhythmAudioFile;
    UPROPERTY(Transient) TObjectPtr<class UMediaPlayer> RhythmPlayer;
    UPROPERTY(Transient) TObjectPtr<class UMediaSoundComponent> RhythmSound;
    bool RhythmMediaStarted=false;
    double RhythmMediaRequested=0;
    bool StartRhythmAudio();
    void StopRhythmAudio();
    double RhythmStart=0;
    int32 RhythmNote=0,RhythmHits=0;
    bool RhythmRunning=false;
    int32 RhythmPointerLane=INDEX_NONE;
    bool RhythmPointerConsumed=false;
    FString RhythmFeedback;
    void DrawRhythm(const rpg::presentation::Rect& safe);
    TArray<FIntPoint> SnakeBody;
    FIntPoint SnakeDirection{1,0},SnakeFood{7,4};
    double SnakeNextStep=0;
    bool SnakeRunning=false,SnakeEnded=false;
    void ResetSnake();
    void DrawSnake(const rpg::presentation::Rect& safe);
    std::array<int32,16> FusionPieces{};
    int32 FusionSelection=INDEX_NONE;
    std::array<int32,9> PicturePieces{};
    int32 PictureSelection=INDEX_NONE;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> PicturePuzzleArt;
    uint8 TrackTurns[5]={1,1,1,1,1};
    void DrawGames(const rpg::presentation::Rect& safe);
    void BackFromGames();
    bool PubHistoryOpen=false,PubHistoryLoaded=false;
    int32 PubHistoryPage=0,PubHistoryDetailPage=0;
    int32 PubHistoryHuntFilter=0,PubHistoryOutcomeFilter=0,PubHistoryEntry=INDEX_NONE;
    TArray<FString> PubHistory;
    void LoadPubHistory();
    void RecordPubAttempt(std::size_t contract,const TCHAR* result,bool receipt);
    int32 PubDetailPage=0;
    FString PubStatus;
    void DrawPubQa(const rpg::presentation::Rect& safe);
    void BackFromPubQa();
    rpg::presentation::StoryProgress StoryQaProgress;
    rpg::presentation::StoryLine StoryQaLine=rpg::presentation::StoryLine::Luminous;
    std::optional<std::size_t> StoryQaSelection;
    bool StoryQaOpen=false,StoryQaLoaded=false;
    enum class AtlasQaTab { Catalog, Correlations, Receipts };
    AtlasQaTab AtlasTab=AtlasQaTab::Catalog;
    rpg::atlas::QaProgress AtlasProgress;
    std::optional<std::size_t> AtlasSelection;
    int32 AtlasDetailPage=0;
    bool AtlasQaOpen=false,LibraryAtlasOpen=false;
    bool Library3DEnabled=false;
    UPROPERTY(Transient) TObjectPtr<class ACameraActor> InteriorCamera;
    UPROPERTY(Transient) TObjectPtr<AActor> InteriorPreviousCamera;
    bool SceneFogHidden=false;
    TArray<TWeakObjectPtr<class UExponentialHeightFogComponent>> HiddenSceneFog;
    void SetSceneFogHidden(bool hidden);
    bool LibraryInteriorBuilt=false,PubInteriorBuilt=false;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> LibraryGlassTint;
    UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> LibrarySkylight;
    UPROPERTY(Transient) TObjectPtr<class UInstancedStaticMeshComponent> LibraryRainOnGlass;
    void UpdateLibraryAtmosphere(double delta);
    bool UpdateInteriorCamera(bool pub,bool focused,int32 area,double drag,double delta);
    void RestoreInteriorCamera();
    bool LibraryPanoramaChecked=false,LibraryFocusInitialized=false;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> LibraryPanorama;
    rpg::presentation::HubArea LibraryArea=rpg::presentation::HubArea::Center;
    rpg::presentation::HubView LibraryView=rpg::presentation::HubView::Auto;
    double LibraryFocusX=0;
    float LibraryLinkHover[3]={};
    void DrawInteriorPanorama(const rpg::presentation::Rect& safe,rpg::presentation::Device device,bool pub);
    bool LibraryBooksOpen=false,StoryQaFromLibrary=false;
    int32 LibraryFirstBook=0;
    int32 LibraryOutgoingFirst=0;
    double LibraryTransitionStart=-1.0;
    double LibrarySlideOffset=0.0;
    unsigned LibrarySelectedBook=1;
    bool LibraryBackgroundChecked[2]={};
    UPROPERTY(Transient) TObjectPtr<UTexture2D> LibraryDesktopBackground;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> LibraryMobileBackground;
    void DrawLibraryBooks(const rpg::presentation::Rect& safe,bool mobile);
    UTexture2D* LoadStoryDisplayCover(unsigned book);
    void DrawAtlasQa(const rpg::presentation::Rect& safe);
    void BackFromAtlasQa();
    void DrawAtlasGallery(const rpg::presentation::Rect& safe);
    void CloseAtlasGallery();
    UPROPERTY(Transient) TObjectPtr<class ASceneCapture2D> AtlasGalleryCamera;
    UPROPERTY(Transient) TObjectPtr<class ASkeletalMeshActor> AtlasGalleryWolf;
    UPROPERTY(Transient) TObjectPtr<class UTextureRenderTarget2D> AtlasGalleryRender;
    bool AtlasGalleryClassic=false;
    bool AtlasGalleryOpen=false,AtlasGalleryMaximum=false,AtlasGalleryDragging=false;
    int32 AtlasGalleryCharacter=0;
    int32 AtlasGalleryVariant=0;
    UPROPERTY(Transient) TArray<TObjectPtr<class UAnimSequence>> JackkyClips;
    bool JackkyLoadAttempted=false;
    double AtlasStrideStart=-1;
    bool AtlasGalleryAlternateGesture=false;
    double AtlasGalleryGestureUntil=0;
    FVector AtlasGalleryHorizontalPivot=FVector::ZeroVector;
    float AtlasGalleryYaw=0,AtlasGalleryDragYaw=0;
    double AtlasGalleryNextCapture=0,AtlasGalleryAnimationEnd=0;
    FString StoryQaStatus;
    void DrawStoryQa(const rpg::presentation::Rect& safe);
    void OpenStoryVideo(const FString& videoId);
    FString FindStoryPreview(std::string_view id,bool phase=false);
    bool StoryPreviewCatalogLoaded=false;
    TMap<FString,FString> StoryChapterPreviews,StoryPilotPhasePreviews;
    void CloseStoryVideo(bool restoreFocus=true);
    FReply OnStoryVideoCloseClicked();
    TSharedPtr<class SWidget> StoryVideoOverlay;
    void DrawStoryShelf(const rpg::presentation::Rect& safe);
    bool OpenBallStoryScene(bool onField=false);
    void DrawBallStoryScene(const rpg::presentation::Rect& safe);
    void DrawBallStoryMap(const rpg::presentation::Rect& safe);
    void LoadBallStoryProgress();
    bool CompleteBallStoryStage(int32 stage);
    bool ResetBallStoryPath();
    bool BallStoryResetOpen=false;
    int32 BallStoryCompleted=0;
    bool BallStorySaveReadable=true, BallStoryBattleActive=false;
    FString BallStoryStatus;
    struct StoryPortraitRegion
    {
        FVector2D Center, Radius, Amplitude;
        double Frequency=1.0, Phase=0.0;
    };
    struct StoryPortrait
    {
        FString Image, Fallback, Motion;
        TArray<FString> Speakers;
        TMap<FString,FString> Expressions;
        TArray<StoryPortraitRegion> Regions;
        FVector4 FaceRect=FVector4(0,0,0,0);
    };
    void LoadStoryPortraits(const FString& presentation);
    void LoadStoryPortraitArt(const FString& actor);
    bool DrawStoryPortrait(const rpg::presentation::Rect& safe,bool portrait,double panelY);
    TMap<FString,StoryPortrait> StoryPortraits;
    struct BallStoryLine { FString Speaker, Text, Expression, Cue, Actor; };
    TArray<BallStoryLine> BallStoryLines;
    FString BallStoryTitle;
    int32 BallStoryIndex=INDEX_NONE;
    double BallStorySceneStartedAt=0.0;
    double BallStoryLineStartedAt=0.0;
    double BallStoryPortraitStartedAt=0.0;
    bool BallStoryOnField=false;
    UPROPERTY(Transient) TMap<FString,TObjectPtr<UTexture2D>> BallStoryArt;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> BallStoryElementalArt;
    double BallStoryHitAt=-1, BallStoryGuardAt=-1, BallStoryHealAt=-1;
    void BackFromStoryQa();
    struct StoryCatalogQaPhase { FString id,title; rpg::presentation::PveLabKind encounter; };
    TArray<StoryCatalogQaPhase> StoryCatalogQaPhases;
    TSet<FString> StoryCatalogQaCompleted;
    bool StoryCatalogQaOpen=false,StoryCatalogQaSaveReadable=true;
    int32 StoryCatalogQaActive=INDEX_NONE,StoryCatalogQaPage=0;
    FString StoryCatalogQaStatus;
    void OpenStoryCatalogQa();
    void StartStoryCatalogQa(int32 index);
    void CompleteStoryCatalogQa();
    TArray<FString> StoryShelfPhaseDetails;
    void LoadStoryPhasePlan(const rpg::presentation::StoryChapter& chapter);
    bool StoryArchiveOpen=false,StoryArchiveDedicated=false;
    unsigned StoryArchiveVolume=0;
    int32 StoryArchivePage=0;
    FString StoryArchiveQuery;
    TSharedPtr<class SWidget> LocalTextOverlay;
    void DrawStoryArchive(const rpg::presentation::Rect& safe);
    void OpenStorySearch();
    void CloseLocalTextOverlay(bool restoreFocus=true);
    void OpenEquipmentCatalog(bool classic);
    unsigned StoryShelfBook=0;
    int32 StoryShelfFirst=0,StoryShelfDetailPage=0;
    std::optional<std::size_t> StoryShelfChapter;
    bool StoryQaPilotOpen=false,StoryQaFromTerminal=false,StoryCoverPanelOpen=false;
    rpg::presentation::LiteraryCoverQa StoryCoverQa;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> StoryPhysicalCover;
    bool StoryPhysicalCoverChecked=false,LiteraryQaReadFailed=false;
    FString LiteraryQaStatus;
    bool SaveLiteraryQaProgress(const rpg::presentation::LiteraryCoverQa&,const rpg::atlas::QaProgress&);
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> StoryShelfCovers;
    std::array<bool,5> StoryShelfCoverChecked{};
    UTexture2D* LoadStoryAuthorCover(unsigned book);
    void RecordStoryNode(std::size_t node,unsigned stars);
    void LoadStoryQaProgress();
    void GrantStoryQaLiteraryItem();
    std::array<std::unique_ptr<rpg::presentation::SequentialVisualSession>,2> SequenceLabs;
    bool SequenceActive=false,SequencePhased=true;
    int32 SequenceGeometryIndex=-1;
    rpg::presentation::SequentialVisualSession* ActiveSequence(){return SequenceLabs[SequencePhased?1:0].get();}
    const rpg::presentation::SequentialVisualSession* ActiveSequence()const{return SequenceLabs[SequencePhased?1:0].get();}
    std::unique_ptr<rpg::presentation::WaveVisualSession> Waves;
    bool PveActive=false,WavesActive=false;
    FString DraftTitle;
    double AtbFrameTime=-1,AtbCarry=0;
    bool RitualFormationMenu=false;
    FString RitualFormationStatus;
    std::array<std::vector<std::string>,3> RitualFormations;
    std::unique_ptr<rpg::presentation::PveVisualSession> RitualFormationBattle;
    rpg::presentation::PveLabKind SelectedPveLab=rpg::presentation::PveLabKind::Ritual;
    int32 WaveGeometryIndex=-1;
    UPROPERTY(Transient) TObjectPtr<class UAudioComponent> KouryshuuMusic;
    bool KouryshuuMusicRequested=false;
    double KouryshuuDuckingUntil=0;
    float KouryshuuDuckingGain=1.f;
    bool CombatAudioOptions=false,CombatAudioMuted=false;
    int32 CombatMasterVolume=100,CombatMusicVolume=100,CombatEffectsVolume=100;
    float CombatAudioGain(int32 channel) const;
    void LoadCombatAudioPreferences();
    float CombatMusicGain() const;
    void SaveCombatAudioPreferences();
    void DrawCombatAudioOptions();
    void PlayCombatImpactSound();
    void UpdateKouryshuuMusic();
    void StopKouryshuuMusic(bool fade=false);
    bool IsKouryshuuScore() const {
        return PveActive && SelectedPveLab==rpg::presentation::PveLabKind::Score &&
            !PubQaBattle && !StoryQaBattle && !RitualFormationBattle;
    }
    FString BattleFighterName(const std::string& id) const;
    rpg::presentation::PveVisualSession* ActivePve(){return PubQaBattle?PubQaBattle.get():StoryQaBattle?StoryQaBattle.get():RitualFormationBattle?RitualFormationBattle.get():PveLabs[static_cast<std::size_t>(SelectedPveLab)].get();}
    const rpg::presentation::PveVisualSession* ActivePve()const{return PubQaBattle?PubQaBattle.get():StoryQaBattle?StoryQaBattle.get():RitualFormationBattle?RitualFormationBattle.get():PveLabs[static_cast<std::size_t>(SelectedPveLab)].get();}
    rpg::presentation::VisualState ActiveState()const{return TutorialActive?Tutorial->state():SharedActive?ActiveShared()->state():SequenceActive?ActiveSequence()->state():WavesActive?Waves->state():PveActive?ActivePve()->state():Session.state();}
    bool ActiveFinished()const{return TutorialActive?Tutorial->finished():SharedActive?ActiveShared()->finished():SequenceActive?ActiveSequence()->finished():WavesActive?Waves->finished():PveActive?ActivePve()->finished():Session.state().combat.battle.phase==rpg::Phase::Finished;}
    void ResetActiveBattle(){if(TutorialActive){if(BallStoryBattleActive){Tutorial->reset();}else{Tutorial=std::make_unique<rpg::presentation::TutorialSession>(TutorialCompleted.standard && StormSealEquipped);}}else if(SharedActive){ActiveShared()->reset();}else if(SequenceActive){ActiveSequence()->reset();}else if(WavesActive){Waves->reset();}else if(PveActive){ActivePve()->reset();}else{Session.reset();}HasActionFeedback=false;}
    rpg::presentation::VisualResult SubmitActiveSlot(uint64 revision,uint32 slot,std::string target){return TutorialActive?Tutorial->submit(revision,slot,std::move(target)):SharedActive?ActiveShared()->submit(revision,slot,std::move(target)):SequenceActive?ActiveSequence()->submit(revision,slot,std::move(target)):WavesActive?Waves->submit(revision,slot,std::move(target)):PveActive?ActivePve()->submit(revision,slot,std::move(target)):Session.submit(revision,slot,std::move(target));}
    rpg::presentation::VisualResult SubmitActiveAction(uint64 revision,const rpg::Action& action){return TutorialActive?Tutorial->submit_action(revision,action):SharedActive?ActiveShared()->submit_action(revision,action):SequenceActive?ActiveSequence()->submit_action(revision,action):WavesActive?Waves->submit_action(revision,action):PveActive?ActivePve()->submit_action(revision,action):Session.submit_action(revision,action);}
    rpg::presentation::VisualResult StepActiveBattle(){return TutorialActive?Tutorial->step_automatic():SharedActive?ActiveShared()->step_automatic():SequenceActive?ActiveSequence()->step_automatic():WavesActive?Waves->step_automatic():PveActive?ActivePve()->step_automatic():Session.step_automatic();}
    std::optional<rpg::presentation::VisualSession> AlternateLabSession;
    rpg::CombatProfile ReferenceProfile=rpg::CombatProfile::Team;
    struct FBeforeClassicLab {
        rpg::presentation::VisualSession Previous;
        rpg::presentation::ScreenFlow PreviousFlow;
        rpg::CombatProfile Profile;
        bool Felipe, CastQA;
    };
    std::optional<FBeforeClassicLab> ClassicLab;
    bool LabSearchInfo=false;
    bool SessionIsFelipe=false,PilotTutorial=false,CastBattleQAActive=false;
    void SelectLabScenario(bool felipe);
    UPROPERTY() TObjectPtr<class UStaticMesh> TargetMarkerMesh=nullptr;
    UPROPERTY(Transient) TObjectPtr<AActor> TargetMarkerActor=nullptr;
    UPROPERTY() TObjectPtr<class UMaterialInterface> TargetMarkerMaterial=nullptr;
    int32 TargetMarkerSegments=0;
    float TargetMarkerRadius=0;
    void UpdateTargetMarker(FVector base,float radius,int32 segments);
    void HideTargetMarker();
    void DestroyTargetMarker();
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> HubTexture=nullptr;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<UTexture2D>> HubAtmosphereTextures;
    // Zero follows the device clock. Overrides are scoped to this play session.
    int32 HubTimePreview=0;
    int32 HubWeatherPreview=0;
    int32 ResolveHubTimePeriod() const;
    UTexture2D* ResolveHubAtmosphere(FLinearColor& tint);
    UPROPERTY(Transient) TObjectPtr<UTexture2D> HubLogo=nullptr;
    UPROPERTY(Transient) TObjectPtr<UFont> HubTitleFont=nullptr;
    UPROPERTY(Transient) TObjectPtr<UFont> HubBodyFont=nullptr;
    UPROPERTY(Transient) TObjectPtr<class UMediaPlayer> IntroPlayer=nullptr;
    UPROPERTY(Transient) TObjectPtr<class UMediaTexture> IntroTexture=nullptr;
    UPROPERTY(Transient) TObjectPtr<class UMediaSoundComponent> IntroSound=nullptr;
    rpg::presentation::MediaFlow IntroFlow;
    rpg::presentation::MediaStartGate IntroStartGate;
    uint64 IntroTicket=0;
    int32 IntroVolumePercent=100;
    double IntroStarted=0,IntroHold=-1;
    bool IntroActive=false;
    FString IntroWatchPath;
    FString IntroWatchToken;
    bool StartupIntroRequested=false;
    void StartIntro();
    void UpdateMobileOrientation();
    enum class EClassicViewPattern : uint8 { Auto, PortraitStacked, HorizontalSide };
    EClassicViewPattern GetClassicViewPattern(bool* forced=nullptr) const;
    bool bUseVerticalStackedClassicView=false;
    bool ResolveClassicStackedView() const;
    enum class EClassicAngle : uint8 { Lateral, Noroeste, Frente, Nordeste, Count };
    TOptional<EClassicAngle> ClassicAngle;
    TMap<FName,FVector> ClassicRestOffsets;
    TWeakObjectPtr<class ACameraActor> ClassicArenaCamera;
    FTransform ClassicCameraOriginal,ClassicCameraStart,ClassicCameraTarget;
    double ClassicCameraAnimationStart=-1;
    bool ClassicCameraOriginalAspect=true;
    float ClassicOriginalFov=90.f;
    int32 ClassicPartySize=0;
    bool ClassicHasBoss=false;
#if WITH_EDITOR
    TMap<FName,double> ClassicTestHeights;
    void MeasureClassicProjection(const TCHAR* shot);
#endif
    const TCHAR* ClassicAngleName() const;
    void CycleClassicAngle();
    void UpdateClassicCamera(bool enabled,double now);
    rpg::presentation::Orientation IntroAndroidOrientation=rpg::presentation::Orientation::Keep;
    double IntroRotationStarted=0;
    void DrawIntro();
    void StopIntro();
    void IntroDeactivate();
    void IntroReactivate();
    UFUNCTION() void IntroEnded();
    bool HubEnabled=false;
    rpg::presentation::ScreenFlow Flow;

    rpg::presentation::HubRoute HubPanelRoute=rpg::presentation::HubRoute::SpecialEvent;
    FString HubPanelTitle;
    FString HubPanelBody;
    int32 HubPanelPage=0;
    rpg::presentation::HubArea HubArea=rpg::presentation::HubArea::Center;
    rpg::presentation::HubView HubView=rpg::presentation::HubView::Auto;
    rpg::presentation::HubRegions HubRegions;
    double HubAspectThreshold=1.5;
    rpg::presentation::SafeInsets HubInsets;
    std::vector<rpg::presentation::HubHotspot> HubLinks;
    FString HubError;
    FString HubTitle=TEXT("Mundus Lupis Disco");
    FString HubCodename=TEXT("LOBO");
    FString HubEventTitle=TEXT("EVENTO ESPECIAL — EM PREPARAÇÃO");
    FString HubEventBody=TEXT("Conteúdo em preparação.");
    FLinearColor HubMagenta=FLinearColor::FromSRGBColor(FColor(217,70,239));
    FLinearColor HubCyan=FLinearColor::FromSRGBColor(FColor(34,211,238));
    FLinearColor HubAmber=FLinearColor::FromSRGBColor(FColor(245,158,11));
    FLinearColor HubCrimson=FLinearColor::FromSRGBColor(FColor(220,38,38));
    FLinearColor HubPanel=FLinearColor(0.005f,0.009f,0.025f,0.8f);
    rpg::presentation::PulseSettings HubPulse;
    bool HubReducedMotion=false;
    bool HubReducedMotionForced=false;

    rpg::presentation::PresentationPreferences Preferences;
    FLinearColor HubBasePanel=HubPanel;
    FString PreferencesStatus;
    void LoadPresentationPreferences();
    void SavePresentationPreferences();
    void ApplyPresentationPreferences();
    void DrawPreferences();
    // -3 closed, -2 about, -1 credits, nonnegative notice index.
    int32 AboutSection=-3;
    void OpenAbout(int32 section=-2,int32 page=0);
    void DrawTeamSetup();
    bool TeamFormationsOpen=false;
    std::vector<std::string> DraftTeam;
    FString TeamStatus;
    int32 TeamMenuPage=0;
    void LoadHubCatalog();
    UPROPERTY(Transient) TObjectPtr<class UUserWidget> HubNavigationWidget;
    bool HubNavigationAttempted=false;
    int32 HubNavigationAction=INDEX_NONE;
    int32 HubNavFontSize=INDEX_NONE;
    int32 HubNavHighlight=INDEX_NONE;
    bool ShowHubNavigation(const rpg::presentation::Rect& first,const rpg::presentation::Rect& last,bool panoramic);
    void HideHubNavigation();
    UFUNCTION() void HubNavLeft(){HubNavigationAction=0;}
    UFUNCTION() void HubNavCenter(){HubNavigationAction=1;}
    UFUNCTION() void HubNavRight(){HubNavigationAction=2;}
    UFUNCTION() void HubNavView(){HubNavigationAction=3;}
    UFUNCTION() void HubNavOptions(){HubNavigationAction=4;}
    void DrawHub();
    void EnterPveLab(rpg::presentation::PveLabKind kind);
    double BossGalleryCaptureTime = 0.0;
    bool BossGalleryBattle=false;
    UPROPERTY(Transient) TObjectPtr<class UUserWidget> BossGalleryWidget;
    UPROPERTY(Transient) TObjectPtr<class ASceneCapture2D> BossGalleryCamera;
    UPROPERTY(Transient) TObjectPtr<class AStaticMeshActor> BossGalleryDragon;
    UPROPERTY(Transient) TObjectPtr<class UTextureRenderTarget2D> BossGalleryRender;
    enum class EAuthoringPanel { None, Menu, Phase, Dragon };
    EAuthoringPanel AuthoringPanel=EAuthoringPanel::None;
    UPROPERTY(Transient) TObjectPtr<UProbeAuthoringSave> AuthoringSave;
    bool AuthoringLoaded=false;
    FProbeAuthoredPhase AuthoringDraft;
    FProbeBossVisual DragonDraft;
    int32 AuthoringNode=3;
    int32 AuthoringWave=0;
    int32 AuthoringDragonPage=0;
    int32 AuthoringPhasePage=0;
    bool AuthoringFromStory=false,DragonFromGallery=false;
    enum class EAuthoringBattle { None, Editor, Story };
    EAuthoringBattle AuthoringBattle=EAuthoringBattle::None;
    FString AuthoringStatus;
    void EnsureAuthoringSave();
    void OpenPhaseAuthoring(bool fromStory);
    UFUNCTION() void OpenDragonAuthoring();
#if WITH_EDITOR
    bool RunGameAuthoringSmoke(bool reopen);
    int32 AuthoringSmokeTapNode=INDEX_NONE;
#endif
    void CloseAuthoring();
    void DrawGameAuthoring();
    void SelectAuthoringNode(int32 node);
    bool PublishAuthoredPhase();
    bool SaveDragonVisual();
    bool OpenAuthoredStoryMap();
    bool StartAuthoredPhase(int32 node,bool draft);
    void ReturnFromAuthoredBattle();
    FProbeBossVisual EffectiveBossVisual(const class UBossGalleryWidget& widget) const;
    void ResetBossGalleryPreview();
    void OpenBossGallery();
    UFUNCTION() void CloseBossGallery();
    UFUNCTION() void SelectGalleryKouryshuu();
    UFUNCTION() void ChallengeGalleryKouryshuu();
    void DrawTerminalTickets(const rpg::presentation::Rect& safe, bool worldDock, bool focused3D);
    void DrawTerminalWorldDock(const rpg::presentation::Rect& dock);
    void HideTerminalWorldDock();
    UPROPERTY(Transient) TObjectPtr<class UStaticMeshComponent> BattleBackdrop;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<UTexture2D>> BattleArt;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> BattleBackdropMaterial;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> BattleBackdropTexture;
    UTexture2D* BattleArtTexture(FName file);
    UTexture2D* BattlePortrait(const FString& actor);
    bool UpdateBattleBackdrop();
    void HideBattleBackdrop();
    UPROPERTY(Transient) TObjectPtr<class UWidgetComponent> TerminalWorldDock;
    TSharedPtr<struct FSlateBrush> TerminalPortraitBrush;
    rpg::presentation::TerminalNavigation TerminalNav;
    int32 TerminalFirstTicket=0,TerminalShortcutFirstTicket=0;
    bool TerminalShortcutOpen=false,TerminalShortcutReturned=false;
    rpg::presentation::HubArea TerminalSector=rpg::presentation::HubArea::Center;
    double TerminalCameraSide=0;
    void ToggleTerminalShortcut();
    bool TerminalArtChecked=false;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> TerminalArt=nullptr;
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> TerminalSignTextures;
    struct FLoboAttack {
        TWeakObjectPtr<class UMeshComponent> Visual;
        TWeakObjectPtr<class UAnimSequence> Run;
        TWeakObjectPtr<class UAnimSequence> Claw;
        TWeakObjectPtr<class UProbeAttackAnimation> Blend;
        float IdlePosition=0.f;
        bool ClawPoseLogged=false, RetreatPoseLogged=false;
        TWeakObjectPtr<class UAnimationAsset> Idle;
        float IdlePlayRate=1.f;
        FTransform Home;
        FQuat Facing=FQuat::Identity;
        FVector Approach;
        TWeakObjectPtr<class AStaticMeshActor> Defender;
        FVector DefenderHome, RecoilOffset, ImpactAnchor;
        FRotator DefenderRotation;
        FString DamageLabel;
        double ImpactTime=-1;
        std::string Target;
        uint64 Revision=0;
        double Started=-1;
        bool Applied=false, Automatic=false, Procedural=false, YoungWolf=false;
        bool IsActive() const { return Started>=0; }
    };
    FLoboAttack LoboAttack;
    bool StartLoboAttack(const std::string& actor,const std::string& target,uint64 revision,bool automatic=false);
    void UpdateLoboAttack();
    void EndLoboAttack();

    TWeakObjectPtr<class USkeletalMeshComponent> ScoreDragon;
    UPROPERTY(Transient) TObjectPtr<class UAnimSequence> DragonIdle;
    UPROPERTY(Transient) TObjectPtr<class UAnimSequence> DragonClaw;
    double DragonImpact=-1;
    bool DragonPreparing=false;
    void UpdateScoreDragon(double now,bool upcoming,bool hit);
    double CombatCueTime=-1;
    bool CombatCueImpact=false,CombatCueEnded=false;
    std::string CombatCueActor;
    TArray<std::string> CombatCueTargets;
    std::optional<rpg::ActionType> CombatCueAction;
    std::optional<rpg::presentation::HubPlan> PanoramaFrom, PanoramaTarget;
    double PanoramaStarted=0;
    std::optional<rpg::presentation::HubPlan> PanoramaLabels, PanoramaDragBase, PanoramaDragPlan;
    float PanoramaLabelOpacity=1.f;
    bool PanoramaDragging=false;
    double PanoramaDragLastX=0, PanoramaDragLastTime=0, PanoramaDragVelocity=0;
    void DrawAnimatedHubLabel(const rpg::presentation::HubHotspot& link,std::size_t index,const FString& labelText,float tx,float ty,float ts,float tw,float th,bool hover,float opacity=1.f);
    bool UpdateHub3D(bool focused);
    const rpg::presentation::HubHotspot* DrawHub3DScene(const rpg::presentation::Rect& scene,bool focused,const rpg::presentation::Rect& actions);
    void RestoreHub3DCamera();
    UPROPERTY(Transient) TObjectPtr<class ACameraActor> Hub3DCamera;
    UPROPERTY(Transient) TObjectPtr<AActor> Hub3DOriginalCamera;
    UPROPERTY(Transient) TArray<TObjectPtr<class UMaterialInstanceDynamic>> Hub3DSignals;
    UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> HubAtmosphereLight;
    float HubAtmosphereBaseIntensity=0.f;
    FLinearColor HubAtmosphereBaseColor=FLinearColor::White;
    UPROPERTY(Transient) TObjectPtr<class ADirectionalLight> HubSun;
    FRotator HubSunBaseRotation=FRotator::ZeroRotator;
    FLinearColor HubSunBaseColor=FLinearColor::White;
    float HubSunBaseIntensity=0.f;
    bool HubSunInUse=false;
    UPROPERTY(Transient) TObjectPtr<class AStaticMeshActor> HubSkyDome;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> HubSkyMaterial;
    TArray<TWeakObjectPtr<class AVolumetricCloud>> HubOriginalClouds;
    FVector2D HubSkyLighting{1.0,0.0};
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> HubFountainWater;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> HubUrbanSignal;
    UPROPERTY(Transient) TArray<TObjectPtr<class UPointLightComponent>> HubUrbanLights;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> HubPlazaStone;
    float HubStoneWetness=0.f;
    float HubAmbientElapsed=0.f;
    UPROPERTY(Transient) TObjectPtr<class UPoseableMeshComponent> HubYoungWolf;
    UPROPERTY(Transient) TObjectPtr<class AActor> HubMonorail;
    UPROPERTY(Transient) TObjectPtr<class AActor> HubRegionalTrain;
    bool HubTerminalHD=false;
    FProbeHubWalk HubWalk;
    FProbeHubFollow HubFollow;
    FProbeHubViews HubViews;
#if WITH_EDITOR
    int32 HubViewsFrame=0;
#endif
    UPROPERTY(Transient) TObjectPtr<class UAnimSequence> HubStride;
    TArray<int32> HubStrideBones;
    int32 HubWalkPelvis=INDEX_NONE;
    bool RouteHubWolf(double x,double y);
    void AdvanceHubWolf();
    const rpg::presentation::HubHotspot* DrawHubEntrances(const rpg::presentation::Rect& scene,
        const rpg::presentation::Rect& actions,const rpg::presentation::Rect& toggle);
    void DrawHubWalk(const rpg::presentation::Rect& scene,const rpg::presentation::Rect& actions);
    int32 HubWolfHead=INDEX_NONE;
    int32 HubWolfChest=INDEX_NONE;
    void CreateHubAmbientActors(TFunctionRef<UMaterialInterface*(FLinearColor,float)> finish);
    void UpdateHubAmbientActors(bool visible);
    FProbePlazaWeather HubPlazaWeather;
    void CreateHubSky();
    void RestoreHubSun();
    float HubRainAmount=0.f;
    void UpdateHub3DAtmosphere();
    void DrawHub3DWeather(const rpg::presentation::Rect& scene);
    double Hub3DApproach=0;
    double Hub3DSide=0, Hub3DSideFrom=0, Hub3DSideTarget=0, Hub3DSlideStart=0;
    bool HubAreaSavePending=false;
    double Hub3DDragOrigin=0, Hub3DDragLastX=0, Hub3DDragLastTime=0, Hub3DDragVelocity=0;
    FProbeHubZoom HubZoom;
    bool HubZoomFocused=false;
    bool Hub3DTrackingDrag=false, Hub3DDragging=false;
    float Hub3DLabelOpacity=1.f;
    bool HubUrbanScale=false;
    bool Hub3DConfigured=false,Hub3DEnabled=false;
    int32 DrawInfoPanel(const FString& title,const TArray<FString>& paragraphs,int32& page,bool action=false,const FString& actionLabel=TEXT("Batalha de laboratório"),const FString& closeLabel=TEXT("Fechar"));
    void ReturnToHub();
    void HandleBack();
    void DrawBattleMenu();
    int32 BattleMenuPage=0;
    int32 SelectedSlot=0;
    uint64 SelectionRevision=0;
    double NextAutomatic=0;
    rpg::presentation::AbilityGesture Gesture;
    rpg::presentation::PointerInput Pointer;
    rpg::presentation::PointerFrame Input;
    float LastTouchX=0,LastTouchY=0;
    rpg::presentation::CanvasMapping CanvasCoordinates;
    bool CanvasCoordinatesKnown=false;
    bool InputWindowActive=false;
    void ReadPointer();
    bool InspectionMode=false;
    int32 InspectionIndex=0;
    std::vector<rpg::presentation::InspectionFrame> InspectionFrames;
    void RefreshArenaActors();
    void DrawInspectionControls();
    FString SelectedTarget;
    FString PopupTitle;
    TArray<FString> PopupLines;
    int32 PopupPage=0;
    void OpenInfo(const FString& title,const std::vector<std::string>& lines);
    FString Message=TEXT("Choose an ability, then a target.");
};
UCLASS()
class RPGENGINEPROBE_API AProbeArenaMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AProbeArenaMode();
    virtual void BeginPlay() override;

};
