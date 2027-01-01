#pragma once

#include "CoreMinimal.h"
#include "CombatRules.h"
#include "GameFramework/Actor.h"
#include "TrainingDummy.generated.h"

class UCapsuleComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

// A straw target that can be struck, set alight, frozen and knocked down, and gets back up by itself.
// The actor's location is the middle of its base, on the floor.
UCLASS(NotBlueprintable)
class ATrainingDummy : public AActor
{
	GENERATED_BODY()

public:
	ATrainingDummy();

	virtual void Tick(float DeltaSeconds) override;

	// Direction is the way the attack was travelling. Returns true when this hit knocked the dummy down.
	bool ReceiveAttack(StormfrayRules::EAttack Attack, const FVector& Direction);

	// A chained thunder hit. Does less damage than the aimed hit, and still stuns.
	bool ReceiveThunderChain(const FVector& Direction);

	void ResetDummy();

	const StormfrayRules::FTargetState& GetState() const { return State; }

	// Where the HUD draws this dummy's health bar and status.
	FVector GetLabelLocation() const;

protected:
	virtual void BeginPlay() override;

private:
	StormfrayRules::FTargetState State;

	// Horizontal direction the dummy leans when hit and falls when knocked down.
	FVector LeanDirection = FVector::ForwardVector;
	float RecoilDegrees = 0.0f;
	float RecoilVelocity = 0.0f;
	float FallAlpha = 0.0f;
	float HitFlash = 0.0f;
	float IceGrowth = 0.0f;
	float SwayTime = 0.0f;
	float EffectTime = 0.0f;

	UPROPERTY()
	TObjectPtr<UCapsuleComponent> Blocker;

	UPROPERTY()
	TObjectPtr<USceneComponent> Body;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> StrawParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> WoodParts;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> TargetRing;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> TargetCenter;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Flames;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> IceShards;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> StatusLight;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> StrawMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> WoodMaterial;

	void OnStateEvent(StormfrayRules::ETargetEvent Event);
	void UpdateBlocking();
	void UpdatePose(float DeltaSeconds);
	void UpdateColors(float DeltaSeconds);
	void UpdateFlames();
	void UpdateIce(float DeltaSeconds);
	void UpdateStatusLight();
};
