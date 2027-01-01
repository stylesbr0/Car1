#include "StormfrayCharacter.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EffectBurst.h"
#include "GroundRing.h"
#include "Stormfray.h"
#include "StormfrayArena.h"
#include "StormfrayGameMode.h"
#include "StormfrayVisuals.h"
#include "Engine/HitResult.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"
#include "LightningArc.h"
#include "MagicBolt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TrainingDummy.h"

using namespace StormfrayRules;

namespace
{
	constexpr float BaseFieldOfView = 95.0f;
	constexpr double LookDegreesPerUnit = 2.5;
	constexpr double MaxLookPitch = 86.0;

	constexpr double StrikeReach = 185.0;
	constexpr float StrikeRadius = 32.0f;

	// The fist is at full stretch, and the blow lands, this long after the click.
	constexpr float StrikeContactSeconds = 0.06f;

	const FVector RightArmRest(36.0, 23.0, -23.0);
	const FVector LeftArmRest(36.0, -23.0, -23.0);

	// How far a thrust is extended: out by OutSeconds, held briefly, then eased back.
	float ThrustAmount(float Time, float OutSeconds, float HoldSeconds, float BackSeconds)
	{
		if (Time < OutSeconds)
		{
			return FMath::InterpEaseOut(0.0f, 1.0f, Time / OutSeconds, 2.0f);
		}
		const float Returning = (Time - OutSeconds - HoldSeconds) / BackSeconds;
		return 1.0f - FMath::SmoothStep(0.0f, 1.0f, Returning);
	}
}

AStormfrayCharacter::AStormfrayCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(34.0f, 92.0f);
	bUseControllerRotationYaw = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.0, 0.0, 74.0));
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(BaseFieldOfView);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = 560.0f;
	Movement->MaxAcceleration = 4200.0f;
	Movement->BrakingDecelerationWalking = 3200.0f;
	Movement->JumpZVelocity = 520.0f;
	Movement->GravityScale = 1.35f;
	Movement->AirControl = 0.45f;

	BuildArms();
}

void AStormfrayCharacter::BuildArms()
{
	using namespace StormfrayVisuals;

	RightArm = CreateDefaultSubobject<USceneComponent>(TEXT("RightArm"));
	RightArm->SetupAttachment(Camera);
	RightArm->SetRelativeLocation(RightArmRest);

	LeftArm = CreateDefaultSubobject<USceneComponent>(TEXT("LeftArm"));
	LeftArm->SetupAttachment(Camera);
	LeftArm->SetRelativeLocation(LeftArmRest);

	// Each arm's origin is the wrist, with the forearm running back towards the viewer. Sleeves are long
	// enough that their ends stay behind the camera at full stretch.
	const FRotator Lengthwise(90.0, 0.0, 0.0);
	SleeveParts.Add(AddPart(*this, RightArm, TEXT("RightSleeve"), EStormfrayShape::Cylinder, FVector(-55.0, 0.0, 0.0), Lengthwise, FVector(10.0, 10.0, 92.0)));
	SleeveParts.Add(AddPart(*this, LeftArm, TEXT("LeftSleeve"), EStormfrayShape::Cylinder, FVector(-55.0, 0.0, 0.0), Lengthwise, FVector(10.0, 10.0, 92.0)));
	BracerParts.Add(AddPart(*this, RightArm, TEXT("RightBracer"), EStormfrayShape::Cylinder, FVector(-8.0, 0.0, 0.0), Lengthwise, FVector(10.8, 10.8, 9.0)));
	BracerParts.Add(AddPart(*this, LeftArm, TEXT("LeftBracer"), EStormfrayShape::Cylinder, FVector(-8.0, 0.0, 0.0), Lengthwise, FVector(10.8, 10.8, 9.0)));
	SkinParts.Add(AddPart(*this, RightArm, TEXT("RightWrist"), EStormfrayShape::Cylinder, FVector(-1.0, 0.0, 0.0), Lengthwise, FVector(6.6, 6.6, 8.0)));
	SkinParts.Add(AddPart(*this, LeftArm, TEXT("LeftWrist"), EStormfrayShape::Cylinder, FVector(-1.0, 0.0, 0.0), Lengthwise, FVector(6.6, 6.6, 8.0)));

	// Right hand: a closed fist.
	SkinParts.Add(AddPart(*this, RightArm, TEXT("Fist"), EStormfrayShape::Cube, FVector(6.0, 0.0, 0.0), FRotator::ZeroRotator, FVector(8.0, 9.0, 8.0)));
	for (int32 Finger = 0; Finger < 4; ++Finger)
	{
		SkinParts.Add(AddPart(*this, RightArm, FString::Printf(TEXT("Knuckle%d"), Finger), EStormfrayShape::Cube,
			FVector(11.0, -3.45 + Finger * 2.3, 0.6), FRotator::ZeroRotator, FVector(3.6, 2.0, 6.6)));
	}
	SkinParts.Add(AddPart(*this, RightArm, TEXT("RightThumb"), EStormfrayShape::Cube, FVector(7.5, -5.2, -1.5), FRotator(0.0, 18.0, 0.0), FVector(7.0, 2.4, 2.6)));

	// Left hand: an open palm facing forwards.
	SkinParts.Add(AddPart(*this, LeftArm, TEXT("Palm"), EStormfrayShape::Cube, FVector(4.0, 0.0, 3.5), FRotator(12.0, 0.0, 0.0), FVector(3.0, 8.6, 9.0)));
	for (int32 Finger = 0; Finger < 4; ++Finger)
	{
		const double Side = -3.3 + Finger * 2.2;
		SkinParts.Add(AddPart(*this, LeftArm, FString::Printf(TEXT("Finger%d"), Finger), EStormfrayShape::Cube,
			FVector(2.6, Side * 1.15, 11.5), FRotator(14.0, 0.0, Side * 2.5), FVector(2.0, 1.8, 8.0)));
	}
	SkinParts.Add(AddPart(*this, LeftArm, TEXT("LeftThumb"), EStormfrayShape::Cube, FVector(4.0, 6.0, 4.5), FRotator(10.0, 0.0, 42.0), FVector(2.2, 2.2, 7.0)));

	PalmGlow = AddPart(*this, LeftArm, TEXT("PalmGlow"), EStormfrayShape::Sphere, FVector(13.0, 0.0, 6.0), FRotator::ZeroRotator, FVector(10.0));
	PalmGlow->SetCastShadow(false);
	PalmGlow->SetVisibility(false);

	for (const TArray<TObjectPtr<UStaticMeshComponent>>* Parts : {&SkinParts, &SleeveParts, &BracerParts})
	{
		for (UStaticMeshComponent* Part : *Parts)
		{
			Part->SetCastShadow(false);
		}
	}

	PalmLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PalmLight"));
	PalmLight->SetupAttachment(LeftArm);
	PalmLight->SetMobility(EComponentMobility::Movable);
	PalmLight->SetRelativeLocation(FVector(22.0, 0.0, 12.0));
	PalmLight->SetIntensityUnits(ELightUnits::Candelas);
	PalmLight->SetIntensity(0.0f);
	PalmLight->SetAttenuationRadius(450.0f);
	PalmLight->SetCastShadows(false);
}

void AStormfrayCharacter::BeginPlay()
{
	Super::BeginPlay();

	const auto Paint = [this](const TArray<TObjectPtr<UStaticMeshComponent>>& Parts, const FLinearColor& Color)
	{
		UMaterialInstanceDynamic* Material = StormfrayVisuals::MakeSurface(this, Color);
		for (UStaticMeshComponent* Part : Parts)
		{
			Part->SetMaterial(0, Material);
		}
	};
	Paint(SkinParts, FLinearColor(0.56f, 0.31f, 0.2f));
	Paint(SleeveParts, FLinearColor(0.07f, 0.075f, 0.11f));
	Paint(BracerParts, FLinearColor(0.2f, 0.1f, 0.045f));

	PalmMaterial = StormfrayVisuals::MakeGlow(this, StormfrayVisuals::FireGlow);
	PalmGlow->SetMaterial(0, PalmMaterial);

	if (APlayerController* Player = Cast<APlayerController>(GetController()))
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->SetShowMouseCursor(false);
	}
}

void AStormfrayCharacter::BuildInput()
{
	if (Controls)
	{
		return;
	}

	const auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, FName(Name));
		Action->ValueType = Type;
		return Action;
	};
	MoveAction = MakeAction(TEXT("MoveAction"), EInputActionValueType::Axis2D);
	LookAction = MakeAction(TEXT("LookAction"), EInputActionValueType::Axis2D);
	JumpAction = MakeAction(TEXT("JumpAction"), EInputActionValueType::Boolean);
	StrikeAction = MakeAction(TEXT("StrikeAction"), EInputActionValueType::Boolean);
	FireAction = MakeAction(TEXT("FireAction"), EInputActionValueType::Boolean);
	IceAction = MakeAction(TEXT("IceAction"), EInputActionValueType::Boolean);
	ThunderAction = MakeAction(TEXT("ThunderAction"), EInputActionValueType::Boolean);
	ResetAction = MakeAction(TEXT("ResetAction"), EInputActionValueType::Boolean);

	Controls = NewObject<UInputMappingContext>(this, TEXT("Controls"));

	// A key press arrives as X = 1. Negate flips it; Swizzle moves it to Y. Move is X forward, Y right.
	const auto MapMove = [this](const FKey& Key, bool bNegate, bool bSideways)
	{
		FEnhancedActionKeyMapping& Mapping = Controls->MapKey(MoveAction, Key);
		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Controls));
		}
		if (bSideways)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Controls));
		}
	};
	MapMove(EKeys::W, false, false);
	MapMove(EKeys::S, true, false);
	MapMove(EKeys::D, false, true);
	MapMove(EKeys::A, true, true);

	Controls->MapKey(LookAction, EKeys::Mouse2D);
	Controls->MapKey(JumpAction, EKeys::SpaceBar);
	Controls->MapKey(StrikeAction, EKeys::LeftMouseButton);
	Controls->MapKey(FireAction, EKeys::RightMouseButton);
	Controls->MapKey(FireAction, EKeys::One);
	Controls->MapKey(IceAction, EKeys::Q);
	Controls->MapKey(IceAction, EKeys::Two);
	Controls->MapKey(IceAction, EKeys::MiddleMouseButton);
	Controls->MapKey(ThunderAction, EKeys::E);
	Controls->MapKey(ResetAction, EKeys::R);
}

void AStormfrayCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	const APlayerController* Player = Cast<APlayerController>(GetController());
	if (!Player)
	{
		return;
	}

	BuildInput();
	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer()))
	{
		Input->AddMappingContext(Controls, 0);
	}
}

void AStormfrayCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	BuildInput();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogStormfray, Error, TEXT("Enhanced Input is not active, so no controls will work. Check Config/DefaultInput.ini."));
		return;
	}

	// Triggered fires every frame while a key is down.
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AStormfrayCharacter::OnMove);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AStormfrayCharacter::OnLook);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(StrikeAction, ETriggerEvent::Triggered, this, &AStormfrayCharacter::OnStrikeHeld);
	Input->BindAction(FireAction, ETriggerEvent::Triggered, this, &AStormfrayCharacter::OnFireHeld);
	// Frost arms on the press. Holding the key must not arm and cancel in the same hold.
	Input->BindAction(IceAction, ETriggerEvent::Started, this, &AStormfrayCharacter::OnIcePressed);
	// Thunder places on the press. The strike comes after the warning, so holding must not place again.
	Input->BindAction(ThunderAction, ETriggerEvent::Started, this, &AStormfrayCharacter::OnThunderHeld);
	Input->BindAction(ResetAction, ETriggerEvent::Started, this, &AStormfrayCharacter::OnReset);
}

void AStormfrayCharacter::OnMove(const FInputActionValue& Value)
{
	const FVector2D Move = Value.Get<FVector2D>();
	AddMovementInput(GetActorForwardVector(), static_cast<float>(Move.X));
	AddMovementInput(GetActorRightVector(), static_cast<float>(Move.Y));
}

// Turns the view directly rather than through AddControllerPitchInput, whose direction and speed depend
// on a legacy project setting.
void AStormfrayCharacter::OnLook(const FInputActionValue& Value)
{
	if (!Controller)
	{
		return;
	}

	const FVector2D Look = Value.Get<FVector2D>() * LookDegreesPerUnit;
	FRotator View = Controller->GetControlRotation();
	View.Yaw += Look.X;
	View.Pitch = FMath::Clamp(FRotator::NormalizeAxis(View.Pitch) + Look.Y, -MaxLookPitch, MaxLookPitch);
	View.Roll = 0.0;
	Controller->SetControlRotation(View);
}

void AStormfrayCharacter::OnStrikeHeld()
{
	// While a spell is armed, the click places it instead of striking.
	if (FrostArm.bArmed)
	{
		bPlaceFrost = true;
		return;
	}
	if (ThunderArm.bArmed)
	{
		bPlaceThunder = true;
		return;
	}
	AttackTimers.NotifyHeld(EAttack::Strike);
}

void AStormfrayCharacter::OnFireHeld()
{
	AttackTimers.NotifyHeld(EAttack::Fire);
}

void AStormfrayCharacter::OnIcePressed()
{
	ThunderArm.bArmed = false;
	FrostArm.PressFrost(AttackTimers.IsReady(EAttack::Ice));
}

void AStormfrayCharacter::OnThunderHeld()
{
	if (bThunderWinding)
	{
		return;
	}
	FrostArm.bArmed = false;
	ThunderArm.PressThunder(AttackTimers.IsReady(EAttack::Thunder));
}

void AStormfrayCharacter::OnReset()
{
	if (AStormfrayGameMode* GameMode = GetWorld()->GetAuthGameMode<AStormfrayGameMode>())
	{
		GameMode->ResetDummies();
	}
}

void AStormfrayCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	StrikeTime += DeltaSeconds;
	CastTime += DeltaSeconds;

	// The controller has already delivered this frame's input, so a press acts on the same frame.
	AttackTimers.Advance(DeltaSeconds);
	if (AttackTimers.TryStart(EAttack::Strike))
	{
		StartStrike();
	}
	if (AttackTimers.TryStart(EAttack::Fire))
	{
		CastFire();
	}
	if (bPlaceFrost)
	{
		bPlaceFrost = false;
		if (FrostArm.Confirm() && AttackTimers.StartNow(EAttack::Ice))
		{
			PlaceFrost();
		}
	}
	if (bPlaceThunder)
	{
		bPlaceThunder = false;
		FVector GroundPoint;
		if (FindGroundPoint(GroundPoint) && ThunderArm.bArmed && AttackTimers.IsReady(EAttack::Thunder))
		{
			ThunderArm.TryPlace(true);
			AttackTimers.StartNow(EAttack::Thunder);
			PlaceThunder(GroundPoint);
		}
	}
	UpdateThunderWarning(DeltaSeconds);
	UpdateAimRings(DeltaSeconds);

	if (bStrikePending && StrikeTime >= StrikeContactSeconds)
	{
		bStrikePending = false;
		LandStrike();
	}

	HitMarker = FMath::Max(0.0f, HitMarker - DeltaSeconds / 0.25f);
	ViewKick = FMath::FInterpTo(ViewKick, 0.0f, DeltaSeconds, 14.0f);
	Camera->SetFieldOfView(BaseFieldOfView - ViewKick);

	UpdateArms(DeltaSeconds);
}

void AStormfrayCharacter::StartStrike()
{
	StrikeTime = 0.0f;
	bStrikePending = true;
	ViewKick = 1.5f;
}

void AStormfrayCharacter::LandStrike()
{
	const FVector Start = Camera->GetComponentLocation();
	const FVector Direction = GetControlRotation().Vector();
	const FVector End = Start + Direction * StrikeReach;
	const FCollisionShape Fist = FCollisionShape::MakeSphere(StrikeRadius);
	const FCollisionQueryParams Query(FName(TEXT("Strike")), false, this);

	// Dummies first, so a fist grazing the floor or a wall still connects with the target beside it.
	FHitResult Hit;
	if (GetWorld()->SweepSingleByObjectType(Hit, Start, End, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldDynamic), Fist, Query))
	{
		if (ATrainingDummy* Dummy = Cast<ATrainingDummy>(Hit.GetActor()))
		{
			AEffectBurst::Spawn(GetWorld(), FVector(Hit.ImpactPoint), -Direction, EEffectBurst::Strike);
			NotifyHitLanded(Dummy->ReceiveAttack(EAttack::Strike, Direction));
			return;
		}
	}

	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Query))
	{
		AEffectBurst::Spawn(GetWorld(), FVector(Hit.ImpactPoint), FVector(Hit.ImpactNormal), EEffectBurst::Strike);
	}
}

void AStormfrayCharacter::CastFire()
{
	CastTime = 0.0f;
	LastSpell = EAttack::Fire;
	ViewKick = FMath::Max(ViewKick, 1.0f);

	StormfrayVisuals::SetColor(PalmMaterial, StormfrayVisuals::FireGlow);
	PalmLight->SetLightColor(StormfrayVisuals::FireLight);

	const FRotator View = GetControlRotation();
	const FVector Eye = Camera->GetComponentLocation();
	const FVector Hand = Eye + View.RotateVector(FVector(62.0, -15.0, -9.0));
	AMagicBolt::Throw(*this, EAttack::Fire, Eye, Hand, View.Vector());
}

void AStormfrayCharacter::PlaceFrost()
{
	CastTime = 0.0f;
	LastSpell = EAttack::Ice;
	ViewKick = FMath::Max(ViewKick, 1.0f);

	StormfrayVisuals::SetColor(PalmMaterial, StormfrayVisuals::IceGlow);
	PalmLight->SetLightColor(StormfrayVisuals::IceLight);

	const FRotator View = GetControlRotation();
	const FVector Eye = Camera->GetComponentLocation();
	const FVector Direction = View.Vector();
	constexpr double FrostRange = 6000.0;

	FHitResult Hit;
	const FCollisionQueryParams Query(FName(TEXT("FrostAim")), false, this);
	FVector Target = Eye + Direction * FrostRange;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Eye, Target, ECC_Visibility, Query))
	{
		Target = FVector(Hit.ImpactPoint);
	}

	// Start a little ahead of the view so the frost does not leave the hand.
	const FVector Start = Eye + Direction * 90.0;
	AMagicBolt::ThrowAt(*this, EAttack::Ice, Start, Target);
}

bool AStormfrayCharacter::FindGroundPoint(FVector& OutPoint) const
{
	const FVector Eye = Camera->GetComponentLocation();
	const FVector Direction = GetControlRotation().Vector();
	constexpr double ThunderRange = 6000.0;

	FHitResult Hit;
	const FCollisionQueryParams Query(FName(TEXT("ThunderGround")), false, this);
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Direction * ThunderRange, ECC_Visibility, Query))
	{
		return false;
	}

	// Ground only: an upward face on the forest floor, not a dummy, rock or tree.
	const double GroundZ = AStormfrayArena::GroundHeight(Hit.ImpactPoint.X, Hit.ImpactPoint.Y);
	if (Cast<ATrainingDummy>(Hit.GetActor()) || Hit.ImpactNormal.Z < 0.7 || FMath::Abs(Hit.ImpactPoint.Z - GroundZ) > 18.0)
	{
		return false;
	}

	OutPoint = FVector(Hit.ImpactPoint);
	return true;
}

void AStormfrayCharacter::PlaceThunder(const FVector& GroundPoint)
{
	// The 6 second wind-up starts at the click. The circle stays on this ground spot.
	ThunderPlace = GroundPoint;
	bThunderWinding = true;
	bThunderWarning = false;
	ThunderWindupLeft = ThunderWindupSeconds;
}

void AStormfrayCharacter::UpdateThunderWarning(float DeltaSeconds)
{
	if (!bThunderWinding)
	{
		return;
	}

	ThunderWindupLeft -= DeltaSeconds;
	if (!bThunderWarning && ThunderWindupLeft <= ThunderWarningSeconds)
	{
		bThunderWarning = true;
	}

	if (ThunderWindupLeft > 0.0f)
	{
		return;
	}

	bThunderWinding = false;
	bThunderWarning = false;
	ThunderWindupLeft = 0.0f;
	StrikeThunder();
}

void AStormfrayCharacter::StrikeThunder()
{
	ViewKick = FMath::Max(ViewKick, 2.2f);

	const FVector StrikePoint = ThunderPlace;
	const FVector Direction = GetControlRotation().Vector();

	// The main bolt falls from the sky onto the center of the circle.
	const FVector Sky = StrikePoint + FVector(0.0, 0.0, 1600.0);
	ALightningArc::Spawn(GetWorld(), Sky, StrikePoint);
	AEffectBurst::Spawn(GetWorld(), StrikePoint, FVector::UpVector, EEffectBurst::Thunder);

	bool bHitAnyone = false;
	bool bKnockedDown = false;
	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(this, ATrainingDummy::StaticClass(), Found);
	TArray<ATrainingDummy*> Inside;
	for (AActor* Actor : Found)
	{
		ATrainingDummy* Dummy = Cast<ATrainingDummy>(Actor);
		if (!Dummy || Dummy->GetState().IsDown())
		{
			continue;
		}
		if (FVector::Dist(Dummy->GetActorLocation(), StrikePoint) <= ThunderRadius)
		{
			Inside.Add(Dummy);
		}
	}
	for (ATrainingDummy* Dummy : Inside)
	{
		// One bolt from the sky onto each dummy the strike hits.
		const FVector HitPoint = Dummy->GetActorLocation() + FVector(0.0, 0.0, 150.0);
		ALightningArc::Spawn(GetWorld(), HitPoint + FVector(0.0, 0.0, 1600.0), HitPoint);
		AEffectBurst::Spawn(GetWorld(), HitPoint, FVector::UpVector, EEffectBurst::Thunder);

		const FVector Away = (Dummy->GetActorLocation() - StrikePoint).GetSafeNormal();
		bKnockedDown = Dummy->ReceiveAttack(EAttack::Thunder, Away.IsNearlyZero() ? Direction : Away) || bKnockedDown;
		bHitAnyone = true;
	}

	if (bHitAnyone)
	{
		NotifyHitLanded(bKnockedDown);
	}
}

void AStormfrayCharacter::UpdateAimRings(float DeltaSeconds)
{
	const bool bShowFrost = FrostArm.bArmed;
	bThunderHeld = false;

	const FVector Eye = Camera->GetComponentLocation();
	const FVector Direction = GetControlRotation().Vector();
	constexpr double AimRange = 6000.0;

	FHitResult Hit;
	const FCollisionQueryParams Query(FName(TEXT("AimRing")), false, this);
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Direction * AimRange, ECC_Visibility, Query);
	const FVector Point = bHit ? FVector(Hit.ImpactPoint) : FVector::ZeroVector;

	FVector GroundPoint;
	const bool bGround = FindGroundPoint(GroundPoint);
	const bool bPlaced = bThunderWinding;
	if (!bPlaced && !(ThunderArm.bArmed && bGround))
	{
		if (ThunderAimRing)
		{
			ThunderAimRing->SetRingVisible(false);
		}
	}
	else
	{
		const FVector CirclePoint = bPlaced ? ThunderPlace : GroundPoint;
		if (!ThunderAimRing)
		{
			ThunderAimRing = AGroundRing::Spawn(GetWorld(), CirclePoint, ThunderRadius, StormfrayVisuals::ThunderGlow);
		}
		if (ThunderAimRing)
		{
			ThunderAimRing->SetRingVisible(true);
			ThunderAimRing->Place(CirclePoint, ThunderRadius);
			ThunderAimRing->SetFillVisible(bThunderWarning);
			if (bThunderWarning)
			{
				ThunderAimRing->SetFillPulse(0.5f + 0.5f * FMath::Sin(ThunderWindupLeft * 14.0f));
			}
		}
	}

	if (!bHit || !bShowFrost)
	{
		if (FrostAimRing)
		{
			FrostAimRing->SetRingVisible(false);
		}
		return;
	}

	if (!FrostAimRing)
	{
		FrostAimRing = AGroundRing::Spawn(GetWorld(), Point, FrostRadius, StormfrayVisuals::IceGlow);
	}
	if (FrostAimRing)
	{
		FrostAimRing->SetRingVisible(true);
		FrostAimRing->Place(Point, FrostRadius);
	}
}

void AStormfrayCharacter::NotifyHitLanded(bool bKnockedDown)
{
	HitMarker = 1.0f;
	bLastHitKnockedDown = bKnockedDown;
	ViewKick = bKnockedDown ? 4.5f : 3.0f;
}

void AStormfrayCharacter::UpdateArms(float DeltaSeconds)
{
	const bool bWalking = GetCharacterMovement()->IsMovingOnGround();
	const float Speed = bWalking ? static_cast<float>(GetVelocity().Size2D()) / GetCharacterMovement()->MaxWalkSpeed : 0.0f;
	WalkAmount = FMath::FInterpTo(WalkAmount, FMath::Clamp(Speed, 0.0f, 1.0f), DeltaSeconds, 10.0f);
	WalkPhase = FMath::Fmod(WalkPhase + DeltaSeconds * 10.5f, UE_TWO_PI * 2.0f);
	const FVector Bob(0.0, 0.7 * WalkAmount * FMath::Sin(WalkPhase * 0.5f), 0.9 * WalkAmount * FMath::Sin(WalkPhase));

	const float Striking = ThrustAmount(StrikeTime, StrikeContactSeconds, 0.05f, 0.22f);
	RightArm->SetRelativeLocation(RightArmRest + Bob + FVector(44.0, -17.0, 13.0) * Striking);
	RightArm->SetRelativeRotation(FRotator(6.0 + 6.0 * Striking, -8.0 - 6.0 * Striking, -35.0 * Striking));

	const float Casting = ThrustAmount(CastTime, 0.05f, 0.07f, 0.24f);
	LeftArm->SetRelativeLocation(LeftArmRest - Bob + FVector(22.0, 7.0, 10.0) * Casting);
	LeftArm->SetRelativeRotation(FRotator(6.0 + 4.0 * Casting, 8.0 + 6.0 * Casting, 0.0));

	const float Glow = FMath::Clamp(1.0f - CastTime / 0.3f, 0.0f, 1.0f);
	PalmGlow->SetVisibility(Glow > 0.0f);
	PalmGlow->SetRelativeScale3D(FVector(0.04 + 0.1 * Glow));
	PalmLight->SetIntensity(20.0f * Glow);
}
