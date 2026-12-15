#include "ProbeArena.h"
#include "Engine/GameViewportClient.h"
#include "Engine/UserInterfaceSettings.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace {
struct FLoboNotice { const TCHAR* Title; const TCHAR* Path; };
constexpr FLoboNotice LoboNotices[]={
    {TEXT("FreeType"),TEXT("Common/FreeType.txt")},
    {TEXT("HarfBuzz"),TEXT("Common/HarfBuzz.txt")},
    {TEXT("libpng"),TEXT("Common/libpng.txt")},
    {TEXT("Ogg e Vorbis"),TEXT("Common/OggVorbis.txt")},
    {TEXT("Opus"),TEXT("Common/Opus.txt")},
    {TEXT("curl"),TEXT("Common/curl.txt")},
    {TEXT("nghttp2"),TEXT("Common/nghttp2.txt")},
    {TEXT("OpenSSL"),TEXT("Common/OpenSSL.txt")},
#if PLATFORM_WINDOWS
    {TEXT("Chromium e CEF"),TEXT("Win64/CEF3.txt")},
    {TEXT("libwebsockets"),TEXT("Win64/WebSockets.txt")},
    {TEXT("oneTBB"),TEXT("Win64/oneTBB.txt")},
    {TEXT("zlib"),TEXT("Win64/zlib.txt")},
#elif PLATFORM_ANDROID
    {TEXT("AndroidX e Kotlin · Apache 2.0"),TEXT("Android/AndroidX.txt")},
    {TEXT("Google Play · componentes"),TEXT("Android/Services.txt")},
#endif
};
}

void AProbeArenaHUD::OpenAbout(int32 section, int32 page)
{
    auto* viewport=GetWorld()->GetGameViewport();
    if(!viewport){return;}
    if(LocalTextOverlay){CloseLocalTextOverlay(false);}
    AboutSection=section;
    const auto rows=SNew(SScrollBox);
    const FLinearColor accent(0.23f,0.88f,1.f);
    const int32 size=FMath::RoundToInt(15.f*Preferences.text_percent/100.f);
    auto label=[size,accent](const FString& value,bool heading=false){
        return SNew(STextBlock).Text(FText::FromString(value)).AutoWrapText(true)
            .WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)
            .Font(FCoreStyle::GetDefaultFontStyle(heading?"Bold":"Regular",heading?size+3:size))
            .ColorAndOpacity(heading?accent:FLinearColor::White);
    };
    auto paragraph=[&](const FString& value,bool heading=false){
        rows->AddSlot().Padding(6,6)[label(value,heading)];
    };
    auto button=[&](const FString& title,int32 next,int32 part=0){
        return SNew(SBox).MinDesiredHeight(48.f).MinDesiredWidth(48.f)
        [SNew(SButton).ButtonColorAndOpacity(FLinearColor(0.06f,0.22f,0.32f))
            .VAlign(VAlign_Center).ContentPadding(FMargin(12,6))
            .OnClicked_Lambda([this,next,part]{
                if(next < -2){CloseLocalTextOverlay();}
                else{OpenAbout(next,part);}
                return FReply::Handled();
            })[label(title)]];
    };
    auto link=[&](const FString& title,int32 next,int32 part=0){
        rows->AddSlot().Padding(0,3)[button(title,next,part)];
    };
    FString title;
    if(section==-2){
        title=TEXT("Sobre");
        FString version;
        GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"),TEXT("ProjectVersion"),version,GGameIni);
        paragraph(TEXT("Contos de Um Lobo na Cidade"),true);
        paragraph(TEXT("Mundus Lupis Disco  ·  LOBO"));
        paragraph(version.IsEmpty()?FString(TEXT("Versão de desenvolvimento")):FString(TEXT("Versão "))+version);
        link(TEXT("Licenças e créditos"),-1);
    }else if(section==-1){
        title=TEXT("Licenças e créditos");
        paragraph(TEXT("Universo e narrativa"),true);
        paragraph(TEXT("Contos de Um Lobo na Cidade\nVolume 1  ·  A Bola Perdida\nAbertura  ·  Sonhando"));
        paragraph(TEXT("Som"),true);
        paragraph(TEXT("Chute contra a parede  ·  1skyland\nFreesound 543167  ·  CC0 1.0"));
        paragraph(TEXT("Tecnologia"),true);
        paragraph(TEXT("Contos de Um Lobo na Cidade uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.\nUnreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved."));
        paragraph(TEXT("Portions of this software are copyright © 1996–2026 The FreeType Project (www.freetype.org). All rights reserved."));
#if PLATFORM_WINDOWS
        paragraph(TEXT("Avisos para Windows"),true);
#elif PLATFORM_ANDROID
        paragraph(TEXT("Avisos para Android"),true);
#else
        paragraph(TEXT("Avisos de software"),true);
#endif
        paragraph(TEXT("Seleção em revisão. Os textos seguem no idioma original."));
        for(int32 i=0;i<static_cast<int32>(UE_ARRAY_COUNT(LoboNotices));++i){link(LoboNotices[i].Title,i);}
    }else{
        const auto& notice=LoboNotices[section];
        title=notice.Title;
        FString source;
        if(!FFileHelper::LoadFileToString(source,*(FPaths::ProjectContentDir()/TEXT("Notices")/notice.Path)) || source.IsEmpty()){
            paragraph(TEXT("Este aviso não está disponível nesta instalação."));
        }else{
            // Limit Slate shaping to one page, even for the combined Chromium notices.
            TArray<int32> offsets{0};
            for(int32 i=0;i<source.Len();++i){
                if(source[i]=='\n' && i-offsets.Last()>=8000){offsets.Add(i+1);}
            }
            if(offsets.Last()!=source.Len()){offsets.Add(source.Len());}
            const int32 count=static_cast<int32>(offsets.Num())-1;
            page=FMath::Clamp(page,0,count-1);
            if(count>1){
                paragraph(FString::Printf(TEXT("Página %d de %d"),page+1,count));
                if(page>0){link(TEXT("‹ Página anterior"),section,page-1);}
                if(page+1<count){link(TEXT("Próxima página ›"),section,page+1);}
            }
            paragraph(source.Mid(offsets[page],offsets[page+1]-offsets[page]));
            if(page+1<count){link(TEXT("Próxima página ›"),section,page+1);}
        }
    }
    LocalTextOverlay=SNew(SBorder).Padding(0).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(0.009f,0.024f,0.054f))
        [SNew(SSafeZone)
        [SNew(SDPIScaler).DPIScale_Lambda([viewport]{
            FVector2D dims=FVector2D::ZeroVector;
            viewport->GetViewportSize(dims);
            return FMath::Max(1.f,GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(
                FIntPoint(FMath::RoundToInt(dims.X),FMath::RoundToInt(dims.Y))));
        })
        [SNew(SBox).Padding(12)
        [SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(6,6)[label(title,true)]
            +SVerticalBox::Slot().FillHeight(1)[rows]
            +SVerticalBox::Slot().AutoHeight().Padding(0,6)[button(TEXT("‹ Voltar"),section>=0?-1:section-1)]
        ]]]];
    viewport->AddViewportWidgetContent(LocalTextOverlay.ToSharedRef(),90);
}
