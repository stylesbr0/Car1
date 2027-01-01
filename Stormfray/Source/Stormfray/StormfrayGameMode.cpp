#include "StormfrayGameMode.h"

#include "StormfrayArena.h"
#include "StormfrayCharacter.h"
#include "StormfrayHUD.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "TrainingDummy.h"

AStormfrayGameMode::AStormfrayGameMode()
{
	DefaultPawnClass = AStormfrayCharacter::StaticClass();
	HUDClass = AStormfrayHUD::StaticClass();
}

void AStormfrayGameMode::StartPlay()
{
	// The player's pawn already exists here, but nothing has begun play or moved yet, so the floor is in
	// place before gravity applies.
	UWorld* World = GetWorld();
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	World->SpawnActor<AStormfrayArena>(AStormfrayArena::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Parameters);

	for (const FVector& Spot : AStormfrayArena::GetDummySpots())
	{
		const double FacingYaw = (AStormfrayArena::GetPlayerStart() - Spot).Rotation().Yaw;
		if (ATrainingDummy* Dummy = World->SpawnActor<ATrainingDummy>(ATrainingDummy::StaticClass(), Spot, FRotator(0.0, FacingYaw, 0.0), Parameters))
		{
			Dummies.Add(Dummy);
		}
	}

	Super::StartPlay();
}

AActor* AStormfrayGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	if (!ArenaStart)
	{
		FActorSpawnParameters Parameters;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ArenaStart = GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), AStormfrayArena::GetPlayerStart(), FRotator::ZeroRotator, Parameters);
	}
	return ArenaStart;
}

void AStormfrayGameMode::ResetDummies()
{
	for (ATrainingDummy* Dummy : Dummies)
	{
		if (Dummy)
		{
			Dummy->ResetDummy();
		}
	}
}

int32 AStormfrayGameMode::CountStanding() const
{
	int32 Standing = 0;
	for (const ATrainingDummy* Dummy : Dummies)
	{
		if (Dummy && !Dummy->GetState().IsDown())
		{
			++Standing;
		}
	}
	return Standing;
}
