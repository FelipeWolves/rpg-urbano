#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "rpg/pve_visual.hpp"
#include "ProbeBattleDraft.generated.h"

UENUM()
enum class EProbeDraftEnemy : uint8
{
    Eco1 UMETA(DisplayName="Eco 1"),
    Eco2 UMETA(DisplayName="Eco 2")
};

USTRUCT()
struct FProbeDraftWave
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category="Onda")
    EProbeDraftEnemy Enemy=EProbeDraftEnemy::Eco1;

    UPROPERTY(EditAnywhere, Category="Onda", meta=(ClampMin="1"))
    int32 Health=4000;

    UPROPERTY(EditAnywhere, Category="Onda", meta=(ClampMin="1"))
    int32 Attack=200;
};

UCLASS(meta=(DisplayName="Rascunho de Batalha"))
class AProbeBattleDraft : public AActor
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category="Fase")
    TArray<FProbeDraftWave> Waves{{}, {EProbeDraftEnemy::Eco2, 6000, 300}};

    UPROPERTY(EditAnywhere, Category="Fase", meta=(ClampMin="1", ClampMax="200"))
    int32 ActionLimit=50;

    UPROPERTY(EditAnywhere, Category="Fase")
    bool RestoreTeamBetweenWaves=false;

    std::unique_ptr<rpg::presentation::WaveVisualSession> BuildPreview() const;
};
