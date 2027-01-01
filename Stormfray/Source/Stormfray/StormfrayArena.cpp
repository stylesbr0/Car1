#include "StormfrayArena.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Misc/ConfigCacheIni.h"
#include "Modules/ModuleManager.h"
#include "ProceduralMeshComponent.h"
#include "Stormfray.h"
#include "StormfrayVisuals.h"

namespace
{
	constexpr double HalfArena = 1600.0;
	constexpr double TerrainHalf = 2800.0;
	constexpr double WallHeight = 520.0;
	constexpr double WallThickness = 80.0;
	constexpr int32 TerrainSteps = 72;
	constexpr int32 RockRings = 7;
	constexpr int32 RockSlices = 10;

	double HashNoise(int32 X, int32 Y)
	{
		uint32 N = static_cast<uint32>(X) * 374761393u + static_cast<uint32>(Y) * 668265263u;
		N = (N ^ (N >> 13)) * 1274126177u;
		return static_cast<double>(N & 0x7fffffffu) / 2147483647.0;
	}

	double SmoothNoise(double X, double Y)
	{
		const int32 X0 = static_cast<int32>(FMath::FloorToInt(X));
		const int32 Y0 = static_cast<int32>(FMath::FloorToInt(Y));
		const double Tx = X - X0;
		const double Ty = Y - Y0;
		const double Sx = Tx * Tx * (3.0 - 2.0 * Tx);
		const double Sy = Ty * Ty * (3.0 - 2.0 * Ty);
		const double A = HashNoise(X0, Y0);
		const double B = HashNoise(X0 + 1, Y0);
		const double C = HashNoise(X0, Y0 + 1);
		const double D = HashNoise(X0 + 1, Y0 + 1);
		return FMath::Lerp(FMath::Lerp(A, B, Sx), FMath::Lerp(C, D, Sx), Sy);
	}

	FVector GroundNormal(double X, double Y)
	{
		constexpr double Step = 18.0;
		const double Dx = AStormfrayArena::GroundHeight(X + Step, Y) - AStormfrayArena::GroundHeight(X - Step, Y);
		const double Dy = AStormfrayArena::GroundHeight(X, Y + Step) - AStormfrayArena::GroundHeight(X, Y - Step);
		return FVector(-Dx, -Dy, Step * 2.0).GetSafeNormal();
	}

	int32 MeshScore(const FString& Path)
	{
		int32 Score = 0;
		if (Path.Contains(TEXT("LOD3")))
		{
			Score += 40;
		}
		else if (Path.Contains(TEXT("LOD2")))
		{
			Score += 30;
		}
		else if (Path.Contains(TEXT("LOD1")))
		{
			Score += 20;
		}
		else if (Path.Contains(TEXT("LOD0")))
		{
			Score -= 10;
		}
		if (Path.Contains(TEXT("SimpleWind")))
		{
			Score += 15;
		}
		if (Path.Contains(TEXT("PivotPainter")) || Path.Contains(TEXT("Pivot_Painter")))
		{
			Score -= 25;
		}
		if (Path.Contains(TEXT("Nanite")) || Path.Contains(TEXT("HighPoly")))
		{
			Score -= 15;
		}
		return Score;
	}

	FString FamilyKey(const FString& Path)
	{
		FString Key = Path.ToLower();
		Key = Key.Replace(TEXT("lod0"), TEXT(""));
		Key = Key.Replace(TEXT("lod1"), TEXT(""));
		Key = Key.Replace(TEXT("lod2"), TEXT(""));
		Key = Key.Replace(TEXT("lod3"), TEXT(""));
		Key = Key.Replace(TEXT("simplewind"), TEXT(""));
		Key = Key.Replace(TEXT("pivotpainter"), TEXT(""));
		return Key;
	}

	int32 ReadCount(const TCHAR* Key, int32 Fallback, int32 MinValue, int32 MaxValue)
	{
		int32 Value = Fallback;
		if (GConfig)
		{
			GConfig->GetInt(TEXT("/Script/Stormfray.StormfrayForest"), Key, Value, GGameIni);
		}
		return FMath::Clamp(Value, MinValue, MaxValue);
	}
}

AStormfrayArena::AStormfrayArena()
{
	PrimaryActorTick.bCanEverTick = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(GetRootComponent());

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(GetRootComponent());
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-46.0, 38.0, 0.0));
	Sun->SetIntensity(8.5f);
	Sun->SetLightColor(FLinearColor(1.0f, 0.94f, 0.82f));
	Sun->SetAtmosphereSunLight(true);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(GetRootComponent());
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(GetRootComponent());
	Fog->SetFogDensity(0.018f);
	Fog->SetFogHeightFalloff(0.22f);
	Fog->SetFogInscatteringColor(FLinearColor(0.55f, 0.64f, 0.58f));
	Fog->SetVolumetricFog(true);

	Clouds = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("Clouds"));
	Clouds->SetupAttachment(GetRootComponent());

	Terrain = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Terrain"));
	Terrain->SetupAttachment(GetRootComponent());
	Terrain->SetMobility(EComponentMobility::Movable);
	Terrain->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	CylinderMesh = StormfrayVisuals::FindShape(EStormfrayShape::Cylinder);
	SphereMesh = StormfrayVisuals::FindShape(EStormfrayShape::Sphere);
	ConeMesh = StormfrayVisuals::FindShape(EStormfrayShape::Cone);

	BuildBounds();
	BuildCollisionTerrain();
}

FVector AStormfrayArena::GetPlayerStart()
{
	return FVector(-1150.0, 0.0, GroundHeight(-1150.0, 0.0) + 100.0);
}

TArray<FVector> AStormfrayArena::GetDummySpots()
{
	const TArray<FVector> Spots = {
		FVector(-450.0, -330.0, 0.0),
		FVector(-450.0, 330.0, 0.0),
		FVector(50.0, -780.0, 0.0),
		FVector(150.0, 0.0, 0.0),
		FVector(50.0, 780.0, 0.0),
		FVector(850.0, 280.0, 0.0)};

	TArray<FVector> Placed;
	for (const FVector& Spot : Spots)
	{
		Placed.Add(FVector(Spot.X, Spot.Y, GroundHeight(Spot.X, Spot.Y)));
	}
	return Placed;
}

double AStormfrayArena::GroundHeight(double X, double Y)
{
	const double Broad = 20.0 * FMath::Sin(X * 0.00112) * FMath::Cos(Y * 0.00094);
	const double Cross = 10.0 * FMath::Sin((X * 0.71 + Y) * 0.00195);
	const double Ripple = 3.8 * (SmoothNoise(X * 0.0042, Y * 0.0042) * 2.0 - 1.0);
	double Height = Broad + Cross + Ripple;

	const double Edge = FMath::Max(FMath::Abs(X), FMath::Abs(Y));
	if (Edge > HalfArena)
	{
		const double Out = Edge - HalfArena;
		Height += 18.0 + Out * 0.028 + 14.0 * FMath::Sin(Out * 0.0034);
	}
	return Height;
}

void AStormfrayArena::BeginPlay()
{
	Super::BeginPlay();
	BuildForest();
}

UBoxComponent* AStormfrayArena::AddBlocker(const FString& Name, const FVector& Center, const FVector& HalfSize)
{
	UBoxComponent* Blocker = CreateDefaultSubobject<UBoxComponent>(FName(*Name));
	Blocker->SetupAttachment(GetRootComponent());
	Blocker->SetRelativeLocation(Center);
	Blocker->InitBoxExtent(HalfSize);
	Blocker->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	return Blocker;
}

UStaticMeshComponent* AStormfrayArena::AddPiece(EStormfrayShape Shape, UMaterialInstanceDynamic* Material, const FVector& Center,
	const FRotator& Rotation, const FVector& SizeCm, bool bCollision)
{
	UStaticMesh* Mesh = CylinderMesh;
	if (Shape == EStormfrayShape::Sphere)
	{
		Mesh = SphereMesh;
	}
	else if (Shape == EStormfrayShape::Cone)
	{
		Mesh = ConeMesh;
	}

	UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(this);
	Piece->SetupAttachment(GetRootComponent());
	Piece->SetStaticMesh(Mesh);
	Piece->SetMaterial(0, Material);
	Piece->SetCollisionProfileName(bCollision ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	Piece->SetRelativeLocation(Center);
	Piece->SetRelativeRotation(Rotation);
	Piece->SetRelativeScale3D(SizeCm / 100.0);
	Piece->RegisterComponent();
	Scenery.Add(Piece);
	return Piece;
}

void AStormfrayArena::BuildBounds()
{
	AddBlocker(TEXT("FloorSafety"), FVector(0.0, 0.0, -180.0), FVector(TerrainHalf, TerrainHalf, 40.0));

	const double WallCenter = HalfArena + WallThickness / 2.0;
	const FVector WallX(WallThickness / 2.0, HalfArena + WallThickness, WallHeight / 2.0);
	const FVector WallY(HalfArena + WallThickness, WallThickness / 2.0, WallHeight / 2.0);
	AddBlocker(TEXT("BoundNorth"), FVector(WallCenter, 0.0, WallHeight / 2.0), WallX);
	AddBlocker(TEXT("BoundSouth"), FVector(-WallCenter, 0.0, WallHeight / 2.0), WallX);
	AddBlocker(TEXT("BoundEast"), FVector(0.0, WallCenter, WallHeight / 2.0), WallY);
	AddBlocker(TEXT("BoundWest"), FVector(0.0, -WallCenter, WallHeight / 2.0), WallY);
}

void AStormfrayArena::BuildCollisionTerrain()
{
	BuildTerrain();
}

void AStormfrayArena::BuildForest()
{
	if (bBuilt)
	{
		return;
	}
	bBuilt = true;

	if (UMaterialInterface* CloudMaterial = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst")))
	{
		Clouds->SetMaterial(CloudMaterial);
	}

	GroundMaterials.Add(StormfrayVisuals::MakeSurface(this, FLinearColor(0.16f, 0.22f, 0.09f)));
	GroundMaterials.Add(StormfrayVisuals::MakeSurface(this, FLinearColor(0.20f, 0.18f, 0.10f)));
	BarkMaterials.Add(StormfrayVisuals::MakeSurface(this, FLinearColor(0.18f, 0.11f, 0.06f)));
	BarkMaterials.Add(StormfrayVisuals::MakeSurface(this, FLinearColor(0.13f, 0.08f, 0.045f)));
	LeafMaterials.Add(StormfrayVisuals::MakeSurface(this, FLinearColor(0.10f, 0.24f, 0.08f)));
	LeafMaterials.Add(StormfrayVisuals::MakeSurface(this, FLinearColor(0.14f, 0.30f, 0.10f)));
	LeafMaterials.Add(StormfrayVisuals::MakeSurface(this, FLinearColor(0.08f, 0.18f, 0.07f)));
	RockMaterials.Add(StormfrayVisuals::MakeSurface(this, FLinearColor(0.28f, 0.27f, 0.24f)));
	RockMaterials.Add(StormfrayVisuals::MakeSurface(this, FLinearColor(0.22f, 0.23f, 0.20f)));

	Terrain->SetMaterial(0, GroundMaterials[0]);
	LoadForestSettings();
	FindFabMeshes();
	BuildRockMesh();
	BuildTrees();
	BuildRocks();
	BuildFoliage();

	UE_LOG(LogStormfray, Log, TEXT("Forest counts: imported trees %d / %d, imported rocks %d / %d, foliage %d / %d, loaded tree meshes %d, loaded rock meshes %d, foliage cull %d."),
		SpawnedImportedTrees, MaxImportedTrees, SpawnedImportedRocks, MaxImportedRocks, SpawnedFoliage, MaxFoliage,
		FabTreeMeshes.Num(), FabRockMeshes.Num(), FoliageCullDistance);
}

void AStormfrayArena::LoadForestSettings()
{
	MaxImportedTrees = ReadCount(TEXT("MaxImportedTrees"), 20, 0, 40);
	MaxImportedRocks = ReadCount(TEXT("MaxImportedRocks"), 10, 0, 20);
	MaxFoliage = ReadCount(TEXT("MaxFoliage"), 64, 0, 120);
	FoliageCullDistance = ReadCount(TEXT("FoliageCullDistance"), 3200, 800, 8000);
	MaxLoadedTreeMeshes = ReadCount(TEXT("MaxLoadedTreeMeshes"), 4, 1, 8);
	MaxLoadedRockMeshes = ReadCount(TEXT("MaxLoadedRockMeshes"), 3, 1, 6);
}

void AStormfrayArena::FindFabMeshes()
{
	FabTreeMeshes.Reset();
	FabRockMeshes.Reset();

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	TArray<FName> ScanPaths;
	ScanPaths.Add(FName(TEXT("/Game/EuropeanBeech")));
	ScanPaths.Add(FName(TEXT("/Game/Megaplant_Library")));

	TArray<FString> GameFolders;
	AssetRegistry.GetSubPaths(TEXT("/Game"), GameFolders, false);
	for (const FString& Folder : GameFolders)
	{
		if (Folder.Contains(TEXT("Nordic_Forest_Rock")) || Folder.Contains(TEXT("NordicForestRock")))
		{
			ScanPaths.Add(FName(Folder));
		}
	}

	FARFilter Filter;
	Filter.PackagePaths = ScanPaths;
	Filter.ClassPaths.Add(UStaticMesh::StaticClass()->GetClassPathName());
	Filter.bRecursivePaths = true;
	Filter.bRecursiveClasses = true;

	TArray<FAssetData> Assets;
	AssetRegistry.GetAssets(Filter, Assets);

	TArray<FAssetData> TreeCandidates;
	TArray<FAssetData> RockCandidates;
	TArray<int32> TreeScores;
	TArray<int32> RockScores;

	for (const FAssetData& Asset : Assets)
	{
		const FString Path = Asset.GetObjectPathString();
		if (Path.Contains(TEXT("Billboard")) || Path.Contains(TEXT("Impostor")) || Path.Contains(TEXT("/Maps/"))
			|| Path.Contains(TEXT("/MSPresets/")) || Path.Contains(TEXT("PivotPainter")) || Path.Contains(TEXT("Pivot_Painter")))
		{
			continue;
		}

		const bool bRock = Path.Contains(TEXT("Nordic_Forest_Rock")) || Path.Contains(TEXT("NordicForestRock"));
		if (bRock)
		{
			RockCandidates.Add(Asset);
			RockScores.Add(MeshScore(Path));
			continue;
		}

		if (Path.Contains(TEXT("/EuropeanBeech/")) || Path.Contains(TEXT("/Megaplant_Library/")))
		{
			TreeCandidates.Add(Asset);
			TreeScores.Add(MeshScore(Path));
		}
	}

		auto LoadBest = [](TArray<FAssetData>& Candidates, TArray<int32>& Scores, TArray<TObjectPtr<UStaticMesh>>& OutMeshes,
		int32 Limit, double MinHeight, const TCHAR* Kind)
	{
		TArray<int32> Order;
		for (int32 Index = 0; Index < Candidates.Num(); ++Index)
		{
			Order.Add(Index);
		}
		Order.Sort([&Scores](int32 A, int32 B) { return Scores[A] > Scores[B]; });

		TArray<FString> UsedFamilies;
		for (int32 OrderIndex = 0; OrderIndex < Order.Num() && OutMeshes.Num() < Limit; ++OrderIndex)
		{
			const FAssetData& Asset = Candidates[Order[OrderIndex]];
			const FString Path = Asset.GetObjectPathString();
			const FString Family = FamilyKey(Path);
			bool bUsed = false;
			for (const FString& Used : UsedFamilies)
			{
				if (Used.Contains(*Family) || Family.Contains(*Used))
				{
					bUsed = true;
					break;
				}
			}
			if (bUsed)
			{
				continue;
			}

			UStaticMesh* Mesh = Cast<UStaticMesh>(Asset.GetAsset());
			if (!Mesh)
			{
				continue;
			}

			const double Height = Mesh->GetBounds().BoxExtent.Z * 2.0;
			if (Height < MinHeight)
			{
				continue;
			}

			UsedFamilies.Add(Family);
			OutMeshes.Add(Mesh);
			UE_LOG(LogStormfray, Log, TEXT("Fab %s mesh: %s"), Kind, *Path);
		}
	};

	LoadBest(TreeCandidates, TreeScores, FabTreeMeshes, MaxLoadedTreeMeshes, 140.0, TEXT("tree"));
	LoadBest(RockCandidates, RockScores, FabRockMeshes, MaxLoadedRockMeshes, 12.0, TEXT("rock"));

	UE_LOG(LogStormfray, Log, TEXT("Fab scan kept %d tree meshes and %d rock meshes."), FabTreeMeshes.Num(), FabRockMeshes.Num());
	if (FabTreeMeshes.Num() == 0)
	{
		UE_LOG(LogStormfray, Log, TEXT("No Fab tree meshes found; using the generated trees."));
	}
	if (FabRockMeshes.Num() == 0)
	{
		UE_LOG(LogStormfray, Log, TEXT("No Fab rock meshes found; using the generated rocks."));
	}
}

UHierarchicalInstancedStaticMeshComponent* AStormfrayArena::GetOrCreateInstances(UStaticMesh* Mesh, UMaterialInstanceDynamic* Material,
	bool bCollision, int32 CullDistance)
{
	for (UHierarchicalInstancedStaticMeshComponent* Existing : Instances)
	{
		if (Existing && Existing->GetStaticMesh() == Mesh)
		{
			return Existing;
		}
	}

	UHierarchicalInstancedStaticMeshComponent* Hism = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
	Hism->SetupAttachment(GetRootComponent());
	Hism->SetMobility(EComponentMobility::Movable);
	Hism->SetStaticMesh(Mesh);
	if (Material)
	{
		Hism->SetMaterial(0, Material);
	}
	Hism->SetCollisionProfileName(bCollision ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	if (CullDistance > 0)
	{
		Hism->SetCullDistances(CullDistance / 2, CullDistance);
	}
	Hism->RegisterComponent();
	Instances.Add(Hism);
	return Hism;
}

void AStormfrayArena::AddMeshInstance(UStaticMesh* Mesh, UMaterialInstanceDynamic* Material, const FVector& Ground, const FRotator& Rotation,
	const FVector& Scale, bool bCollision, int32 CullDistance, bool bSitOnGround)
{
	FVector Location = Ground;
	if (bSitOnGround)
	{
		const FBoxSphereBounds Bounds = Mesh->GetBounds();
		Location.Z -= (Bounds.Origin.Z - Bounds.BoxExtent.Z) * Scale.Z;
	}

	UHierarchicalInstancedStaticMeshComponent* Hism = GetOrCreateInstances(Mesh, Material, bCollision, CullDistance);
	Hism->AddInstance(FTransform(Rotation, Location, Scale), false);
}

void AStormfrayArena::BuildTerrain()
{
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	const int32 Count = TerrainSteps + 1;
	Vertices.Reserve(Count * Count);
	Normals.Reserve(Count * Count);
	UVs.Reserve(Count * Count);

	for (int32 Row = 0; Row < Count; ++Row)
	{
		for (int32 Column = 0; Column < Count; ++Column)
		{
			const double X = -TerrainHalf + (TerrainHalf * 2.0) * Column / TerrainSteps;
			const double Y = -TerrainHalf + (TerrainHalf * 2.0) * Row / TerrainSteps;
			Vertices.Add(FVector(X, Y, GroundHeight(X, Y)));
			Normals.Add(GroundNormal(X, Y));
			UVs.Add(FVector2D(static_cast<float>(Column) / TerrainSteps, static_cast<float>(Row) / TerrainSteps));
			Colors.Add(FColor::White);
			Tangents.Add(FProcMeshTangent(FVector(1.0, 0.0, 0.0), false));
		}
	}

	for (int32 Row = 0; Row < TerrainSteps; ++Row)
	{
		for (int32 Column = 0; Column < TerrainSteps; ++Column)
		{
			const int32 I = Row * Count + Column;
			Triangles.Add(I);
			Triangles.Add(I + Count);
			Triangles.Add(I + 1);
			Triangles.Add(I + 1);
			Triangles.Add(I + Count);
			Triangles.Add(I + Count + 1);
		}
	}

	Terrain->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, true);
}

void AStormfrayArena::FillRockMesh(TArray<FVector>& Vertices, TArray<int32>& Triangles, TArray<FVector>& Normals,
	TArray<FVector2D>& UVs, TArray<FColor>& Colors, TArray<FProcMeshTangent>& Tangents) const
{
	for (int32 Ring = 0; Ring <= RockRings; ++Ring)
	{
		const double V = static_cast<double>(Ring) / RockRings;
		const double Pitch = (V - 0.5) * UE_TWO_PI * 0.5;
		const double Radius = FMath::Cos(Pitch);
		const double Z = FMath::Sin(Pitch);
		for (int32 Slice = 0; Slice <= RockSlices; ++Slice)
		{
			const double U = static_cast<double>(Slice) / RockSlices;
			const double Yaw = U * UE_TWO_PI;
			const double Noise = 0.78 + 0.34 * SmoothNoise(U * 4.0, V * 4.0);
			const FVector Point(Radius * FMath::Cos(Yaw) * Noise, Radius * FMath::Sin(Yaw) * Noise, Z * Noise);
			Vertices.Add(Point * 50.0);
			Normals.Add(Point.GetSafeNormal());
			UVs.Add(FVector2D(static_cast<float>(U), static_cast<float>(V)));
			Colors.Add(FColor::White);
			Tangents.Add(FProcMeshTangent(FVector(1.0, 0.0, 0.0), false));
		}
	}

	const int32 Stride = RockSlices + 1;
	for (int32 Ring = 0; Ring < RockRings; ++Ring)
	{
		for (int32 Slice = 0; Slice < RockSlices; ++Slice)
		{
			const int32 I = Ring * Stride + Slice;
			Triangles.Add(I);
			Triangles.Add(I + Stride);
			Triangles.Add(I + 1);
			Triangles.Add(I + 1);
			Triangles.Add(I + Stride);
			Triangles.Add(I + Stride + 1);
		}
	}
}

void AStormfrayArena::BuildRockMesh()
{
	FillRockMesh(RockVertices, RockTriangles, RockNormals, RockUVs, RockColors, RockTangents);
}

bool AStormfrayArena::IsClearing(double X, double Y, double Extra) const
{
	const FVector Start = GetPlayerStart();
	if (FVector::Dist2D(FVector(X, Y, 0.0), Start) < 220.0 + Extra)
	{
		return true;
	}

	for (const FVector& Spot : GetDummySpots())
	{
		if (FVector::Dist2D(FVector(X, Y, 0.0), Spot) < 160.0 + Extra)
		{
			return true;
		}
	}
	return false;
}

void AStormfrayArena::BuildTrees()
{
	const FRandomStream Random(11);
	int32 Placed = 0;
	const int32 TreeLimit = FabTreeMeshes.Num() > 0 ? MaxImportedTrees : 78;
	for (int32 Attempt = 0; Attempt < 220 && Placed < TreeLimit; ++Attempt)
	{
		const double X = (Random.GetFraction() * 2.0 - 1.0) * (TerrainHalf - 180.0);
		const double Y = (Random.GetFraction() * 2.0 - 1.0) * (TerrainHalf - 180.0);
		const double Edge = FMath::Max(FMath::Abs(X), FMath::Abs(Y));
		if (FabTreeMeshes.Num() > 0 && Edge < 1100.0)
		{
			continue;
		}
		if (Edge < 980.0 && Random.GetFraction() < 0.72f)
		{
			continue;
		}
		if (IsClearing(X, Y, FabTreeMeshes.Num() > 0 ? 180.0 : 40.0))
		{
			continue;
		}

		const double Ground = GroundHeight(X, Y);
		if (FabTreeMeshes.Num() > 0)
		{
			UStaticMesh* Mesh = FabTreeMeshes[Random.RandRange(0, FabTreeMeshes.Num() - 1)];
			const double Scale = 0.88 + Random.GetFraction() * 0.28;
			AddMeshInstance(Mesh, nullptr, FVector(X, Y, Ground), FRotator(0.0, Random.GetFraction() * 360.0, 0.0),
				FVector(Scale), true, 0, true);
			++SpawnedImportedTrees;
			++Placed;
			continue;
		}

		const bool bPine = Random.GetFraction() > 0.45f;
		const double Height = bPine ? 520.0 + Random.GetFraction() * 260.0 : 380.0 + Random.GetFraction() * 220.0;
		const double Trunk = 22.0 + Random.GetFraction() * 14.0;
		UMaterialInstanceDynamic* Bark = BarkMaterials[Random.RandRange(0, BarkMaterials.Num() - 1)];
		UMaterialInstanceDynamic* Leaf = LeafMaterials[Random.RandRange(0, LeafMaterials.Num() - 1)];

		AddPiece(EStormfrayShape::Cylinder, Bark, FVector(X, Y, Ground + Height * 0.28), FRotator::ZeroRotator,
			FVector(Trunk, Trunk, Height * 0.56), true);

		if (bPine)
		{
			for (int32 Layer = 0; Layer < 4; ++Layer)
			{
				const double Width = 210.0 - Layer * 38.0;
				const double Z = Ground + Height * 0.42 + Layer * (Height * 0.14);
				AddPiece(EStormfrayShape::Cone, Leaf, FVector(X, Y, Z), FRotator::ZeroRotator, FVector(Width, Width, 150.0), false);
			}
		}
		else
		{
			for (int32 Clump = 0; Clump < 5; ++Clump)
			{
				const double Yaw = Clump * 72.0 + Random.GetFraction() * 20.0;
				const FVector Out = FRotator(0.0, Yaw, 0.0).Vector() * (38.0 + Random.GetFraction() * 28.0);
				const double Size = 130.0 + Random.GetFraction() * 70.0;
				AddPiece(EStormfrayShape::Sphere, Leaf,
					FVector(X, Y, Ground + Height * 0.72) + Out + FVector(0.0, 0.0, (Clump % 2) * 28.0),
					FRotator::ZeroRotator, FVector(Size, Size * 0.92, Size * 0.78), false);
			}
		}
		++Placed;
	}
}

void AStormfrayArena::BuildRocks()
{
	const FRandomStream Random(19);
	int32 Placed = 0;
	const int32 RockLimit = FabRockMeshes.Num() > 0 ? MaxImportedRocks : 28;
	for (int32 Attempt = 0; Attempt < 90 && Placed < RockLimit; ++Attempt)
	{
		const double X = (Random.GetFraction() * 2.0 - 1.0) * (HalfArena - 80.0);
		const double Y = (Random.GetFraction() * 2.0 - 1.0) * (HalfArena - 80.0);
		if (IsClearing(X, Y, 80.0))
		{
			continue;
		}

		const double Size = 55.0 + Random.GetFraction() * 90.0;
		if (FabRockMeshes.Num() > 0)
		{
			UStaticMesh* Mesh = FabRockMeshes[Random.RandRange(0, FabRockMeshes.Num() - 1)];
			const FBoxSphereBounds Bounds = Mesh->GetBounds();
			const double MeshSize = FMath::Max(Bounds.BoxExtent.X, Bounds.BoxExtent.Y) * 2.0;
			const double Scale = MeshSize > 1.0 ? (Size * 2.0) / MeshSize : 1.0;
			AddMeshInstance(Mesh, nullptr, FVector(X, Y, GroundHeight(X, Y)),
				FRotator(Random.GetFraction() * 12.0, Random.GetFraction() * 360.0, Random.GetFraction() * 8.0),
				FVector(Scale), true, 0, true);
			++SpawnedImportedRocks;
			++Placed;
			continue;
		}

		UProceduralMeshComponent* Rock = NewObject<UProceduralMeshComponent>(this);
		Rock->SetupAttachment(GetRootComponent());
		Rock->SetMobility(EComponentMobility::Movable);
		Rock->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Rock->SetRelativeLocation(FVector(X, Y, GroundHeight(X, Y) + Size * 0.16));
		Rock->SetRelativeRotation(FRotator(Random.GetFraction() * 16.0, Random.GetFraction() * 360.0, Random.GetFraction() * 10.0));
		Rock->SetRelativeScale3D(FVector(Size / 50.0, Size * 0.86 / 50.0, Size * 0.58 / 50.0));
		Rock->RegisterComponent();
		Rock->CreateMeshSection(0, RockVertices, RockTriangles, RockNormals, RockUVs, RockColors, RockTangents, true);
		Rock->SetMaterial(0, RockMaterials[Random.RandRange(0, RockMaterials.Num() - 1)]);
		Rocks.Add(Rock);
		++Placed;
	}
}

void AStormfrayArena::BuildFoliage()
{
	const FRandomStream Random(23);
	UMaterialInstanceDynamic* Grass = LeafMaterials[1];
	UMaterialInstanceDynamic* Bush = LeafMaterials[0];

	const int32 GrassLimit = FMath::Max(0, MaxFoliage - MaxFoliage / 5);
	for (int32 Index = 0; Index < GrassLimit; ++Index)
	{
		const double X = (Random.GetFraction() * 2.0 - 1.0) * (HalfArena - 40.0);
		const double Y = (Random.GetFraction() * 2.0 - 1.0) * (HalfArena - 40.0);
		if (IsClearing(X, Y, 40.0))
		{
			continue;
		}

		const double Height = 18.0 + Random.GetFraction() * 16.0;
		AddMeshInstance(ConeMesh, Grass, FVector(X, Y, GroundHeight(X, Y) + Height * 0.45),
			FRotator(Random.GetFraction() * 8.0, Random.GetFraction() * 360.0, 0.0),
			FVector(10.0 + Random.GetFraction() * 8.0, 10.0, Height) / 100.0, false, FoliageCullDistance, false);
		++SpawnedFoliage;
	}

	const int32 BushLimit = MaxFoliage - SpawnedFoliage;
	for (int32 Index = 0; Index < BushLimit; ++Index)
	{
		const double X = (Random.GetFraction() * 2.0 - 1.0) * (HalfArena - 120.0);
		const double Y = (Random.GetFraction() * 2.0 - 1.0) * (HalfArena - 120.0);
		if (IsClearing(X, Y, 70.0))
		{
			continue;
		}

		const double Size = 48.0 + Random.GetFraction() * 36.0;
		AddMeshInstance(SphereMesh, Bush, FVector(X, Y, GroundHeight(X, Y) + Size * 0.28),
			FRotator::ZeroRotator, FVector(Size * 1.2, Size, Size * 0.7) / 100.0, false, FoliageCullDistance, false);
		++SpawnedFoliage;
	}
}
