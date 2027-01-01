#pragma once

#include "CoreMinimal.h"
#include "CombatRules.h"
#include "GameFramework/Character.h"
#include "StormfrayCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;
class AGroundRing;
struct FInputActionValue;

// The hero, seen in first person: the right fist strikes, the left hand casts.
UCLASS(NotBlueprintable)
class AStormfrayCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AStormfrayCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void NotifyControllerChanged() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// Called by strikes and bolts when they reach a dummy.
	void NotifyHitLanded(bool bKnockedDown);

	const StormfrayRules::FAttackTimers& GetAttackTimers() const { return AttackTimers; }
	bool IsFrostArmed() const { return FrostArm.bArmed; }
	bool IsThunderArmed() const { return ThunderArm.bArmed; }

	// 1 at the moment of a hit, fading to 0.
	float GetHitMarker() const { return HitMarker; }
	bool WasLastHitKnockdown() const { return bLastHitKnockedDown; }

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY()
	TObjectPtr<USceneComponent> RightArm;

	UPROPERTY()
	TObjectPtr<USceneComponent> LeftArm;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> SkinParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> SleeveParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> BracerParts;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> PalmGlow;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> PalmLight;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PalmMaterial;

	// Input assets are created in code; these references also keep them from being garbage collected.
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Controls;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> StrikeAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> IceAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ThunderAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ResetAction;

	StormfrayRules::FAttackTimers AttackTimers;
	StormfrayRules::FFrostArm FrostArm;
	StormfrayRules::FThunderArm ThunderArm;
	StormfrayRules::EAttack LastSpell = StormfrayRules::EAttack::Fire;
	bool bPlaceFrost = false;
	bool bPlaceThunder = false;
	bool bThunderHeld = false;
	bool bThunderWinding = false;
	bool bThunderWarning = false;
	float ThunderWindupLeft = 0.0f;
	FVector ThunderPlace = FVector::ZeroVector;

	// Seconds since each arm last attacked; large when idle.
	float StrikeTime = 100.0f;
	float CastTime = 100.0f;
	bool bStrikePending = false;

	float HitMarker = 0.0f;
	bool bLastHitKnockedDown = false;
	float ViewKick = 0.0f;
	float WalkPhase = 0.0f;
	float WalkAmount = 0.0f;

	void BuildArms();
	void BuildInput();

	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnStrikeHeld();
	void OnFireHeld();
	void OnIcePressed();
	void OnThunderHeld();
	void OnReset();

	void StartStrike();
	void LandStrike();
	void CastFire();
	void PlaceFrost();
	bool FindGroundPoint(FVector& OutPoint) const;
	void PlaceThunder(const FVector& GroundPoint);
	void StrikeThunder();
	void UpdateThunderWarning(float DeltaSeconds);
	void UpdateAimRings(float DeltaSeconds);

	UPROPERTY(Transient)
	TObjectPtr<AGroundRing> ThunderAimRing;

	UPROPERTY(Transient)
	TObjectPtr<AGroundRing> FrostAimRing;

	void UpdateArms(float DeltaSeconds);
};
