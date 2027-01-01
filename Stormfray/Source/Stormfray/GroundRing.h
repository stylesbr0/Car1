#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GroundRing.generated.h"

class UStaticMeshComponent;

// A circle of small markers on the ground, with an optional glow filling the inside.
UCLASS(NotBlueprintable)
class AGroundRing : public AActor
{
	GENERATED_BODY()

public:
	AGroundRing();

	static AGroundRing* Spawn(UWorld* World, const FVector& Center, float Radius, const FLinearColor& Color);

	void Place(const FVector& Center, float Radius);
	void SetRingVisible(bool bVisible);
	void SetFillVisible(bool bVisible);
	void SetFillPulse(float Pulse);

	// A strike marker removes itself after a short time.
	void SetLifeSeconds(float Seconds);

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Marks;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Fill;

	float Age = 0.0f;
	float LifeSeconds = 0.0f;
};
