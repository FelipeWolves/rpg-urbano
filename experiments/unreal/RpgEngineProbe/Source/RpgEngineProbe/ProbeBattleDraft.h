#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SaveGame.h"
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

USTRUCT()
struct FProbeAuthoredPhase
{
    GENERATED_BODY()

    UPROPERTY()
    TArray<FProbeDraftWave> Waves{{}, {EProbeDraftEnemy::Eco2, 6000, 300}};

    UPROPERTY()
    int32 ActionLimit=50;

    UPROPERTY()
    bool RestoreTeam=false;

    std::unique_ptr<rpg::presentation::WaveVisualSession> BuildPreview() const;
};

USTRUCT()
struct FProbeBossVisual
{
    GENERATED_BODY()

    UPROPERTY() bool Hologram=true;
    UPROPERTY() bool Rotate=true;
    UPROPERTY() float Speed=12.f;
    UPROPERTY() float Yaw=20.f;
    UPROPERTY() float Distance=0.82f;
    UPROPERTY() float Height=0.30f;
    UPROPERTY() float Fov=39.f;
    UPROPERTY() float Glow=1.f;
    UPROPERTY() float Scan=1.f;
    UPROPERTY() float Opacity=1.f;
};

UCLASS()
class UProbeAuthoringSave : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY() TMap<int32,FProbeAuthoredPhase> Phases;
    UPROPERTY() bool HasBossVisual=false;
    UPROPERTY() FProbeBossVisual BossVisual;

    static UProbeAuthoringSave* Load();
    bool Store();
    static bool IsStoryNode(int32 Node){return Node>=3 && Node<=10;}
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

    FProbeAuthoredPhase ExportPhase() const;

    std::unique_ptr<rpg::presentation::WaveVisualSession> BuildPreview() const;
};
