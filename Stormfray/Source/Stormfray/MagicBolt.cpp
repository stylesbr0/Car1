#include "MagicBolt.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EffectBurst.h"
#include "GroundRing.h"
#include "Kismet/GameplayStatics.h"
#include "StormfrayCharacter.h"
#include "StormfrayVisuals.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TrainingDummy.h"

using namespace StormfrayRules;

namespace
{
	constexpr double FireSpeed = 3800.0;
	constexpr double IceSpeed = 2000.0;
	constexpr int32 NumTrailParts = 7;
	constexpr float MaxFlightSeconds = 3.0f;
}

AMagicBolt::AMagicBolt()
{
	PrimaryActorTick.bCanEverTick = true;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Core = StormfrayVisuals::AddPart(*this, GetRootComponent(), TEXT("Core"), EStormfrayShape::Sphere,
		FVector::ZeroVector, FRotator::ZeroRotator, FVector(24.0));
	Core->SetCastShadow(false);

	for (int32 Index = 0; Index < NumTrailParts; ++Index)
	{
		UStaticMeshComponent* Part = StormfrayVisuals::AddPart(*this, GetRootComponent(), FString::Printf(TEXT("Trail%d"), Index),
			EStormfrayShape::Sphere, FVector::ZeroVector, FRotator::ZeroRotator, FVector::ZeroVector);
		Part->SetCastShadow(false);
		Trail.Add(Part);
	}

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(GetRootComponent());
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetRelativeLocation(FVector(-35.0, 0.0, 15.0));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(45.0f);
	Light->SetAttenuationRadius(700.0f);
	Light->SetCastShadows(false);
}

void AMagicBolt::Throw(APawn& Caster, EAttack InSpell, const FVector& EyeLocation, const FVector& HandLocation, const FVector& AimDirection)
{
	UWorld* World = Caster.GetWorld();
	if (!World)
	{
		return;
	}

	// The bolt leaves the hand but must land on the crosshair, so aim at whatever the eye is looking at.
	// Very near targets are treated as further away; otherwise the bolt would fly off sideways.
	constexpr double AimRange = 6000.0;
	constexpr double NearestAim = 250.0;
	FHitResult Aim;
	const FCollisionQueryParams Query(FName(TEXT("SpellAim")), false, &Caster);
	const bool bAimHit = World->LineTraceSingleByChannel(Aim, EyeLocation, EyeLocation + AimDirection * AimRange, ECC_Visibility, Query);
	const double AimDistance = bAimHit ? FMath::Max(static_cast<double>(Aim.Distance), NearestAim) : AimRange;
	const FVector Direction = (EyeLocation + AimDirection * AimDistance - HandLocation).GetSafeNormal();

	FActorSpawnParameters Parameters;
	Parameters.Owner = &Caster;
	Parameters.Instigator = &Caster;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AMagicBolt* Bolt = World->SpawnActor<AMagicBolt>(AMagicBolt::StaticClass(), HandLocation, Direction.Rotation(), Parameters))
	{
		Bolt->Launch(InSpell, EyeLocation, Direction);
	}
}

void AMagicBolt::ThrowAt(APawn& Caster, EAttack InSpell, const FVector& Start, const FVector& Target)
{
	UWorld* World = Caster.GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Direction = (Target - Start).GetSafeNormal();
	FActorSpawnParameters Parameters;
	Parameters.Owner = &Caster;
	Parameters.Instigator = &Caster;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AMagicBolt* Bolt = World->SpawnActor<AMagicBolt>(AMagicBolt::StaticClass(), Start, Direction.Rotation(), Parameters))
	{
		Bolt->Launch(InSpell, Start, Direction);
	}
}

void AMagicBolt::Launch(EAttack InSpell, const FVector& EyeLocation, const FVector& Direction)
{
	Spell = InSpell;
	const bool bFire = Spell == EAttack::Fire;

	Velocity = Direction * (bFire ? FireSpeed : IceSpeed);
	SweepRadius = bFire ? 12.0 : 18.0;
	Light->SetLightColor(bFire ? StormfrayVisuals::FireLight : StormfrayVisuals::IceLight);

	UMaterialInstanceDynamic* CoreMaterial = StormfrayVisuals::MakeGlow(this, bFire ? StormfrayVisuals::FlameGlow : StormfrayVisuals::IceGlow);
	UMaterialInstanceDynamic* TrailMaterial = StormfrayVisuals::MakeGlow(this, bFire ? StormfrayVisuals::FireGlow : StormfrayVisuals::IceGlow * 0.4f);
	Core->SetMaterial(0, CoreMaterial);
	for (UStaticMeshComponent* Part : Trail)
	{
		Part->SetMaterial(0, TrailMaterial);
	}

	// Fire is a round ember; ice is a long spike.
	Core->SetRelativeScale3D((bFire ? FVector(24.0) : FVector(70.0, 20.0, 20.0)) / 100.0);
	UpdateLook();

	Advance(EyeLocation, GetActorLocation());
}

void AMagicBolt::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	if (Age >= MaxFlightSeconds)
	{
		Destroy();
		return;
	}

	const FVector Start = GetActorLocation();
	if (Advance(Start, Start + Velocity * DeltaSeconds))
	{
		Travelled += FVector::Dist(Start, GetActorLocation());
		UpdateLook();
	}
}

void AMagicBolt::UpdateLook()
{
	const bool bFire = Spell == EAttack::Fire;
	const double Spacing = bFire ? 20.0 : 24.0;
	for (int32 Index = 0; Index < Trail.Num(); ++Index)
	{
		const double Behind = (Index + 1) * Spacing;
		const double Taper = 1.0 - static_cast<double>(Index + 1) / (NumTrailParts + 1);
		const double Wobble = (bFire ? 5.0 : 2.5) * FMath::Sin(Age * 45.0 + Index * 1.9);

		// Parts that would still be behind the caster's hand stay hidden.
		const double Width = Travelled > Behind ? (bFire ? 20.0 : 14.0) * Taper : 0.0;
		Trail[Index]->SetVisibility(Width > 0.0);
		Trail[Index]->SetRelativeLocation(FVector(-Behind, Wobble, Wobble * 0.6));
		Trail[Index]->SetRelativeScale3D(FVector(Width) / 100.0);
	}
}

bool AMagicBolt::Advance(const FVector& Start, const FVector& End)
{
	FHitResult Hit;
	const FCollisionQueryParams Query(FName(TEXT("SpellFlight")), false, GetInstigator());
	if (!GetWorld()->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Visibility,
		FCollisionShape::MakeSphere(static_cast<float>(SweepRadius)), Query))
	{
		SetActorLocation(End);
		return true;
	}

	const FVector Direction = Velocity.GetSafeNormal();
	const FVector ImpactPoint(Hit.ImpactPoint);
	const bool bFire = Spell == EAttack::Fire;
	AEffectBurst::Spawn(GetWorld(), ImpactPoint - Direction * 8.0, -Direction, bFire ? EEffectBurst::Fire : EEffectBurst::Ice);

	bool bKnockedDown = false;
	bool bHitAnyone = false;
	if (bFire)
	{
		if (ATrainingDummy* Dummy = Cast<ATrainingDummy>(Hit.GetActor()))
		{
			bKnockedDown = Dummy->ReceiveAttack(Spell, Direction);
			bHitAnyone = true;
		}
	}
	else
	{
		if (AGroundRing* Landing = AGroundRing::Spawn(GetWorld(), ImpactPoint, FrostRadius, StormfrayVisuals::IceGlow))
		{
			Landing->SetLifeSeconds(0.7f);
		}

		TArray<AActor*> Found;
		UGameplayStatics::GetAllActorsOfClass(this, ATrainingDummy::StaticClass(), Found);
		for (AActor* Actor : Found)
		{
			ATrainingDummy* Dummy = Cast<ATrainingDummy>(Actor);
			if (!Dummy || Dummy->GetState().IsDown())
			{
				continue;
			}
			if (FVector::Dist(Dummy->GetActorLocation(), ImpactPoint) > FrostRadius)
			{
				continue;
			}

			const FVector Away = (Dummy->GetActorLocation() - ImpactPoint).GetSafeNormal();
			bKnockedDown = Dummy->ReceiveAttack(EAttack::Ice, Away.IsNearlyZero() ? Direction : Away) || bKnockedDown;
			bHitAnyone = true;
		}
	}

	if (bHitAnyone)
	{
		if (AStormfrayCharacter* Hero = Cast<AStormfrayCharacter>(GetInstigator()))
		{
			Hero->NotifyHitLanded(bKnockedDown);
		}
	}

	Destroy();
	return false;
}
