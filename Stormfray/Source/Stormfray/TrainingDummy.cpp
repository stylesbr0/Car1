#include "TrainingDummy.h"

#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EffectBurst.h"
#include "StormfrayVisuals.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace StormfrayRules;

namespace
{
	constexpr int32 NumFlames = 9;
	constexpr int32 NumIceShards = 10;
	constexpr float BlockerRadius = 36.0f;
	constexpr float BlockerHalfHeight = 96.0f;

	constexpr float FallDegrees = 84.0f;
	constexpr float FallSeconds = 0.3f;
	constexpr float RiseSeconds = 0.6f;

	const FLinearColor StrawColor(0.55f, 0.38f, 0.16f);
	const FLinearColor WoodColor(0.16f, 0.085f, 0.04f);
	const FLinearColor BurningColor(0.5f, 0.1f, 0.02f);
	const FLinearColor FrozenColor(0.3f, 0.62f, 0.85f);
	const FLinearColor DownColor(0.12f, 0.11f, 0.1f);
}

ATrainingDummy::ATrainingDummy()
{
	PrimaryActorTick.bCanEverTick = true;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Blocker = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(GetRootComponent());
	Blocker->InitCapsuleSize(BlockerRadius, BlockerHalfHeight);
	Blocker->SetRelativeLocation(FVector(0.0, 0.0, BlockerHalfHeight));
	Blocker->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);

	using namespace StormfrayVisuals;

	WoodParts.Add(AddPart(*this, GetRootComponent(), TEXT("Base"), EStormfrayShape::Cylinder,
		FVector(0.0, 0.0, 5.0), FRotator::ZeroRotator, FVector(80.0, 80.0, 10.0)));

	// Everything that leans and falls hangs off Body, which pivots at the base.
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(GetRootComponent());
	Body->SetRelativeLocation(FVector(0.0, 0.0, 10.0));

	WoodParts.Add(AddPart(*this, Body, TEXT("Post"), EStormfrayShape::Cylinder,
		FVector(0.0, 0.0, 40.0), FRotator::ZeroRotator, FVector(13.0, 13.0, 80.0)));
	WoodParts.Add(AddPart(*this, Body, TEXT("Crossbar"), EStormfrayShape::Cylinder,
		FVector(0.0, 0.0, 122.0), FRotator(0.0, 0.0, 90.0), FVector(11.0, 11.0, 125.0)));

	StrawParts.Add(AddPart(*this, Body, TEXT("Torso"), EStormfrayShape::Cylinder,
		FVector(0.0, 0.0, 102.0), FRotator::ZeroRotator, FVector(50.0, 50.0, 72.0)));
	StrawParts.Add(AddPart(*this, Body, TEXT("Head"), EStormfrayShape::Sphere,
		FVector(0.0, 0.0, 160.0), FRotator::ZeroRotator, FVector(36.0, 36.0, 42.0)));
	StrawParts.Add(AddPart(*this, Body, TEXT("LeftMitt"), EStormfrayShape::Sphere,
		FVector(0.0, -62.0, 122.0), FRotator::ZeroRotator, FVector(22.0)));
	StrawParts.Add(AddPart(*this, Body, TEXT("RightMitt"), EStormfrayShape::Sphere,
		FVector(0.0, 62.0, 122.0), FRotator::ZeroRotator, FVector(22.0)));

	TargetRing = AddPart(*this, Body, TEXT("TargetRing"), EStormfrayShape::Cylinder,
		FVector(24.5, 0.0, 106.0), FRotator(90.0, 0.0, 0.0), FVector(34.0, 34.0, 4.0));
	TargetCenter = AddPart(*this, Body, TEXT("TargetCenter"), EStormfrayShape::Cylinder,
		FVector(25.5, 0.0, 106.0), FRotator(90.0, 0.0, 0.0), FVector(16.0, 16.0, 4.0));

	for (int32 Index = 0; Index < NumFlames; ++Index)
	{
		UStaticMeshComponent* Flame = AddPart(*this, Body, FString::Printf(TEXT("Flame%d"), Index), EStormfrayShape::Cone,
			FVector::ZeroVector, FRotator::ZeroRotator, FVector(20.0));
		Flame->SetCastShadow(false);
		Flame->SetVisibility(false);
		Flames.Add(Flame);
	}

	for (int32 Index = 0; Index < NumIceShards; ++Index)
	{
		// A lower and an upper ring of spikes leaning outwards.
		const bool bUpper = Index % 2 == 1;
		const double Yaw = Index * (360.0 / NumIceShards);
		const FVector Outward = FRotator(0.0, Yaw, 0.0).Vector();
		UStaticMeshComponent* Shard = AddPart(*this, Body, FString::Printf(TEXT("IceShard%d"), Index), EStormfrayShape::Cone,
			Outward * (bUpper ? 24.0 : 30.0) + FVector(0.0, 0.0, bUpper ? 118.0 : 34.0),
			FRotator(-24.0, Yaw, 0.0), FVector::ZeroVector);
		Shard->SetCastShadow(false);
		Shard->SetVisibility(false);
		IceShards.Add(Shard);
	}

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(Body);
	StatusLight->SetMobility(EComponentMobility::Movable);
	StatusLight->SetRelativeLocation(FVector(55.0, 0.0, 130.0));
	StatusLight->SetIntensityUnits(ELightUnits::Candelas);
	StatusLight->SetAttenuationRadius(650.0f);
	StatusLight->SetCastShadows(false);
	StatusLight->SetVisibility(false);
}

void ATrainingDummy::BeginPlay()
{
	Super::BeginPlay();

	// Out of step with each other, so the row does not sway as one.
	SwayTime = FMath::FRandRange(0.0f, 10.0f);

	StrawMaterial = StormfrayVisuals::MakeSurface(this, StrawColor);
	for (UStaticMeshComponent* Part : StrawParts)
	{
		Part->SetMaterial(0, StrawMaterial);
	}

	WoodMaterial = StormfrayVisuals::MakeSurface(this, WoodColor);
	for (UStaticMeshComponent* Part : WoodParts)
	{
		Part->SetMaterial(0, WoodMaterial);
	}

	TargetRing->SetMaterial(0, StormfrayVisuals::MakeSurface(this, FLinearColor(0.55f, 0.03f, 0.025f)));
	TargetCenter->SetMaterial(0, StormfrayVisuals::MakeSurface(this, FLinearColor(0.8f, 0.76f, 0.66f)));

	UMaterialInstanceDynamic* Deep = StormfrayVisuals::MakeGlow(this, StormfrayVisuals::FireGlow);
	UMaterialInstanceDynamic* Bright = StormfrayVisuals::MakeGlow(this, StormfrayVisuals::FlameGlow);
	for (int32 Index = 0; Index < Flames.Num(); ++Index)
	{
		Flames[Index]->SetMaterial(0, Index % 3 == 0 ? Bright : Deep);
	}

	UMaterialInstanceDynamic* Ice = StormfrayVisuals::MakeSurface(this, FLinearColor(0.5f, 0.82f, 1.0f));
	UMaterialInstanceDynamic* IceCore = StormfrayVisuals::MakeGlow(this, StormfrayVisuals::IceGlow * 0.25f);
	for (int32 Index = 0; Index < IceShards.Num(); ++Index)
	{
		IceShards[Index]->SetMaterial(0, Index % 3 == 0 ? IceCore : Ice);
	}
}

bool ATrainingDummy::ReceiveAttack(EAttack Attack, const FVector& Direction)
{
	if (State.IsDown())
	{
		return false;
	}

	const FVector Flat = Direction.GetSafeNormal2D();
	if (!Flat.IsNearlyZero())
	{
		LeanDirection = Flat;
	}

	HitFlash = 1.0f;

	const ETargetEvent Event = State.ApplyAttack(Attack);

	// Frozen solid: it takes the hit without rocking. A stunned dummy still jolts.
	if (!State.IsFrozen())
	{
		RecoilVelocity = Attack == EAttack::Strike ? 300.0f : Attack == EAttack::Thunder ? 240.0f : 170.0f;
	}

	OnStateEvent(Event);
	return Event == ETargetEvent::KnockedDown;
}

bool ATrainingDummy::ReceiveThunderChain(const FVector& Direction)
{
	if (State.IsDown())
	{
		return false;
	}

	const FVector Flat = Direction.GetSafeNormal2D();
	if (!Flat.IsNearlyZero())
	{
		LeanDirection = Flat;
	}

	HitFlash = 1.0f;
	const ETargetEvent Event = State.ApplyThunder(true);
	if (!State.IsFrozen())
	{
		RecoilVelocity = 200.0f;
	}

	OnStateEvent(Event);
	return Event == ETargetEvent::KnockedDown;
}

void ATrainingDummy::ResetDummy()
{
	State.Reset();
	RecoilDegrees = 0.0f;
	RecoilVelocity = 0.0f;
	HitFlash = 0.0f;
}

FVector ATrainingDummy::GetLabelLocation() const
{
	return GetActorLocation() + FVector(0.0, 0.0, FMath::Lerp(222.0, 95.0, static_cast<double>(FallAlpha)));
}

void ATrainingDummy::OnStateEvent(ETargetEvent Event)
{
	if (Event == ETargetEvent::KnockedDown)
	{
		AEffectBurst::Spawn(GetWorld(), GetActorLocation() + FVector(0.0, 0.0, 110.0), LeanDirection, EEffectBurst::Knockdown);
	}
}

void ATrainingDummy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	EffectTime += DeltaSeconds;
	OnStateEvent(State.Advance(DeltaSeconds));

	UpdateBlocking();
	UpdatePose(DeltaSeconds);
	UpdateColors(DeltaSeconds);
	UpdateFlames();
	UpdateIce(DeltaSeconds);
	UpdateStatusLight();
}

// A fallen dummy can be walked and shot over. It turns solid again only once the player has stepped
// clear, so standing on it as it rises never traps the player inside it.
void ATrainingDummy::UpdateBlocking()
{
	const bool bIsBlocking = Blocker->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
	if (State.IsDown())
	{
		if (bIsBlocking)
		{
			Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		return;
	}

	if (!bIsBlocking)
	{
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		const APawn* PlayerPawn = Player ? Player->GetPawn() : nullptr;
		if (!PlayerPawn || FVector::Dist2D(PlayerPawn->GetActorLocation(), GetActorLocation()) > BlockerRadius + 40.0)
		{
			Blocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		}
	}
}

void ATrainingDummy::UpdatePose(float DeltaSeconds)
{
	const bool bLyingDown = State.IsDown() && State.DownRemaining > RiseSeconds;
	FallAlpha = bLyingDown
		? FMath::Min(1.0f, FallAlpha + DeltaSeconds / FallSeconds)
		: FMath::Max(0.0f, FallAlpha - DeltaSeconds / RiseSeconds);

	// Damped spring, in small steps so a slow frame cannot make it explode.
	float Remaining = FMath::Min(DeltaSeconds, 0.1f);
	while (Remaining > 0.0f)
	{
		const float Step = FMath::Min(Remaining, 1.0f / 120.0f);
		RecoilVelocity += (-260.0f * RecoilDegrees - 11.0f * RecoilVelocity) * Step;
		RecoilDegrees += RecoilVelocity * Step;
		Remaining -= Step;
	}

	float Sway = 0.0f;
	if (State.IsStunned())
	{
		// A fast shake, so a stun reads differently from the slow idle sway.
		Sway = 5.5f * FMath::Sin(EffectTime * 42.0f);
	}
	else if (!State.IsFrozen() && !State.IsDown())
	{
		SwayTime += DeltaSeconds;
		Sway = 1.6f * FMath::Sin(SwayTime * 1.7f);
	}

	// Squared, so it starts toppling slowly and lands hard.
	const float Lean = FallAlpha * FallAlpha * FallDegrees + RecoilDegrees * (1.0f - FallAlpha);
	const FVector LeanAxis = FVector::CrossProduct(FVector::UpVector, LeanDirection);
	const FQuat LeanTurn(LeanAxis, FMath::DegreesToRadians(static_cast<double>(Lean)));
	const FQuat SwayTurn(GetActorForwardVector(), FMath::DegreesToRadians(static_cast<double>(Sway)));
	Body->SetWorldRotation(LeanTurn * SwayTurn * GetActorQuat());
}

void ATrainingDummy::UpdateColors(float DeltaSeconds)
{
	HitFlash = FMath::Max(0.0f, HitFlash - DeltaSeconds / 0.16f);

	FLinearColor Straw = StrawColor;
	FLinearColor Wood = WoodColor;
	if (State.IsDown())
	{
		Straw = DownColor;
		Wood = DownColor;
	}
	else if (State.IsFrozen())
	{
		Straw = FrozenColor;
		Wood = FrozenColor * 0.7f;
	}
	else if (State.IsBurning())
	{
		const float Flicker = 0.5f + 0.5f * FMath::Sin(EffectTime * 19.0f);
		Straw = FMath::Lerp(StrawColor * 0.35f, BurningColor, Flicker);
	}
	else if (State.IsStunned())
	{
		const float Flicker = 0.5f + 0.5f * FMath::Sin(EffectTime * 36.0f);
		Straw = FMath::Lerp(StrawColor, FLinearColor(0.72f, 0.64f, 1.0f), Flicker);
	}

	StormfrayVisuals::SetColor(StrawMaterial, FMath::Lerp(Straw, FLinearColor::White, HitFlash));
	StormfrayVisuals::SetColor(WoodMaterial, FMath::Lerp(Wood, FLinearColor::White, HitFlash));
}

void ATrainingDummy::UpdateFlames()
{
	const bool bBurning = State.IsBurning();

	// The fire dies down over its last second.
	const float Strength = FMath::Clamp(State.BurnRemaining, 0.35f, 1.0f);

	for (int32 Index = 0; Index < Flames.Num(); ++Index)
	{
		UStaticMeshComponent* Flame = Flames[Index];
		Flame->SetVisibility(bBurning);
		if (!bBurning)
		{
			continue;
		}

		const float Offset = static_cast<float>(Index) / static_cast<float>(NumFlames);
		const float Rise = FMath::Frac(EffectTime * 1.5f + Offset * 3.7f);
		const double Yaw = Index * 137.5 + EffectTime * 70.0;
		const double Radius = 30.0 - 16.0 * Rise;
		const FVector Around = FRotator(0.0, Yaw, 0.0).Vector() * Radius;
		const double Width = 26.0 * Strength * (1.0 - 0.75 * Rise);

		Flame->SetRelativeLocation(Around + FVector(0.0, 0.0, 50.0 + 60.0 * Offset + 85.0 * Rise));
		Flame->SetRelativeScale3D(FVector(Width, Width, Width * 2.1) / 100.0);
	}
}

void ATrainingDummy::UpdateIce(float DeltaSeconds)
{
	const bool bFrozen = State.IsFrozen();
	if (!bFrozen && IceGrowth > 0.5f && !State.IsDown())
	{
		AEffectBurst::Spawn(GetWorld(), GetActorLocation() + FVector(0.0, 0.0, 100.0), FVector::UpVector, EEffectBurst::Ice);
	}
	IceGrowth = bFrozen ? FMath::Min(1.0f, IceGrowth + DeltaSeconds / 0.12f) : 0.0f;

	// Shiver just before the ice breaks, as a warning.
	const double Shiver = bFrozen && State.FreezeRemaining < 0.8f ? 1.0 + 0.1 * FMath::Sin(EffectTime * 60.0f) : 1.0;

	for (int32 Index = 0; Index < IceShards.Num(); ++Index)
	{
		UStaticMeshComponent* Shard = IceShards[Index];
		Shard->SetVisibility(bFrozen);
		if (bFrozen)
		{
			const double Width = (18.0 + 4.0 * (Index % 3)) * IceGrowth * Shiver;
			const double Height = (58.0 + 12.0 * (Index % 4)) * IceGrowth;
			Shard->SetRelativeScale3D(FVector(Width, Width, Height) / 100.0);
		}
	}
}

void ATrainingDummy::UpdateStatusLight()
{
	const bool bBurning = State.IsBurning();
	const bool bFrozen = State.IsFrozen();
	const bool bStunned = State.IsStunned();
	StatusLight->SetVisibility(bBurning || bFrozen || bStunned);
	if (bBurning)
	{
		StatusLight->SetLightColor(StormfrayVisuals::FireLight);
		StatusLight->SetIntensity(34.0f + 10.0f * FMath::Sin(EffectTime * 23.0f) * FMath::Sin(EffectTime * 9.0f));
	}
	else if (bFrozen)
	{
		StatusLight->SetLightColor(StormfrayVisuals::IceLight);
		StatusLight->SetIntensity(18.0f);
	}
	else if (bStunned)
	{
		StatusLight->SetLightColor(StormfrayVisuals::ThunderLight);
		StatusLight->SetIntensity(28.0f + 16.0f * FMath::Sin(EffectTime * 48.0f));
	}
}
