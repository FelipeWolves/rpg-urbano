#include "ProbeInventory.h"
#include "rpg/mode_inventory.hpp"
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
FString StatName(FString key){
    key.RemoveFromEnd(TEXT("_PCT"));
    key.RemoveFromEnd(TEXT("_FLAT"));
    static const TMap<FString,FString> names={
        {TEXT("SPD"),TEXT("Velocidade")},{TEXT("ATK"),TEXT("Ataque")},{TEXT("DEF"),TEXT("Defesa")},
        {TEXT("HP"),TEXT("PV")},{TEXT("MAG"),TEXT("Magia")},{TEXT("SPR"),TEXT("Espírito")},
        {TEXT("ACC"),TEXT("Precisão")},{TEXT("RESIST"),TEXT("Resistência")},
        {TEXT("CRIT_RATE"),TEXT("Chance crítica")},{TEXT("CRIT_DMG"),TEXT("Dano crítico")},
        {TEXT("CRIT_DMG_TAKEN_REDUCTION"),TEXT("Redução de dano crítico")},
        {TEXT("OUTGOING_HEALING"),TEXT("Cura realizada")}};
    if(const auto* found=names.Find(key)){return *found;}
    return key;
}

FString EquipmentSummary(const FJsonObject& entry){
    TArray<FString> parts;
    const auto add=[&](const FString& key,double value){
        const FString number=FText::AsNumber(value).ToString();
        parts.Add(FString::Printf(TEXT("%s %s%s%s"),*StatName(key),value>0?TEXT("+"):TEXT(""),
            *number,key.EndsWith(TEXT("_PCT"))?TEXT("%"):TEXT("")));
    };
    const TSharedPtr<FJsonObject>* stats=nullptr;
    if(entry.TryGetObjectField(TEXT("stats"),stats) && stats && stats->IsValid()){
        static constexpr const TCHAR* order[]={TEXT("HP"),TEXT("ATK"),TEXT("DEF"),TEXT("MAG"),TEXT("SPR"),
            TEXT("SPD"),TEXT("CRIT_RATE_PCT"),TEXT("ACC_PCT"),TEXT("RESIST_PCT")};
        for(const TCHAR* key:order){
            double value=0;
            if((*stats)->TryGetNumberField(key,value)){add(key,value);}
        }
    }
    const TArray<TSharedPtr<FJsonValue>>* bonuses=nullptr;
    if(entry.TryGetArrayField(TEXT("statBonuses"),bonuses) && bonuses){
        for(const auto& value:*bonuses){
            const TSharedPtr<FJsonObject>* bonus=nullptr;
            FString key;double number=0;
            if(value && value->TryGetObject(bonus) && bonus && *bonus &&
                (*bonus)->TryGetStringField(TEXT("stat"),key) && (*bonus)->TryGetNumberField(TEXT("value"),number)){add(key,number);}
        }
    }
    double pieces=0;
    if(entry.TryGetNumberField(TEXT("requiredPieces"),pieces)){
        parts.Insert(FString::Printf(TEXT("%.0f peças"),pieces),0);
    }
    TArray<FString> main;
    if(entry.TryGetStringArrayField(TEXT("allowedMainStats"),main)){
        for(auto& key:main){key=StatName(key)+(key.EndsWith(TEXT("_PCT"))?TEXT(" %"):TEXT(""));}
        parts.Add(TEXT("Principal · ")+FString::Join(main,TEXT(", ")));
    }
    return FString::Join(parts,TEXT(" · "));
}

TSharedPtr<FJsonObject> ReadEquipmentCatalog(const FString& mode){
    const FString path=FPaths::ProjectContentDir()/
        FString::Printf(TEXT("Presentation/data/presentation/catalogo_equipamentos_%s.json"),*mode);
    FString json;
    TSharedPtr<FJsonObject> catalog;
    if(!FFileHelper::LoadFileToString(json,*path) ||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json),catalog)){return nullptr;}
    FString profile;
    const TSharedPtr<FJsonObject>* meta=nullptr;
    if(!catalog || !catalog->TryGetObjectField(TEXT("catalogMetadata"),meta) || !meta || !*meta ||
       !(*meta)->TryGetStringField(TEXT("combatProfile"),profile) ||
       profile!=(mode==TEXT("classico")?TEXT("Classic"):TEXT("Standard_Teams"))){return nullptr;}
    return catalog;
}
}

std::vector<std::string> ProbeEquipmentLines(const rpg::inventory::Bag& bag){
    if(bag.items.empty()){return {};}
    const bool classic=bag.mode==rpg::inventory::Mode::Classic;
    const FString mode=classic?TEXT("classico"):TEXT("padrao");
    const auto catalog=ReadEquipmentCatalog(mode);
    TMap<FString,FString> labels;
    const auto collect=[&](const CatalogGroup& group){
        const TArray<TSharedPtr<FJsonValue>>* entries=nullptr;
        if(!catalog || !catalog->TryGetArrayField(group.field,entries) || !entries){return;}
        for(const auto& value:*entries){
            const TSharedPtr<FJsonObject>* item=nullptr;
            FString id,name;
            if(!value || !value->TryGetObject(item) || !item || !*item ||
               !(*item)->TryGetStringField(group.id,id) || !(*item)->TryGetStringField(TEXT("displayName"),name)){continue;}
#if !UE_BUILD_SHIPPING
            FString alias;
            if(GConfig && GConfig->GetString(*(TEXT("Lobo.EquipmentDisplay.")+mode),*id,alias,GGameUserSettingsIni) && !alias.IsEmpty()){name=alias;}
#endif
            const FString detail=EquipmentSummary(**item);
            labels.Add(id,detail.IsEmpty()?name:name+TEXT(" · ")+detail);
        }
    };
    if(classic){collect(classicGroups[0]);}
    else{collect(standardGroups[0]);collect(standardGroups[1]);}
    std::vector<std::string> lines{"Atributos de referência · sem bônus aplicado."};
    for(const auto& [id,count]:bag.items){
        const FString key=UTF8_TO_TCHAR(id.c_str());
        const auto* label=labels.Find(key);
        const FString text=label?*label:TEXT("Sem ficha · ")+key;
        lines.push_back(std::to_string(count)+" × "+TCHAR_TO_UTF8(*text));
    }
    return lines;
}

void AProbeArenaHUD::OpenEquipmentCatalog(bool classic){
    auto* viewport=GetWorld()->GetGameViewport();
    if(!viewport || LocalTextOverlay){return;}
    const FString mode=classic?TEXT("classico"):TEXT("padrao");
    const FString section=TEXT("Lobo.EquipmentDisplay.")+mode;
    const auto catalog=ReadEquipmentCatalog(mode);
    const bool loaded=catalog.IsValid();
    const auto rows=SNew(SScrollBox);
    const auto status=SNew(STextBlock).Text(FText::FromString(loaded?
        TEXT("Prévia de atributos, sem equipar. Nome local vazio restaura o original."):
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
            const auto summary=EquipmentSummary(**entry);
            if(!summary.IsEmpty()){description=summary+(description.IsEmpty()?FString():TEXT("\\n")+description);}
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
                    TEXT("Modo Clássico · Memória · Itens fixos"):TEXT("Modo Padrão · Coleção · Relíquias")))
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