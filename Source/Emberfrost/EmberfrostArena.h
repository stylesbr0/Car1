#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EmberfrostArena.generated.h"

class UBoxComponent;
class UDirectionalLightComponent;
class UMaterialInstanceDynamic;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

// The walled stone arena with its sky and lights. The floor's top surface is at Z = 0.
UCLASS(NotBlueprintable)
class AEmberfrostArena : public AActor
{
	GENERATED_BODY()

public:
	AEmberfrostArena();

	static FVector GetPlayerStart() { return FVector(-1150.0, 0.0, 100.0); }
	static TArray<FVector> GetDummySpots();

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
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Stones;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> StoneMaterials;

	UBoxComponent* AddBlocker(const FString& Name, const FVector& Center, const FVector& HalfSize);
	UStaticMeshComponent* AddStone(UStaticMesh* Mesh, UMaterialInstanceDynamic* Material, const FVector& Center, const FVector& SizeCm, double Yaw = 0.0);
	UMaterialInstanceDynamic* PickStone(const FRandomStream& Random) const;

	void BuildFloor(const FRandomStream& Random);
	void BuildWalls(const FRandomStream& Random);
	void BuildPillars(const FRandomStream& Random);
};
