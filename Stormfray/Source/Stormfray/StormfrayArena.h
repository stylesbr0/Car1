#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StormfrayVisuals.h"
#include "ProceduralMeshComponent.h"
#include "StormfrayArena.generated.h"

class UBoxComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UHierarchicalInstancedStaticMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UVolumetricCloudComponent;

// A forest clearing with rolling ground, trees, rocks and foliage.
// Fab tree and rock meshes are used when those packs are in Content; otherwise the generated shapes stay.
UCLASS(NotBlueprintable)
class AStormfrayArena : public AActor
{
	GENERATED_BODY()

public:
	AStormfrayArena();

	static FVector GetPlayerStart();
	static TArray<FVector> GetDummySpots();
	static double GroundHeight(double X, double Y);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY()
	TObjectPtr<USkyLightComponent> SkyLight;

	UPROPERTY()
	TObjectPtr<USkyAtmosphereComponent> Atmosphere;

	UPROPERTY()
	TObjectPtr<UExponentialHeightFogComponent> Fog;

	UPROPERTY()
	TObjectPtr<UVolumetricCloudComponent> Clouds;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Terrain;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> ConeMesh;

	TArray<FVector> RockVertices;
	TArray<int32> RockTriangles;
	TArray<FVector> RockNormals;
	TArray<FVector2D> RockUVs;
	TArray<FColor> RockColors;
	TArray<FProcMeshTangent> RockTangents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Scenery;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UProceduralMeshComponent>> Rocks;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> GroundMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> BarkMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> LeafMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> RockMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMesh>> FabTreeMeshes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMesh>> FabRockMeshes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Instances;

	int32 MaxImportedTrees = 12;
	int32 MaxImportedRocks = 8;
	int32 MaxFoliage = 32;
	int32 MaxImportedInstances = 20;
	int32 FoliageCullDistance = 3200;
	int32 MaxLoadedTreeMeshes = 2;
	int32 MaxLoadedRockMeshes = 1;
	int32 MaxLoadedMeshes = 3;
	bool bMemoryGuardTripped = false;
	int32 MaxMeshTriangles = 60000;
	int32 MaxTreeSizeCm = 2200;
	int32 MaxRockSizeCm = 700;
	int32 SpawnPerFrame = 4;
	int32 SpawnedImportedTrees = 0;
	int32 SpawnedImportedRocks = 0;
	int32 SpawnedFoliage = 0;
	int32 LoadedImportedMeshes = 0;
	int32 SkippedMeshes = 0;

	struct FPendingSpawn
	{
		TObjectPtr<UStaticMesh> Mesh;
		TObjectPtr<UMaterialInstanceDynamic> Material;
		FVector Ground = FVector::ZeroVector;
		FRotator Rotation = FRotator::ZeroRotator;
		FVector Scale = FVector::OneVector;
		bool bCollision = false;
		int32 CullDistance = 0;
		bool bSitOnGround = false;
		bool bImported = false;
	};

	TArray<FPendingSpawn> PendingSpawns;
	int32 NextSpawn = 0;

	bool bBuilt = false;
	bool bSpawnFinished = false;

	UBoxComponent* AddBlocker(const FString& Name, const FVector& Center, const FVector& HalfSize);
	UStaticMeshComponent* AddPiece(EStormfrayShape Shape, UMaterialInstanceDynamic* Material, const FVector& Center,
		const FRotator& Rotation, const FVector& SizeCm, bool bCollision);

	void BuildCollisionTerrain();
	void BuildForest();
	void BuildTerrain();
	void BuildRockMesh();
	void FillRockMesh(TArray<FVector>& Vertices, TArray<int32>& Triangles, TArray<FVector>& Normals,
		TArray<FVector2D>& UVs, TArray<FColor>& Colors, TArray<FProcMeshTangent>& Tangents) const;
	void LoadForestSettings();
	void FindFabMeshes();
	void BuildTrees();
	void BuildRocks();
	void BuildFoliage();
	void BuildBounds();
	UHierarchicalInstancedStaticMeshComponent* GetOrCreateInstances(UStaticMesh* Mesh, UMaterialInstanceDynamic* Material,
		bool bCollision, int32 CullDistance);
	void AddMeshInstance(UStaticMesh* Mesh, UMaterialInstanceDynamic* Material, const FVector& Ground, const FRotator& Rotation,
		const FVector& Scale, bool bCollision, int32 CullDistance, bool bSitOnGround);
	void QueueImportedSpawn(UStaticMesh* Mesh, const FVector& Ground, const FRotator& Rotation, const FVector& Scale);
	void FinishForestLog();
	bool MeshFitsBudget(UStaticMesh* Mesh, const FString& Path, bool bRock);
	bool HasSafeMemory() const;
	void LogMemory(const TCHAR* When) const;

	bool IsClearing(double X, double Y, double Extra) const;
};
