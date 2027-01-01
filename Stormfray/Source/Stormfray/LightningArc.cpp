#include "LightningArc.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "StormfrayVisuals.h"

namespace
{
	constexpr int32 NumSegments = 12;
	constexpr float Lifetime = 0.22f;
}

ALightningArc::ALightningArc()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Root);

	for (int32 Index = 0; Index < NumSegments; ++Index)
	{
		UStaticMeshComponent* Segment = StormfrayVisuals::AddPart(*this, GetRootComponent(), FString::Printf(TEXT("Segment%d"), Index),
			EStormfrayShape::Cube, FVector::ZeroVector, FRotator::ZeroRotator, FVector(8.0));
		Segment->SetMobility(EComponentMobility::Movable);
		Segment->SetCastShadow(false);
		Segments.Add(Segment);
	}

	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(GetRootComponent());
	Flash->SetMobility(EComponentMobility::Movable);
	Flash->SetIntensityUnits(ELightUnits::Candelas);
	Flash->SetAttenuationRadius(900.0f);
	Flash->SetCastShadows(false);
}

void ALightningArc::Spawn(UWorld* World, const FVector& Start, const FVector& End)
{
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ALightningArc* Arc = World->SpawnActor<ALightningArc>(ALightningArc::StaticClass(), Start, FRotator::ZeroRotator, Parameters);
	if (!Arc)
	{
		return;
	}

	const FVector Delta = End - Start;
	const double Length = FMath::Max(Delta.Size(), 1.0);
	const FVector Direction = Delta / Length;
	const FVector Side = FVector::CrossProduct(Direction, FVector::UpVector).GetSafeNormal();
	const FVector Lift = FVector::CrossProduct(Side, Direction).GetSafeNormal();

	UMaterialInstanceDynamic* Glow = StormfrayVisuals::MakeGlow(Arc, StormfrayVisuals::ThunderGlow * 0.65f);
	FVector Previous = Start;
	for (int32 Index = 0; Index < Arc->Segments.Num(); ++Index)
	{
		const float Along = static_cast<float>(Index + 1) / static_cast<float>(NumSegments);
		const bool bLast = Index + 1 == NumSegments;
		const double Jitter = bLast ? 0.0 : 22.0;
		const FVector Next = bLast ? End : Start + Delta * Along
			+ Side * FMath::FRandRange(-Jitter, Jitter)
			+ Lift * FMath::FRandRange(-Jitter, Jitter);

		const FVector Middle = (Previous + Next) * 0.5;
		const FVector Step = Next - Previous;
		UStaticMeshComponent* Segment = Arc->Segments[Index];
		Segment->SetMaterial(0, Glow);
		Segment->SetWorldLocation(Middle);
		Segment->SetWorldRotation(Step.Rotation());
		Segment->SetWorldScale3D(FVector(FMath::Max(Step.Size(), 8.0), 4.0, 4.0) / 100.0);
		Previous = Next;
	}

	Arc->Flash->SetWorldLocation(End + FVector(0.0, 0.0, 80.0));
	Arc->Flash->SetLightColor(StormfrayVisuals::ThunderLight);
	Arc->Flash->SetAttenuationRadius(280.0f);
	Arc->Flash->SetIntensity(28.0f);
}

void ALightningArc::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	if (Age >= Lifetime)
	{
		Destroy();
		return;
	}

	const float Left = 1.0f - Age / Lifetime;
	Flash->SetIntensity(28.0f * Left * Left);
}
