#include "ScorchMark.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "StormfrayVisuals.h"

namespace
{
	constexpr float Lifetime = 2.4f;
}

AScorchMark::AScorchMark()
{
	PrimaryActorTick.bCanEverTick = true;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	GetRootComponent()->SetMobility(EComponentMobility::Movable);

	Mark = StormfrayVisuals::AddPart(*this, GetRootComponent(), TEXT("Mark"), EStormfrayShape::Cylinder,
		FVector::ZeroVector, FRotator::ZeroRotator, FVector(46.0, 46.0, 3.0));
	Mark->SetMobility(EComponentMobility::Movable);
	Mark->SetCastShadow(false);
}

void AScorchMark::Spawn(UWorld* World, const FVector& Location, const FVector& Normal)
{
	if (!World)
	{
		return;
	}

	const FVector Up = Normal.GetSafeNormal();
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// The cylinder's thin axis is Z. Pitching the surface normal's rotation lines that axis up with the surface.
	const FRotator Facing = Up.Rotation() + FRotator(-90.0, 0.0, 0.0);
	AScorchMark* Scorch = World->SpawnActor<AScorchMark>(AScorchMark::StaticClass(), Location + Up * 2.0, Facing, Parameters);
	if (!Scorch)
	{
		return;
	}

	Scorch->Mark->SetMaterial(0, StormfrayVisuals::MakeSurface(Scorch, FLinearColor(0.03f, 0.02f, 0.015f)));
}

void AScorchMark::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	if (Age >= Lifetime)
	{
		Destroy();
		return;
	}

	const float Left = 1.0f - Age / Lifetime;
	Mark->SetRelativeScale3D(FVector(46.0, 46.0, 3.0) * Left / 100.0);
}
