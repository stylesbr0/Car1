#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EffectBurst.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

enum class EEffectBurst : uint8
{
	Strike,
	Fire,
	Ice,
	Thunder,
	Knockdown
};

// A short spray of fragments with a flash of light. Removes itself.
UCLASS(NotBlueprintable)
class AEffectBurst : public AActor
{
	GENERATED_BODY()

public:
	AEffectBurst();

	static void Spawn(UWorld* World, const FVector& Location, const FVector& Direction, EEffectBurst Kind);

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Fragments;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Flash;

	TArray<FVector> Velocities;
	TArray<double> Sizes;
	FVector Stretch = FVector::OneVector;
	float Age = 0.0f;
	float Lifetime = 0.5f;
	float Gravity = 900.0f;
	float FlashCandelas = 0.0f;

	void Start(const FVector& Direction, EEffectBurst Kind);
};
