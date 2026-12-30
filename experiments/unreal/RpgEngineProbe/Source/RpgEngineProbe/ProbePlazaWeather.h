#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"

class AActor;
class UStaticMesh;
class UWorld;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

class FProbePlazaWeather
{
public:
    void Initialize(AActor& Plaza, UStaticMesh& Cube, UStaticMesh& Cylinder, UStaticMesh& LeafMesh,
        TFunctionRef<UMaterialInterface*(FLinearColor, float)> Finish);
    void BindLibraryBanners(UInstancedStaticMeshComponent& Fabric, const FTransform& Facade);
    void BindTrees(UInstancedStaticMeshComponent& Trees);
    void AddLeafSource(FVector Foot);
    void Update(float DeltaSeconds, float Rain, bool bReducedMotion, int32 EffectsQuality);
    void Hide();
    FVector2D GetCloudOffset() const { return CloudOffset; }

private:
    struct FSurface
    {
        FVector Center;
        FVector2D HalfExtent;
        FVector2D Slope;
        double Yaw = 0.0;

        bool Covers(FVector2D Point) const;
        double HeightAt(FVector2D Point) const;
        FVector EdgePoint(double Across) const;
    };

    struct FGroundCell
    {
        float Height = 0.f;
        float Grade = 0.f;
        float Water = 0.f;
        float Flux = 0.f;
        int32 Outlet = INDEX_NONE;
        bool bGround = false;
        bool bBoundary = false;
        bool bCovered = false;
    };

    struct FCatchment
    {
        FSurface Roof;
        float Flow = 0.f;
        float Exposure = 1.f;
        int32 LowerRoof[3] = {INDEX_NONE, INDEX_NONE, INDEX_NONE};
        FVector Landings[3];
    };

    FSurface Basin{{-425, -345, 74}, {108, 108}, {0, 0}};
    FVector LowPaving{532, -92, 4};
    FSurface Canopy{{813, 0, 443}, {89, 275}, {0.035, 0}};
    FVector DrainEdge{720, -92, 440};
    TArray<FSurface> Ground;
    TArray<FCatchment> Catchments;
    TArray<FGroundCell> Cells;
    TArray<float> WaterDelta;
    TArray<float> RoofInflow;
    TArray<int32> RoofOrder;
    TArray<FVector> LeafSources;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Banners;
    FTransform BannerFrame = FTransform::Identity;
    void UpdateBanners(bool bReducedMotion);
    FVector2D Wind{26, 11};
    FVector2D CloudOffset{0, 0};
    float Time = 0.f;
    float WaterElapsed = 0.f;
    float GeometryElapsed = 0.f;
    float LastRain = -1.f;
    int32 LastQuality = INDEX_NONE;
    int32 GroundLeafQuality = INDEX_NONE;
    bool LastReducedMotion = false;
    bool bLoggedCoverage = false;

    TWeakObjectPtr<UInstancedStaticMeshComponent> Drops;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Ripples;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Puddles;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Runoff;
    TWeakObjectPtr<UInstancedStaticMeshComponent> GroundLeaves;
    TWeakObjectPtr<UInstancedStaticMeshComponent> AirLeaves;
    TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> TreeMaterials;
    TArray<FTransform> DropTransforms;
    TArray<FTransform> RippleTransforms;
    TArray<FTransform> PuddleTransforms;
    TArray<FTransform> RunoffTransforms;
    TArray<FTransform> LeafTransforms;

    void BuildDrainage();
    void AdvanceDrainage(float Rain, float Step);
    FVector FindRunoffLanding(FVector From, int32 Source, int32& LowerRoof) const;
    double GroundHeight(FVector2D Point) const;
    FVector TraceRain(FVector2D Floor, bool& bRoof, bool& bBasin) const;
    void ApplyTreeWind(FLinearColor Motion);
    void UpdateRain(float Rain, int32 Quality, bool bReducedMotion);
    void UpdateLeaves(int32 Quality, bool bReducedMotion);
};

void AddProbePlazaWeatherMarkers(UWorld& World, const FVector& Origin);
