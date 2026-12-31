#include "ProbeArena.h"
#include "rpg/terminal_view.hpp"
#include "rpg/persistence.hpp"
#include "rpg/mode_inventory.hpp"
#include "ProbeInventory.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include "Dom/JsonObject.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Button.h"
#include "Components/WidgetSwitcher.h"
#include "Components/TextBlock.h"
#include "Engine/Canvas.h"
#include "Engine/UserInterfaceSettings.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/DateTime.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Misc/Guid.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
namespace {
using namespace rpg::presentation;
class UnrealSaveFiles final:public rpg::storage::Files {
 FString Root;bool Progress;FString LegacyRoot;
 FString Path(std::string_view key)const{return Root/UTF8_TO_TCHAR(std::string(key).c_str());}
public:
 explicit UnrealSaveFiles(FString root,bool progress=false,FString legacyRoot={}):
     Root(MoveTemp(root)),Progress(progress),LegacyRoot(MoveTemp(legacyRoot)){}
 bool ensure_directory()override{return IFileManager::Get().MakeDirectory(*Root,true);}
 rpg::storage::ReadResult read(std::string_view key,std::size_t limit)override{
  FString path=Path(key);
  auto& files=IFileManager::Get();
  if(!files.FileExists(*path)){
      if(LegacyRoot.IsEmpty()){return {};}
      path=LegacyRoot/UTF8_TO_TCHAR(std::string(key).c_str());
      if(!files.FileExists(*path)){return {};}
  }
  TUniquePtr<FArchive> file(IFileManager::Get().CreateFileReader(*path));const int64 size=file?file->TotalSize():-1;
  if(size<0||size>static_cast<int64>(limit)){return {rpg::storage::ReadState::Failed,{}};}
  if(!Progress){file.Reset();FString text;if(!FFileHelper::LoadFileToString(text,*path)){return {rpg::storage::ReadState::Failed,{}};}return {rpg::storage::ReadState::Ready,TCHAR_TO_UTF8(*text)};}
  std::string bytes(static_cast<std::size_t>(size),char{});if(size){file->Serialize(bytes.data(),size);}
  if(file->IsError()){return {rpg::storage::ReadState::Failed,{}};}return {rpg::storage::ReadState::Ready,MoveTemp(bytes)};
 }
 bool copy(std::string_view from,std::string_view to)override{return IFileManager::Get().Copy(*Path(to),*Path(from),true,false)==COPY_OK;}
 bool write(std::string_view key,std::string_view bytes)override{TArray<uint8> data;data.Append(reinterpret_cast<const uint8*>(bytes.data()),static_cast<int32>(bytes.size()));return FFileHelper::SaveArrayToFile(data,*Path(key));}
 bool replace(std::string_view target,std::string_view temporary)override{return IFileManager::Get().Move(*Path(target),*Path(temporary),true,Progress,false,true);}
 void discard(std::string_view key)override{IFileManager::Get().Delete(*Path(key),false,false,true);}
};
UnrealSaveFiles StoryProgressFiles(const TCHAR* folder){
    const FString legacy=FPaths::ProjectSavedDir()/folder;
#if PLATFORM_ANDROID
    // Scoped Android storage allows writes in the game's own files directory.
    const FString appData=FPaths::ProjectPersistentDownloadDir();
    if(!appData.IsEmpty()){return UnrealSaveFiles(appData/folder,true,legacy);}
#endif
    return UnrealSaveFiles(legacy,true);
}
rpg::storage::Keys StorageKeys(const FString& filename){
 const std::string name=TCHAR_TO_UTF8(*filename);const std::string id=TCHAR_TO_UTF8(*FGuid::NewGuid().ToString(EGuidFormats::Digits));
 return {name,name+".tmp-"+id,name+".bak",name+".invalid-"+id};
}
FString Text(const std::string& value){return UTF8_TO_TCHAR(value.c_str());}
std::string Utf8(const FString& value){return TCHAR_TO_UTF8(*value);}
auto FormationKeys(const TCHAR* profile,int32 slot){
    return StorageKeys(FString::Printf(TEXT("%s-%d-v1.txt"),profile,slot));
}
std::vector<std::string> ReadFormation(rpg::storage::Files& files,const rpg::storage::Keys& keys){
    const auto stored=rpg::storage::bounded_read(files,keys.primary,4096);
    if(stored.state!=rpg::storage::ReadState::Ready){return {};}
    TArray<FString> lines;
    Text(stored.bytes).ParseIntoArrayLines(lines,false);
    std::vector<std::string> ids;
    for(const auto& line:lines){ids.push_back(Utf8(line));}
    return ids;
}
FString String(const TSharedPtr<FJsonObject>& object,const TCHAR* key){
    FString value;if(!object || !object->TryGetStringField(key,value)){throw std::invalid_argument("Missing string field");}return value;
}
double Number(const TSharedPtr<FJsonObject>& object,const TCHAR* key){
    double value=0;if(!object || !object->TryGetNumberField(key,value) || !std::isfinite(value)){throw std::invalid_argument("Missing finite numeric field");}return value;
}
TSharedPtr<FJsonObject> Object(const TSharedPtr<FJsonObject>& object,const TCHAR* key){
    const TSharedPtr<FJsonObject>* value=nullptr;if(!object || !object->TryGetObjectField(key,value) || !value || !value->IsValid()){throw std::invalid_argument("Missing object field");}return *value;
}
Rect ReadRect(const TSharedPtr<FJsonObject>& value){return {Number(value,TEXT("x")),Number(value,TEXT("y")),Number(value,TEXT("width")),Number(value,TEXT("height"))};}
const TArray<TSharedPtr<FJsonValue>>& Array(const TSharedPtr<FJsonObject>& object,const TCHAR* key){
    const TArray<TSharedPtr<FJsonValue>>* value=nullptr;if(!object || !object->TryGetArrayField(key,value) || !value){throw std::invalid_argument("Missing array field");}return *value;
}
Device DeviceProfile(PresentationMode preference){
#if PLATFORM_ANDROID || PLATFORM_IOS
    const Device actual=Device::Mobile;
#else
    const Device actual=Device::Desktop;
#endif
    FString name;
    if(!FParse::Value(FCommandLine::Get(),TEXT("Presentation="),name)){return presentation_device(preference,actual);}
    const auto mode=parse_presentation_mode(Utf8(name));
    if(!mode){static bool warned=false;if(!warned){UE_LOG(LogTemp,Warning,TEXT("Unknown Presentation; using Auto"));warned=true;}return actual;}
    return presentation_device(*mode,actual);
}
}
UProbeAuthoringSave* UProbeAuthoringSave::Load()
{
    auto files=StoryProgressFiles(TEXT("Authoring"));
    const auto keys=StorageKeys(TEXT("lobo-autoria-local-v1.sav"));
    const auto data=rpg::storage::bounded_read(files,keys.primary,128*1024);
    if(data.state==rpg::storage::ReadState::Missing){return NewObject<UProbeAuthoringSave>();}
    if(data.state!=rpg::storage::ReadState::Ready){return nullptr;}
    TArray<uint8> bytes;
    bytes.Append(reinterpret_cast<const uint8*>(data.bytes.data()),static_cast<int32>(data.bytes.size()));
    return Cast<UProbeAuthoringSave>(UGameplayStatics::LoadGameFromMemory(bytes));
}

bool UProbeAuthoringSave::Store()
{
    TArray<uint8> bytes;
    if(!UGameplayStatics::SaveGameToMemory(this,bytes) || bytes.Num()>128*1024){return false;}
    auto files=StoryProgressFiles(TEXT("Authoring"));
    const auto keys=StorageKeys(TEXT("lobo-autoria-local-v1.sav"));
    const std::string_view data(reinterpret_cast<const char*>(bytes.GetData()),bytes.Num());
    if(!files.ensure_directory() || !files.write(keys.temporary,data) || !files.replace(keys.primary,keys.temporary)){
        files.discard(keys.temporary);
        return false;
    }
    return true;
}

namespace {
constexpr std::string_view BallStoryCheckpointRecords[]={
    "RPG_BALL_STORY 1\ncompleted 0\n",
    "RPG_BALL_STORY 1\ncompleted 1\n",
    "RPG_BALL_STORY 1\ncompleted 2\n"
};

int32 ReadBallStoryCheckpoint(UnrealSaveFiles& files,const rpg::storage::Keys& keys){
    const auto record=rpg::storage::bounded_read(files,keys.primary,64);
    if(record.state==rpg::storage::ReadState::Missing){return 0;}
    if(record.state==rpg::storage::ReadState::Ready){
        for(int32 i=0;i<UE_ARRAY_COUNT(BallStoryCheckpointRecords);++i){
            if(record.bytes==BallStoryCheckpointRecords[i]){return i;}
        }
    }
    return INDEX_NONE;
}

bool WriteBallStoryCheckpoint(UnrealSaveFiles& files,const rpg::storage::Keys& keys,int32 checkpoint){
    if(!files.ensure_directory()){
        UE_LOG(LogTemp,Warning,TEXT("BALL_STORY_SAVE_FAILED stage=%d operation=directory"),checkpoint);
        return false;
    }
    if(!files.write(keys.temporary,BallStoryCheckpointRecords[checkpoint])){
        UE_LOG(LogTemp,Warning,TEXT("BALL_STORY_SAVE_FAILED stage=%d operation=write"),checkpoint);
    }else if(files.replace(keys.primary,keys.temporary)){
        return true;
    }else{
        UE_LOG(LogTemp,Warning,TEXT("BALL_STORY_SAVE_FAILED stage=%d operation=replace"),checkpoint);
    }
    files.discard(keys.temporary);
    return false;
}
}
void AProbeArenaHUD::LoadBallStoryProgress(){
    auto files=StoryProgressFiles(TEXT("Story"));
    const auto checkpoint=ReadBallStoryCheckpoint(files,StorageKeys(TEXT("a-bola-perdida-v1.txt")));
    BallStorySaveReadable=checkpoint!=INDEX_NONE;
    BallStoryCompleted=FMath::Max(0,checkpoint);
    BallStoryStatus=BallStorySaveReadable?TEXT(""):TEXT("Progresso indisponível. O arquivo foi preservado.");
}
bool AProbeArenaHUD::CompleteBallStoryStage(int32 stage){
    auto files=StoryProgressFiles(TEXT("Story"));
    const auto keys=StorageKeys(TEXT("a-bola-perdida-v1.txt"));
    const auto checkpoint=ReadBallStoryCheckpoint(files,keys);
    if(checkpoint==INDEX_NONE || stage<1 || stage>2 || stage>checkpoint+1){
        BallStoryStatus=TEXT("Não foi possível salvar esta etapa.");
        return false;
    }
    if(stage>checkpoint && !WriteBallStoryCheckpoint(files,keys,stage)){
        BallStoryStatus=TEXT("Não foi possível salvar esta etapa. Você pode repeti-la.");
        return false;
    }
    BallStoryCompleted=FMath::Max(checkpoint,stage);
    BallStoryStatus=TEXT("Progresso salvo.");
    UE_LOG(LogTemp,Display,TEXT("BALL_STORY_CHECKPOINT completed=%d"),BallStoryCompleted);
    return true;
}
bool AProbeArenaHUD::ResetBallStoryPath(){
    auto files=StoryProgressFiles(TEXT("Story"));
    const auto keys=StorageKeys(TEXT("a-bola-perdida-v1.txt"));
    const int32 checkpoint=ReadBallStoryCheckpoint(files,keys);
    if(checkpoint==INDEX_NONE || (checkpoint>0 && !WriteBallStoryCheckpoint(files,keys,0))){
        BallStoryStatus=TEXT("Não foi possível zerar o caminho.");
        return false;
    }
    BallStoryCompleted=0;
    BallStoryStatus=TEXT("Caminho zerado. A cena 01 está disponível.");
    UE_LOG(LogTemp,Display,TEXT("BALL_STORY_RESET completed=0"));
    return true;
}

void AProbeArenaHUD::LoadTutorialProgress(){
 try{auto files=StoryProgressFiles(TEXT("Tutorials"));TutorialCompleted=rpg::presentation::load_tutorial_completion(files,StorageKeys(TEXT("bola-perdida-v1.txt")));TutorialSaveStatus=TEXT("Conclusoes locais carregadas.");}
 catch(const std::exception& e){TutorialSaveStatus=Text(e.what());}
 try{
    auto files=StoryProgressFiles(TEXT("Tutorials"));
    const auto bag=rpg::inventory::load(files,rpg::inventory::Mode::Standard);
    StandardEquipmentLines.Reset();
    for(const auto& line:ProbeEquipmentLines(bag)){StandardEquipmentLines.Add(Text(line));}
    StormSealEquipped=bag.storm_equipped;
    StormSealSaveReadable=true;
 }catch(const std::exception&){StormSealEquipped=false;StormSealSaveReadable=false;}
}
void AProbeArenaHUD::RecordTutorialCompletion(bool classic){
 try{auto files=StoryProgressFiles(TEXT("Tutorials"));TutorialCompleted=rpg::presentation::record_tutorial_completion(files,StorageKeys(TEXT("bola-perdida-v1.txt")),classic);TutorialSaveStatus=TEXT("Conclusao salva em Saved/Tutorials/bola-perdida-v1.txt; sem moedas.");}
 catch(const std::exception& e){TutorialSaveStatus=Text(e.what());}
 if(!classic && BallStoryBattleActive){CompleteBallStoryStage(2);}
}
void AProbeArenaHUD::LoadHubCatalog(){
    HubTexture=nullptr;HubLogo=nullptr;HubTitleFont=nullptr;HubBodyFont=nullptr;HubLinks.clear();
    const auto inset=[&](const TCHAR* key){
        float value=0;GConfig->GetFloat(TEXT("RpgPrototype"),key,value,GGameIni);
        if(!FMath::IsFinite(value) || value<0){UE_LOG(LogTemp,Warning,TEXT("Invalid %s; using zero"),key);return 0.0;}
        return static_cast<double>(value);
    };
    HubInsets={inset(TEXT("SafeLeft")),inset(TEXT("SafeTop")),inset(TEXT("SafeRight")),inset(TEXT("SafeBottom"))};
    try{
        const FString root=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Presentation"));
        const FString path=root/TEXT("data/presentation/startup.json");
        const int64 bytes=IFileManager::Get().FileSize(*path);
        if(bytes<1 || bytes>1024*1024){throw std::invalid_argument("Hub catalog missing or too large");}
        FString json;if(!FFileHelper::LoadFileToString(json,*path)){throw std::invalid_argument("Cannot read local hub catalog");}
        TSharedPtr<FJsonObject> catalog;
        if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json),catalog) || !catalog.IsValid() || Number(catalog,TEXT("schemaVersion"))!=1){throw std::invalid_argument("Invalid hub catalog schema");}
        const auto hub=Object(catalog,TEXT("hub"));const auto regions=Object(hub,TEXT("regions"));
        HubRegions={ReadRect(Object(regions,TEXT("Left"))),ReadRect(Object(regions,TEXT("Center"))),ReadRect(Object(regions,TEXT("Right")))};
        HubAspectThreshold=Number(hub,TEXT("panoramicMinAspect"));
        const FString area=String(hub,TEXT("initialArea")),view=String(hub,TEXT("view"));
        if(area!=TEXT("Left") && area!=TEXT("Center") && area!=TEXT("Right")){throw std::invalid_argument("Unknown initial hub area");}
        if(view!=TEXT("Auto") && view!=TEXT("Focused") && view!=TEXT("Panoramic")){throw std::invalid_argument("Unknown hub view");}
        HubArea=area==TEXT("Left")?rpg::presentation::HubArea::Left:area==TEXT("Right")?rpg::presentation::HubArea::Right:rpg::presentation::HubArea::Center;
        HubView=view==TEXT("Focused")?rpg::presentation::HubView::Focused:view==TEXT("Panoramic")?rpg::presentation::HubView::Panoramic:rpg::presentation::HubView::Auto;
        const TSharedPtr<FJsonObject>* visualPtr=nullptr;
        if(hub->TryGetObjectField(TEXT("visual"),visualPtr) && visualPtr && visualPtr->IsValid()){
            const auto visual=*visualPtr,palette=Object(visual,TEXT("palette"));
            HubTitle=String(visual,TEXT("title"));HubCodename=String(visual,TEXT("codename"));
            const auto readColor=[&](const TCHAR* name){
                const FString hex=String(palette,name);
                if(hex.Len()!=7 || hex[0]!=TEXT('#')){throw std::invalid_argument("Expected RGB hex color");}
                for(int32 index=1;index<hex.Len();++index){if(!FChar::IsHexDigit(hex[index])){throw std::invalid_argument("Invalid RGB hex color");}}
                return FLinearColor::FromSRGBColor(FColor::FromHex(hex));
            };
            HubMagenta=readColor(TEXT("magenta"));HubCyan=readColor(TEXT("cyanBright"));
            HubAmber=readColor(TEXT("amber"));HubCrimson=readColor(TEXT("crimson"));HubPanel=readColor(TEXT("panel"));
            const double opacity=Number(palette,TEXT("panelOpacity"));if(opacity<0 || opacity>1){throw std::invalid_argument("Invalid panel opacity");}
            HubPanel.A=static_cast<float>(opacity);
            const auto pulse=Object(visual,TEXT("battlePulse"));
            HubPulse={Number(pulse,TEXT("period")),Number(pulse,TEXT("minimumScale")),Number(pulse,TEXT("maximumScale")),
                Number(pulse,TEXT("ringMaximumScale")),Number(pulse,TEXT("ringOpacity")),Number(pulse,TEXT("ringStroke")),Number(pulse,TEXT("minimumTarget"))};
            validate_pulse(HubPulse);
            if(!visual->TryGetBoolField(TEXT("reducedMotion"),HubReducedMotion)){throw std::invalid_argument("Missing reduced motion preference");}
            const auto fonts=Object(visual,TEXT("fonts"));
            const auto loadFont=[&](const TCHAR* key){
                const FString filename=FPaths::ConvertRelativePathToFull(root/String(fonts,key));
                const int64 size=IFileManager::Get().FileSize(*filename);
                if(!FPaths::IsUnderDirectory(filename,root) || size<1 || size>4*1024*1024){throw std::invalid_argument("Local font missing or invalid");}
                auto* font=NewObject<UFont>(this);
                font->FontCacheType=EFontCacheType::Runtime;
                font->LegacyFontSize=18;
                font->GetMutableInternalCompositeFont()=FCompositeFont(FName(TEXT("Regular")),filename,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
                return font;
            };
            HubTitleFont=loadFont(TEXT("primaryPath"));HubBodyFont=loadFont(TEXT("secondaryPath"));HubBodyFont->LegacyFontSize=14;
            const auto logo=Object(visual,TEXT("logo"));
            const FString logoFile=FPaths::ConvertRelativePathToFull(root/String(logo,TEXT("runtimePath")));
            const int64 logoBytes=IFileManager::Get().FileSize(*logoFile);
            if(!FPaths::IsUnderDirectory(logoFile,root) || logoBytes<1 || logoBytes>1024*1024){throw std::invalid_argument("Local logo missing or invalid");}
            HubLogo=FImageUtils::ImportFileAsTexture2D(logoFile);
            if(!HubLogo || HubLogo->GetSizeX()!=132 || HubLogo->GetSizeY()!=132){throw std::invalid_argument("Logo decode/dimensions mismatch");}
            const auto panel=Object(visual,TEXT("eventPanel"));
            HubEventTitle=String(panel,TEXT("title"));HubEventBody=String(panel,TEXT("body"));
        }
        Preferences.reduced_motion=HubReducedMotion;
        HubReducedMotionForced=FParse::Param(FCommandLine::Get(),TEXT("ReducedMotion"));
        HubReducedMotion=HubReducedMotion || HubReducedMotionForced;
        std::optional<Asset> panorama;
        for(const auto& entry:Array(catalog,TEXT("assets"))){
            const auto asset=entry->AsObject();
            if(String(asset,TEXT("role"))!=TEXT("HubPanorama")){continue;}
            if(panorama || String(asset,TEXT("status"))!=TEXT("Ready")){throw std::invalid_argument("Hub panorama must be uniquely ready");}
            const double width=Number(asset,TEXT("width")),height=Number(asset,TEXT("height"));
            if(width<1 || height<1 || width>8192 || height>8192 || std::floor(width)!=width || std::floor(height)!=height){throw std::invalid_argument("Invalid hub image dimensions");}
            panorama=Asset{Utf8(String(asset,TEXT("id"))),Utf8(String(asset,TEXT("path"))),{static_cast<uint32>(width),static_cast<uint32>(height)}};
            validate_asset(*panorama);
        }
        if(!panorama){throw std::invalid_argument("Hub panorama not declared");}
        const auto& links=Array(hub,TEXT("hotspots"));
        if(links.Num()>16){throw std::invalid_argument("Too many provisional hub links");}
        std::vector<HubHotspot> parsed;
        for(const auto& entry:links){
            const auto object=entry->AsObject();const auto anchor=Object(object,TEXT("anchor"));
            const FString route=String(object,TEXT("route"));bool visible=false;
            if(!object->TryGetBoolField(TEXT("visible"),visible) || (route!=TEXT("SpecialEventPlaceholder") && route!=TEXT("ReferenceBattle") && route!=TEXT("Terminal") && route!=TEXT("Unavailable"))){throw std::invalid_argument("Unknown hub link route");}
            HubHotspot hotspot{Utf8(String(object,TEXT("id"))),Utf8(String(object,TEXT("label"))),route==TEXT("ReferenceBattle")?HubRoute::Battle:route==TEXT("Terminal")?HubRoute::Terminal:route==TEXT("Unavailable")?HubRoute::Unavailable:HubRoute::SpecialEvent,
                Number(anchor,TEXT("x")),Number(anchor,TEXT("y")),ReadRect(Object(object,TEXT("hitArea"))),visible};
            validate_hotspot(hotspot);
            if(std::ranges::any_of(parsed,[&](const HubHotspot& known){return known.id==hotspot.id;})){throw std::invalid_argument("Duplicate hub link");}
            parsed.push_back(std::move(hotspot));
        }
        (void)plan_hub(panorama->size,{1280,720},DeviceProfile(Preferences.mode),HubArea,HubView,HubAspectThreshold,HubRegions);
        const FString image=FPaths::ConvertRelativePathToFull(root/Text(panorama->relative_path));
        const int64 imageBytes=IFileManager::Get().FileSize(*image);
        if(!FPaths::IsUnderDirectory(image,root) || imageBytes<1 || imageBytes>32*1024*1024){throw std::invalid_argument("Hub image missing, outside root or too large");}
        auto* texture=FImageUtils::ImportFileAsTexture2D(image);
        if(!texture || texture->GetSizeX()!=static_cast<int32>(panorama->size.width) || texture->GetSizeY()!=static_cast<int32>(panorama->size.height)){throw std::invalid_argument("Hub image decode/dimensions mismatch");}
        HubTexture=texture;HubLinks=std::move(parsed);HubError.Empty();
        UE_LOG(LogTemp,Display,TEXT("HUB_LOADED links=%d image=%dx%d"),static_cast<int32>(HubLinks.size()),texture->GetSizeX(),texture->GetSizeY());
    }catch(const std::exception& error){
        HubLinks.clear();HubTexture=nullptr;HubError=Text(error.what());
        UE_LOG(LogTemp,Warning,TEXT("HUB_UNAVAILABLE %s"),*HubError);
    }
}
void AProbeArenaHUD::ApplyPresentationPreferences()
{
    HubArea=Preferences.area;HubView=Preferences.view;
    HubReducedMotion=Preferences.reduced_motion || HubReducedMotionForced;
    HubPanel=Preferences.high_contrast?FLinearColor(0,0,0,1):HubBasePanel;
}
void AProbeArenaHUD::LoadPresentationPreferences()
{
    HubBasePanel=HubPanel;HubReducedMotionForced=FParse::Param(FCommandLine::Get(),TEXT("ReducedMotion"));
    Preferences.area=HubArea;Preferences.view=HubView;
    FString configured=TEXT("Auto");GConfig->GetString(TEXT("RpgPrototype"),TEXT("PresentationMode"),configured,GGameIni);
    if(const auto mode=parse_presentation_mode(Utf8(configured))){Preferences.mode=*mode;}
    UnrealSaveFiles files(FPaths::ProjectSavedDir()/TEXT("Presentation"));
    const auto result=rpg::storage::load_preferences(files,StorageKeys(TEXT("preferences-v1.txt")),Preferences);
    Preferences=result.values;
    PreferencesStatus=result.source==PreferenceSource::Backup?TEXT("Cópia anterior carregada."):result.primary_invalid?TEXT("Arquivo inválido; usando padrões."):TEXT("Preferências locais.");
    ApplyPresentationPreferences();
}
void AProbeArenaHUD::SavePresentationPreferences()
{
    Preferences.area=HubArea;Preferences.view=HubView;ApplyPresentationPreferences();
    try{
        UnrealSaveFiles files(FPaths::ProjectSavedDir()/TEXT("Presentation"));
        rpg::storage::save_preferences(files,StorageKeys(TEXT("preferences-v1.txt")),Preferences);
    }catch(const std::exception& e){PreferencesStatus=Text(e.what());return;}
    PreferencesStatus=TEXT("Preferências salvas neste dispositivo.");
}
int32 AProbeArenaHUD::ResolveHubTimePeriod() const
{
#if WITH_EDITOR
    static const int32 capturePeriod=[]{
        int32 period=0;
        FParse::Value(FCommandLine::Get(),TEXT("HubCapturePeriod="),period);
        return period>=1 && period<=4?period:0;
    }();
    if(capturePeriod){return capturePeriod;}
#endif
    if(HubTimePreview!=0){return HubTimePreview;}
    const int32 hour=FDateTime::Now().GetHour();
    if(hour<5 || hour>=19){return 4;}
    if(hour<7){return 1;}
    return hour<17?2:3;
}

UTexture2D* AProbeArenaHUD::ResolveHubAtmosphere(FLinearColor& tint)
{
    if(!HubTexture){return nullptr;}
    const int32 period=ResolveHubTimePeriod();
    const TCHAR* file=nullptr;
    if(period==4){
        file=HubWeatherPreview==0?TEXT("bg_home_night_clear_moonless.png"):TEXT("bg_home_night_rain_overcast.png");
    }else if(HubWeatherPreview==2){
        file=TEXT("bg_home_day_severe_storm.png");
    }else if(HubWeatherPreview==1){
        file=TEXT("bg_home_day_rain.png");
    }else if(period==1 || period==3){
        file=TEXT("bg_home_dawn_clear.png");
    }
    if(period==3){tint=FLinearColor(1.f,0.8f,0.64f);}
    if(!file){return HubTexture.Get();}

    const FName key(file);
    auto* cached=HubAtmosphereTextures.Find(key);
    if(!cached){
        auto* texture=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/
            TEXT("Presentation/assets/runtime/hub")/file);
        // Variants share artwork coordinates. Reject unrelated crops instead of shifting links.
        if(texture && (FMath::Abs(texture->GetSizeX()-HubTexture->GetSizeX())>4 ||
                       FMath::Abs(texture->GetSizeY()-HubTexture->GetSizeY())>4)){
            texture=nullptr;
        }
        cached=&HubAtmosphereTextures.Add(key,texture);
    }
    if(cached->Get()){return cached->Get();}
    tint=FLinearColor::White;
    return HubTexture.Get();
}
void AProbeArenaHUD::DrawPreferences()
{
    const auto frame=plan_hub_frame({static_cast<uint32>(Canvas->SizeX),static_cast<uint32>(Canvas->SizeY)},0,HubInsets);
    if(!frame){if(PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)){Flow.back(false,false);}return;}
    const double width=std::min(600.0,frame->safe.width-24),height=std::min(510.0,frame->safe.height-24);
    const double x=frame->safe.x+(frame->safe.width-width)/2,y=frame->safe.y+(frame->safe.height-height)/2;
    DrawRect(HubPanel,static_cast<float>(x),static_cast<float>(y),static_cast<float>(width),static_cast<float>(height));
    const auto text=[&](const FString& value,double tx,double ty,FColor color){
        float w=0,h=0;GetTextSize(value,w,h,HubBodyFont);const float scale=static_cast<float>(std::min(1.0,(width-32)/std::max(1.0,static_cast<double>(w))));
        DrawText(value,color,static_cast<float>(tx),static_cast<float>(ty),HubBodyFont,scale);
    };
    text(TEXT("PREFERÊNCIAS LOCAIS"),x+16,y+8,FColor::Cyan);text(PreferencesStatus,x+16,y+28,FColor::White);
    const double touch=48.0*FMath::Max(1.f,GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(FIntPoint(Canvas->SizeX,Canvas->SizeY)));
    const double rowStep=FMath::Min(52.0,(height-68-touch)/7.0);
    const auto button=[&](int row,const FString& value,bool enabled=true){
        Rect rect{x+16,y+52+row*rowStep,width-32,rowStep-4};
        DrawRect(enabled?FLinearColor(0.08f,0.20f,0.32f):FLinearColor(0.12f,0.12f,0.12f),static_cast<float>(rect.x),static_cast<float>(rect.y),static_cast<float>(rect.width),static_cast<float>(rect.height));
        text(value,rect.x+8,rect.y+FMath::Max(1.0,(rect.height-22)/2),enabled?FColor::White:FColor(160,160,160));return enabled && pointer_clicked(Input,rect);
    };
    if(button(0,HubReducedMotionForced?TEXT("Movimento reduzido forçado nesta execução"):Preferences.reduced_motion?TEXT("Movimento: reduzido"):TEXT("Movimento: normal"),!HubReducedMotionForced)){Preferences.reduced_motion=!Preferences.reduced_motion;SavePresentationPreferences();return;}
    if(button(1,Preferences.high_contrast?TEXT("Contraste: alto"):TEXT("Contraste: padrão"))){Preferences.high_contrast=!Preferences.high_contrast;SavePresentationPreferences();return;}
    if(button(2,FString::Printf(TEXT("Texto dos painéis: %u%%"),Preferences.text_percent))){Preferences.text_percent=Preferences.text_percent==100?125:Preferences.text_percent==125?150:100;SavePresentationPreferences();return;}
    const TCHAR* mode=Preferences.mode==PresentationMode::Auto?TEXT("Auto"):Preferences.mode==PresentationMode::Desktop?TEXT("Desktop"):TEXT("Mobile");
    FString forcedMode;const bool forced=FParse::Value(FCommandLine::Get(),TEXT("Presentation="),forcedMode);
    if(button(3,forced?FString(TEXT("Apresentação desta execução: "))+forcedMode:FString(TEXT("Apresentação: "))+mode,!forced)){Preferences.mode=Preferences.mode==PresentationMode::Auto?PresentationMode::Desktop:Preferences.mode==PresentationMode::Desktop?PresentationMode::Mobile:PresentationMode::Auto;SavePresentationPreferences();return;}
    const TCHAR* timeLabels[]={TEXT("Automático (relógio local)"),TEXT("Amanhecer"),TEXT("Dia"),TEXT("Entardecer"),TEXT("Noite")};
    const TCHAR* nightLabels[]={TEXT("Noite clara"),TEXT("Noite com chuva"),TEXT("Noite com tempestade")};
    const TCHAR* weatherLabels[]={TEXT("Limpo"),TEXT("Chuva"),TEXT("Tempestade")};
    const int32 nightPeriod=UE_ARRAY_COUNT(timeLabels)-1;
    const TCHAR* timeLabel=HubTimePreview==nightPeriod?nightLabels[HubWeatherPreview]:timeLabels[HubTimePreview];
    if(button(4,FString(TEXT("Horário do Hub: "))+timeLabel)){
        if(HubTimePreview==nightPeriod && HubWeatherPreview+1<UE_ARRAY_COUNT(nightLabels)){
            ++HubWeatherPreview;
        }else{
            HubTimePreview=(HubTimePreview+1)%UE_ARRAY_COUNT(timeLabels);
            if(HubTimePreview==nightPeriod || HubTimePreview==0){HubWeatherPreview=0;}
        }
        return;
    }
    if(button(5,FString(TEXT("Clima de teste: "))+weatherLabels[HubWeatherPreview])){
        HubWeatherPreview=(HubWeatherPreview+1)%UE_ARRAY_COUNT(weatherLabels);return;
    }
    bool visionForced=false;
    const auto vision=GetClassicViewPattern(&visionForced);
    const TCHAR* names[]={TEXT("Auto"),TEXT("PortraitStacked"),TEXT("HorizontalSide")};
    if(button(6,FString(visionForced?TEXT("Visão Clássica nesta execução: "):TEXT("Visão Clássica: "))+names[static_cast<int32>(vision)],!visionForced)){
        GConfig->SetString(TEXT("Lobo.Classic"),TEXT("ViewPattern"),names[(static_cast<int32>(vision)+1)%3],GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
        return;
    }
    const Rect close{x+16,y+height-touch-8,(width-40)/2,touch};
    const Rect about{close.x+close.width+8,close.y,close.width,touch};
    DrawRect(FLinearColor(0.06f,0.24f,0.35f),about.x,about.y,about.width,about.height);
    text(TEXT("Sobre"),about.x+8,about.y+(touch-22)/2,FColor::Cyan);
    if(pointer_clicked(Input,about)){OpenAbout();return;}
    DrawRect(FLinearColor(0.08f,0.20f,0.32f),static_cast<float>(close.x),static_cast<float>(close.y),static_cast<float>(close.width),static_cast<float>(close.height));
    text(TEXT("Voltar"),close.x+8,close.y+(touch-22)/2,FColor::White);
    if(pointer_clicked(Input,close) || PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)){Flow.back(false,false);}
}
void AProbeArenaHUD::GrantStoryQaLiteraryItem(){
    auto next=StoryCoverQa;
    if(grant_story_qa_literary_item(StoryQaProgress,next) && SaveLiteraryQaProgress(next,AtlasProgress)){
        StoryQaStatus=TEXT("Item literário de QA recebido.");
        LiteraryQaStatus=StoryQaStatus;
    }
}

void AProbeArenaHUD::RecordStoryNode(std::size_t node,unsigned stars){
    if(!complete_story_node(StoryQaProgress,node,StoryQaLine,stars)){return;}
    rpg::atlas::register_story_qa_completion(AtlasProgress,story_pilot_nodes()[node].id);
    UnrealSaveFiles files(FPaths::ProjectSavedDir()/TEXT("QA/Story"),true);
    const auto keys=StorageKeys(TEXT("station-v1.txt"));
    if(files.ensure_directory() && files.write(keys.temporary,encode_story_progress(StoryQaProgress))
        && files.replace(keys.primary,keys.temporary)){
        StoryQaStatus=TEXT("Estrelas salvas no laboratório.");
        GrantStoryQaLiteraryItem();
        return;
    }
    files.discard(keys.temporary);
    StoryQaStatus=TEXT("Falha ao salvar. Estrelas disponíveis nesta sessão.");
}

bool AProbeArenaHUD::SaveLiteraryQaProgress(const LiteraryCoverQa& cover,const rpg::atlas::QaProgress& atlas){
    if(LiteraryQaReadFailed){return false;}
    UnrealSaveFiles files(FPaths::ProjectSavedDir()/TEXT("QA/Literary"),true);
    const auto keys=StorageKeys(TEXT("progress-v1.txt"));
    if(!files.ensure_directory() || !files.write(keys.temporary,rpg::atlas::encode_literary_qa(cover,atlas))
        || !files.replace(keys.primary,keys.temporary)){
        files.discard(keys.temporary);
        LiteraryQaStatus=TEXT("Falha ao salvar QA. A alteração não foi aplicada.");
        return false;
    }
    StoryCoverQa=cover;
    AtlasProgress=atlas;
    LiteraryQaStatus=TEXT("Progresso de QA salvo.");
    return true;
}

void AProbeArenaHUD::LoadStoryQaProgress(){
    if(!StoryQaLoaded){
        StoryQaLoaded=true;
        UnrealSaveFiles literary(FPaths::ProjectSavedDir()/TEXT("QA/Literary"),true);
        const auto literaryRead=literary.read("progress-v1.txt",4096);
        if(literaryRead.state!=rpg::storage::ReadState::Missing &&
            (literaryRead.state!=rpg::storage::ReadState::Ready ||
             !rpg::atlas::decode_literary_qa(literaryRead.bytes,StoryCoverQa,AtlasProgress))){
            LiteraryQaReadFailed=true;
            LiteraryQaStatus=TEXT("Save literário inválido ou ilegível. Arquivo preservado.");
        }
        UnrealSaveFiles files(FPaths::ProjectSavedDir()/TEXT("QA/Story"),true);
        const auto read=files.read("station-v1.txt",128);
        if(read.state==rpg::storage::ReadState::Ready){
            if(const auto saved=decode_story_progress(read.bytes)){
                StoryQaProgress=*saved;
                const auto& nodes=story_pilot_nodes();
                for(std::size_t i=0;i<nodes.size();++i){
                    if(saved->stars[i]>0){rpg::atlas::register_story_qa_completion(AtlasProgress,nodes[i].id);}
                }
                GrantStoryQaLiteraryItem();
            }
            else{StoryQaStatus=TEXT("Save de QA inválido. Exibindo mapa inicial.");}
        }else if(read.state==rpg::storage::ReadState::Failed){
            StoryQaStatus=TEXT("Não foi possível ler o save de QA.");
        }
    }
}

void AProbeArenaHUD::DrawStoryQa(const Rect& safe){
    LoadStoryQaProgress();
    const auto fittedText=[&](const FString& label,const Rect& bounds,FColor color,float maxScale=1.f){
        float width=0,height=0;
        GetTextSize(label,width,height,HubBodyFont);
        const float scale=FMath::Min3(maxScale,float(bounds.width)/FMath::Max(1.f,width),float(bounds.height)/FMath::Max(1.f,height));
        DrawText(label,color,bounds.x,bounds.y,HubBodyFont,scale);
    };
    const auto button=[&](const Rect& bounds,const FString& label,bool enabled=true,bool selected=false){
        const bool hovered=enabled && contains(bounds,Input.x,Input.y);
        DrawRect(selected || hovered?FLinearColor(0.10f,0.31f,0.42f):FLinearColor(0.055f,0.10f,0.17f),
            bounds.x,bounds.y,bounds.width,bounds.height);
        fittedText(label,{bounds.x+6,bounds.y+10,bounds.width-12,bounds.height-16},
            enabled?FColor::White:FColor(155,172,194));
        return enabled && pointer_clicked(Input,bounds);
    };
    DrawRect(FLinearColor(0.016f,0.029f,0.055f),0,0,Canvas->SizeX,Canvas->SizeY);
    if(safe.width<230 || safe.height<380){
        DrawText(TEXT("Amplie a janela para ver o mapa de QA. Esc volta ao Hub."),FColor::White,safe.x,safe.y);
        return;
    }
    const auto chapterPreview=FindStoryPreview("ultimo-embarque-qa");
    const double titleWidth=chapterPreview.IsEmpty()?safe.width-20:safe.width*0.60-16;
    fittedText(TEXT("HISTÓRIA • QA / ÚLTIMO EMBARQUE"),{safe.x+10,safe.y+6,titleWidth,30},FColor::Cyan);
    if(!chapterPreview.IsEmpty() &&
        button({safe.x+safe.width*0.60,safe.y+4,safe.width*0.40-10,34},TEXT("Assistir prévia"))){
        OpenStoryVideo(chapterPreview);return;
    }
    const double tabWidth=(safe.width-28)/3;
    const TCHAR* labels[]={TEXT("Luminosa"),TEXT("Crepuscular"),TEXT("Sombria")};
    const FLinearColor colors[]={FLinearColor(0.29f,0.88f,0.94f),FLinearColor(0.95f,0.60f,0.27f),FLinearColor(0.66f,0.49f,0.93f)};
    for(int32 i=0;i<3;++i){
        const auto line=static_cast<StoryLine>(i);
        if(button({safe.x+10+i*(tabWidth+4),safe.y+42,tabWidth,42},labels[i],true,StoryQaLine==line)){
            StoryQaLine=line;StoryQaSelection.reset();Pointer.cancel_until_release();return;
        }
    }
    const auto& nodes=story_pilot_nodes();
    const Rect map{safe.x+10,safe.y+94,safe.width-20,safe.height-230};
    const bool narrow=safe.width<620;
    const auto point=[&](const StoryNode& node){
        return narrow?FVector2D(map.x+map.width*0.5,map.y+map.height*node.position.x):
            FVector2D(map.x+map.width*node.position.x,map.y+map.height*node.position.y);
    };
    const auto visible=[&](const StoryNode& node){return !node.line || node.line==StoryQaLine;};
    const auto ink=colors[static_cast<int32>(StoryQaLine)];
    for(const auto& node:nodes){
        if(!visible(node)){continue;}
        for(const auto& next:nodes){
            if(!visible(next) || std::ranges::find(node.next,next.id)==node.next.end()){continue;}
            const auto from=point(node),to=point(next);
            DrawLine(from.X,from.Y,to.X,to.Y,ink,2.f);
        }
    }
    unsigned visibleStars=0;
    std::array<std::string_view,7> visiblePhases{},completedPhases{};
    std::size_t visibleCount=0,completedCount=0;
    for(std::size_t i=0;i<nodes.size();++i){
        const auto& node=nodes[i];
        if(!visible(node)){continue;}
        const auto center=point(node);
        const double width=narrow?FMath::Min(230.0,map.width-10):FMath::Min(154.0,map.width*0.17);
        const double height=narrow?FMath::Min(36.0,map.height*0.17):44.0;
        const Rect bounds{center.X-width*0.5,center.Y-height*0.5,width,height};
        const unsigned stars=StoryQaProgress.stars[i];
        visibleStars+=stars;
        visiblePhases[visibleCount++]=node.id;
        if(stars>0){completedPhases[completedCount++]=node.id;}
        const FString label=FString(UTF8_TO_TCHAR(node.title))+
            (stars?FString::Printf(TEXT(" • %u/3"),stars):story_node_available(StoryQaProgress,i,StoryQaLine)?TEXT(""):TEXT(" • Bloq."));
        if(button(bounds,label,story_node_available(StoryQaProgress,i,StoryQaLine),StoryQaSelection==i)){
            StoryQaSelection=i;Pointer.cancel_until_release();return;
        }
    }
    const double bottom=safe.y+safe.height-126;
    const auto chapter=chapter_completion(std::span(visiblePhases).first(visibleCount),
        std::span(completedPhases).first(completedCount));
    fittedText(FString::Printf(TEXT("Fases: %d/%d • %.0f%% | Estrelas: %u/%d"),
        static_cast<int32>(chapter.completed),static_cast<int32>(chapter.total),
        chapter.percentage().value_or(0),visibleStars,static_cast<int32>(chapter.total*3)),{safe.x+10,bottom,safe.width-20,20},FColor::Yellow);
    if(StoryQaSelection){
        const auto index=*StoryQaSelection;
        const auto& node=nodes[index];
        const bool dialogue=node.kind==StoryNodeKind::Dialogue;
        const TCHAR* description=dialogue?TEXT("A estação aguarda seu próximo passo."):node.kind==StoryNodeKind::Hybrid?
            TEXT("O acesso está bloqueado. Passe pela patrulha para avançar."):TEXT("Encontro local de teste.");
        const auto phasePreview=FindStoryPreview(node.id,true);
        fittedText(description,{safe.x+10,bottom+22,
            phasePreview.IsEmpty()?safe.width-20:safe.width*0.60-16,22},FColor::White);
        if(!phasePreview.IsEmpty() &&
            button({safe.x+safe.width*0.60,bottom+18,safe.width*0.40-10,28},TEXT("Prévia da fase"))){
            OpenStoryVideo(phasePreview);return;
        }
        if(button({safe.x+10,bottom+48,safe.width*0.54,46},dialogue?TEXT("Concluir diálogo"):TEXT("Iniciar combate"))){
            if(dialogue){RecordStoryNode(index,1);StoryQaSelection.reset();}
            else{
                auto session=std::make_unique<PveVisualSession>(pve_lab_definition(node.kind==StoryNodeKind::Boss?PveLabKind::Phased:PveLabKind::Ritual));
                if(Flow.enter_arena(false)){
                    StoryQaBattle=MoveTemp(session);
                    SelectedPveLab=node.kind==StoryNodeKind::Boss?PveLabKind::Phased:PveLabKind::Ritual;
                    PveActive=true;SelectedSlot=0;SelectedTarget.Empty();HasActionFeedback=false;
                    Gesture.cancel();HideTerminalWorldDock();RefreshArenaActors();
                    NextAutomatic=GetWorld()->GetTimeSeconds()+0.5;
                }
            }
            Pointer.cancel_until_release();return;
        }
    }
    if(button({safe.x+safe.width*0.65,bottom+48,safe.width*0.32,46},TEXT("Voltar à estante"))){
        StoryQaSelection.reset();BackFromStoryQa();return;
    }
    fittedText(StoryQaStatus,{safe.x+10,bottom+100,safe.width-20,20},FColor::Cyan);
}

void AProbeArenaHUD::EnterPveLab(rpg::presentation::PveLabKind kind){
    auto& selected=PveLabs[static_cast<std::size_t>(kind)];
    if(!selected){selected=std::make_unique<rpg::presentation::PveVisualSession>(rpg::presentation::pve_lab_definition(kind));}
    else if(selected->finished() || selected->state().stopped){selected->reset();}
    if(Flow.new_attempt_required()){Session.reset();}Flow.acknowledge_new_attempt();
    if(Flow.enter_arena(selected->finished())){TutorialActive=false;PveActive=true;SelectedPveLab=kind;WavesActive=false;SequenceActive=false;SharedActive=false;SelectedSlot=0;SelectedTarget.Empty();Gesture.cancel();Pointer.cancel_until_release();RefreshArenaActors();NextAutomatic=GetWorld()->GetTimeSeconds()+0.5;Message=TEXT("Teste local; consulte objetivo e limites no HUD.");}
}

void AProbeArenaHUD::ReturnToHub(){
    if(Flow.screen()!=UiScreen::Hub && !Flow.return_hub()){return;}HasActionFeedback=false;Gesture.cancel();PopupLines.Empty();SelectedSlot=0;SelectedTarget.Empty();
    if(ClassicLab){
        Session=std::move(ClassicLab->Previous);
        Flow=ClassicLab->PreviousFlow;
        ReferenceProfile=ClassicLab->Profile;
        SessionIsFelipe=ClassicLab->Felipe;
        CastBattleQAActive=ClassicLab->CastQA;
        ClassicLab.reset();
        ClassicAngle.Reset();
        HubPanelRoute=HubRoute::SpecialEvent;
        AtbCarry=0;AtbFrameTime=-1;BattleMenuPage=0;
        RefreshArenaActors();
        Pointer.cancel_until_release();
        return;
    }
    if(AuthoringBattle!=EAuthoringBattle::None){ReturnFromAuthoredBattle();return;}
    if(PubQaBattle){
        const auto result=PubQaBattle->observation();
        const bool victory=result.finished && result.objective_met;
        const bool awarded=PubBoard.finish(victory);
        if(PubSelection){
            RecordPubAttempt(*PubSelection,victory?TEXT("Vitória"):result.finished?TEXT("Derrota"):TEXT("Abandono"),awarded);
        }
        PubStatus=awarded?TEXT("Caçada concluída. Recibo de QA registrado."):
            victory?TEXT("Caçada concluída. O recibo já foi registrado nesta sessão."):
            TEXT("Tentativa encerrada. O objetivo da caçada continua disponível.");
        PubQaBattle.reset();PubSelection.reset();PveActive=false;
        Flow.acknowledge_new_attempt();Flow.open_location();Pointer.cancel_until_release();return;
    }
    if(StoryQaBattle){
        if(StoryQaBattle->observation().objective_met){
            if(StoryCatalogQaActive!=INDEX_NONE){CompleteStoryCatalogQa();}
            else if(StoryQaSelection){RecordStoryNode(*StoryQaSelection,3);}
        }else if(StoryCatalogQaActive!=INDEX_NONE){StoryCatalogQaStatus=TEXT("Fase em aberto. Você pode tentar de novo.");}
        StoryCatalogQaActive=INDEX_NONE;
        StoryQaBattle.reset();StoryQaSelection.reset();PveActive=false;
        Flow.acknowledge_new_attempt();Flow.open_location();Pointer.cancel_until_release();return;
    }
    RitualFormationBattle.reset();
    DraftTitle.Reset();
    if(PveActive || WavesActive || SequenceActive || SharedActive || TutorialActive){Flow.acknowledge_new_attempt();PveActive=false;WavesActive=false;SequenceActive=false;SharedActive=false;TutorialActive=false;RefreshArenaActors();}
    if(BallStoryBattleActive){
        BallStoryBattleActive=false;
        Flow.open_location();
        Pointer.cancel_until_release();
        return;
    }
    if(BossGalleryBattle){
        BossGalleryBattle=false;
        if(Flow.open_location()){OpenBossGallery();}
        return;
    }
    if(HubPanelRoute==HubRoute::Terminal && TerminalNav.return_to_labs(Flow)){Pointer.cancel_until_release();}
    UE_LOG(LogTemp,Display,TEXT("HUB_RETURN attempt=%llu"),static_cast<unsigned long long>(Session.state().progress.attempt));
}
int32 AProbeArenaHUD::DrawInfoPanel(const FString& title,const TArray<FString>& paragraphs,int32& page,bool action,const FString& actionLabel,const FString& closeLabel)
{
    if(Canvas->SizeX<1 || Canvas->SizeY<1){return 0;}
    const auto frame=plan_hub_frame({static_cast<uint32>(Canvas->SizeX),static_cast<uint32>(Canvas->SizeY)},0,HubInsets);
    if(!frame){DrawText(TEXT("Amplie a janela para ler o painel."),FColor::White,8,20);return PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)?1:0;}
    float tw=0,th=0;GetTextSize(TEXT("Ágj"),tw,th,HubBodyFont);
    const float textScale=Preferences.text_percent/100.f;
    const double step=std::max(22.0,static_cast<double>(th)*textScale+4);
    const bool classicDrawer=bUseVerticalStackedClassicView && Flow.screen()==UiScreen::Arena &&
        (title==TEXT("Habilidades e magias") || title==ProbeClassicBagTitle);
    auto panelSpace=frame->safe;
    if(classicDrawer){
        panelSpace.y+=panelSpace.height*0.22;
        panelSpace.height*=0.51;
    }
    auto layout=plan_info_panel(panelSpace,step,action);
    if(!layout && classicDrawer){layout=plan_info_panel(frame->safe,step,action);}
    if(!layout){return PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)?1:0;}
    const auto& p=*layout;
    DrawRect(HubPanel,static_cast<float>(p.box.x),static_cast<float>(p.box.y),static_cast<float>(p.box.width),static_cast<float>(p.box.height));
    const auto button=[&](Rect r,const FString& text,bool enabled){
        DrawRect(enabled?FLinearColor(0.08f,0.20f,0.32f):FLinearColor(0.10f,0.10f,0.12f),static_cast<float>(r.x),static_cast<float>(r.y),static_cast<float>(r.width),static_cast<float>(r.height));
        float w=0,h=0;GetTextSize(text,w,h,HubBodyFont);const float scale=static_cast<float>(std::min(1.0,(r.width-12)/std::max(1.0,static_cast<double>(w))));
        DrawText(text,enabled?FColor::White:FColor(150,150,150),static_cast<float>(r.x+6),static_cast<float>(r.y+8),HubBodyFont,scale);
        return enabled && pointer_clicked(Input,r);
    };
    std::vector<std::string> lines;
    try{
        std::string text=Utf8(title)+"\n\n";
        for(int32 i=0;i<paragraphs.Num();++i){if(i){text+='\n';}text+=Utf8(paragraphs[i]);}
        lines=wrap_text(text,p.body.width,[&](std::string_view value){
            float width=0,height=0;GetTextSize(Text(std::string(value)),width,height,HubBodyFont);return static_cast<double>(width)*textScale;
        });
    }catch(const std::exception&){lines={"Texto indisponível."};}
    const auto slice=text_page(lines.size(),p.capacity,static_cast<std::size_t>(std::max(0,page)));
    page=static_cast<int32>(slice.page);
    for(std::size_t i=slice.begin;i<slice.end;++i){
        DrawText(Text(lines[i]),i==0?FColor::Cyan:FColor::White,static_cast<float>(p.body.x),static_cast<float>(p.body.y+(i-slice.begin)*step),HubBodyFont,textScale);
    }
    const FString previous=FString::Printf(TEXT("Anterior (%d/%d)"),page+1,static_cast<int32>(slice.pages));
    if(button(p.close,closeLabel,true) || PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)){return 1;}
    const bool drag=classicDrawer && Input.released && contains(p.body,Input.origin_x,Input.origin_y);
    const double delta=drag?Input.y-Input.origin_y:0.0;
    if(button(p.previous,previous,slice.page>0) || (slice.page>0 && classicDrawer &&
       (delta>36 || PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollUp)))){--page;}
    if(button(p.next,TEXT("Próxima"),slice.page+1<slice.pages) || (slice.page+1<slice.pages && classicDrawer &&
       (delta< -36 || PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollDown)))){++page;}
    if(p.action && button(*p.action,actionLabel,true)){return 2;}
    return 0;
}
void AProbeArenaHUD::SelectLabScenario(bool felipe){
    if(CastBattleQAActive){
        Session=rpg::presentation::VisualSession(rpg::terminal_lab_setup(),ReferenceProfile);
        CastBattleQAActive=false;
        Flow.acknowledge_new_attempt();
        SelectedSlot=0;
        SelectedTarget.Empty();
        Gesture.cancel();
        Pointer.cancel_until_release();
        DraftTeam=Session.team().selected;
        RefreshArenaActors();
    }
    const bool leavingRitual=PveActive || WavesActive || SequenceActive || SharedActive || TutorialActive;PveActive=false;WavesActive=false;SequenceActive=false;SharedActive=false;TutorialActive=false;
    if(felipe==SessionIsFelipe){if(leavingRitual){RefreshArenaActors();}return;}
    // Preserve each scenario in memory; neither progress ledger is imported into the other.
    if(!AlternateLabSession){
        if(felipe){AlternateLabSession.emplace(rpg::felipe_pilot_setup(PilotTutorial),rpg::CombatProfile::Team);}
        else{AlternateLabSession.emplace(ReferenceProfile==rpg::CombatProfile::Classic?rpg::classic_reference_setup():rpg::terminal_lab_setup(),ReferenceProfile);}
    }
    std::swap(Session,*AlternateLabSession);SessionIsFelipe=felipe;
    Flow.acknowledge_new_attempt();Gesture.cancel();Pointer.cancel_until_release();
    SelectedSlot=0;SelectedTarget.Empty();PopupLines.Empty();BattleMenuPage=0;
    DraftTeam=Session.team().selected;RefreshArenaActors();
    Message=felipe?TEXT("Piloto Felipe — teste local, sem PvP online."):TEXT("Laboratorio de referencia.");
    UE_LOG(LogTemp,Display,TEXT("HUB_LAB_SCENARIO felipe=%d"),felipe?1:0);
}
void AProbeArenaHUD::DrawAnimatedHubLabel(const rpg::presentation::HubHotspot& link,std::size_t index,const FString& labelText,float tx,float ty,float ts,float tw,float th,bool hover,float opacity)
{
    using namespace rpg::presentation;
    const bool future=link.route==HubRoute::Unavailable && link.id!="arena-pvp" && link.id!="library" && link.id!="pub";
    float& hoverAmount=HubLabelHover.FindOrAdd(Text(link.id));
    hoverAmount=HubReducedMotion?(hover?1.f:0.f):FMath::FInterpTo(hoverAmount,hover?1.f:0.f,FMath::Min(GetWorld()->GetDeltaSeconds(),0.1f),8.f);
    const auto motion=label_motion(GetWorld()->GetTimeSeconds(),HubReducedMotion,static_cast<double>(index)*0.65);
    ty+=static_cast<float>(motion.offset_y);
    auto* font=HubLabelFont?HubLabelFont.Get():HubTitleFont.Get();
    const FLinearColor idleInk=((future?FLinearColor(0.32f,0.55f,0.67f):FLinearColor(0.38f,0.72f,0.84f))*1.3f).GetClamped();
    FColor ink=FMath::Lerp(idleInk,FLinearColor(0.82f,0.98f,1.f),hoverAmount).ToFColorSRGB();
    ink.A=static_cast<uint8>(255.f*opacity);
    const FString glowId=TEXT("halo_label_")+Text(link.id);
    const auto* geometry=LabelGlowGeometry.Find(glowId);
    if(auto* texture=UiTexture(glowId);texture && geometry && LabelGlowText.FindRef(glowId)==labelText){
        const float sx=tw*ts/static_cast<float>(geometry->X),sy=th*ts/static_cast<float>(geometry->Y);
        const FLinearColor glowColor(0.18f,0.75f,1.f,FMath::Lerp(0.28f,0.85f,hoverAmount)*opacity);
        DrawTexture(texture,tx-static_cast<float>(geometry->Z)*sx,ty-static_cast<float>(geometry->W)*sy,
            texture->GetSizeX()*sx,texture->GetSizeY()*sy,0,0,1,1,glowColor,BLEND_Translucent);
    }
    DrawText(labelText,ink,tx,ty,font,ts);
}

void AProbeArenaHUD::HideHubNavigation()
{
    HubNavigationAction=INDEX_NONE;
    if(HubNavigationWidget){HubNavigationWidget->SetVisibility(ESlateVisibility::Collapsed);}
}

bool AProbeArenaHUD::ShowHubNavigation(const Rect& first,const Rect& last,bool panoramic)
{
    const auto topLeft=canvas_to_viewport(first.x,first.y,CanvasCoordinates);
    const auto bottomRight=canvas_to_viewport(last.x+last.width,last.y+last.height,CanvasCoordinates);
    if(!CanvasCoordinatesKnown || !topLeft || !bottomRight){HideHubNavigation();return false;}
    if(!HubNavigationAttempted){
        HubNavigationAttempted=true;
        auto* type=LoadClass<UUserWidget>(nullptr,TEXT("/Game/UI/WBP_HubNavigation.WBP_HubNavigation_C"),
            nullptr,LOAD_NoWarn);
        if(type){
            auto* widget=CreateWidget<UUserWidget>(PlayerOwner,type);
            if(widget){
                auto* left=Cast<UButton>(widget->GetWidgetFromName(TEXT("Nav_Left")));
                auto* center=Cast<UButton>(widget->GetWidgetFromName(TEXT("Nav_Center")));
                auto* right=Cast<UButton>(widget->GetWidgetFromName(TEXT("Nav_Right")));
                auto* view=Cast<UButton>(widget->GetWidgetFromName(TEXT("Nav_View")));
                auto* options=Cast<UButton>(widget->GetWidgetFromName(TEXT("Nav_Options")));
                if(left && center && right && view && options){
                    left->OnClicked.AddDynamic(this,&AProbeArenaHUD::HubNavLeft);
                    center->OnClicked.AddDynamic(this,&AProbeArenaHUD::HubNavCenter);
                    right->OnClicked.AddDynamic(this,&AProbeArenaHUD::HubNavRight);
                    view->OnClicked.AddDynamic(this,&AProbeArenaHUD::HubNavView);
                    options->OnClicked.AddDynamic(this,&AProbeArenaHUD::HubNavOptions);
                    HubNavigationWidget=widget;
                    widget->AddToViewport(12);
                }
            }
        }
    }
    if(!HubNavigationWidget){return false;}
    if(auto* labels=Cast<UWidgetSwitcher>(HubNavigationWidget->GetWidgetFromName(TEXT("ViewLabels")))){
        labels->SetActiveWidgetIndex(panoramic?0:1);
    }
    const float viewportScale=FMath::Max(0.01f,UWidgetLayoutLibrary::GetViewportScale(this));
    // Size captions in viewport pixels, then convert to Slate points. Keep the authored widget intact.
    const double cell=(bottomRight->x-topLeft->x)/5.0;
    const double pixels=FMath::Min(15.0*Preferences.text_percent/100.0,(cell-10.0)/5.8);
    const int32 fontSize=FMath::Max(1,FMath::FloorToInt(pixels*.75/viewportScale));
    if(HubNavFontSize!=fontSize){
        for(const TCHAR* name:{TEXT("Caption_0"),TEXT("Caption_1"),TEXT("Caption_2"),TEXT("Caption_3"),TEXT("Caption_Panorama"),TEXT("Caption_4")}){
            if(auto* caption=Cast<UTextBlock>(HubNavigationWidget->GetWidgetFromName(name))){
                auto font=caption->GetFont();
                font.Size=fontSize;
                caption->SetFont(font);
            }
        }
        HubNavFontSize=fontSize;
#if WITH_EDITOR
        if(FCString::Strifind(FCommandLine::Get(),TEXT("HubCaptureText="))){
            UE_LOG(LogTemp,Display,TEXT("LOBO_HUB_UI text=%u nav=UMG size=%d"),Preferences.text_percent,fontSize);
        }
#endif
    }
    const int32 active=panoramic?3:HubArea==rpg::presentation::HubArea::Left?0:
        HubArea==rpg::presentation::HubArea::Right?2:1;
    if(HubNavHighlight!=active){
        const TCHAR* names[]={TEXT("Nav_Left"),TEXT("Nav_Center"),TEXT("Nav_Right"),TEXT("Nav_View"),TEXT("Nav_Options")};
        for(int32 i=0;i<5;++i){
            if(auto* nav=Cast<UButton>(HubNavigationWidget->GetWidgetFromName(names[i]))){
                nav->SetBackgroundColor(i==active?FLinearColor(.02f,.28f,.36f,.97f):FLinearColor(.01f,.035f,.07f,.88f));
            }
        }
        HubNavHighlight=active;
    }
    HubNavigationWidget->SetPositionInViewport(FVector2D(topLeft->x,topLeft->y));
    HubNavigationWidget->SetDesiredSizeInViewport(FVector2D(bottomRight->x-topLeft->x,bottomRight->y-topLeft->y)/viewportScale);
    HubNavigationWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    return true;
}

void AProbeArenaHUD::DrawHub(){
    if(Canvas->SizeX<1 || Canvas->SizeY<1){return;}
#if WITH_EDITOR
    static const bool cityTour=FParse::Param(FCommandLine::Get(),TEXT("HubTour"));
    static const bool captureAreaApplied=[this]{
        FString area;
        if(FParse::Value(FCommandLine::Get(),TEXT("HubCaptureArea="),area)){
            HubArea=area.Equals(TEXT("Left"),ESearchCase::IgnoreCase)?HubArea::Left:
                area.Equals(TEXT("Right"),ESearchCase::IgnoreCase)?HubArea::Right:HubArea::Center;
            HubView=HubView::Focused;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("HubCapturePanorama"))){HubView=HubView::Panoramic;}
        int32 weather=0;
        if(FParse::Value(FCommandLine::Get(),TEXT("HubCaptureWeather="),weather)){
            HubWeatherPreview=FMath::Clamp(weather,0,2);
        }
        int32 requestedText=0;
        if(FParse::Value(FCommandLine::Get(),TEXT("HubCaptureText="),requestedText) &&
            (requestedText==100 || requestedText==125 || requestedText==150)){
            Preferences.text_percent=requestedText;
        }
        if(cityTour){HubTimePreview=2;}
        return true;
    }();
#endif
    const bool focused3D=HubView==HubView::Focused || (HubView==HubView::Auto &&
        (DeviceProfile(Preferences.mode)==Device::Mobile || Canvas->SizeX/float(Canvas->SizeY)<HubAspectThreshold));
    const bool libraryScene=AtlasQaOpen && Flow.screen()==UiScreen::Location && Library3DEnabled &&
        !LibraryAtlasOpen && !LibraryBooksOpen && !StoryCoverPanelOpen;
    const bool pubScene=PubQaOpen && Flow.screen()==UiScreen::Location && Pub3DEnabled && !PubBoardOpen && PubPreview==INDEX_NONE;
    if(!libraryScene && !pubScene){RestoreInteriorCamera();}
    const bool preview3D=!libraryScene && !pubScene && UpdateHub3D(focused3D);
    if(!preview3D){RestoreHubSun();}
    SetSceneFogHidden(preview3D || pubScene);
    auto framePlan=plan_hub_frame({static_cast<uint32>(Canvas->SizeX),static_cast<uint32>(Canvas->SizeY)},0,HubInsets);
    if(!framePlan){DrawText(TEXT("Amplie a janela ou reduza as margens simuladas."),FColor::White,8,20);return;}
    auto& layout=*framePlan;
    if(preview3D && Flow.screen()==UiScreen::Hub){
        const double dpi=FMath::Max(1.f,GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(
            FIntPoint(Canvas->SizeX,Canvas->SizeY)));
        const double extra=FMath::Clamp(48.0*(dpi-1.0),0.0,layout.scene.height-64.0);
        for(auto& item:layout.navigation){item.y-=extra;item.height+=extra;}
        layout.scene.height-=extra;
    }
    Rect controls=layout.safe;
    if(preview3D && focused3D){
        const double width=FMath::Min(static_cast<double>(Canvas->SizeX),Canvas->SizeY*9.0/16.0);
        const double left=(Canvas->SizeX-width)*0.5;
        controls.x=FMath::Max(controls.x,left);
        controls.width=FMath::Min(layout.safe.x+layout.safe.width,left+width)-controls.x;
    }
    const double actionPadding=FMath::Clamp(controls.width*0.04,4.0,12.0);
    const double actionWidth=FMath::Min(160.0,(controls.width-3.0*actionPadding)*0.5);
    const double firstAction=controls.x+actionPadding;
    const double secondAction=firstAction+actionWidth+actionPadding;
#if WITH_EDITOR
    static FString portraitCapture;
    static const bool capturePortrait=FParse::Value(FCommandLine::Get(),TEXT("StoryPortraitCapture="),portraitCapture);
    if(capturePortrait){
        static int32 frames=0;
        if(frames==0){
            int32 line=1;
            FParse::Value(FCommandLine::Get(),TEXT("StoryPortraitLine="),line);
            if(!OpenBallStoryScene(FParse::Param(FCommandLine::Get(),TEXT("StoryPortraitField")))){
                FPlatformMisc::RequestExitWithStatus(false,1);
                return;
            }
            BallStoryIndex=FMath::Clamp(line-1,0,BallStoryLines.Num()-1);
            FString actor;
            if(FParse::Value(FCommandLine::Get(),TEXT("StoryPortraitActor="),actor) && StoryPortraits.Contains(actor)){
                BallStoryLines[BallStoryIndex].Actor=actor;
                LoadStoryPortraitArt(actor);
            }
        }
        DrawBallStoryScene(layout.safe);
        switch(++frames){
        case 38:
            FScreenshotRequest::RequestScreenshot(portraitCapture,false,false);
            break;
        case 77:
            if(FString later;FParse::Value(FCommandLine::Get(),TEXT("StoryPortraitLater="),later)){
                FScreenshotRequest::RequestScreenshot(later,false,false);
            }
            break;
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("StoryMapCapture"))){
        DrawBallStoryMap(layout.safe);
        static int32 mapFrames=0;
        if(++mapFrames==12){
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("A-Bola-Perdida-Mapa.png"),false,false);
        }
        return;
    }
#endif
    const float mx=static_cast<float>(Input.x),my=static_cast<float>(Input.y);
    const bool clicked=Input.tap;
    const auto button=[&](const Rect& rect,const FString& label){
        const bool hover=contains(rect,mx,my);
        DrawRect(hover?FLinearColor(HubCyan.R*0.15f,HubCyan.G*0.15f,HubCyan.B*0.15f,0.92f):HubPanel,
            static_cast<float>(rect.x),static_cast<float>(rect.y),static_cast<float>(rect.width),static_cast<float>(rect.height));
        float width=0,height=0;GetTextSize(label,width,height,HubBodyFont);
        const float scale=static_cast<float>(std::min({1.0,(rect.width-16)/std::max(1.0,static_cast<double>(width)),(rect.height-12)/std::max(1.0,static_cast<double>(height))}));
        DrawText(label,FColor::White,static_cast<float>(rect.x+8),static_cast<float>(rect.y+6),HubBodyFont,scale);
        return clicked && pointer_clicked(Input,rect);
    };
#if WITH_EDITOR
    if(HubWalk.TestStep==2 && (PubQaOpen || AtlasQaOpen) && Flow.screen()==UiScreen::Location){
        static int32 interiorFrames=0;
        if(++interiorFrames==38){
            UE_LOG(LogTemp,Display,TEXT("LOBO_DOOR interior=%s"),PubQaOpen?TEXT("pub"):TEXT("library"));
            if(PubQaOpen){BackFromPubQa();}else{BackFromAtlasQa();}
            return;
        }
    }
#endif
    if(GamesOpen && Flow.screen()==UiScreen::Location){HideTerminalWorldDock();DrawGames(layout.safe);return;}
    if(PubQaOpen && Flow.screen()==UiScreen::Location){HideTerminalWorldDock();
        if(PubBoardOpen || PubPreview!=INDEX_NONE){DrawPubQa(layout.safe);}
        else{DrawInteriorPanorama(layout.safe,DeviceProfile(Preferences.mode),true);}
        return;}
    if(AtlasQaOpen && Flow.screen()==UiScreen::Location){
        HideTerminalWorldDock();
        if(StoryCoverPanelOpen){DrawStoryShelf(layout.safe);}
        else if(LibraryBooksOpen){DrawLibraryBooks(layout.safe,DeviceProfile(Preferences.mode)==Device::Mobile);}
        else if(LibraryAtlasOpen){DrawAtlasQa(layout.safe);}
        else{DrawInteriorPanorama(layout.safe,DeviceProfile(Preferences.mode),false);}
        return;
    }
    if(Flow.screen()==UiScreen::Hub && FParse::Param(FCommandLine::Get(),TEXT("AtlasQA"))
        && InputWindowActive && PlayerOwner->WasInputKeyJustPressed(EKeys::F4) && Flow.open_location()){
        AtlasQaOpen=true;LibraryAtlasOpen=true;AtlasTab=AtlasQaTab::Catalog;
        Pointer.cancel_until_release();return;
    }
    if(StoryQaOpen && Flow.screen()==UiScreen::Location){
        HideTerminalWorldDock();
        if(StoryQaPilotOpen){DrawStoryQa(layout.safe);}
        else{DrawStoryShelf(layout.safe);}
#if WITH_EDITOR
        static FString returnCapture;
        static const bool captureReturn=FParse::Value(FCommandLine::Get(),TEXT("BallStoryReturnCapture="),returnCapture);
        static int32 returnFrames=0;
        if(captureReturn && BallStoryCompleted==2 && StoryShelfChapter && ++returnFrames==15){
            FScreenshotRequest::RequestScreenshot(returnCapture,false,false);
        }
#endif
        return;
    }
    if(Flow.screen()==UiScreen::Hub && FParse::Param(FCommandLine::Get(),TEXT("StoryQA"))){
        if(InputWindowActive && PlayerOwner->WasInputKeyJustPressed(EKeys::F3) && Flow.open_location()){
            StoryQaOpen=true;Pointer.cancel_until_release();return;
        }
    }
    const auto enterBattle=[&](){
        if(Flow.screen()!=UiScreen::Hub && Flow.screen()!=UiScreen::Location){return;}
        if(Flow.new_attempt_required()){Session.reset();}
        if(!Flow.enter_arena(Session.state().combat.battle.phase==rpg::Phase::Finished)){return;}
        NextAutomatic=GetWorld()->GetTimeSeconds()+0.5;
        Gesture.cancel();SelectedSlot=0;SelectedTarget.Empty();
        UE_LOG(LogTemp,Display,TEXT("HUB_BATTLE attempt=%llu"),static_cast<unsigned long long>(Session.state().progress.attempt));
    };
    if(Flow.screen()==UiScreen::Location && HubPanelRoute==HubRoute::Terminal){
        switch(terminal_view(preview3D,Hub3DApproach,TerminalNav.labs_open())){
        case TerminalView::Approach:
            HideTerminalWorldDock();
            Pointer.cancel_until_release();
            return;
        case TerminalView::Tickets:
            DrawTerminalTickets(layout.safe,false,focused3D);
            return;
        case TerminalView::Labs:
            break;
        }
    }
    HideTerminalWorldDock();
    if(!preview3D){DrawRect(FLinearColor(0.015f,0.02f,0.03f),0,0,Canvas->SizeX,Canvas->SizeY);}
    if(Flow.screen()==UiScreen::TeamSetup){DrawTeamSetup();return;}
    if(!HubTexture){
        if(button({layout.safe.x+20,layout.safe.y+170,180,48},TEXT("Equipe / Save"))){if(Flow.new_attempt_required()){Session.reset();Flow.acknowledge_new_attempt();}TeamFormationsOpen=false;TeamMenuPage=0;HubPanelPage=0;DraftTeam=Session.team().selected;Flow.open_team();return;}
        DrawText(TEXT("Hub indisponível. A batalha continua acessível."),FColor::White,static_cast<float>(layout.safe.x+20),static_cast<float>(layout.safe.y+40));
        DrawText(HubError,FColor::Orange,static_cast<float>(layout.safe.x+20),static_cast<float>(layout.safe.y+65));
        if(button({layout.safe.x+20,layout.safe.y+110,180,48},TEXT("Abrir batalha"))){enterBattle();}return;
    }
    auto plan=plan_hub({static_cast<uint32>(HubTexture->GetSizeX()),static_cast<uint32>(HubTexture->GetSizeY())},
        {static_cast<uint32>(layout.scene.width),static_cast<uint32>(layout.scene.height)},DeviceProfile(Preferences.mode),HubArea,HubView,HubAspectThreshold,HubRegions);
    plan.content.x+=layout.scene.x;plan.content.y+=layout.scene.y;
    bool panoramaMoving=false;
    if(preview3D || HubReducedMotion || Flow.screen()!=UiScreen::Hub){
        PanoramaFrom.reset();
        PanoramaTarget.reset();
        PanoramaDragBase.reset();PanoramaDragPlan.reset();PanoramaDragging=false;
    }else{
        const double now=GetWorld()->GetTimeSeconds();
        constexpr double duration=0.45;
        const auto blendRect=[](const Rect& from,const Rect& to,double t){
            return Rect{FMath::Lerp(from.x,to.x,t),FMath::Lerp(from.y,to.y,t),
                FMath::Lerp(from.width,to.width,t),FMath::Lerp(from.height,to.height,t)};
        };
        const auto sameRect=[](const Rect& a,const Rect& b){
            return a.x==b.x && a.y==b.y && a.width==b.width && a.height==b.height;
        };
        const auto displayed=[&](){
            auto current=*PanoramaTarget;
            if(PanoramaFrom){
                const double t=FMath::SmoothStep(0.0,1.0,(now-PanoramaStarted)/duration);
                current.source_uv=blendRect(PanoramaFrom->source_uv,current.source_uv,t);
                current.content=blendRect(PanoramaFrom->content,current.content,t);
            }
            return current;
        };

        if(!PanoramaTarget || (sameRect(PanoramaTarget->source_uv,plan.source_uv)
            && !sameRect(PanoramaTarget->content,plan.content))){
            PanoramaTarget=plan;
            PanoramaFrom.reset();
        }else if(!sameRect(PanoramaTarget->source_uv,plan.source_uv)){
            PanoramaFrom=displayed();
            PanoramaTarget=plan;
            PanoramaStarted=now;
        }
        if(PanoramaFrom && now-PanoramaStarted>=duration){
            PanoramaFrom.reset();
            // A press that began on a moving image cannot select an arriving label.
            if(!PanoramaDragBase && (Input.down || Input.tap)){Pointer.cancel_until_release();Input.tap=false;}
        }
        panoramaMoving=PanoramaFrom.has_value();
        plan=displayed();
    }
    if(!preview3D && Flow.screen()==UiScreen::Hub && plan.view==HubView::Focused && !HubReducedMotion){
        const double now=GetWorld()->GetTimeSeconds();
        if(Input.pressed && contains(plan.content,Input.x,Input.y)){
            PanoramaDragBase=plan;
            PanoramaDragPlan=plan;
            PanoramaDragLastX=Input.x;
            PanoramaDragLastTime=now;
            PanoramaDragVelocity=0;
            PanoramaDragging=false;
        }
        if(PanoramaDragBase && (Input.down || Input.released) && !Input.cancelled){
            const double dx=Input.x-Input.origin_x;
            const double dy=Input.y-Input.origin_y;
            if(!PanoramaDragging && FMath::Abs(dx)>=12 && FMath::Abs(dx)>1.25*FMath::Abs(dy)){
                PanoramaDragging=true;
            }
            if(now>PanoramaDragLastTime){
                if(!Input.released || Input.x!=PanoramaDragLastX){
                    PanoramaDragVelocity=(Input.x-PanoramaDragLastX)/(now-PanoramaDragLastTime);
                    PanoramaDragLastTime=now;
                    PanoramaDragLastX=Input.x;
                }
            }
            if(PanoramaDragging){
                auto dragged=*PanoramaDragBase;
                const auto& viewport=dragged.content;
                auto& crop=dragged.source_uv;
                crop.x=FMath::Clamp(crop.x-dx*crop.width/viewport.width,0.0,1.0-crop.width);
                PanoramaDragPlan=dragged;
            }
        }
        if(PanoramaDragBase && (Input.released || Input.cancelled || !Input.down)){
            if(PanoramaDragging && PanoramaDragPlan){
                PanoramaFrom=*PanoramaDragPlan;
                PanoramaStarted=now;
                const double dx=Input.x-Input.origin_x;
                const double velocity=now-PanoramaDragLastTime<=0.10?PanoramaDragVelocity:0;
                const bool advance=FMath::Abs(dx)>=PanoramaDragBase->content.width*0.18
                    || (FMath::Abs(dx)>=24 && FMath::Abs(velocity)>=550 && velocity*dx>0);
                if(Input.released && !Input.cancelled && advance){
                    const int area=HubArea==HubArea::Left?0:HubArea==HubArea::Center?1:2;
                    const int next=FMath::Clamp(area+(dx<0?1:-1),0,2);
                    if(next!=area){
                        HubArea=next==0?HubArea::Left:next==1?HubArea::Center:HubArea::Right;
                        HubView=HubView::Focused;
                        SavePresentationPreferences();
                    }
                }
                plan=*PanoramaDragPlan;
                panoramaMoving=true;
                Input.tap=false;
                Pointer.cancel_until_release();
            }
            PanoramaDragBase.reset();
            PanoramaDragPlan.reset();
            PanoramaDragging=false;
        }else if(PanoramaDragging && PanoramaDragPlan){
            plan=*PanoramaDragPlan;
            panoramaMoving=true;
            Input.tap=false;
        }
    }

    if(preview3D || HubReducedMotion || Flow.screen()!=UiScreen::Hub || !PanoramaLabels){
        PanoramaLabels=plan;
        PanoramaLabelOpacity=1.f;
    }else if(panoramaMoving){
        PanoramaLabelOpacity=FMath::Max(0.f,PanoramaLabelOpacity-GetWorld()->GetDeltaSeconds()/0.14f);
    }else{
        PanoramaLabels=plan;
        PanoramaLabelOpacity=FMath::Min(1.f,PanoramaLabelOpacity+GetWorld()->GetDeltaSeconds()/0.18f);
    }
    const auto& r=plan.content;const auto& uv=plan.source_uv;
    if(!preview3D){
        FLinearColor tint=FLinearColor::White;
        auto* panorama=ResolveHubAtmosphere(tint);
        DrawTexture(panorama,static_cast<float>(r.x),static_cast<float>(r.y),static_cast<float>(r.width),static_cast<float>(r.height),
        static_cast<float>(uv.x),static_cast<float>(uv.y),static_cast<float>(uv.width),static_cast<float>(uv.height),tint,BLEND_Opaque);}
    const auto line=[&](double x1,double y1,double x2,double y2,FLinearColor color,double stroke){
        DrawLine(static_cast<float>(x1),static_cast<float>(y1),static_cast<float>(x2),static_cast<float>(y2),color,static_cast<float>(stroke));
    };
    const bool city=preview3D && Flow.screen()==UiScreen::Hub;
    const double headerX=city?controls.x:layout.header.x;
    const double touch=48.0*FMath::Max(1.f,GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(
        FIntPoint(Canvas->SizeX,Canvas->SizeY)));
    const bool storyShortcut=!TutorialCompleted.standard && (city || layout.safe.width>=350);
    const int count=3+int(storyShortcut)+int(!UE_BUILD_SHIPPING);
    const bool wide=!focused3D && controls.width>=300+count*FMath::Max(124.0,touch+4);
    const double stripWidth=FMath::Min(controls.width-(wide?300.0:0.0),count*FMath::Max(144.0,touch+4));
    const double stripX=controls.x+(controls.width-stripWidth)*(wide?1.0:0.5);
    const double stripY=layout.header.y+(wide?4:58);
    const double tileHeight=FMath::Max(50.0,touch);
    const Rect actions{stripX,stripY,stripWidth,tileHeight};
    if(city){
        DrawRect(FLinearColor(.009f,.022f,.05f,.78f),headerX,layout.header.y,wide?286:controls.width,56);
        line(headerX+12,layout.header.y+55,headerX+58,layout.header.y+55,HubCyan,2);
    }
    const auto shortcut=[&](int id,const Rect& legacy,const FString& full,const FString& shortName){
        if(!city){return button(legacy,full);}
        const double pitch=stripWidth/count;
        const double gap=FMath::Clamp(pitch-touch,0.0,4.0);
        const Rect box{stripX+id*pitch+gap/2,stripY,pitch-gap,tileHeight};
        const bool hot=InputWindowActive && contains(box,mx,my);
        const FLinearColor ink=(id==3 && storyShortcut)?FLinearColor(1.f,.69f,.21f):HubCyan;
        DrawRect(hot?FLinearColor(.03f,.17f,.24f,.95f):FLinearColor(.01f,.035f,.07f,.84f),
            box.x,box.y,box.width,box.height);
        DrawRect(ink,box.x,box.y+box.height-2,box.width,hot?3:1);
        const double cx=box.x+(wide?16:box.width*.5),cy=box.y+(wide?box.height*.5:14);
        const auto stroke=[&](double a,double b,double c,double d){line(cx+a,cy+b,cx+c,cy+d,ink,1.6);};
        if(id==0){
            stroke(-4,-4,0,-8);stroke(0,-8,4,-4);stroke(4,-4,0,0);stroke(0,0,-4,-4);
            stroke(-8,7,-5,3);stroke(-5,3,5,3);stroke(5,3,8,7);
        }else if(id==1){
            stroke(-5,-7,7,0);stroke(7,0,-5,7);stroke(-5,7,-5,-7);
        }else if(id==2){
            stroke(-8,0,0,-5);stroke(0,-5,8,0);stroke(8,0,0,5);stroke(0,5,-8,0);
            stroke(-8,4,0,9);stroke(0,9,8,4);
        }else if(id==3 && storyShortcut){
            stroke(-8,-5,0,-3);stroke(0,-3,8,-5);stroke(0,-3,0,7);
            stroke(-8,-5,-8,5);stroke(8,-5,8,5);stroke(-8,5,0,7);stroke(0,7,8,5);
        }else{
            for(int i=-1;i<=1;++i){stroke(-8,i*6,8,i*6);stroke(i*4,i*6-2,i*4,i*6+2);}
        }
        const FString& caption=wide?full:shortName;
        float w=0,h=0;GetTextSize(caption,w,h,HubBodyFont);
        const double space=box.width-(wide?34:6);
        const float desired=(wide?.83f:.74f)*Preferences.text_percent/100.f;
        const float scale=FMath::Min3(desired,static_cast<float>(space/FMath::Max(w,1.f)),
            static_cast<float>((box.height-(wide?8:24))/FMath::Max(h,1.f)));
        DrawText(caption,FColor::White,wide?box.x+28:cx-w*scale*.5,
            box.y+(box.height+(wide?0:21)-h*scale)*.5,HubBodyFont,scale);
        return clicked && pointer_clicked(Input,box);
    };
    if(HubLogo){DrawTexture(HubLogo,static_cast<float>(headerX+12),static_cast<float>(layout.header.y+4),48,48,0,0,1,1,FLinearColor::White,BLEND_Translucent);}
    DrawText(HubTitle,HubCyan.ToFColorSRGB(),static_cast<float>(headerX+68),static_cast<float>(layout.header.y+4),HubTitleFont);
    DrawText(TEXT("CODINOME: ")+HubCodename,FColor::White,static_cast<float>(headerX+68),static_cast<float>(layout.header.y+28),HubBodyFont,0.75f);
    if(Flow.screen()==UiScreen::Options){DrawPreferences();return;}
    if(Flow.screen()==UiScreen::Hub && shortcut(2,{firstAction,layout.header.y+112,actionWidth,48},Hub3DEnabled?TEXT("Ver Hub 2D"):TEXT("Ver Hub 3D"),TEXT("Hub 2D"))){
        Hub3DEnabled=!Hub3DEnabled;
        if(!Hub3DEnabled){RestoreHub3DCamera();}
        Pointer.cancel_until_release();
        return;
    }
    if(Flow.screen()==UiScreen::Hub && shortcut(1,{secondAction,layout.header.y+60,actionWidth,48},TEXT("Rever abertura"),TEXT("Abertura"))){Message=TEXT("Preparando abertura local...");StartIntro();return;}
    if(Flow.screen()==UiScreen::Hub && shortcut(0,{firstAction,layout.header.y+60,actionWidth,48},TEXT("Equipe / Save"),TEXT("Equipe"))){
        if(Flow.new_attempt_required()){Session.reset();Flow.acknowledge_new_attempt();}
        TeamFormationsOpen=false;TeamMenuPage=0;HubPanelPage=0;DraftTeam=Session.team().selected;TeamStatus=TEXT("Seleção atual. Aplicar inicia nova tentativa; salvar usa a equipe já aplicada.");Flow.open_team();return;
    }
    if(Flow.screen()==UiScreen::Location && HubPanelRoute==HubRoute::SpecialEvent && !LabSearchInfo){
        const double width=FMath::Min(420.0,layout.safe.width-16);
        const double x=layout.safe.x+(layout.safe.width-width)*0.5;
        const double y=layout.safe.y+FMath::Max(0.0,(layout.safe.height-204.0)*0.5);
        DrawRect(FLinearColor(.02f,.045f,.08f,.95f),x-6,y,width+12,204);
        DrawText(TEXT("LAB-EXP"),FColor::Cyan,x+8,y+6,HubTitleFont);
        if(button({x,y+40,width,48},TEXT("Combate Clássico"))){
            const auto previous=Flow;
            if(!ClassicLab && Flow.enter_arena(false)){
                ClassicLab.emplace(FBeforeClassicLab{std::move(Session),previous,ReferenceProfile,SessionIsFelipe,CastBattleQAActive});
                ReferenceProfile=rpg::CombatProfile::Classic;
                Session=rpg::presentation::VisualSession(rpg::classic_reference_setup(),ReferenceProfile);
                SessionIsFelipe=false;CastBattleQAActive=false;
                AtbCarry=0;AtbFrameTime=-1;ClassicAngle.Reset();
                Gesture.cancel();SelectedSlot=0;SelectedTarget.Empty();BattleMenuPage=0;
                NextAutomatic=GetWorld()->GetTimeSeconds()+0.5;
                Message=TEXT("Combate Clássico · Treino sem recompensas");
                RefreshArenaActors();
                Pointer.cancel_until_release();
            }
        }else if(button({x,y+94,width,48},TEXT("Eventos · A Bola Perdida"))){
            LabSearchInfo=true;HubPanelPage=0;Pointer.cancel_until_release();
        }else if(button({x,y+148,width,48},TEXT("Voltar ao Hub")) || PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)){
            Flow.back(false,false);Pointer.cancel_until_release();
        }
        return;
    }
    if(Flow.screen()==UiScreen::Location && HubPanelRoute==HubRoute::SpecialEvent){
        TArray<FString> text={TEXT("A BOLA PERDIDA — BUSCA CLÁSSICA"),TEXT("Nas nuvens, um garoto chuta e o jovem Lobo espalma a bola para a Terra. Com as mães proibindo a descida, as crianças organizam uma busca secreta."),TEXT("Recupere a bola antes que a tempestade atinja 100%. A busca tem três ações próprias e preserva o combate padrão."),TEXT("Regras de teste. Buscar soma 25 pontos. Concentrar dá mais 25 na próxima busca. A tempestade sobe 15 por ação. Avançar reduz 20 antes da subida. Há diálogo em 50%. Apenas a conclusão fica salva localmente, sem recompensas.")};
        const auto result=DrawInfoPanel(TEXT("LAB - EXP | EVENTOS ESPECIAIS"),text,HubPanelPage,true,TEXT("Iniciar busca clássica"),TEXT("Voltar ao Lab-Exp"));
        if(result==1){LabSearchInfo=false;}else if(result==2){LabSearchInfo=false;Search.reset();SearchActive=true;HubPanelPage=0;Pointer.cancel_until_release();}return;
    }
    if(Flow.screen()==UiScreen::Location){
        if(HubPanelRoute==HubRoute::Terminal){
            const double x=layout.safe.x+12,w=std::max(48.0,std::min(400.0,layout.safe.width-24)),y=layout.header.y+104;
            if(RitualFormationMenu){
                const double menuY=layout.safe.y+12;
                DrawRect(HubPanel,layout.safe.x,layout.safe.y,layout.safe.width,layout.safe.height);
                DrawText(TEXT("RITUAL LOCAL · PREPARAÇÃO"),FColor::Cyan,x,menuY,HubBodyFont);
                if(button({x,menuY+34,w,42},TEXT("Jogar com Felipe · padrão"))){
                    RitualFormationMenu=false;EnterPveLab(PveLabKind::Ritual);return;
                }
                for(int32 slot=1;slot<=3;++slot){
                    const auto& ids=RitualFormations[slot-1];
                    const FString label=ids.size()==3?
                        FString::Printf(TEXT("Formação %d · %s / %s / %s"),slot,*Text(ids[0]),*Text(ids[1]),*Text(ids[2])):
                        FString::Printf(TEXT("Formação %d · Vazia"),slot);
                    if(!button({x,menuY+34+slot*46,w,42},label)){continue;}
                    try{
                        rpg::TeamSelection selection(rpg::terminal_lab_setup());
                        if(ids.size()!=3 || selection.select(ids)!=rpg::SelectionError::None){
                            RitualFormationStatus=TEXT("Salve três personagens em Equipe / Save primeiro.");
                            Pointer.cancel_until_release();return;
                        }
                        auto setup=selection.compose();
                        rpg::PveDefinition ritual;
                        ritual.id="ritual-formacoes-qa";ritual.attempt_id="ritual-formacoes-qa-1";ritual.boss_id="B1";
                        ritual.roster=std::move(setup.roster);ritual.rules=std::move(setup.rules);
                        ritual.loadouts=std::move(setup.loadouts);
                        auto battle=std::make_unique<PveVisualSession>(std::move(ritual));
                        Flow.acknowledge_new_attempt();
                        if(!Flow.enter_arena(false)){return;}
                        RitualFormationBattle=MoveTemp(battle);RitualFormationMenu=false;
                        PveActive=true;SelectedPveLab=PveLabKind::Ritual;
                        TutorialActive=false;WavesActive=false;SequenceActive=false;SharedActive=false;
                        SelectedSlot=0;SelectedTarget.Empty();HasActionFeedback=false;
                        Gesture.cancel();Pointer.cancel_until_release();RefreshArenaActors();
                        NextAutomatic=GetWorld()->GetTimeSeconds()+0.5;
                        Message=TEXT("Ritual de QA com formação salva. Vença B1.");
                    }catch(const std::exception&){
                        RitualFormationStatus=TEXT("Não foi possível usar esta formação no Ritual.");
                    }
                    return;
                }
                DrawText(RitualFormationStatus,FColor::Orange,x,menuY+220,HubBodyFont,0.7f);
                if(button({x,layout.safe.y+layout.safe.height-48,w,42},TEXT("Voltar aos laboratórios"))){
                    RitualFormationMenu=false;Pointer.cancel_until_release();
                }
                return;
            }
            if(TerminalNav.lab_page()!=3 && button({x,y+290,w,48},TEXT("Tutorial A Bola Perdida >"))){TerminalNav.open_tutorial();Pointer.cancel_until_release();return;}
            DrawText(FString::Printf(TEXT("TERMINAL — TESTES LOCAIS %d/4"),TerminalNav.lab_page()+1),FColor::Cyan,static_cast<float>(x),static_cast<float>(y-35),HubBodyFont,0.8f);
            if(TerminalNav.lab_page()==3){
                if(button({x,y,w,48},TEXT("Tutorial padrao — A Bola Perdida"))){
                    StartStandardTutorial();
                    return;
                }
                if(button({x,y+54,w,48},TEXT("< Outros laboratorios"))){TerminalNav.show_first_lab_page();Pointer.cancel_until_release();return;}
                if(button({x,y+108,w,48},TEXT("Voltar aos bilhetes"))){TerminalNav.close_labs();Pointer.cancel_until_release();return;}return;
            }
            if(TerminalNav.lab_page()==0){
                if(button({x,y,w,48},TEXT("Laboratorio de equipe"))){SelectLabScenario(false);enterBattle();return;}
                if(button({x,y+54,w,48},TEXT("Ritual local — Preparar equipe"))){
                    UnrealSaveFiles files(FPaths::ProjectSavedDir()/TEXT("QA/Formations"),true);
                    for(int32 slot=1;slot<=3;++slot){
                        RitualFormations[slot-1]=ReadFormation(files,FormationKeys(TEXT("equipe"),slot));
                    }
                    RitualFormationMenu=true;RitualFormationStatus.Reset();Pointer.cancel_until_release();return;
                }
                if(button({x,y+108,w,48},TEXT("Ritual — fases do chefe"))){EnterPveLab(rpg::presentation::PveLabKind::Phased);return;}
                if(button({x,y+162,w,48},TEXT("Ondas consecutivas — Felipe"))){
                    if(!Waves){Waves=std::make_unique<rpg::presentation::WaveVisualSession>();}else if(Waves->finished() || Waves->state().stopped){Waves->reset();}
                    if(Flow.new_attempt_required()){Session.reset();}Flow.acknowledge_new_attempt();
                    if(Flow.enter_arena(Waves->finished())){TutorialActive=false;WavesActive=true;PveActive=false;SequenceActive=false;SharedActive=false;SelectedSlot=0;SelectedTarget.Empty();Gesture.cancel();Pointer.cancel_until_release();RefreshArenaActors();NextAutomatic=GetWorld()->GetTimeSeconds()+0.5;Message=TEXT("Conclua as duas ondas; transicoes seguem WaveV2.");}return;
                }
            }else if(TerminalNav.lab_page()==1){
                if(button({x,y,w,48},TEXT("Kouryshuu — pontuação por dano"))){EnterPveLab(rpg::presentation::PveLabKind::Score);return;}
                if(button({x,y+54,w,48},TEXT("Sobrevivencia — 3 turnos do chefe"))){EnterPveLab(rpg::presentation::PveLabKind::Survival);return;}
            }
            if(TerminalNav.lab_page()==1){
                const auto enterSequence=[&](bool phases){
                    auto& selected=SequenceLabs[phases?1:0];
                    if(!selected){selected=std::make_unique<rpg::presentation::SequentialVisualSession>(rpg::presentation::sequential_lab_definition(phases));}else if(selected->finished() || selected->state().stopped){selected->reset();}
                    if(Flow.new_attempt_required()){Session.reset();}Flow.acknowledge_new_attempt();
                    if(Flow.enter_arena(selected->finished())){TutorialActive=false;SequenceActive=true;SequencePhased=phases;WavesActive=false;PveActive=false;SharedActive=false;SelectedSlot=0;SelectedTarget.Empty();Gesture.cancel();Pointer.cancel_until_release();RefreshArenaActors();NextAutomatic=GetWorld()->GetTimeSeconds()+0.5;Message=TEXT("Chefe com HP continuo; janela de 4 acoes por equipe.");}
                };
                if(button({x,y+108,w,48},TEXT("3 equipes — fases do chefe"))){enterSequence(true);return;}
                if(button({x,y+162,w,48},TEXT("3 equipes — kit fixo do chefe"))){enterSequence(false);return;}
            }
            if(TerminalNav.lab_page()==2){
                const auto enterShared=[&](bool global){
                    auto& selected=SharedLabs[global?1:0];
                    if(!selected){selected=std::make_unique<rpg::presentation::SharedVisualSession>(rpg::presentation::shared_lab_definition(global));}else if(selected->finished() || selected->state().stopped){selected->reset();}
                    if(Flow.new_attempt_required()){Session.reset();}Flow.acknowledge_new_attempt();
                    if(Flow.enter_arena(selected->finished())){TutorialActive=false;SharedActive=true;SharedGlobalSpecial=global;SequenceActive=false;WavesActive=false;PveActive=false;SelectedSlot=0;SelectedTarget.Empty();Gesture.cancel();Pointer.cancel_until_release();RefreshArenaActors();NextAutomatic=GetWorld()->GetTimeSeconds()+0.5;Message=TEXT("Tres frentes ativas, um chefe. Consulte escopos e proximo ataque local.");}
                };
                if(button({x,y,w,48},TEXT("3 frentes — ataques locais"))){enterShared(false);return;}
                if(button({x,y+54,w,48},TEXT("3 frentes — especial global"))){enterShared(true);return;}
            }
            const double nav=(w-8)/2;
            if(button({x,y+216,nav,48},TerminalNav.lab_page()==0?TEXT("Mais modos >"):TerminalNav.lab_page()==1?TEXT("Frentes locais >"):TEXT("< Primeiros modos"))){TerminalNav.advance_lab_page();Pointer.cancel_until_release();return;}
            if(button({x+nav+8,y+216,nav,48},TEXT("Voltar"))){TerminalNav.close_labs();Pointer.cancel_until_release();return;}return;
        }
        TArray<FString> paragraphs;paragraphs.Add(HubPanelBody);
        const int32 result=DrawInfoPanel(HubPanelTitle,paragraphs,HubPanelPage,HubPanelRoute==HubRoute::Terminal || HubPanelRoute==HubRoute::Battle,HubPanelRoute==HubRoute::Battle?TEXT("Testar Felipe (local)"):TEXT("Abrir batalha"));
        if(result==1){Flow.back(false,false);}else if(result==2){SelectLabScenario(HubPanelRoute==HubRoute::Battle);enterBattle();}return;
    }
    const auto openDestination=[&](const HubHotspot& link){
        if(link.id=="games"){
            if(Flow.open_location()){
                HubPanelRoute=link.route;
                GamesOpen=true;Pointer.cancel_until_release();
            }
            return;
        }
        if(link.id=="pub"){
            if(Flow.open_location()){
                HubPanelRoute=link.route;
                PubQaOpen=true;PubSelection.reset();
                Pub3DEnabled=preview3D;
                Pointer.cancel_until_release();
            }
            return;
        }
        if(link.id=="library"){
            if(Flow.open_location()){
                HubPanelRoute=link.route;
                AtlasQaOpen=true;
                Library3DEnabled=preview3D;
                Pointer.cancel_until_release();
            }
            return;
        }
        if(link.route==HubRoute::Battle){enterBattle();return;}
        HubPanelRoute=link.route;HubPanelTitle=Text(link.label);
        if(link.id=="arena-pvp"){HubPanelRoute=HubRoute::Battle;HubPanelTitle=TEXT("Arena PvP — piloto local temporario");HubPanelBody=TEXT("Acesso de teste ao piloto Felipe contra ECO-1 e ECO-2 controlados localmente. A1 ativa, A2 passiva e A3 em area. Nao e PvP, nao ha jogadores remotos ou servico online. Progresso e save separados do laboratorio do Terminal.");}
        else if(link.route==HubRoute::Terminal){
            HubPanelBody=TEXT("Escolha um bilhete para acessar os destinos disponíveis.");
        }else if(link.route==HubRoute::SpecialEvent){HubPanelTitle=HubEventTitle;HubPanelBody=HubEventBody;}
        else{HubPanelBody=TEXT("Em breve. Este local está mapeado no panorama, mas seu sistema ainda não foi implementado. Nenhuma compra, recompensa, partida online ou alteração de progresso será executada aqui.");}
        TerminalShortcutOpen=TerminalShortcutReturned=false;
        TerminalSector=HubArea;
        TerminalCameraSide=TerminalSector==HubArea::Left?-1.0:TerminalSector==HubArea::Right?1.0:0.0;
        HubPanelPage=0;TerminalNav.show_first_lab_page();TerminalFirstTicket=0;TerminalNav.close_labs();Flow.open_location();
    };
#if !UE_BUILD_SHIPPING
    if(Flow.screen()==UiScreen::Hub && shortcut(count-1,{firstAction,layout.header.y+164,actionWidth,48},TEXT("Editar jogo"),TEXT("Editor"))){
        AuthoringStatus.Reset();AuthoringPanel=EAuthoringPanel::Menu;HideHubNavigation();Pointer.cancel_until_release();return;
    }
#endif
    if(storyShortcut && Flow.screen()==UiScreen::Hub &&
        shortcut(3,{secondAction,layout.header.y+112,actionWidth,48},TEXT("Começar história"),TEXT("História"))){
        for(const auto& link:HubLinks){
            if(link.route==HubRoute::Terminal){openDestination(link);Pointer.cancel_until_release();return;}
        }
    }
    if(preview3D){
        auto visibleScene=layout.scene;
        if(focused3D){
            const double width=FMath::Min(static_cast<double>(Canvas->SizeX),Canvas->SizeY*9.0/16.0);
            const double height=static_cast<double>(Canvas->SizeY);
            const double left=(Canvas->SizeX-width)*0.5;
            const double top=(Canvas->SizeY-height)*0.5;
            const double right=FMath::Min(visibleScene.x+visibleScene.width,left+width);
            const double bottom=FMath::Min(visibleScene.y+visibleScene.height,top+height);
            visibleScene.x=FMath::Max(visibleScene.x,left);
            visibleScene.y=FMath::Max(visibleScene.y,top);
            visibleScene.width=right-visibleScene.x;
            visibleScene.height=bottom-visibleScene.y;
        }
        DrawHub3DWeather(visibleScene);

        if(const auto* destination=DrawHub3DScene(visibleScene,focused3D,actions)){openDestination(*destination);return;}
    }
    if(!preview3D && PanoramaLabelOpacity>0.f) for(std::size_t index=0;index<HubLinks.size();++index){
        const auto& link=HubLinks[index];
        const auto projected=project_hotspot(*PanoramaLabels,link);if(!projected){continue;}
        const FString labelText=Text(rpg::presentation::hub_uppercase(link.label));
        float tw=0,th=0;GetTextSize(labelText,tw,th,HubLabelFont?HubLabelFont.Get():HubTitleFont.Get());
        const double scale=std::min(0.9,(r.width-24)/std::max(1.0,static_cast<double>(tw)));
        const double width=std::min(tw*scale+24,r.width),height=std::max(32.0,th*scale+12.0);
        const Rect label{std::clamp(projected->label_x-width/2,r.x,r.x+r.width-width),
            std::clamp(projected->label_y-height/2,r.y,r.y+r.height-height),width,height};
        const auto hit=minimum_target(label,r,48);if(!hit){continue;}
        const bool hover=!panoramaMoving && PanoramaLabelOpacity>=1.f && InputWindowActive && contains(*hit,mx,my);
        if(Preferences.high_contrast){DrawRect(HubPanel,static_cast<float>(label.x),static_cast<float>(label.y-3),static_cast<float>(label.width),static_cast<float>(label.height+6));}
        if(Preferences.high_contrast){line(label.x+5,label.y+label.height,label.x+label.width-5,label.y+label.height,HubCyan,1);}
        DrawAnimatedHubLabel(link,index,labelText,label.x+12,label.y+6,scale,tw,th,hover,PanoramaLabelOpacity);
        if(!panoramaMoving && PanoramaLabelOpacity>=1.f && pointer_clicked(Input,*hit)){openDestination(link);return;}
    }
    const bool panoramic=preview3D?!focused3D:plan.view==rpg::presentation::HubView::Panoramic;
    const bool umg=ShowHubNavigation(layout.navigation[0],layout.navigation[4],panoramic);
    const auto navClick=[&](int32 index,const TCHAR* label){
        return umg?HubNavigationAction==index:button(layout.navigation[index],label);
    };
    const auto focus=[&](rpg::presentation::HubArea area){
        HubFollow.Set(false);
        HubArea=area;
        HubView=HubView::Focused;
        SavePresentationPreferences();
    };
    if(navClick(0,TEXT("Esquerda")) || PlayerOwner->WasInputKeyJustPressed(EKeys::Left)){
        focus(rpg::presentation::HubArea::Left);
    }
    if(navClick(1,TEXT("Centro"))){focus(rpg::presentation::HubArea::Center);}
    if(navClick(2,TEXT("Direita")) || PlayerOwner->WasInputKeyJustPressed(EKeys::Right)){
        focus(rpg::presentation::HubArea::Right);
    }
    if(navClick(3,panoramic?TEXT("Focar área"):TEXT("Panorama"))){
        HubFollow.Set(false);
        HubView=panoramic?rpg::presentation::HubView::Focused:rpg::presentation::HubView::Panoramic;
        SavePresentationPreferences();
    }
    if(navClick(4,TEXT("Opções"))){Flow.open_options();HideHubNavigation();}
    HubNavigationAction=INDEX_NONE;
#if WITH_EDITOR
    static FString capturePath;
    static const bool capture=FParse::Value(FCommandLine::Get(),TEXT("HubCapture="),capturePath);
    static FString laterCapturePath;
    static const bool laterCapture=FParse::Value(FCommandLine::Get(),TEXT("HubCaptureLater="),laterCapturePath);
    static int32 captureFrames=0;
    if(capture && preview3D && Flow.screen()==UiScreen::Hub){
        ++captureFrames;
        // For the optional tour, reuse one world per viewport and exercise the real slide.
        const int32 shot=cityTour?(captureFrames-1)/190:0;
        const int32 frame=captureFrames-190*shot;
        const int32 wing=focused3D?shot%3:0;
        const bool night=shot>=(focused3D?3:1);
        const TCHAR* name=focused3D?(wing==0?TEXT("Center"):wing==1?TEXT("Left"):TEXT("Right")):TEXT("Panorama");
        // The simulation advances at a fixed rate for matching shots. Measure real elapsed time instead.
        static double previous=0;
        static TArray<double> samples;
        const double wall=FPlatformTime::Seconds();
        if(frame==1){samples.Reset();}
        if(frame>45 && frame<=180 && (frame<90 || frame>95)){
            samples.Add((wall-previous)*1000.0);
        }
        previous=wall;
        if(frame==180 && !samples.IsEmpty()){
            samples.Sort();
            UE_LOG(LogTemp,Display,TEXT("LOBO_HUB_FRAMES n=%d median_ms=%.3f p95_ms=%.3f reduced=%d"),
                samples.Num(),samples[samples.Num()/2],samples[FMath::CeilToInt(samples.Num()*0.95)-1],HubReducedMotion?1:0);
        }
        if(cityTour){
            if(frame==90){
                const FString file=FString::Printf(TEXT("%s/%s-%d-%d.png"),*capturePath,name,night?4:2,HubWeatherPreview);
                FScreenshotRequest::RequestScreenshot(file,true,false);
            }
            if(frame==190){
                HubArea=wing==0?HubArea::Left:wing==1?HubArea::Right:HubArea::Center;
                if(!focused3D){HubArea=HubArea::Center;}
                if(shot+1>=(focused3D?3:1)){HubTimePreview=4;}
            }
        }else if(captureFrames==90){FScreenshotRequest::RequestScreenshot(capturePath,true,false);}
        if(laterCapture && captureFrames==240){FScreenshotRequest::RequestScreenshot(laterCapturePath,true,false);}
    }
#endif
}




bool AProbeArenaHUD::SaveStormSealEquipment(bool equip){
    if(!TutorialCompleted.standard || !StormSealSaveReadable){return false;}
    auto files=StoryProgressFiles(TEXT("Tutorials"));
    try{
        auto bag=rpg::inventory::load(files,rpg::inventory::Mode::Standard);
        bag.storm_equipped=equip;
        rpg::inventory::save(files,bag);
    }catch(const std::exception&){
        TutorialInventoryStatus=TEXT("Não foi possível salvar a alteração.");
        return false;
    }
    StormSealEquipped=equip;
    TutorialInventoryStatus=equip?TEXT("Equipamento salvo."):TEXT("Selo devolvido ao inventário.");
    UE_LOG(LogTemp,Display,TEXT("TUTORIAL_SEAL_EQUIPPED %d"),equip?1:0);
    return true;
}

#if WITH_EDITOR
void AProbeArenaHUD::RunBallStorySmoke(bool reopen){
    const auto done=[](bool passed){
        UE_LOG(LogTemp,Display,TEXT("BALL_STORY_SMOKE passed=%d"),passed?1:0);
        FString capture;
        if(!passed || !FParse::Value(FCommandLine::Get(),TEXT("BallStoryReturnCapture="),capture)){
            FPlatformMisc::RequestExitWithStatus(false,passed?0:1);
        }
    };
    LoadBallStoryProgress();
    if(FParse::Param(FCommandLine::Get(),TEXT("BallStoryResetSmoke"))){
        if(BallStoryCompleted!=2 || !TutorialCompleted.standard || !StormSealEquipped || !ResetBallStoryPath()){
            done(false);return;
        }
        LoadBallStoryProgress();
        done(BallStorySaveReadable && BallStoryCompleted==0 && TutorialCompleted.standard && StormSealEquipped);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("BallStoryResetReopen"))){
        const bool restored=BallStorySaveReadable && BallStoryCompleted==0 && TutorialCompleted.standard && StormSealEquipped;
        UE_LOG(LogTemp,Display,TEXT("BALL_STORY_RESET_REOPEN completed=%d seal=%d"),BallStoryCompleted,StormSealEquipped);
        done(restored);
        return;
    }
    if(reopen){
        if(BallStoryCompleted!=2 || !TutorialCompleted.standard || !StormSealEquipped ||
           !StartStandardTutorial(true)){done(false);return;}
        const auto view=Tutorial->state();
        const auto ally=std::ranges::find_if(view.combat.battle.fighters,[](const rpg::Fighter& fighter){
            return fighter.definition.id=="CHAR_FELIPE_JOVEM";
        });
        PrepareInventoryView();
        TutorialInventoryOpen=false;
        const bool bonus=ally!=view.combat.battle.fighters.end() && ally->definition.max_health==31 &&
            SealBaseHP==30 && SealBoostHP==ally->definition.max_health;
        if(FParse::Param(FCommandLine::Get(),TEXT("EquipmentSmoke"))){
            using namespace rpg::inventory;
            const auto standard=ProbeEquipmentLines(Bag{Mode::Standard,false,{{"SET_STD_4P_WIND",1}}});
            const auto fixed=ProbeEquipmentLines(Bag{Mode::Classic,false,{{"EQ_CLS_WPN_01",1}}});
            const auto mismatch=ProbeEquipmentLines(Bag{Mode::Classic,false,{{"SET_STD_4P_WIND",1}}});
            const bool atlasOk=ProbeCheckAtlasStats();
            UE_LOG(LogTemp,Display,TEXT("ATLAS_MODES_SMOKE passed=%d"),int(atlasOk));
            const bool ok=atlasOk && standard.size()==2 && standard.back().find("Velocidade +25")!=std::string::npos &&
                standard.back().find("+25%")==std::string::npos && fixed.size()==2 &&
                fixed.back().find("Ataque +28")!=std::string::npos && mismatch.size()==2 &&
                mismatch.back().find("Sem ficha")!=std::string::npos;
            UE_LOG(LogTemp,Display,TEXT("EQUIPMENT_SMOKE passed=%d"),int(ok));
            if(!ok){done(false);return;}
        }
        UE_LOG(LogTemp,Display,TEXT("BALL_STORY_REOPEN stage=%d seal=%d bonus=%d"),BallStoryCompleted,StormSealEquipped,bonus);
        done(bonus);
        return;
    }
    if(BallStoryCompleted!=0 || TutorialCompleted.standard || !Flow.open_location() ||
       !OpenBallStoryScene() || !CompleteBallStoryStage(1) || !OpenBallStoryScene(true)){
        done(false);return;
    }
    BallStoryIndex=INDEX_NONE;
    StoryQaOpen=true;
    StoryShelfBook=1;
    StoryShelfChapter=0;
    for(int32 attempt=0;attempt<2;++attempt){
        if(!StartStandardTutorial(true)){done(false);return;}
        Tutorial->acknowledge();
        for(int32 step=0;step<20 && !ActiveFinished();++step){
            const auto view=ActiveState();
            const auto result=view.automatic?StepActiveBattle():SubmitActiveSlot(view.revision,1,"ELEMENTAL_VENTO");
            if(!result.accepted()){done(false);return;}
            ShowActionFeedback(result);
        }
        if(!Tutorial->hud().objective_met || BallStoryCompleted!=2 || !TutorialCompleted.standard ||
           !Flow.finish() || !SaveStormSealEquipment(true)){done(false);return;}
        ReturnToHub();
        LoadBallStoryProgress();
        const bool onMap=Flow.screen()==rpg::presentation::UiScreen::Location &&
            StoryQaOpen && StoryShelfBook==1 && StoryShelfChapter &&
            story_chapters(1)[*StoryShelfChapter].id=="a-bola-perdida" && !BallStoryBattleActive;
        if(!onMap || !BallStorySaveReadable || BallStoryCompleted!=2 ||
           BallStoryHitAt<0 || BallStoryGuardAt<0 || BallStoryHealAt<0){done(false);return;}
        UE_LOG(LogTemp,Display,TEXT("BALL_STORY_MAP_RETURN saved=%d hit=1 guard=1 heal=1"),BallStoryCompleted);
    }
    done(true);
}
#endif

std::vector<std::string> ProbeClassicInventoryLines(){
    auto files=StoryProgressFiles(TEXT("Tutorials"));
    try{
        const auto bag=rpg::inventory::load(files,rpg::inventory::Mode::Classic);
        std::vector<std::string> lines{"Memória · Equipamentos fixos da campanha"};
        if(bag.items.empty()){lines.emplace_back("Mochila vazia.");}
        for(const auto& line:ProbeEquipmentLines(bag)){lines.push_back(line);}
        lines.emplace_back("Consulta · O uso de consumíveis ainda está em preparação.");
        return lines;
    }catch(const std::exception&){return {"Modo Clássico · Registro indisponível. Arquivo preservado."};}
}

void AProbeArenaHUD::DrawTutorialInventory(bool fromTutorial){
    const bool owned=TutorialCompleted.standard;
    TArray<FString> lines{
        TEXT("Coleção · Relíquias e conjuntos"),
        TEXT("Felipe · A Bola Perdida · 1-2"),
        owned?TEXT("Selo da Tempestade · 1"):TEXT("Selo da Tempestade · Conclua A Bola Perdida para desbloquear."),
        SealBaseHP>0?FString::Printf(TEXT("PV máximos · Sem selo %d · Com selo %d (+5%%)"),SealBaseHP,SealBoostHP):
            FString(TEXT("Selo · +5% de PV máximos na próxima tentativa.")),
        owned && StormSealEquipped?TEXT("Equipado em Felipe."):TEXT("Espaço de selo livre.")
    };
    if(StormSealSaveReadable){
        if(SealBaseHP>0){lines.Add(FString::Printf(TEXT("Próxima tentativa · %d PV"),owned && StormSealEquipped?SealBoostHP:SealBaseHP));}
        lines.Append(StandardEquipmentLines);
    }
    if(!fromTutorial){
        lines.Add(FString::Printf(TEXT("Item de troca de skin literária · Quantidade: %d"),StoryCoverQa.has_item?1:0));
        lines.Add(StoryCoverQa.unlocked()?TEXT("Item consumido no desbloqueio da edição física do Volume 1."):
            TEXT("Obtenção no piloto Último Embarque. Use o item no Volume 1 após completar o volume de QA."));
    }
    if(!StormSealSaveReadable){lines.Add(TEXT("O registro local de equipamento está indisponível."));}
    if(!TutorialInventoryStatus.IsEmpty()){lines.Add(TutorialInventoryStatus);}
    const int32 action=DrawInfoPanel(TEXT("Modo Padrão · Inventário"),lines,TutorialInventoryPage,
        owned && StormSealSaveReadable,StormSealEquipped?TEXT("Desequipar"):TEXT("Equipar em Felipe"),TEXT("Voltar"));
    if(action==1){
        TutorialInventoryOpen=false;
        Pointer.cancel_until_release();
    }else if(action==2){
        SaveStormSealEquipment(!StormSealEquipped);
        Pointer.cancel_until_release();
    }
}

void AProbeArenaHUD::DrawTeamSetup(){
    if(TutorialInventoryOpen){DrawTutorialInventory(false);return;}
    const auto frame=plan_hub_frame({static_cast<uint32>(Canvas->SizeX),static_cast<uint32>(Canvas->SizeY)},0,HubInsets);
    if(!frame){return;}
    const auto& safe=frame->safe;
    if(!PopupLines.IsEmpty()){if(DrawInfoPanel(PopupTitle,PopupLines,PopupPage)==1){PopupLines.Empty();}return;}
    DrawRect(HubPanel,static_cast<float>(safe.x),static_cast<float>(safe.y),static_cast<float>(safe.width),static_cast<float>(safe.height));
    DrawText(TEXT("EQUIPE E PROGRESSO LOCAL"),FColor::Cyan,static_cast<float>(safe.x+12),static_cast<float>(safe.y+8),HubBodyFont);
    const auto team=Session.team();
    // One catalog member per page keeps touch targets usable in small viewports.
    const int32 count=static_cast<int32>(team.available.size());
    HubPanelPage=FMath::Clamp(HubPanelPage,0,FMath::Max(0,count-1));
    const double width=std::max(48.0,safe.width-24);
    const double row=52;
    const int32 capacity=FMath::Max(1,static_cast<int32>((safe.height-140)/row));
    const int32 pages=((TeamFormationsOpen?6:(UE_BUILD_SHIPPING?8:9))+capacity-1)/capacity;
    TeamMenuPage=FMath::Clamp(TeamMenuPage,0,pages-1);
    const auto footer=[&](int index,const FString& label){
        Rect rect{safe.x+12+index*(width/3),safe.y+safe.height-56,width/3-4,48};
        DrawRect(FLinearColor(0.08f,0.20f,0.32f),static_cast<float>(rect.x),static_cast<float>(rect.y),static_cast<float>(rect.width),static_cast<float>(rect.height));
        float tw=0,th=0;GetTextSize(label,tw,th,HubBodyFont);const float scale=static_cast<float>(std::min(1.0,(rect.width-8)/std::max(1.0,static_cast<double>(tw))));
        DrawText(label,FColor::White,static_cast<float>(rect.x+4),static_cast<float>(rect.y+12),HubBodyFont,scale);
        return pointer_clicked(Input,rect);
    };
    if(footer(0,TEXT("Voltar"))){if(TeamFormationsOpen){TeamFormationsOpen=false;TeamMenuPage=0;}else{Flow.back(false,false);}return;}
    if(footer(1,TEXT("Anterior"))){TeamMenuPage=FMath::Max(0,TeamMenuPage-1);return;}
    if(footer(2,TEXT("Próxima"))){TeamMenuPage=FMath::Min(pages-1,TeamMenuPage+1);return;}
    DrawText(FString::Printf(TEXT("Rascunho: %d | Página %d/%d"),static_cast<int32>(DraftTeam.size()),TeamMenuPage+1,pages),FColor::White,static_cast<float>(safe.x+12),static_cast<float>(safe.y+28),HubBodyFont,0.7f);
    const auto button=[&](int index,const FString& label){
        if(index/capacity!=TeamMenuPage){return false;}
        Rect rect{safe.x+12,safe.y+52+(index%capacity)*row,width,48};
        if(rect.y+rect.height>safe.y+safe.height){return false;}
        DrawRect(FLinearColor(0.08f,0.20f,0.32f),static_cast<float>(rect.x),static_cast<float>(rect.y),static_cast<float>(rect.width),static_cast<float>(rect.height));
        float tw=0,th=0;GetTextSize(label,tw,th,HubBodyFont);
        const float scale=static_cast<float>(std::min(1.0,(width-12)/std::max(1.0,static_cast<double>(tw))));
        DrawText(label,FColor::White,static_cast<float>(rect.x+6),static_cast<float>(rect.y+10),HubBodyFont,scale);
        return pointer_clicked(Input,rect);
    };
    if(TeamFormationsOpen){
        UnrealSaveFiles files(FPaths::ProjectSavedDir()/TEXT("QA/Formations"),true);
        const auto valid=[&](const std::vector<std::string>& ids){
            return ids.size()==3 && ids[0]!=ids[1] && ids[0]!=ids[2] && ids[1]!=ids[2] &&
                std::ranges::all_of(ids,[&](const auto& id){return std::ranges::find(team.available,id)!=team.available.end();});
        };
        for(int32 slot=0;slot<3;++slot){
            const auto keys=FormationKeys(CastBattleQAActive?TEXT("elenco-qa"):SessionIsFelipe?(PilotTutorial?TEXT("tutorial"):TEXT("felipe")):
                ReferenceProfile==rpg::CombatProfile::Classic?TEXT("classico"):TEXT("equipe"),slot+1);
            if(button(slot*2,FString::Printf(TEXT("Salvar rascunho na formação %d"),slot+1))){
                if(!valid(DraftTeam)){TeamStatus=TEXT("Escolha três personagens distintos antes de salvar.");}
                else{
                    const auto bytes=DraftTeam[0]+"\n"+DraftTeam[1]+"\n"+DraftTeam[2];
                    const bool saved=files.ensure_directory() && files.write(keys.temporary,bytes) &&
                        files.replace(keys.primary,keys.temporary);
                    TeamStatus=saved?TEXT("Formação salva."):TEXT("Não foi possível salvar a formação.");
                }
                OpenInfo(TEXT("Formações"),{Utf8(TeamStatus)});return;
            }
            if(button(slot*2+1,FString::Printf(TEXT("Carregar formação %d"),slot+1))){
                auto ids=ReadFormation(files,keys);
                if(valid(ids)){
                    DraftTeam=MoveTemp(ids);TeamFormationsOpen=false;TeamMenuPage=0;
                    TeamStatus=TEXT("Formação carregada no rascunho. Use Aplicar equipe para jogar com ela.");
                }else{TeamStatus=TEXT("Formação vazia ou incompatível com este elenco.");}
                OpenInfo(TEXT("Formações"),{Utf8(TeamStatus)});return;
            }
        }
        return;
    }
    if(count>0){
        const auto& id=team.available[HubPanelPage];const auto found=std::ranges::find(DraftTeam,id);
        const bool selected=found!=DraftTeam.end();
        if(button(0,FString::Printf(TEXT("%s %s (%d/%d)"),selected?TEXT("[X]"):TEXT("[ ]"),*Text(id),HubPanelPage+1,count))){
            if(selected){DraftTeam.erase(found);}else{DraftTeam.push_back(id);}return;
        }
        if(button(1,TEXT("Próximo personagem"))){HubPanelPage=(HubPanelPage+1)%count;return;}
    }
    if(button(2,TEXT("Aplicar equipe (nova tentativa)"))){
        try{const auto error=Session.select_team(DraftTeam);if(error==rpg::SelectionError::None){RefreshArenaActors();SelectedSlot=0;SelectedTarget.Empty();Gesture.cancel();}TeamStatus=error==rpg::SelectionError::None?TEXT("Equipe aplicada; progresso preservado."):TEXT("Equipe inválida: selecione de 1 a 5 IDs disponíveis, sem repetição.");}
        catch(const std::exception& e){TeamStatus=Text(e.what());}OpenInfo(TEXT("Equipe / Save"),{Utf8(TeamStatus)});return;
    }
    const FString directory=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("LocalProgress"));
    const bool pilot=SessionIsFelipe;
    const FString filename=CastBattleQAActive?TEXT("elenco-qa-v1.save"):pilot?(PilotTutorial?TEXT("felipe-tutorial-v1.save"):TEXT("felipe-pilot-v1.save")):TEXT("progress-v1.save");
    UnrealSaveFiles files(directory,true);
    if(button(3,TEXT("Salvar progresso aplicado"))){
        try{
            const auto bytes=Session.export_save();
            rpg::storage::save_progress(files,StorageKeys(filename),bytes);
            TeamStatus=FString::Printf(TEXT("Progresso salvo em Saved/LocalProgress/%s."),*filename);
        }catch(const std::exception& e){TeamStatus=Text(e.what());}OpenInfo(TEXT("Equipe / Save"),{Utf8(TeamStatus)});return;
    }
    if(button(4,TEXT("Carregar progresso (nova tentativa)"))){
        try{
            Session.import_save(rpg::storage::load_progress(files,StorageKeys(filename)));
            RefreshArenaActors();SelectedSlot=0;SelectedTarget.Empty();Gesture.cancel();DraftTeam=Session.team().selected;TeamStatus=TEXT("Progresso carregado. Nova tentativa; batalha anterior não é restaurada.");
        }catch(const std::exception& e){TeamStatus=Text(e.what());}OpenInfo(TEXT("Equipe / Save"),{Utf8(TeamStatus)});return;
    }
#if !UE_BUILD_SHIPPING
    if(button(8,TEXT("Catálogos de equipamentos (desenvolvimento)"))){
        OpenEquipmentCatalog(ReferenceProfile==rpg::CombatProfile::Classic);return;
    }
#endif
    if(button(7,TEXT("Inventário"))){
        LoadStoryQaProgress();
        LoadTutorialProgress();PrepareInventoryView();
        Pointer.cancel_until_release();
        return;
    }
    if(button(6,TEXT("Formações de equipe"))){TeamFormationsOpen=true;TeamMenuPage=0;return;}
    if(button(5,TEXT("Ver mensagem / resultado da operação"))){OpenInfo(TEXT("Equipe / Save"),{Utf8(TeamStatus)});return;}
}

void AProbeArenaHUD::LoadPubHistory(){
    if(PubHistoryLoaded){return;}
    PubHistoryLoaded=true;
    UnrealSaveFiles files(FPaths::ProjectSavedDir()/TEXT("QA/Pub"),true);
    const auto keys=StorageKeys(TEXT("history-v1.txt"));
    const auto stored=rpg::storage::bounded_read(files,keys.primary,16384);
    if(stored.state==rpg::storage::ReadState::Ready){
        FString(UTF8_TO_TCHAR(stored.bytes.c_str())).ParseIntoArrayLines(PubHistory);
        if(PubHistory.Num()>40){PubHistory.SetNum(40);}
    }
}

void AProbeArenaHUD::RecordPubAttempt(std::size_t contract,const TCHAR* result,bool receipt){
    LoadPubHistory();
    PubHistory.Insert(FString(UTF8_TO_TCHAR(rpg::hunt::qa_contracts[contract].title))+TEXT(" · ")+result+
        (receipt?TEXT(" · Recibo de QA"):TEXT("")),0);
    if(PubHistory.Num()>40){PubHistory.SetNum(40);}
    UnrealSaveFiles files(FPaths::ProjectSavedDir()/TEXT("QA/Pub"),true);
    const auto keys=StorageKeys(TEXT("history-v1.txt"));
    if(!(files.ensure_directory() && files.write(keys.temporary,Utf8(FString::Join(PubHistory,TEXT("\n")))) &&
        files.replace(keys.primary,keys.temporary))){
        UE_LOG(LogTemp,Warning,TEXT("Não foi possível gravar o histórico local do Pub."));
    }
}
void AProbeArenaHUD::OpenStoryCatalogQa(){
    StoryCatalogQaOpen=true;StoryCatalogQaPage=0;StoryCatalogQaActive=INDEX_NONE;
    StoryCatalogQaPhases.Reset();StoryCatalogQaCompleted.Reset();
    StoryCatalogQaSaveReadable=true;
    StoryCatalogQaStatus=TEXT("Catálogo de fases de QA indisponível.");
    FString text;
    TSharedPtr<FJsonObject> root;
    double version=0;
    const TArray<TSharedPtr<FJsonValue>>* phases=nullptr;
    if(!FFileHelper::LoadFileToString(text,*(FPaths::ProjectContentDir()/
        TEXT("Presentation/data/presentation/story-phase-plan.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(text),root) || !root ||
        !root->TryGetNumberField(TEXT("schemaVersion"),version) || version!=1 ||
        !root->TryGetArrayField(TEXT("qaPilot"),phases) || !phases || phases->IsEmpty()){return;}
    TArray<StoryCatalogQaPhase> parsed;
    TSet<FString> ids;
    for(const auto& value:*phases){
        const TSharedPtr<FJsonObject>* item=nullptr;
        FString id,title,encounter;
        if(!value || !value->TryGetObject(item) || !item || !*item ||
            !(*item)->TryGetStringField(TEXT("id"),id) || id.IsEmpty() || id.Len()>64 ||
            id.Contains(TEXT("\n")) || id.Contains(TEXT("\r")) || ids.Contains(id) ||
            !(*item)->TryGetStringField(TEXT("title"),title) || title.TrimStartAndEnd().IsEmpty() ||
            !(*item)->TryGetStringField(TEXT("encounter"),encounter) ||
            (encounter!=TEXT("ritual") && encounter!=TEXT("phased"))){return;}
        ids.Add(id);
        parsed.Add({MoveTemp(id),MoveTemp(title),encounter==TEXT("ritual")?PveLabKind::Ritual:PveLabKind::Phased});
    }
    StoryCatalogQaPhases=MoveTemp(parsed);
    UnrealSaveFiles files(FPaths::ProjectSavedDir()/TEXT("QA/StoryCatalog"),true);
    const auto stored=rpg::storage::bounded_read(files,"completed-v1.txt",16384);
    if(stored.state==rpg::storage::ReadState::Failed){
        StoryCatalogQaSaveReadable=false;
        StoryCatalogQaStatus=TEXT("Save de QA ilegível. Arquivo preservado.");
        return;
    }
    if(stored.state==rpg::storage::ReadState::Ready){
        TArray<FString> lines;
        Text(stored.bytes).ParseIntoArrayLines(lines);
        for(const auto& id:lines){if(ids.Contains(id)){StoryCatalogQaCompleted.Add(id);}}
    }
    StoryCatalogQaStatus=TEXT("Trilha de QA · sem recompensas");
}

void AProbeArenaHUD::StartStoryCatalogQa(int32 index){
    if(!StoryCatalogQaPhases.IsValidIndex(index) || !StoryCatalogQaSaveReadable){return;}
    for(int32 i=0;i<index;++i){
        if(!StoryCatalogQaCompleted.Contains(StoryCatalogQaPhases[i].id)){return;}
    }
    const auto kind=StoryCatalogQaPhases[index].encounter;
    auto battle=std::make_unique<PveVisualSession>(pve_lab_definition(kind));
    Flow.acknowledge_new_attempt();
    if(!Flow.enter_arena(false)){return;}
    StoryCatalogQaActive=index;StoryQaBattle=MoveTemp(battle);SelectedPveLab=kind;
    PveActive=true;WavesActive=false;SequenceActive=false;SharedActive=false;TutorialActive=false;
    SelectedSlot=0;SelectedTarget.Empty();HasActionFeedback=false;
    Gesture.cancel();Pointer.cancel_until_release();HideTerminalWorldDock();RefreshArenaActors();
    NextAutomatic=GetWorld()->GetTimeSeconds()+0.5;
}

void AProbeArenaHUD::CompleteStoryCatalogQa(){
    const auto& phase=StoryCatalogQaPhases[StoryCatalogQaActive];
    TArray<FString> lines;
    for(const auto& item:StoryCatalogQaPhases){
        if(item.id==phase.id || StoryCatalogQaCompleted.Contains(item.id)){lines.Add(item.id);}
    }
    UnrealSaveFiles files(FPaths::ProjectSavedDir()/TEXT("QA/StoryCatalog"),true);
    const auto keys=StorageKeys(TEXT("completed-v1.txt"));
    if(files.ensure_directory() && files.write(keys.temporary,Utf8(FString::Join(lines,TEXT("\n")))) &&
        files.replace(keys.primary,keys.temporary)){
        StoryCatalogQaCompleted.Add(phase.id);StoryCatalogQaStatus=TEXT("Fase concluída e progresso salvo.");
    }else{
        files.discard(keys.temporary);StoryCatalogQaStatus=TEXT("Falha ao salvar a conclusão.");
    }
}