#include "ProbePlazaWeather.h"

#include "Algo/Count.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace {
constexpr int32 DropBudgets[] = {90, 138, 192};
constexpr int32 RoofRows = 3;
constexpr int32 MaxDrops = DropBudgets[2] + 8;
constexpr int32 MaxRippleSegments = 15 * 10;
constexpr int32 PuddlesPerArea = 12;
constexpr int32 MaxPuddles = 3 * PuddlesPerArea;
constexpr int32 MaxRunoff = 156;
constexpr int32 MaxAirLeaves = 12;
constexpr int32 MaxGroundLeaves = 54;
constexpr double FallSpeed = 790.0;
constexpr double CellSize = 100.0;
constexpr int32 Columns = 33;
constexpr int32 Rows = 37;
const FVector2D GridStart(-1100, -1975);
const FVector HiddenLocation(-400, -300, -12);
const FTransform HiddenInstance(FQuat::Identity, HiddenLocation, FVector(0.001));
const FVector CanopyCenter(813, 0, 443);
const FVector BasinCenter(-425, -345, 74);
const FVector LowPavingCenter(532, -92, 4);
const FVector DrainEdgeCenter(720, -92, 440);

int32 GroundIndex(FVector2D Point)
{
    const FVector2D Grid = (Point - GridStart) / CellSize;
    const int32 X = FMath::FloorToInt(Grid.X);
    const int32 Y = FMath::FloorToInt(Grid.Y);
    return X >= 0 && X < Columns && Y >= 0 && Y < Rows ? Y * Columns + X : INDEX_NONE;
}

FVector2D GroundPoint(int32 Index)
{
    return GridStart + FVector2D(Index % Columns + 0.5, Index / Columns + 0.5) * CellSize;
}

int32 WeatherArea(double Y)
{
    return Y < -560.0 ? 0 : Y > 560.0 ? 2 : 1;
}

struct FMarker
{
    const TCHAR* Tag;
    FVector Position;
};
const FMarker Markers[] = {
    {TEXT("HubRainCanopy"), CanopyCenter}, {TEXT("HubRainBasin"), BasinCenter},
    {TEXT("HubRainLowPaving"), LowPavingCenter}, {TEXT("HubRainDrainEdge"), DrainEdgeCenter}
};

double WrapUnit(double Value)
{
    return Value - FMath::FloorToDouble(Value);
}

double Scatter(int32 Index, double Salt)
{
    return WrapUnit((Index + 1) * Salt);
}

FTransform Segment(FVector Head, FVector Tail, double Width)
{
    const FVector Delta = Head - Tail;
    return FTransform(Delta.Rotation(), (Head + Tail) * 0.5,
        FVector(Delta.Size() / 100.0, Width / 100.0, Width / 100.0));
}

void ShowInstances(TWeakObjectPtr<UInstancedStaticMeshComponent> WeakGroup, TArray<FTransform>& Values, int32 Capacity)
{
    auto* Group = WeakGroup.Get();
    if (!Group) { return; }
    Group->SetVisibility(!Values.IsEmpty());
    if (Values.IsEmpty()) { return; }
    while (Values.Num() < Capacity) { Values.Add(HiddenInstance); }
    if (Group->BatchUpdateInstancesTransforms(0, Values, false, false, true))
    {
        Group->MarkRenderInstancesDirty();
    }
}
}

bool FProbePlazaWeather::FSurface::Covers(FVector2D Point) const
{
    const FVector2D Offset = (Point - FVector2D(Center)).GetRotated(-Yaw);
    return FMath::Abs(Offset.X) <= HalfExtent.X && FMath::Abs(Offset.Y) <= HalfExtent.Y;
}

double FProbePlazaWeather::FSurface::HeightAt(FVector2D Point) const
{
    return Center.Z + FVector2D::DotProduct((Point - FVector2D(Center)).GetRotated(-Yaw), Slope);
}

FVector FProbePlazaWeather::FSurface::EdgePoint(double Across) const
{
    FVector2D Local(-HalfExtent.X - 4.0, Across * HalfExtent.Y);
    const FVector2D Position = FVector2D(Center) + Local.GetRotated(Yaw);
    return FVector(Position.X, Position.Y, HeightAt(Position));
}

void FProbePlazaWeather::BuildDrainage()
{
    // The surfaces follow the Hub's two upper slabs, the lower Pub court, and the six stair treads.
    // Grade is a separate drainage potential so the wet materials remain flush with the artwork.
    Ground = {{{570, -470, 2.0}, {1600, 1100}, {0, 0}},
        {{1130, 1030, 2.0}, {1040, 400}, {0, 0}}, {{-340, 1030, -147.0}, {430, 400}, {0, 0}}};
    for (int32 Step = 0; Step < 6; ++Step)
    {
        Ground.Add({{70.0 - Step * 54.0, 934, -2.0 - Step * 24.5}, {27, 150}, {0, 0}});
    }
    const FSurface Roofs[] = {
        Canopy,
        {{890, 0, 478}, {86, 645}, {0.040, 0}},
        {{1120, -995, 508}, {178, 295}, {0.031, 0}, -35},
        {{680, -1230, 301}, {120, 215}, {0.036, 0}, -48},
        {{835, 935, 270}, {174, 265}, {0.031, 0}, 42},
        {{210, 105, 260}, {190, 230}, {0.045, 0}},
        {{-260, 1150, 42}, {150, 187}, {0.032, 0}},
        {{-447, 1150, 23}, {32, 128}, {0.22, 0}},
        {{1080, -714, 328}, {150, 180}, {0.039, 0}}
    };
    for (const FSurface& Roof : Roofs) { Catchments.Add({Roof}); }

    const FVector Track[] = {{930,365,406},{865,610,397},{655,835,387},{355,1045,378},{30,1230,370},{-410,1430,362}};
    const FVector Monorail[] = {{1075,-835,340},{1040,-1190,330},{850,-1510,320},{500,-1890,314}};
    const auto AddTrack = [&](TConstArrayView<FVector> Line, double HalfWidth)
    {
        for (int32 Index = 1; Index < Line.Num(); ++Index)
        {
            const FVector Center = (Line[Index - 1] + Line[Index]) * 0.5;
            const FVector Along = Line[Index - 1] - Line[Index];
            const double Length = FVector2D(Along).Size();
            // Discharge to the outside of the low end of each sloped segment.
            Catchments.Add({{Center, {Length * 0.5 + 5.0, HalfWidth}, {Along.Z / Length, 0}, Along.Rotation().Yaw}});
        }
    };
    AddTrack(Track, 89);
    AddTrack(Monorail, 43);

    RoofInflow.SetNumZeroed(Catchments.Num());
    for (int32 Index = 0; Index < Catchments.Num(); ++Index)
    {
        auto& Catchment = Catchments[Index];
        const auto& Roof = Catchment.Roof;
        int32 OpenSamples = 0;
        for (double U : {-0.8, 0.0, 0.8})
        {
            for (double V : {-0.8, 0.0, 0.8})
            {
                const FVector2D Sample = FVector2D(Roof.Center) +
                    FVector2D(U * Roof.HalfExtent.X, V * Roof.HalfExtent.Y).GetRotated(Roof.Yaw);
                bool bCovered = false;
                for (int32 Other = 0; Other < Catchments.Num(); ++Other)
                {
                    const auto& Barrier = Catchments[Other].Roof;
                    if (Other != Index && Barrier.Covers(Sample) &&
                        Barrier.HeightAt(Sample) > Roof.HeightAt(Sample) + 1.0) { bCovered = true; break; }
                }
                OpenSamples += !bCovered;
            }
        }
        Catchment.Exposure = OpenSamples / 9.f;
        for (int32 Outlet = 0; Outlet < RoofRows; ++Outlet)
        {
            FVector Edge = Roof.EdgePoint((Outlet - 1) * 0.68);
            if (Index == 0 && Outlet == 1) { Edge = DrainEdge; }
            Catchment.Landings[Outlet] = FindRunoffLanding(Edge, Index, Catchment.LowerRoof[Outlet]);
        }
        RoofOrder.Add(Index);
    }
    RoofOrder.Sort([&](int32 Left, int32 Right){
        return Catchments[Left].Roof.Center.Z > Catchments[Right].Roof.Center.Z;
    });

    Cells.SetNum(Columns * Rows);
    WaterDelta.SetNumZeroed(Cells.Num());
    const FVector2D LowMemory[] = {{-620,-1010}, {-80,-1240}, FVector2D(LowPaving),
        {-660,-270}, {460,780}, {-450,965}, {1000,1090}};
    for (int32 Index = 0; Index < Cells.Num(); ++Index)
    {
        FGroundCell& Cell = Cells[Index];
        const FVector2D Point = GroundPoint(Index);
        Cell.Height = GroundHeight(Point);
        Cell.bGround = Cell.Height > -190.f;
        if (!Cell.bGround) { continue; }
        const double Run = (Point.X + 0.17 * Point.Y) * 0.009;
        double Depression = 0;
        for (const FVector2D& Low : LowMemory)
        {
            Depression += 8.0 * FMath::Max(0.0, 1.0 - (Point - Low).Size() / 260.0);
        }
        Cell.Grade = Cell.Height + Run - Depression;
        for (const auto& Catchment : Catchments)
        {
            if (Catchment.Roof.Covers(Point) && Catchment.Roof.HeightAt(Point) > Cell.Height + 4.0)
            {
                Cell.bCovered = true;
                break;
            }
        }
    }
    const FIntPoint Neighbours[] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
    for (int32 Index = 0; Index < Cells.Num(); ++Index)
    {
        auto& Cell = Cells[Index];
        if (!Cell.bGround) { continue; }
        const FVector2D Point = GroundPoint(Index);
        double Steepest = 0.10;
        double LowestRim = TNumericLimits<double>::Max();
        int32 Spill = INDEX_NONE;
        for (const auto& Offset : Neighbours)
        {
            const int32 Other = GroundIndex(Point + FVector2D(Offset.X, Offset.Y) * CellSize);
            if (Other == INDEX_NONE || !Cells[Other].bGround)
            {
                Cell.bBoundary = true;
                continue;
            }
            const double Grade = Cells[Other].Grade;
            if (Grade < LowestRim) { LowestRim = Grade; Spill = Other; }
            const double Drop = (Cell.Grade - Grade) / (Offset.X && Offset.Y ? 1.414 : 1.0);
            if (Drop > Steepest) { Steepest = Drop; Cell.Outlet = Other; }
        }
        if (Cell.Outlet == INDEX_NONE && !Cell.bBoundary) { Cell.Outlet = Spill; }
    }
}

double FProbePlazaWeather::GroundHeight(FVector2D Point) const
{
    double Height = -240.0;
    // Stair treads replace the lower slab locally and meet the upper terrace at their top.
    for (const FSurface& Floor : Ground)
    {
        if (Floor.Covers(Point)) { Height = FMath::Max(Height, Floor.HeightAt(Point)); }
    }
    return Height;
}

void FProbePlazaWeather::AdvanceDrainage(float Rain, float Step)
{
    if (Rain <= 0.002f && !Cells.ContainsByPredicate([](const FGroundCell& Cell){return Cell.Water > 0.002f;}))
    {
        for (auto& Catchment : Catchments) { Catchment.Flow = 0.f; }
        return;
    }

    for (int32 Index = 0; Index < Cells.Num(); ++Index)
    {
        WaterDelta[Index] = 0.f;
        auto& Cell = Cells[Index];
        if (!Cell.bGround) { continue; }
        if (!Cell.bCovered) { Cell.Water += Rain * 0.33f * Step; }
        Cell.Water = FMath::Max(0.f, Cell.Water - (Rain > 0.002f ? 0.056f : 0.15f) * Step);
        Cell.Flux = 0.f;
    }
    for (int32 Index = 0; Index < Catchments.Num(); ++Index) { RoofInflow[Index] = 0.f; }
    for (const int32 Index : RoofOrder)
    {
        auto& Catchment = Catchments[Index];
        const FSurface& Roof = Catchment.Roof;
        const float CatchmentSize = Roof.HalfExtent.X * Roof.HalfExtent.Y / 22000.0;
        const float Inflow = Rain * Catchment.Exposure * CatchmentSize + RoofInflow[Index];
        Catchment.Flow = FMath::FInterpTo(Catchment.Flow, Inflow, Step, Rain > 0.01f ? 2.5f : 0.54f);
        const float WaterPerEdge = Catchment.Flow * Step * 0.44f;
        for (int32 Outlet = 0; Outlet < RoofRows; ++Outlet)
        {
            const int32 Lower = Catchment.LowerRoof[Outlet];
            if (Lower != INDEX_NONE)
            {
                RoofInflow[Lower] += Catchment.Flow / RoofRows;
                continue;
            }
            const int32 Sink = GroundIndex(FVector2D(Catchment.Landings[Outlet]));
            if (Cells.IsValidIndex(Sink) && Cells[Sink].bGround) { Cells[Sink].Water += WaterPerEdge; }
        }
    }
    for (int32 Index = 0; Index < Cells.Num(); ++Index)
    {
        auto& Cell = Cells[Index];
        if (!Cell.bGround || Cell.Water <= 0.002f) { continue; }
        if (Cell.Outlet == INDEX_NONE)
        {
            if (Cell.bBoundary) { WaterDelta[Index] -= Cell.Water * FMath::Min(0.95f, Step * 2.f); }
            continue;
        }
        const FGroundCell& Next = Cells[Cell.Outlet];
        const float Head = Cell.Grade + Cell.Water - (Next.Grade + Next.Water);
        if (Head <= 0.08f) { continue; }
        const float Rate = FMath::Min(Cell.Water, Head * 0.42f) * FMath::Min(0.8f, Step * 3.3f);
        WaterDelta[Index] -= Rate;
        WaterDelta[Cell.Outlet] += Rate;
        Cell.Flux = Rate / Step;
    }
    for (int32 Index = 0; Index < Cells.Num(); ++Index)
    {
        Cells[Index].Water = FMath::Clamp(Cells[Index].Water + WaterDelta[Index], 0.f, 9.f);
    }
}

FVector FProbePlazaWeather::FindRunoffLanding(FVector From, int32 Source, int32& LowerRoof) const
{
    const FVector2D Point(From);
    double Floor = GroundHeight(Point);
    LowerRoof = INDEX_NONE;
    for (int32 Index = 0; Index < Catchments.Num(); ++Index)
    {
        const auto& Candidate = Catchments[Index].Roof;
        if (Index == Source || Candidate.Center.Z >= Catchments[Source].Roof.Center.Z || !Candidate.Covers(Point)) { continue; }
        const double Height = Candidate.HeightAt(Point);
        if (Height > Floor && Height < From.Z - 2.0) { Floor = Height; LowerRoof = Index; }
    }
    return FVector(Point.X, Point.Y, Floor);
}

FVector FProbePlazaWeather::TraceRain(FVector2D Floor, bool& bRoof, bool& bBasin) const
{
    double Elevation = GroundHeight(Floor);
    bBasin = (Floor - FVector2D(Basin.Center)).SizeSquared() < FMath::Square(Basin.HalfExtent.X);
    if (bBasin) { Elevation = Basin.HeightAt(Floor); }
    bRoof = false;
    FVector Hit(Floor.X, Floor.Y, Elevation);
    for (const auto& Catchment : Catchments)
    {
        const auto& Surface = Catchment.Roof;
        const FVector2D LocalWind = Wind.GetRotated(-Surface.Yaw) / FallSpeed;
        const double Distance = (Surface.HeightAt(Floor) - Elevation) /
            (1.0 + FVector2D::DotProduct(Surface.Slope, LocalWind));
        if (Elevation + Distance <= Hit.Z) { continue; }
        const FVector2D AtRoof = Floor - Wind * (Distance / FallSpeed);
        if (!Surface.Covers(AtRoof)) { continue; }
        bRoof = true;
        Hit = FVector(AtRoof.X, AtRoof.Y, Elevation + Distance);
    }
    return Hit;
}

void AddProbePlazaWeatherMarkers(UWorld& World, const FVector& Origin)
{
#if WITH_EDITOR
    for (const auto& Marker : Markers)
    {
        if (auto* Point = World.SpawnActor<ATargetPoint>(Origin + Marker.Position, FRotator::ZeroRotator))
        {
            Point->Tags.Add(FName(Marker.Tag));
            Point->SetActorLabel(Marker.Tag);
        }
    }
#endif
}

void FProbePlazaWeather::Initialize(AActor& Plaza, UStaticMesh& Cube, UStaticMesh& Cylinder, UStaticMesh& LeafMesh,
    TFunctionRef<UMaterialInterface*(FLinearColor, float)> Finish)
{
    FVector* Locations[] = {&Canopy.Center, &Basin.Center, &LowPaving, &DrainEdge};
    for (TActorIterator<ATargetPoint> Point(Plaza.GetWorld()); Point; ++Point)
    {
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(Markers); ++Index)
        {
            if (Point->ActorHasTag(FName(Markers[Index].Tag)))
            {
                *Locations[Index] = Point->GetActorLocation() - Plaza.GetActorLocation();
            }
        }
    }

    BuildDrainage();

    const auto MakeGroup = [&](UStaticMesh& Mesh, const FLinearColor& Color, float Roughness, int32 Count)
    {
        auto* Group = NewObject<UInstancedStaticMeshComponent>(&Plaza);
        Plaza.AddInstanceComponent(Group);
        Group->SetupAttachment(Plaza.GetRootComponent());
        Group->SetStaticMesh(&Mesh);
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCastShadow(false);
        Group->SetCanEverAffectNavigation(false);
        Group->SetVisibility(false);
        if (auto* Material = Finish(Color, Roughness)) { Group->SetMaterial(0, Material); }
        TArray<FTransform> Pool;
        Pool.Init(HiddenInstance, Count);
        Group->AddInstances(Pool, false, false, false);
        Group->RegisterComponent();
        return Group;
    };

    Drops = MakeGroup(Cube, {0.40f, 0.61f, 0.75f}, 0.24f, MaxDrops);
    Ripples = MakeGroup(Cube, {0.25f, 0.48f, 0.58f}, 0.29f, MaxRippleSegments);
    Runoff = MakeGroup(Cube, {0.28f, 0.46f, 0.54f}, 0.20f, MaxRunoff);
    if (auto* RainLight = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Hub/SceneArt/M_HubRainLight.M_HubRainLight"), nullptr, LOAD_NoWarn))
    {
        const auto ApplyWaterLight = [&](UInstancedStaticMeshComponent& Group, FLinearColor Tint, float Alpha)
        {
            if (auto* Material = Group.CreateDynamicMaterialInstance(0, RainLight))
            {
                Material->SetVectorParameterValue(TEXT("Tint"), Tint);
                Material->SetScalarParameterValue(TEXT("Alpha"), Alpha);
            }
        };
        ApplyWaterLight(*Drops.Get(), {0.57f, 0.69f, 0.83f}, 0.59f);
        ApplyWaterLight(*Ripples.Get(), {0.27f, 0.55f, 0.68f}, 0.54f);
        ApplyWaterLight(*Runoff.Get(), {0.18f, 0.32f, 0.42f}, 0.34f);
    }

    // One instanced quad per pool. Fall back to the original geometry if either asset is missing.
    auto* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* Film = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Hub/SceneArt/M_HubPoca.M_HubPoca"), nullptr, LOAD_NoWarn);
    Puddles = MakeGroup(Plane && Film ? *Plane : Cylinder, {0.078f, 0.123f, 0.147f}, 0.14f, MaxPuddles);
    if (Plane && Film) { Puddles->SetMaterial(0, Film); }
    UE_LOG(LogTemp, Display, TEXT("LOBO_HUB_WATER film=%d capacity=%d"), Plane && Film, MaxPuddles);
    GroundLeaves = MakeGroup(LeafMesh, {0.39f, 0.26f, 0.068f}, 0.70f, MaxGroundLeaves);
    AirLeaves = MakeGroup(LeafMesh, {0.45f, 0.35f, 0.085f}, 0.70f, MaxAirLeaves);
    DropTransforms.Reserve(MaxDrops);
    RippleTransforms.Reserve(MaxRippleSegments);
    PuddleTransforms.Reserve(MaxPuddles);
    RunoffTransforms.Reserve(MaxRunoff);
    LeafTransforms.Reserve(MaxGroundLeaves);
    UE_LOG(LogTemp, Display, TEXT("LOBO_PLAZA_WEATHER_READY surfaces=%d catchments=%d tiles=%d"),
        Ground.Num(), Catchments.Num(), static_cast<int32>(Algo::CountIf(Cells, [](const FGroundCell& Cell){return Cell.bGround;})));
}

void FProbePlazaWeather::BindTrees(UInstancedStaticMeshComponent& Trees)
{
    const FBox Bounds = Trees.GetStaticMesh()->GetBoundingBox();
    const FVector Root(Bounds.GetCenter().X, Bounds.GetCenter().Y, Bounds.Min.Z);
    const FVector Origin = Trees.GetOwner()->GetActorLocation();
    // Static phase in radians for the bark and leaves. Keep one draw group for all wings.
    Trees.SetNumCustomDataFloats(1);
    int32 Phases = 0;
    for (int32 Index = 0; Index < Trees.GetInstanceCount(); ++Index)
    {
        FTransform Placed;
        if (!Trees.GetInstanceTransform(Index, Placed, true)) { continue; }
        const FVector Foot = Placed.TransformPosition(Root) - Origin;
        AddLeafSource(Foot);
        const float Phase = static_cast<float>(0.0041 * Foot.Y + 0.0013 * Foot.X);
        if (Trees.SetCustomDataValue(Index, 0, Phase, false)) { ++Phases; }
    }
    Trees.MarkRenderStateDirty();
    UE_LOG(LogTemp, Display, TEXT("LOBO_HUB_WIND trees=%d leafSources=%d phases=%d"),
        Trees.GetInstanceCount(), LeafSources.Num(), Phases);

    for (int32 Index = 0; Index < Trees.GetNumMaterials(); ++Index)
    {
        if (auto* Material = Trees.CreateDynamicMaterialInstance(Index))
        {
            TreeMaterials.Add(Material);
        }
    }
}

void FProbePlazaWeather::AddLeafSource(FVector Foot)
{
    LeafSources.Add(Foot);
}

void FProbePlazaWeather::BindLibraryBanners(UInstancedStaticMeshComponent& Fabric, const FTransform& Facade)
{
    Banners = &Fabric;
    BannerFrame = Facade;
    UpdateBanners(true);
}

void FProbePlazaWeather::UpdateBanners(bool bReducedMotion)
{
    auto* Fabric = Banners.Get();
    if (!Fabric) { return; }
    // Connected strips hang from fixed poles. Use the rain/leaf gust and the same update budget.
    constexpr int32 Segments = 6;
    const double Strength = bReducedMotion ? 0.0 : FMath::Min(1.0, Wind.Size() / 135.0);
    const FVector Air = FVector(Wind.X, Wind.Y, 0).GetSafeNormal();
    const bool bCreate = Fabric->GetInstanceCount() == 0;
    int32 Index = 0;
    for (const double Side : {-1., 1.})
    {
        FVector Top = BannerFrame.TransformPosition({0, Side * 225, 0});
        for (int32 Part = 0; Part < Segments; ++Part)
        {
            const double T = (Part + 1.) / Segments;
            const double Wave = FMath::Sin(Time * 3.0 - T * 3.5 + Side * 0.45);
            const FVector Down = (FVector::DownVector + Air * (T * Strength * (0.55 + 0.38 * Wave))).GetSafeNormal();
            const FQuat Rotation = FQuat::FindBetweenNormals(FVector::DownVector, Down) * BannerFrame.GetRotation();
            const FTransform Pose(Rotation, Top + Down * 15., FVector(0.035, Part == Segments-1 ? 0.54 : 0.68, 0.308));
            if (bCreate) { Fabric->AddInstance(Pose); }
            else { Fabric->UpdateInstanceTransform(Index, Pose, false, Index == 2 * Segments - 1, true); }
            Top += Down * 30.;
            ++Index;
        }
    }
}

void FProbePlazaWeather::ApplyTreeWind(FLinearColor Motion)
{
    for (const auto& Material : TreeMaterials)
    {
        if (auto* Instance = Material.Get())
        {
            Instance->SetVectorParameterValue(TEXT("PlazaWind"), Motion);
        }
    }
}

void FProbePlazaWeather::Update(float DeltaSeconds, float Rain, bool bReducedMotion, int32 EffectsQuality)
{
    if (!Drops.IsValid()) { return; }
    const float Step = FMath::Clamp(DeltaSeconds, 0.f, 0.08f);
    const int32 Quality = FMath::Clamp(EffectsQuality, 0, 2);
    if (!bReducedMotion) { Time += Step; }
    const double Gust = 0.67 + 0.23 * FMath::Sin(Time * 0.74) + 0.10 * FMath::Sin(Time * 1.87);
    const FVector2D Direction = FVector2D(1.0, 0.42 + Rain * 0.18 + 0.18 * FMath::Sin(Time * 0.064)).GetSafeNormal();
    Wind = Direction * (36.0 + Rain * 214.0) * Gust;
    if (!bReducedMotion) { CloudOffset += Wind * (FMath::Min(Step, 1.f / 24.f) / 40.0); }
    // XY is bend in cm, Z drives the lateral wave in both tree materials.
    // Keep a visible breeze when dry without accelerating clouds or changing rain trajectories.
    const FVector2D Bend = Direction * ((7.0 + 5.0 * Gust) * (1.0 + 0.65 * Rain));
    const float Wave = 2.35f * Time + 0.42f * FMath::Sin(1.67f * Time);
    ApplyTreeWind(bReducedMotion ? FLinearColor::Transparent : FLinearColor(Bend.X, Bend.Y, Wave, 0));

    if (bReducedMotion)
    {
        if (!LastReducedMotion || !FMath::IsNearlyEqual(LastRain, Rain, 0.003f))
        {
            // Settle to a static wet or dry composition when a player changes the weather.
            for (auto& Cell : Cells) { Cell.Water = Cell.Flux = 0.f; }
            for (auto& Catchment : Catchments) { Catchment.Flow = 0.f; }
            for (int32 Tick = 0; Tick < 26; ++Tick) { AdvanceDrainage(Rain, 0.15f); }
        }
    }
    else
    {
        constexpr float WaterStep = 0.125f;
        WaterElapsed += Step;
        if (WaterElapsed >= WaterStep)
        {
            WaterElapsed -= WaterStep;
            AdvanceDrainage(Rain, WaterStep);
        }
    }

    // The low profile updates moving instances at 24 Hz while material and sky motion stay smooth.
    const float RenderInterval = Quality == 0 ? 1.f / 24.f : 1.f / 45.f;
    GeometryElapsed += Step;
    const bool bChanged = !FMath::IsNearlyEqual(LastRain, Rain, 0.003f) || LastQuality != Quality || LastReducedMotion != bReducedMotion;
    if (!bChanged && (bReducedMotion || GeometryElapsed < RenderInterval)) { return; }
    GeometryElapsed = FMath::Fmod(GeometryElapsed, RenderInterval);
    LastRain = Rain;
    LastQuality = Quality;
    if (!bReducedMotion || !LastReducedMotion) { UpdateBanners(bReducedMotion); }
    LastReducedMotion = bReducedMotion;
    UpdateRain(Rain, Quality, bReducedMotion);
    UpdateLeaves(Quality, bReducedMotion);
}

void FProbePlazaWeather::UpdateRain(float Rain, int32 Quality, bool bReducedMotion)
{
    DropTransforms.Reset();
    RippleTransforms.Reset();
    PuddleTransforms.Reset();
    RunoffTransforms.Reset();
    const auto AddRing = [&](FVector Contact, double Phase, double Limit, bool bBasin)
    {
        constexpr int32 Sides = 10;
        constexpr double Lifetime = 0.24;
        if (Phase > Lifetime || RippleTransforms.Num() + Sides > MaxRippleSegments) { return; }
        const double Progress = Phase / Lifetime;
        const double Radius = FMath::Lerp(3.5, Limit, Progress);
        if (bBasin && (FVector2D(Contact - Basin.Center)).Size() + Radius > Basin.HalfExtent.X) { return; }
        Contact.Z += 0.8;
        const auto At = [&](int32 Index)
        {
            const double Angle = Index * UE_TWO_PI / Sides;
            return Contact + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0);
        };
        for (int32 Side = 0; Side < Sides; ++Side)
        {
            RippleTransforms.Add(Segment(At(Side + 1), At(Side), FMath::Lerp(1.25, 0.38, Progress)));
        }
    };

    const auto* Plaza = Drops->GetOwner();
    const auto* Controller = Plaza->GetWorld()->GetFirstPlayerController();
    const auto* Camera = Controller ? Controller->GetViewTarget() : nullptr;
    const FVector LocalCamera = Camera ? Camera->GetActorLocation() - Plaza->GetActorLocation() : HiddenLocation;
    const FVector Velocity(Wind.X, Wind.Y, -FallSpeed);
    struct FImpact { FVector Point; double Age; };
    TArray<FImpact, TInlineAllocator<MaxDrops>> Impacts;
    const int32 FallingCount = FMath::RoundToInt(Rain * DropBudgets[Quality]);
    const double Lanes[] = {-1720.0, -560.0, 560.0, 1510.0};
    for (int32 Index = 0; Index < FallingCount; ++Index)
    {
        const int32 Area = Index % 3;
        const double X = -1100.0 + 2630.0 * Scatter(Index, 0.51879);
        const double Y = FMath::Lerp(Lanes[Area], Lanes[Area + 1], Scatter(Index, 0.71931));
        FVector2D Floor(X, Y);
        if (Area == 1 && Index % 15 == 1)
        {
            const double Angle = UE_TWO_PI * Scatter(Index, 0.618034);
            const double Radius = 76.0 * FMath::Sqrt(Scatter(Index, 0.414214));
            Floor = FVector2D(Basin.Center) + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
        }
        bool bRoof;
        bool bBasin;
        const FVector Contact = TraceRain(Floor, bRoof, bBasin);
        const double Phase = WrapUnit(Time * (0.64 + Scatter(Index, 0.3456) * 0.21) + Scatter(Index, 0.5851));
        if (Phase < 0.86)
        {
            const FVector Head = Contact - Velocity * (0.86 - Phase);
            const double CameraDistance = FVector::Distance(Head, LocalCamera);
            if (Camera && CameraDistance < 135.0) { continue; }
            const double NearFade = Camera ? FMath::Clamp((CameraDistance - 110.0) / 500.0, 0.14, 1.0) : 1.0;
            const double LengthSeconds = (0.033 + 0.025 * Rain) * NearFade;
            DropTransforms.Add(Segment(Head, Head - Velocity * LengthSeconds, (1.15 + Rain) * NearFade));
        }
        else if (!bRoof)
        {
            const double Age = (Phase - 0.86) * 1.55;
            if (bBasin) { AddRing(Contact, Age, 18., true); }
            else { Impacts.Add({Contact, Age}); }
        }
    }

    // Reserve candidates across the three wings and across the depth of each wing.
    int32 Pools[MaxPuddles];
    int32 Runnels[MaxPuddles];
    for (int32 Slot = 0; Slot < MaxPuddles; ++Slot) { Pools[Slot] = Runnels[Slot] = INDEX_NONE; }
    int32 WetByArea[3] = {};
    int32 FlowByArea[3] = {};
    for (int32 Index = 0; Index < Cells.Num(); ++Index)
    {
        const FGroundCell& Cell = Cells[Index];
        if (!Cell.bGround || Cell.Water < 0.22f) { continue; }
        const FVector2D Point = GroundPoint(Index);
        const int32 Area = WeatherArea(Point.Y);
        ++WetByArea[Area];
        const double From = Area == 0 ? -1570.0 : Area == 1 ? -560.0 : 560.0;
        const double To = Area == 0 ? -560.0 : Area == 1 ? 560.0 : 1430.0;
        const int32 Across = FMath::Clamp(FMath::FloorToInt((Point.Y - From) * 4.0 / (To - From)), 0, 3);
        const int32 Depth = FMath::Clamp(FMath::FloorToInt((Point.X + 1030.0) / 940.0), 0, 2);
        const int32 Slot = Area * PuddlesPerArea + Across * 3 + Depth;
        // Steps and covered cells can drain, but only open, level paving collects a visible pool.
        if (!Cell.bCovered && (Cell.Height == Ground[0].Center.Z || Cell.Height == Ground[2].Center.Z) &&
            (Pools[Slot] == INDEX_NONE || Cell.Water > Cells[Pools[Slot]].Water)) { Pools[Slot] = Index; }
        if (Cell.Flux > 0.11f)
        {
            ++FlowByArea[Area];
            if (Runnels[Slot] == INDEX_NONE || Cell.Flux > Cells[Runnels[Slot]].Flux) { Runnels[Slot] = Index; }
        }
    }
    for (int32 Slot = 0; Slot < MaxPuddles; ++Slot)
    {
        if (Pools[Slot] != INDEX_NONE)
        {
            const FGroundCell& Cell = Cells[Pools[Slot]];
            const FVector2D Point = GroundPoint(Pools[Slot]);
            const double Depth = FMath::Max(0., double(Cell.Water) - .22);
            double Radius = FMath::Min(78., 42. * FMath::Sqrt(Depth));
            // Keep the water on its own landing, even beside a step or the terrace drop.
            for (int32 Base = 0; Base < 3; ++Base)
            {
                const auto& Slab = Ground[Base];
                if (Slab.Center.Z != Cell.Height || !Slab.Covers(Point)) { continue; }
                const FVector2D D = Point - FVector2D(Slab.Center);
                Radius = FMath::Min(Radius, FMath::Min(Slab.HalfExtent.X - FMath::Abs(D.X),
                    Slab.HalfExtent.Y - FMath::Abs(D.Y)));
                break;
            }
            if (Cell.Height == Ground[2].Center.Z)
            {
                for (int32 StepIndex = 3; StepIndex < Ground.Num(); ++StepIndex)
                {
                    const auto& Tread = Ground[StepIndex];
                    const FVector2D D = Point - FVector2D(Tread.Center);
                    const FVector2D Gap(FMath::Max(0., FMath::Abs(D.X) - Tread.HalfExtent.X),
                        FMath::Max(0., FMath::Abs(D.Y) - Tread.HalfExtent.Y));
                    Radius = FMath::Min(Radius, Gap.Size());
                }
            }
            if (Radius > 3.)
            {
                const int32 Seed = Pools[Slot];
                const FVector2D Slope = Cell.Outlet == INDEX_NONE ? FVector2D::ZeroVector : GroundPoint(Cell.Outlet) - Point;
                const double Yaw = (Slope.IsNearlyZero() ? 0. : FMath::RadiansToDegrees(FMath::Atan2(Slope.Y, Slope.X)))
                    + 52. * (Scatter(Seed, .61803) - .5);
                const double Minor = Radius * (.53 + .32 * Scatter(Seed, .41421));
                const FVector Center(Point.X, Point.Y, Cell.Height + .26);
                PuddleTransforms.Add(FTransform(FRotator(0, Yaw, 0), Center, FVector(Radius / 50., Minor / 50., .009)));
                for (const auto& Hit : Impacts)
                {
                    if (FMath::Abs(Hit.Point.Z - Cell.Height) > 1.) { continue; }
                    const double Space = Minor * .48 - FVector::Dist2D(Hit.Point, Center);
                    if (Space > 4.) { AddRing(Hit.Point, Hit.Age, FMath::Min(16., Space), false); }
                }
            }
        }
        if (Runnels[Slot] != INDEX_NONE)
        {
            const int32 From = Runnels[Slot];
            const int32 To = Cells[From].Outlet;
            const FVector2D Start = GroundPoint(From);
            const FVector2D End = GroundPoint(To);
            const FVector A(Start.X, Start.Y, Cells[From].Height + 0.52);
            const FVector B(End.X, End.Y, Cells[To].Height + 0.52);
            const double Phase = bReducedMotion ? 0.35 : WrapUnit(Time * 0.91 + Scatter(Slot, 0.414214));
            const double Width = FMath::Clamp(.9 + Cells[From].Flux * 1.3, 1., 4.);
            RunoffTransforms.Add(Segment(FMath::Lerp(A, B, Phase), FMath::Lerp(A, B, FMath::Min(1.0, Phase + 0.37)), Width));
        }
    }
    for (int32 Index = 0; Index < Catchments.Num(); ++Index)
    {
        const auto& Catchment = Catchments[Index];
        const float Flow = bReducedMotion ? Rain * Catchment.Exposure : Catchment.Flow;
        if (Flow < 0.045f) { continue; }
        const auto& Surface = Catchment.Roof;
        for (int32 Outlet = 0; Outlet < RoofRows; ++Outlet)
        {
            const double Across = (Outlet - 1) * 0.68;
            FVector Edge = Surface.EdgePoint(Across);
            if (Index == 0 && Outlet == 1) { Edge = DrainEdge; }
            const auto& Contact = Catchment.Landings[Outlet];
            const double Phase = bReducedMotion ? 0.55 : WrapUnit(Time * 1.46 + Scatter(Index * 3 + Outlet, 0.58197));
            const FVector Head = FMath::Lerp(Edge, Contact, Phase * Phase);
            RunoffTransforms.Add(Segment(Head, FMath::Lerp(Edge, Contact, FMath::Max(0.0, Phase * Phase - 0.12)),
                FMath::Clamp(1.35 + Flow, 1.4, 3.8)));
            if (Quality > 0 || Outlet == 1)
            {
                const FVector2D Track = FVector2D(Surface.Center) +
                    FVector2D(0, Across * Surface.HalfExtent.Y).GetRotated(Surface.Yaw);
                const FVector Origin(Track.X, Track.Y, Surface.HeightAt(Track) + 1.1);
                const FVector Exit = Surface.EdgePoint(Across) + FVector(0, 0, 0.9);
                RunoffTransforms.Add(Segment(FMath::Lerp(Origin, Exit, Phase),
                    FMath::Lerp(Origin, Exit, FMath::Min(1.0, Phase + 0.46)), FMath::Clamp(1.1 + Flow, 1.2, 4.4)));
            }
        }
    }
    if (!bLoggedCoverage && Rain > 0.45f && WetByArea[0] && WetByArea[1] && WetByArea[2] &&
        FlowByArea[0] && FlowByArea[1] && FlowByArea[2])
    {
        bLoggedCoverage = true;
        UE_LOG(LogTemp, Display, TEXT("LOBO_HUB_RUNOFF left=%d/%d center=%d/%d right=%d/%d"),
            WetByArea[0], FlowByArea[0], WetByArea[1], FlowByArea[1], WetByArea[2], FlowByArea[2]);
    }
    ShowInstances(Drops, DropTransforms, MaxDrops);
    ShowInstances(Ripples, RippleTransforms, MaxRippleSegments);
    ShowInstances(Puddles, PuddleTransforms, MaxPuddles);
    ShowInstances(Runoff, RunoffTransforms, MaxRunoff);
}

void FProbePlazaWeather::UpdateLeaves(int32 Quality, bool bReducedMotion)
{
    if (auto* Leaves = GroundLeaves.Get(); Leaves && (!Leaves->IsVisible() || GroundLeafQuality != Quality))
    {
        GroundLeafQuality = Quality;
        LeafTransforms.Reset();
        const int32 LeavesPerTree = FMath::Min(4 + Quality * 2,
            MaxGroundLeaves / FMath::Max(1, LeafSources.Num()));
        for (const FVector& Tree : LeafSources)
        {
            for (int32 Index = 0; Index < LeavesPerTree; ++Index)
            {
                const double Angle = UE_TWO_PI * Scatter(Index, 0.618034);
                const double Radius = 85.0 + Scatter(Index, 0.414214) * 58.0;
                const double Length = 0.058 + Scatter(Index, 0.94871) * 0.073;
                const FVector2D XY(Tree.X + FMath::Cos(Angle) * Radius, Tree.Y + FMath::Sin(Angle) * Radius);
                const double GroundZ = GroundHeight(XY);
                if (GroundZ < -190.0) { continue; }
                const FVector Point(XY.X, XY.Y, GroundZ + 0.8);
                LeafTransforms.Add(FTransform(FRotator(0, Angle * 60.0, 3), Point, FVector(Length, Length * 0.45, 0.013)));
            }
        }
        ShowInstances(GroundLeaves, LeafTransforms, MaxGroundLeaves);
    }

    LeafTransforms.Reset();
    if (!bReducedMotion && !LeafSources.IsEmpty())
    {
        const int32 Count = FMath::Min(MaxAirLeaves, LeafSources.Num() + Quality * 3);
        for (int32 Index = 0; Index < Count; ++Index)
        {
            const FVector Source = LeafSources[Index % LeafSources.Num()];
            const double Phase = WrapUnit(Time * (0.13 + Scatter(Index, 0.21934) * 0.09) + Scatter(Index, 0.618034));
            const FVector2D Drift = Wind.GetSafeNormal() * (Phase * (92.0 + Wind.Size() * 1.35));
            const double Flutter = FMath::Sin(Phase * 33.0 + Index);
            const FVector Point(Source.X + Drift.X, Source.Y + Drift.Y + Flutter * 13.0,
                Source.Z + FMath::Lerp(215.0, 12.0, Phase) + Flutter * 11.0);
            const double Size = 0.001 + (0.12 + Scatter(Index, 0.3487) * 0.045)
                * FMath::SmoothStep(0.0, 0.06, Phase) * FMath::SmoothStep(0.0, 0.12, 1.0 - Phase);
            LeafTransforms.Add(FTransform(FRotator(Flutter * 49.0, Phase * 540.0, Flutter * 41.0),
                Point, FVector(Size, Size * 0.53, Size * 0.11)));
        }
    }
    ShowInstances(AirLeaves, LeafTransforms, MaxAirLeaves);
}

void FProbePlazaWeather::Hide()
{
    LastRain = -1.f;
    for (const auto& Group : {Drops, Ripples, Puddles, Runoff, GroundLeaves, AirLeaves})
    {
        if (auto* Component = Group.Get()) { Component->SetVisibility(false); }
    }
}
