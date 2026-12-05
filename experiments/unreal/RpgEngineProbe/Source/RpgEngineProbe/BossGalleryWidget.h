#pragma once

#include "Blueprint/UserWidget.h"
#include "Materials/MaterialInterface.h"
#include "BossGalleryWidget.generated.h"

UCLASS(Blueprintable)
class UBossGalleryWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitrine|Holograma", meta=(DisplayName="Usar holograma"))
    bool bUseHologram = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitrine|Holograma", meta=(DisplayName="Material do holograma", EditCondition="bUseHologram"))
    TSoftObjectPtr<UMaterialInterface> HologramMaterial;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitrine|Rotacao", meta=(DisplayName="Giro automatico"))
    bool bAutoRotate = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitrine|Rotacao", meta=(DisplayName="Velocidade (graus por segundo)", ClampMin="0", ClampMax="90", EditCondition="bAutoRotate"))
    float RotationSpeed = 12.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitrine|Enquadramento", meta=(DisplayName="Angulo inicial do dragao", ClampMin="-180", ClampMax="180"))
    float InitialYaw = 20.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitrine|Enquadramento", meta=(DisplayName="Distancia da camera", ClampMin="0.35", ClampMax="3.0"))
    float DistanceScale = 0.82f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitrine|Enquadramento", meta=(DisplayName="Altura do foco", ClampMin="-1.0", ClampMax="1.0"))
    float FocusHeight = 0.30f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitrine|Enquadramento", meta=(DisplayName="Campo de visao", ClampMin="15", ClampMax="85"))
    float FieldOfView = 39.f;
};