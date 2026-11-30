#include "ProbeArena.h"
#include "Dom/JsonObject.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace {
struct CatalogGroup { const TCHAR* field; const TCHAR* id; const TCHAR* title; };
constexpr CatalogGroup standardGroups[]={
    {TEXT("sets4Piece"),TEXT("setId"),TEXT("Conjuntos de quatro peças")},
    {TEXT("sets2Piece"),TEXT("setId"),TEXT("Conjuntos de duas peças")},
    {TEXT("slots"),TEXT("slotId"),TEXT("Espaços de equipamento")}
};
constexpr CatalogGroup classicGroups[]={
    {TEXT("items"),TEXT("itemId"),TEXT("Itens do Clássico")},
    {TEXT("slots"),TEXT("slotId"),TEXT("Espaços de equipamento")}
};
}

void AProbeArenaHUD::OpenEquipmentCatalog(bool classic){
    auto* viewport=GetWorld()->GetGameViewport();
    if(!viewport || LocalTextOverlay){return;}
    const FString mode=classic?TEXT("classico"):TEXT("padrao");
    const FString filename=FPaths::ProjectContentDir()/
        FString::Printf(TEXT("Presentation/data/presentation/catalogo_equipamentos_%s.json"),*mode);
    const FString section=TEXT("Lobo.EquipmentDisplay.")+mode;
    FString json;
    TSharedPtr<FJsonObject> catalog;
    const bool loaded=FFileHelper::LoadFileToString(json,*filename) &&
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json),catalog) && catalog.IsValid();
    const auto rows=SNew(SScrollBox);
    const auto status=SNew(STextBlock).Text(FText::FromString(loaded?
        TEXT("Nomes locais de desenvolvimento. Campo vazio restaura o nome do catálogo."):
        TEXT("Catálogo indisponível."))).AutoWrapText(true);
    const auto addGroup=[&](const CatalogGroup& group){
        const TArray<TSharedPtr<FJsonValue>>* entries=nullptr;
        if(!catalog->TryGetArrayField(group.field,entries) || !entries){return;}
        rows->AddSlot().Padding(0,12,0,4)
        [
            SNew(STextBlock).Text(FText::FromString(group.title))
        ];
        for(const auto& value:*entries){
            const TSharedPtr<FJsonObject>* entry=nullptr;
            FString id,original,description;
            if(!value || !value->TryGetObject(entry) || !entry || !*entry ||
                !(*entry)->TryGetStringField(group.id,id) || id.IsEmpty() ||
                !(*entry)->TryGetStringField(TEXT("displayName"),original)){continue;}
            (*entry)->TryGetStringField(TEXT("displayDescription"),description);
            FString name;
            if(GConfig){GConfig->GetString(*section,*id,name,GGameUserSettingsIni);}
            const TSharedRef<SEditableTextBox> input=SNew(SEditableTextBox)
                .Text(FText::FromString(name.IsEmpty()?original:name));
            rows->AddSlot().Padding(0,2,6,10)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(STextBlock).Text(FText::FromString(id)).AutoWrapText(true)
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.f)[input]
                    + SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)
                    [
                        SNew(SButton).Text(FText::FromString(TEXT("Salvar nome")))
                        .ContentPadding(FMargin(8,7))
                        .OnClicked_Lambda([input,status,section,id,original]{
                            if(!GConfig || GGameUserSettingsIni.IsEmpty()){
                                status->SetText(FText::FromString(TEXT("Configuração local indisponível.")));
                                return FReply::Handled();
                            }
                            FString edited=input->GetText().ToString().TrimStartAndEnd().Left(100);
                            edited.ReplaceInline(TEXT("\r"),TEXT(" "));
                            edited.ReplaceInline(TEXT("\n"),TEXT(" "));
                            if(edited.IsEmpty() || edited==original){
                                GConfig->RemoveKey(*section,*id,GGameUserSettingsIni);
                                input->SetText(FText::FromString(original));
                                status->SetText(FText::FromString(TEXT("Nome do catálogo restaurado.")));
                            }else{
                                GConfig->SetString(*section,*id,*edited,GGameUserSettingsIni);
                                input->SetText(FText::FromString(edited));
                                status->SetText(FText::FromString(TEXT("Nome salvo na configuração local.")));
                            }
                            GConfig->Flush(false,GGameUserSettingsIni);
                            return FReply::Handled();
                        })
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(STextBlock).Text(FText::FromString(description)).AutoWrapText(true)
                ]
            ];
        }
    };
    if(loaded){
        if(classic){for(const auto& group:classicGroups){addGroup(group);}}
        else{for(const auto& group:standardGroups){addGroup(group);}}
    }
    LocalTextOverlay=SNew(SBorder)
        .BorderBackgroundColor(FLinearColor(0.06f,0.09f,0.14f,1.f))
        .Padding(FMargin(14,10))
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(STextBlock).Text(FText::FromString(classic?
                    TEXT("Equipamentos · Clássico"):TEXT("Equipamentos · Padrão")))
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,6)[status]
            + SVerticalBox::Slot().FillHeight(1.f)[rows]
            + SVerticalBox::Slot().AutoHeight().Padding(0,8,0,0)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1.f)
                [
                    SNew(SButton).Text(FText::FromString(classic?TEXT("Ver Padrão"):TEXT("Ver Clássico")))
                    .ContentPadding(FMargin(10,8))
                    .OnClicked_Lambda([this,classic]{
                        CloseLocalTextOverlay(false);OpenEquipmentCatalog(!classic);return FReply::Handled();
                    })
                ]
                + SHorizontalBox::Slot().FillWidth(1.f).Padding(6,0,0,0)
                [
                    SNew(SButton).Text(FText::FromString(TEXT("Voltar")))
                    .ContentPadding(FMargin(10,8))
                    .OnClicked_Lambda([this]{CloseLocalTextOverlay();return FReply::Handled();})
                ]
            ]
        ];
    Pointer.cancel_until_release();
    viewport->AddViewportWidgetContent(LocalTextOverlay.ToSharedRef(),90);
}