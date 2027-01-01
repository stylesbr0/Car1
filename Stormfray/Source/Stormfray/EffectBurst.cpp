#include "EffectBurst.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "StormfrayVisuals.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr int32 NumFragments = 14;
}

AEffectBurst::AEffectBurst()
{
	PrimaryActorTick.bCanEverTick = true;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	for (int32 Index = 0; Index < NumFragments; ++Index)
	{
		UStaticMeshComponent* Fragment = StormfrayVisuals::AddPart(*this, GetRootComponent(), FString::Printf(TEXT("Fragment%d"), Index),
			EStormfrayShape::Cube, FVector::ZeroVector, FRotator::ZeroRotator, FVector(5.0));
		Fragment->SetMobility(EComponentMobility::Movable);
		Fragment->SetCastShadow(false);
		Fragments.Add(Fragment);
	}

	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(GetRootComponent());
	Flash->SetMobility(EComponentMobility::Movable);
	Flash->SetIntensityUnits(ELightUnits::Candelas);
	Flash->SetAttenuationRadius(600.0f);
	Flash->SetCastShadows(false);
}

void AEffectBurst::Spawn(UWorld* World, const FVector& Location, const FVector& Direction, EEffectBurst Kind)
{
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AEffectBurst* Burst = World->SpawnActor<AEffectBurst>(AEffectBurst::StaticClass(), Location, FRotator::ZeroRotator, Parameters))
	{
		Burst->Start(Direction.GetSafeNormal(), Kind);
	}
}

void AEffectBurst::Start(const FVector& Direction, EEffectBurst Kind)
{
	double Speed = 320.0;
	double Spread = 0.9;
	double BaseSize = 6.0;
	UMaterialInstanceDynamic* First = nullptr;
	UMaterialInstanceDynamic* Second = nullptr;

	switch (Kind)
	{
	case EEffectBurst::Strike:
		First = StormfrayVisuals::MakeGlow(this, FLinearColor(5.0f, 4.2f, 2.6f));
		Second = StormfrayVisuals::MakeSurface(this, FLinearColor(0.6f, 0.43f, 0.18f));
		Flash->SetLightColor(FLinearColor(1.0f, 0.85f, 0.6f));
		FlashCandelas = 25.0f;
		Lifetime = 0.38f;
		break;

	case EEffectBurst::Fire:
		First = StormfrayVisuals::MakeGlow(this, StormfrayVisuals::FireGlow);
		Second = StormfrayVisuals::MakeGlow(this, StormfrayVisuals::FlameGlow);
		Flash->SetLightColor(StormfrayVisuals::FireLight);
		FlashCandelas = 140.0f;
		Speed = 420.0;
		BaseSize = 13.0;
		Gravity = -320.0f;
		Lifetime = 0.55f;
		Stretch = FVector(0.7, 0.7, 1.8);
		break;

	case EEffectBurst::Ice:
		First = StormfrayVisuals::MakeGlow(this, StormfrayVisuals::IceGlow * 0.5f);
		Second = StormfrayVisuals::MakeSurface(this, FLinearColor(0.6f, 0.88f, 1.0f));
		Flash->SetLightColor(StormfrayVisuals::IceLight);
		FlashCandelas = 80.0f;
		Stretch = FVector(0.5, 0.5, 2.2);
		BaseSize = 8.0;
		Lifetime = 0.6f;
		break;

	case EEffectBurst::Thunder:
		First = StormfrayVisuals::MakeGlow(this, StormfrayVisuals::ThunderGlow);
		Second = StormfrayVisuals::MakeGlow(this, StormfrayVisuals::ThunderGlow * 0.45f);
		Flash->SetLightColor(StormfrayVisuals::ThunderLight);
		FlashCandelas = 160.0f;
		Speed = 520.0;
		Spread = 1.1;
		BaseSize = 7.0;
		Lifetime = 0.28f;
		Gravity = 200.0f;
		break;

	case EEffectBurst::Knockdown:
		First = StormfrayVisuals::MakeSurface(this, FLinearColor(0.62f, 0.45f, 0.2f));
		Second = StormfrayVisuals::MakeSurface(this, FLinearColor(0.35f, 0.24f, 0.1f));
		Speed = 420.0;
		Spread = 1.4;
		BaseSize = 9.0;
		Lifetime = 0.8f;
		break;
	}

	Velocities.Reserve(Fragments.Num());
	Sizes.Reserve(Fragments.Num());
	for (int32 Index = 0; Index < Fragments.Num(); ++Index)
	{
		const FVector Heading = (Direction + FMath::VRand() * Spread).GetSafeNormal();
		Velocities.Add(Heading * Speed * FMath::FRandRange(0.4, 1.0) + FVector(0.0, 0.0, 90.0));
		Sizes.Add(BaseSize * FMath::FRandRange(0.5, 1.2));
		Fragments[Index]->SetMaterial(0, Index % 2 == 0 ? First : Second);
		Fragments[Index]->SetRelativeRotation(FMath::VRand().Rotation());
		Fragments[Index]->SetRelativeScale3D(Stretch * Sizes[Index] / 100.0);
	}

	Flash->SetRelativeLocation(Direction * 25.0);
	Flash->SetIntensity(FlashCandelas);
}

void AEffectBurst::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	if (Age >= Lifetime)
	{
		Destroy();
		return;
	}

	const double Left = 1.0 - Age / Lifetime;
	for (int32 Index = 0; Index < Velocities.Num(); ++Index)
	{
		Velocities[Index].Z -= Gravity * DeltaSeconds;
		Fragments[Index]->AddRelativeLocation(Velocities[Index] * DeltaSeconds);
		Fragments[Index]->SetRelativeScale3D(Stretch * Sizes[Index] * Left / 100.0);
	}
	Flash->SetIntensity(FlashCandelas * static_cast<float>(Left * Left));
}
