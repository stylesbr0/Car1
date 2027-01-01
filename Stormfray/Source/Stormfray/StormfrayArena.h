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

	int32 MaxImportedTrees = 20;
	int32 MaxImportedRocks = 10;
	int32 MaxFoliage = 64;
	int32 FoliageCullDistance = 3200;
	int32 MaxLoadedTreeMeshes = 4;
	int32 MaxLoadedRockMeshes = 3;
	int32 SpawnedImportedTrees = 0;
	int32 SpawnedImportedRocks = 0;
	int32 SpawnedFoliage = 0;

	bool bBuilt = false;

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

	bool IsClearing(double X, double Y, double Extra) const;
};
