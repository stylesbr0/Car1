#pragma once

#include "CoreMinimal.h"
#include "CombatRules.h"
#include "GameFramework/Actor.h"
#include "MagicBolt.generated.h"

class APawn;
class UPointLightComponent;
class UStaticMeshComponent;

// A fire or ice bolt. It flies straight and sweeps its own path each frame, so it never skips through
// a target however fast it is.
UCLASS(NotBlueprintable)
class AMagicBolt : public AActor
{
	GENERATED_BODY()

public:
	AMagicBolt();

	// EyeLocation is where the caster looks from. The gap between it and the hand is checked at once, so
	// point-blank casts hit instead of starting behind the target.
	static void Throw(APawn& Caster, StormfrayRules::EAttack InSpell, const FVector& EyeLocation, const FVector& HandLocation, const FVector& AimDirection);

	// Frost placed by a click. It starts in front of the view, not in the hand, and flies to Target.
	static void ThrowAt(APawn& Caster, StormfrayRules::EAttack InSpell, const FVector& Start, const FVector& Target);

	virtual void Tick(float DeltaSeconds) override;

private:
	StormfrayRules::EAttack Spell = StormfrayRules::EAttack::Fire;
	FVector Velocity = FVector::ZeroVector;
	double SweepRadius = 12.0;
	double Travelled = 0.0;
	float Age = 0.0f;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Core;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Trail;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> FlameShell;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Embers;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	TArray<FVector> EmberVelocity;
	TArray<float> EmberLife;
	float EmberSpawnLeft = 0.0f;

	void Launch(StormfrayRules::EAttack InSpell, const FVector& EyeLocation, const FVector& Direction);
	void UpdateLook();
	void UpdateFire(float DeltaSeconds);
	void SpawnEmber();

	// Moves to End, or stops at the first thing hit. Returns false once the bolt is spent.
	bool Advance(const FVector& Start, const FVector& End);
};
