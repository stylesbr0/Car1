#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LightningArc.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

// A short jagged bolt between two points. Removes itself.
UCLASS(NotBlueprintable)
class ALightningArc : public AActor
{
	GENERATED_BODY()

public:
	ALightningArc();

	static void Spawn(UWorld* World, const FVector& Start, const FVector& End);

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Segments;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Flash;

	float Age = 0.0f;
};
