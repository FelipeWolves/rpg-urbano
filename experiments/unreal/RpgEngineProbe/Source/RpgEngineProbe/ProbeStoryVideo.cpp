#include "ProbeArena.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "IWebBrowserWindow.h"
#include "SWebBrowser.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace {
bool IsStoryVideoId(const FString& id){
    if(id.Len()!=11){return false;}
    for(const TCHAR ch:id){
        if(!((ch>=TEXT('A') && ch<=TEXT('Z')) || (ch>=TEXT('a') && ch<=TEXT('z')) ||
            (ch>=TEXT('0') && ch<=TEXT('9')) || ch==TEXT('-') || ch==TEXT('_'))){return false;}
    }
    return true;
}
}

FString AProbeArenaHUD::FindStoryPreview(std::string_view id,bool phase){
    if(!StoryPreviewCatalogLoaded){
        StoryPreviewCatalogLoaded=true;
        FString text;
        TSharedPtr<FJsonObject> root;
        double version=0;
        if(FFileHelper::LoadFileToString(text,*(FPaths::ProjectContentDir()/
            TEXT("Presentation/data/presentation/story-previews.json"))) &&
            FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(text),root) && root &&
            root->TryGetNumberField(TEXT("schemaVersion"),version) && version==1){
            const auto load=[&](const TCHAR* field,TMap<FString,FString>& previews){
                const TSharedPtr<FJsonObject>* entries=nullptr;
                if(!root->TryGetObjectField(field,entries) || !entries || !*entries){return;}
                for(const auto& entry:(*entries)->Values){
                    FString videoId;
                    if(entry.Value && entry.Value->TryGetString(videoId) && IsStoryVideoId(videoId)){
                        previews.Add(FString(entry.Key.ToView()),MoveTemp(videoId));
                    }
                }
            };
            load(TEXT("chapters"),StoryChapterPreviews);
            load(TEXT("pilotPhases"),StoryPilotPhasePreviews);
        }
    }
    const FUTF8ToTCHAR converted(id.data(),static_cast<int32>(id.size()));
    return (phase?StoryPilotPhasePreviews:StoryChapterPreviews).FindRef(FString(converted.Length(),converted.Get()));
}

void AProbeArenaHUD::OpenStoryVideo(const FString& videoId){
    if(StoryVideoOverlay || !IsStoryVideoId(videoId)){return;}
    auto* viewport=GetWorld()->GetGameViewport();
    if(!viewport){return;}
    const FString clientUrl=TEXT("https://com.yourcompany.rpgengineprobe/");
    const FString embedUrl=TEXT("https://www.youtube.com/embed/")+videoId+TEXT("?playsinline=1");
    const FString html=FString::Printf(TEXT(
        "<!doctype html><html lang='pt-BR'><head><meta charset='utf-8'>"
        "<meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<meta name='referrer' content='strict-origin-when-cross-origin'>"
        "<style>html,body{margin:0;width:100%%;height:100%%;background:#111;color:#fff}"
        "iframe{width:100%%;height:100%%;border:0;display:block}</style></head>"
        "<body><iframe title='Prévia no YouTube' src='%s' "
        "allow='encrypted-media; picture-in-picture' referrerpolicy='strict-origin-when-cross-origin'>"
        "</iframe></body></html>"),*embedUrl);
    const auto browser=SNew(SWebBrowser)
#if PLATFORM_ANDROID
        .InitialURL(TEXT("about:blank"))
#else
        .InitialURL(clientUrl)
        .ContentsToLoad(html)
#endif
        .ShowControls(false)
        .ShowAddressBar(false)
        .SupportsThumbMouseButtonNavigation(false)
        .OnBeforePopup_Lambda([](FString,FString){return true;})
        .OnBeforeNavigation_Lambda([clientUrl,embedUrl](const FString& url,const FWebNavigationRequest& request){
            return request.bIsMainFrame && url!=clientUrl && url!=embedUrl && url!=TEXT("about:blank");
        });
#if PLATFORM_ANDROID
    browser->LoadString(html,clientUrl);
#endif
    StoryVideoOverlay=SNew(SBorder)
        .BorderBackgroundColor(FLinearColor(0.07f,0.09f,0.14f,1.f))
        .Padding(FMargin(14,10))
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)
            [
                SNew(STextBlock).Text(FText::FromString(TEXT("Prévia do capítulo · YouTube")))
            ]
            + SVerticalBox::Slot().FillHeight(1.f)
            [
                browser
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,8,0,0)
            [
                SNew(SButton)
                .ContentPadding(FMargin(12,8))
                .Text(FText::FromString(TEXT("Voltar ao capítulo")))
                .OnClicked_UObject(this,&AProbeArenaHUD::OnStoryVideoCloseClicked)
            ]
        ];
    Pointer.cancel_until_release();
    viewport->AddViewportWidgetContent(StoryVideoOverlay.ToSharedRef(),100);
}

FReply AProbeArenaHUD::OnStoryVideoCloseClicked(){
    CloseStoryVideo();
    return FReply::Handled();
}

void AProbeArenaHUD::CloseStoryVideo(bool restoreFocus){
    if(!StoryVideoOverlay){return;}
    if(auto* world=GetWorld()){
        if(auto* viewport=world->GetGameViewport()){viewport->RemoveViewportWidgetContent(StoryVideoOverlay.ToSharedRef());}
    }
    StoryVideoOverlay.Reset();
    if(restoreFocus){
        Pointer.cancel_until_release();
        if(FSlateApplication::IsInitialized()){FSlateApplication::Get().SetAllUserFocusToGameViewport();}
    }
}