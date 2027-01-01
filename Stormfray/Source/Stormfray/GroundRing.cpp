#include "GroundRing.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "StormfrayVisuals.h"

namespace
{
	constexpr int32 NumMarks = 28;
}

AGroundRing::AGroundRing()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Root);

	for (int32 Index = 0; Index < NumMarks; ++Index)
	{
		UStaticMeshComponent* Mark = StormfrayVisuals::AddPart(*this, GetRootComponent(), FString::Printf(TEXT("Mark%d"), Index),
			EStormfrayShape::Cube, FVector::ZeroVector, FRotator::ZeroRotator, FVector(36.0, 12.0, 8.0));
		// Static meshes default to static, and a static piece will not follow the circle as it moves.
		Mark->SetMobility(EComponentMobility::Movable);
		Mark->SetCastShadow(false);
		Marks.Add(Mark);
	}

	Fill = StormfrayVisuals::AddPart(*this, GetRootComponent(), TEXT("Fill"), EStormfrayShape::Cylinder,
		FVector(0.0, 0.0, 3.0), FRotator::ZeroRotator, FVector(100.0, 100.0, 4.0));
	Fill->SetMobility(EComponentMobility::Movable);
	Fill->SetCastShadow(false);
	Fill->SetVisibility(false);
}

AGroundRing* AGroundRing::Spawn(UWorld* World, const FVector& Center, float Radius, const FLinearColor& Color)
{
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGroundRing* Ring = World->SpawnActor<AGroundRing>(AGroundRing::StaticClass(), Center, FRotator::ZeroRotator, Parameters);
	if (!Ring)
	{
		return nullptr;
	}

	UMaterialInstanceDynamic* Glow = StormfrayVisuals::MakeGlow(Ring, Color);
	for (UStaticMeshComponent* Mark : Ring->Marks)
	{
		Mark->SetMaterial(0, Glow);
	}
	Ring->Fill->SetMaterial(0, StormfrayVisuals::MakeGlow(Ring, Color * 0.45f));
	Ring->Place(Center, Radius);
	return Ring;
}

void AGroundRing::Place(const FVector& Center, float Radius)
{
	SetActorLocation(Center);
	// The engine cylinder is 100 cm across, so the fill matches the circle's diameter.
	Fill->SetRelativeScale3D(FVector(Radius * 2.0, Radius * 2.0, 4.0) / 100.0);
	for (int32 Index = 0; Index < Marks.Num(); ++Index)
	{
		const double Yaw = Index * (360.0 / NumMarks);
		const FVector Out = FRotator(0.0, Yaw, 0.0).Vector();
		// Lift the marks so they sit above the floor tiles instead of inside them.
		Marks[Index]->SetRelativeLocation(Out * Radius + FVector(0.0, 0.0, 12.0));
		Marks[Index]->SetRelativeRotation(FRotator(0.0, Yaw, 0.0));
	}
}

void AGroundRing::SetRingVisible(bool bVisible)
{
	SetActorHiddenInGame(!bVisible);
	if (!bVisible)
	{
		Fill->SetVisibility(false);
	}
}

void AGroundRing::SetFillVisible(bool bVisible)
{
	Fill->SetVisibility(bVisible);
}

void AGroundRing::SetFillPulse(float Pulse)
{
	const float Lift = 2.0f + 2.0f * Pulse;
	Fill->SetRelativeLocation(FVector(0.0, 0.0, Lift));
}

void AGroundRing::SetLifeSeconds(float Seconds)
{
	LifeSeconds = Seconds;
	Age = 0.0f;
}

void AGroundRing::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (LifeSeconds <= 0.0f)
	{
		return;
	}

	Age += DeltaSeconds;
	if (Age >= LifeSeconds)
	{
		Destroy();
	}
}
