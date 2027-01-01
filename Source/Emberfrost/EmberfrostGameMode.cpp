#include "EmberfrostGameMode.h"

#include "EmberfrostArena.h"
#include "EmberfrostCharacter.h"
#include "EmberfrostHUD.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "TrainingDummy.h"

AEmberfrostGameMode::AEmberfrostGameMode()
{
	DefaultPawnClass = AEmberfrostCharacter::StaticClass();
	HUDClass = AEmberfrostHUD::StaticClass();
}

void AEmberfrostGameMode::StartPlay()
{
	// The player's pawn already exists here, but nothing has begun play or moved yet, so the floor is in
	// place before gravity applies.
	UWorld* World = GetWorld();
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	World->SpawnActor<AEmberfrostArena>(AEmberfrostArena::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Parameters);

	for (const FVector& Spot : AEmberfrostArena::GetDummySpots())
	{
		const double FacingYaw = (AEmberfrostArena::GetPlayerStart() - Spot).Rotation().Yaw;
		if (ATrainingDummy* Dummy = World->SpawnActor<ATrainingDummy>(ATrainingDummy::StaticClass(), Spot, FRotator(0.0, FacingYaw, 0.0), Parameters))
		{
			Dummies.Add(Dummy);
		}
	}

	Super::StartPlay();
}

AActor* AEmberfrostGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	if (!ArenaStart)
	{
		FActorSpawnParameters Parameters;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ArenaStart = GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), AEmberfrostArena::GetPlayerStart(), FRotator::ZeroRotator, Parameters);
	}
	return ArenaStart;
}

void AEmberfrostGameMode::ResetDummies()
{
	for (ATrainingDummy* Dummy : Dummies)
	{
		if (Dummy)
		{
			Dummy->ResetDummy();
		}
	}
}

int32 AEmberfrostGameMode::CountStanding() const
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
