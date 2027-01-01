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

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	for (int32 Index = 0; Index < NumMarks; ++Index)
	{
		UStaticMeshComponent* Mark = StormfrayVisuals::AddPart(*this, GetRootComponent(), FString::Printf(TEXT("Mark%d"), Index),
			EStormfrayShape::Cube, FVector::ZeroVector, FRotator::ZeroRotator, FVector(18.0, 8.0, 4.0));
		Mark->SetCastShadow(false);
		Marks.Add(Mark);
	}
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
	Ring->Place(Center, Radius);
	return Ring;
}

void AGroundRing::Place(const FVector& Center, float Radius)
{
	SetActorLocation(Center);
	for (int32 Index = 0; Index < Marks.Num(); ++Index)
	{
		const double Yaw = Index * (360.0 / NumMarks);
		const FVector Out = FRotator(0.0, Yaw, 0.0).Vector();
		Marks[Index]->SetRelativeLocation(Out * Radius + FVector(0.0, 0.0, 4.0));
		Marks[Index]->SetRelativeRotation(FRotator(0.0, Yaw, 0.0));
	}
}

void AGroundRing::SetRingVisible(bool bVisible)
{
	SetActorHiddenInGame(!bVisible);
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
