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
	static void Throw(APawn& Caster, EmberfrostRules::EAttack InSpell, const FVector& EyeLocation, const FVector& HandLocation, const FVector& AimDirection);

	virtual void Tick(float DeltaSeconds) override;

private:
	EmberfrostRules::EAttack Spell = EmberfrostRules::EAttack::Fire;
	FVector Velocity = FVector::ZeroVector;
	double SweepRadius = 12.0;
	double Travelled = 0.0;
	float Age = 0.0f;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Core;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Trail;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	void Launch(EmberfrostRules::EAttack InSpell, const FVector& EyeLocation, const FVector& Direction);
	void UpdateLook();

	// Moves to End, or stops at the first thing hit. Returns false once the bolt is spent.
	bool Advance(const FVector& Start, const FVector& End);
};
