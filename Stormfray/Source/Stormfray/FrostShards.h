#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FrostShards.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

// Ice shards that burst up from the ground where frost lands, then sink away after the freeze.
UCLASS(NotBlueprintable)
class AFrostShards : public AActor
{
	GENERATED_BODY()

public:
	AFrostShards();

	static void Spawn(UWorld* World, const FVector& ImpactPoint, const AActor* Ignore);

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Shards;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Glow;

	TArray<FVector> GroundPoints;
	TArray<FRotator> Tilts;
	TArray<double> Widths;
	TArray<double> Heights;
	TArray<float> RiseDelays;
	float Age = 0.0f;

	void Start(const FVector& ImpactPoint, const AActor* Ignore);
	void PlaceShard(int32 Index, float Rise, float Sink);
};
