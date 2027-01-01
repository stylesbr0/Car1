#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ScorchMark.generated.h"

class UStaticMeshComponent;

// A dark burn left on the surface a fire bolt hit. Fades and removes itself.
UCLASS(NotBlueprintable)
class AScorchMark : public AActor
{
	GENERATED_BODY()

public:
	AScorchMark();

	static void Spawn(UWorld* World, const FVector& Location, const FVector& Normal);

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Mark;

	float Age = 0.0f;
};
