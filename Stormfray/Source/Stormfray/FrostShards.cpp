#include "FrostShards.h"

#include "CollisionQueryParams.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CombatRules.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "StormfrayArena.h"
#include "StormfrayVisuals.h"
#include "TrainingDummy.h"

using namespace StormfrayRules;

namespace
{
	constexpr int32 NumShards = 11;
	constexpr float RiseSeconds = 0.24f;
	constexpr float SinkSeconds = 0.75f;
	constexpr float Lifetime = FreezeSeconds + SinkSeconds;
	constexpr float GlowCandelas = 16.0f;

	bool FindGround(UWorld* World, const FVector& Around, const AActor* Ignore, FVector& OutPoint)
	{
		FHitResult Hit;
		const FCollisionQueryParams Query(FName(TEXT("FrostShardGround")), false, Ignore);
		const FVector Start(Around.X, Around.Y, FMath::Max(Around.Z, 0.0) + 520.0);
		const FVector End(Around.X, Around.Y, -240.0);
		if (!World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Query))
		{
			return false;
		}

		// Trees, rocks and dummies are not the ground the shards should rise from.
		const double GroundZ = AStormfrayArena::GroundHeight(Hit.ImpactPoint.X, Hit.ImpactPoint.Y);
		if (Hit.ImpactNormal.Z < 0.65 || Cast<ATrainingDummy>(Hit.GetActor()) || FMath::Abs(Hit.ImpactPoint.Z - GroundZ) > 18.0)
		{
			return false;
		}

		OutPoint = FVector(Hit.ImpactPoint);
		return true;
	}
}

AFrostShards::AFrostShards()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Root);

	for (int32 Index = 0; Index < NumShards; ++Index)
	{
		UStaticMeshComponent* Shard = StormfrayVisuals::AddPart(*this, GetRootComponent(), FString::Printf(TEXT("Shard%d"), Index),
			EStormfrayShape::Cone, FVector::ZeroVector, FRotator::ZeroRotator, FVector(8.0));
		Shard->SetMobility(EComponentMobility::Movable);
		Shard->SetCastShadow(false);
		Shard->SetVisibility(false);
		Shards.Add(Shard);
	}

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(GetRootComponent());
	Glow->SetMobility(EComponentMobility::Movable);
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetAttenuationRadius(260.0f);
	Glow->SetCastShadows(false);
	Glow->SetLightColor(StormfrayVisuals::IceLight);
	Glow->SetIntensity(0.0f);
}

void AFrostShards::Spawn(UWorld* World, const FVector& ImpactPoint, const AActor* Ignore)
{
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AFrostShards* Burst = World->SpawnActor<AFrostShards>(AFrostShards::StaticClass(), ImpactPoint, FRotator::ZeroRotator, Parameters))
	{
		Burst->Start(ImpactPoint, Ignore);
	}
}

void AFrostShards::Start(const FVector& ImpactPoint, const AActor* Ignore)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		Destroy();
		return;
	}

	FVector Center = ImpactPoint;
	if (!FindGround(World, ImpactPoint, Ignore, Center))
	{
		Center = FVector(ImpactPoint.X, ImpactPoint.Y, AStormfrayArena::GroundHeight(ImpactPoint.X, ImpactPoint.Y));
	}
	SetActorLocation(Center);

	UMaterialInstanceDynamic* Ice = StormfrayVisuals::MakeSurface(this, FLinearColor(0.62f, 0.86f, 1.0f));
	UMaterialInstanceDynamic* IceCore = StormfrayVisuals::MakeGlow(this, StormfrayVisuals::IceGlow * 0.18f);

	GroundPoints.Reserve(NumShards);
	Tilts.Reserve(NumShards);
	Widths.Reserve(NumShards);
	Heights.Reserve(NumShards);
	RiseDelays.Reserve(NumShards);

	for (int32 Index = 0; Index < NumShards; ++Index)
	{
		FVector Ground = Center;
		bool bFound = false;
		for (int32 Attempt = 0; Attempt < 6 && !bFound; ++Attempt)
		{
			const double Yaw = Index * 137.5 + FMath::FRandRange(0.0, 28.0) + Attempt * 41.0;
			const double Radius = FrostRadius * FMath::FRandRange(0.16, 0.82);
			const FVector Offset = FRotator(0.0, Yaw, 0.0).Vector() * Radius;
			bFound = FindGround(World, Center + Offset, Ignore, Ground);
		}
		if (!bFound)
		{
			Ground = Center + FRotator(0.0, Index * 137.5, 0.0).Vector() * (FrostRadius * 0.45);
			Ground.Z = AStormfrayArena::GroundHeight(Ground.X, Ground.Y);
		}

		GroundPoints.Add(Ground);
		Tilts.Add(FRotator(FMath::FRandRange(-30.0, -8.0), FMath::FRandRange(0.0, 360.0), FMath::FRandRange(-12.0, 12.0)));
		Widths.Add(FMath::FRandRange(11.0, 17.0));
		Heights.Add(FMath::FRandRange(40.0, 86.0));
		RiseDelays.Add(static_cast<float>(FMath::FRandRange(0.0, 0.08)));

		Shards[Index]->SetMaterial(0, Index % 3 == 0 ? IceCore : Ice);
		Shards[Index]->SetVisibility(true);
		PlaceShard(Index, 0.0f, 0.0f);
	}

	Glow->SetWorldLocation(Center + FVector(0.0, 0.0, 36.0));
	Glow->SetIntensity(GlowCandelas);
}

void AFrostShards::PlaceShard(int32 Index, float Rise, float Sink)
{
	const double Shown = FMath::Clamp(static_cast<double>(Rise), 0.0, 1.0) * (1.0 - FMath::Clamp(static_cast<double>(Sink), 0.0, 1.0));
	const double Height = Heights[Index] * Shown;
	const double Width = Widths[Index] * (0.35 + 0.65 * Shown);
	// The cone pivot is in the middle, so half the shown height sits above the ground.
	const FVector Location = GroundPoints[Index] + FVector(0.0, 0.0, Height * 0.5 - Heights[Index] * 0.35 * (1.0 - Shown));
	Shards[Index]->SetWorldLocation(Location);
	Shards[Index]->SetWorldRotation(Tilts[Index]);
	Shards[Index]->SetWorldScale3D(FVector(Width, Width, FMath::Max(Height, 1.0)) / 100.0);
	Shards[Index]->SetVisibility(Shown > 0.04);
}

void AFrostShards::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	if (Age >= Lifetime)
	{
		Destroy();
		return;
	}

	const float Sink = Age > FreezeSeconds ? (Age - FreezeSeconds) / SinkSeconds : 0.0f;
	for (int32 Index = 0; Index < Shards.Num(); ++Index)
	{
		const float RiseAge = FMath::Max(0.0f, Age - RiseDelays[Index]);
		const float Linear = FMath::Clamp(RiseAge / RiseSeconds, 0.0f, 1.0f);
		const float Rise = 1.0f - (1.0f - Linear) * (1.0f - Linear);
		PlaceShard(Index, Rise, Sink);
	}

	const float GlowLeft = Sink > 0.0f ? 1.0f - Sink : 1.0f;
	Glow->SetIntensity(GlowCandelas * GlowLeft * GlowLeft);
}
